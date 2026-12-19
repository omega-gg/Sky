# Web loader: libcurl-impersonate and the Anubis solver

## Context
Some sites block Sky's `WLoaderNetwork` before any backend logic runs:
- Cloudflare rejects the TLS fingerprint of Qt's network stack;
- Anubis serves a proof-of-work page instead of the content.

Today the only answer is Chromium (`SkWeb/WLoaderWeb`, its registration commented out in
MotionBox), which is too heavy and doesn't exist on mobile.

We add a Sky loader with two parts:
- **TLS:** libcurl-impersonate sends Chrome's TLS and HTTP/2 fingerprint.
- **Anubis:** a native solver built on `QJsonDocument` and `QCryptographicHash`.

Backends opt in per query with VBML `SET type "web"`.

We test it under Sky-runtime on Windows first. Mobile was checked: the packages exist for
Android (4 ABIs) and iOS.

**Relevance:**
- The original lwthiker/curl-impersonate has stalled, but the lexiforest fork is maintained:
  v2.4.2 came out on 2026-12-07, on curl 8.23, with targets up to `chrome154` and
  `safari26_0_ios`.
- yt-dlp's `--impersonate` uses that fork through curl_cffi.
- The cookie jar uses the Netscape format, the same as yt-dlp's `--cookies cookies.txt`, so a
  cookies.txt exported for yt-dlp works as is. `--cookies-from-browser` (decrypting browser
  databases) is out of scope.

Rules: efficient, minimal, clean and simple; reuse Sky; faithful to the codebase. The first step
is to copy this plan to `Sky/doc/plan/loader-curl.md`.

## Decisions
- **Profile:** `chrome154`, not `chrome124` (2024, stale), set by
  `curl_easy_impersonate(curl, "chrome154", 1)`. The 1 adds Chrome's default headers. The profile
  is one `#define` in the `.cpp`.
- **TLS verification:** `CURLOPT_SSL_VERIFYPEER 0`, as `WLoaderNetwork` does (`VerifyNone`).
  - It doesn't change the fingerprint.
  - It removes the need for a CA bundle on mobile.
- **Threading:** one worker thread per loader, running a `curl_multi` loop.
  - One `CURLSH` shares the cookies, so no locks are needed.
  - Requests enter through a mutex queue and `curl_multi_wakeup`.
  - Results come back with a queued `QMetaObject::invokeMethod`.
  - The shared `wControllerFile` read thread is not used, because a network request would block
    file reads.
- **Cookies:**
  - `pathStorage() + "/cookies.txt"` is loaded once into the share.
  - It is flushed with `CURLOPT_COOKIELIST "FLUSH"` after each Anubis pass and in the
    destructor.
  - `data->cookies() == false` leaves the share off for that request.
- **Anubis "fast" and "slow"** (the default, protocol v1.28.2):
  - Detect a 200 page holding `<script id="anubis_challenge" type="application/json">`.
  - Parse `{rules:{difficulty}, challenge:{id, randomData}}` and the `anubis_base_prefix`
    script.
  - Search `nonce = 0, 1, …` until `sha256(randomData + decimal nonce)` in hex starts with
    `difficulty` zeros. One `QCryptographicHash` is reused with `reset()`, and the check runs on
    the raw bytes (`difficulty / 2` zero bytes, plus a zero high nibble when odd).
  - GET `{prefix}/.within.website/x/cmd/anubis/api/pass-challenge?id=&response=&nonce=&redir=&elapsedTime=`
    on the same handle with `FOLLOWLOCATION`:
    - the test cookie `techaro.lol-anubis-cookie-verification` is already in the share;
    - the 302 sets `techaro.lol-anubis` and leads back to the page.
  - One attempt per request. A second challenge is an error.
  - `metarefresh`, `preact` and the wasm algorithms are left out, as an error naming the
    algorithm.
  - `Accept-Encoding` comes from the Chrome profile, which includes gzip, as Anubis requires.
- **Query:** `TypeWeb` is re-enabled in `WBackendNet.h`, and `getTypeQuery` maps `"web"` to it.
  - The header uses the newline form (`Key: value` lines go into a `curl_slist`).
  - A body is sent with `POSTFIELDS`, and a method with `CUSTOMREQUEST`.
  - The final URL goes through `applyUrl` when it changed.

## Files
**Sky** (on a dev branch)
- **`src/SkCore/src/io/WLoaderCurl.{h,_p.h,cpp}`:**
  - modelled on `WLoaderNetwork` and `WLoaderBarcode` (`load` and `abort`, a `QBuffer` per
    request, `complete`, `setError`);
  - `#ifndef SK_NO_LOADERCURL`, `SK_CORE_EXPORT`, `W_DECLARE_PUBLIC`;
  - private statics: `getAnubis(html, url)`, which returns the pass URL or an empty string, and
    `solve(randomData, difficulty)`.
  - **Add it to `src/SkCore/src/io/io.pri`.**
- **`src/Sk.pri`:** `!exists($$SK/include/curl): DEFINES += SK_NO_LOADERCURL`, the same pattern
  as the `SK_VLC` probe. Builds without curl are unchanged.
- **`src/SkCore/SkCore.pro`:**
  - `!contains(DEFINES, SK_NO_LOADERCURL)`: `LIBS += -L$$SK/lib -lcurl-impersonate`;
  - Android uses `lib/$$ABI` with the static `.a` and `-Wl,--exclude-libs,libcurl-impersonate.a`.
- **Media query type:**
  - `src/SkGui/src/media/WBackendNet.h`: uncomment `TypeWeb`, after checking that no enum value
    is stored or compared as a number;
  - `src/SkBackend/src/media/WBackendUniversal.cpp`, `getTypeQuery`: map `"web"` to `TypeWeb`.
- **Packaging:**
  - `configure.sh` copies `include/curl` and, on Windows, `libcurl-impersonate.dll` into
    `include/` and `lib/`;
  - `deploy.sh` copies the DLL;
  - `include/generate.sh` is unchanged (SkCore is already covered), but includes are regenerated
    for `WLoaderCurl`.
- **`doc/plan/loader-curl.md`:** this plan, then the learnings.

**3rdparty** (omega-gg/3rdparty)
- **`generate.sh`:** `curl_version="2.4.2"`. It downloads
  `https://github.com/lexiforest/curl-impersonate/releases/download/v$curl_version/libcurl-impersonate-v$curl_version.<target>.tar.gz`
  into `$external/curl-impersonate/$curl_version`.
- **Targets:**
  - Windows: `x86_64-win32`; `i686-win32` for win32;
  - Linux: `x86_64-linux-gnu`;
  - macOS: `x86_64-macos` and `arm64-macos`;
  - Android: `aarch64-linux-android`, `arm-linux-androideabi`, `i686-linux-android` and
    `x86_64-linux-android`;
  - iOS: the static `.a` or the xcframework.
- **Scope:** only Windows is wired and tested in this pass. The other targets are added to the
  download table so that the mobile work is a configure-only step.

**Sky-runtime**
- **`src/controllers/ControllerCore.{h,cpp}`:**
  - under `#ifndef SK_NO_LOADERCURL`, `_loaderWeb = new WLoaderCurl(this)` is registered on
    `TypeWeb`;
  - `Q_PROPERTY(WAbstractLoader * loaderWeb …)` exposes it;
  - a `controllerDownload` context property is added beside `controllerFile`.
- **`test/sky-web.sky`:** `sky sky-web.sky <url>... [quit=<ms>]`.
  - It calls `controllerDownload.getData(core.loaderWeb, url, item)` for each URL.
  - On `loaded` it logs a `WEB` line: the url, the error, the size, the `<title>` and the first
    200 characters.
  - It writes into `test/web/log/` (an empty `.gitignore` placeholder).
- **Packaging:** `configure.sh` and `deploy.sh` copy the DLL, as for the other libraries.

## Verification (one targeted check at a time)
1. **Build:** Sky with curl present, and Sky without `include/curl` to check the guard. Then
   Sky-runtime.
2. **Fingerprint:** `sky sky-web.sky https://tls.peet.ws/api/all`. The JA4 and the Akamai HTTP/2
   fingerprint match Chrome's, and the user agent says Chrome 154. Compared with
   `WLoaderNetwork` on the same URL, they differ.
3. **Anubis:** a live Anubis-protected URL, found at test time:
   - the log shows the difficulty, the nonce and the solve time, then the real page title;
   - a second run is served directly from the saved `techaro.lol-anubis` cookie in
     `cookies.txt`.
4. **Cloudflare:** a Cloudflare-fronted page that rejects `WLoaderNetwork` returns its content.
5. **Abort and quit:** quit during a request, with no crash or hang (the worker joins), and the
   cookie jar is saved.
6. **Regression:** `sky-player.sky` plays as before.

Commits are local, with no Claude trailer. Nothing is pushed without the user's word.

## Risks
- **Cloudflare:** a JavaScript challenge or Turnstile is not solved. Only the TLS and HTTP/2
  fingerprint passes.
- **Anubis:** a site that picks `metarefresh`, `preact` or the wasm algorithms fails clearly. Its
  protocol details were read from the main branch (v1.28.2) and may change.
- **MinGW:** it links the DLL directly. If `-lcurl-impersonate` picks the MSVC
  `libcurl-impersonate.lib`, only the DLL is copied into `Sky/lib`.
- **Fingerprint age:** `chrome154` ages, so the profile is bumped with the package version.
