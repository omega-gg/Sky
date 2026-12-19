# Web loader: Qt WebView for the TLS check and Anubis

## Context
Some sites block Sky's `WLoaderNetwork` before any backend logic runs:
- Cloudflare rejects the TLS fingerprint of Qt's network stack;
- Anubis serves a proof-of-work page instead of the content.

**Why a web view.** A web view is a real browser engine, so it passes both checks and whatever
comes next. That rules out libcurl-impersonate (fingerprint only, no JavaScript) and a native
Anubis solver (one algorithm only).

| Platform | Engine |
|---|---|
| Windows | WebView2 |
| Android | Android System WebView |
| macOS, iOS | WKWebView |
| Linux | Qt WebEngine (Qt's only Linux backend) |

**What we revive.** Sky already has the pieces:
- the commented `TypeWeb` query type;
- a `WLoaderWeb` on QWebEngine, in a SkWeb module that is never built;
- a deploy that ships the QtWebView QML module and its plugins on Linux, macOS, Android and
  MSVC.

We replace SkWeb with a small `WLoaderWeb` in SkGui, which drives a QML `WebView` created on the
first request.

**Constraints:** Qt 6.10.1 (no Qt upgrade), MinGW on Windows, Qt 6 only, every platform including
Linux, no startup cost, and the fastest runtime we can get.

Rules: efficient, minimal, clean and simple; reuse Sky; faithful to the codebase.

## Decisions
- **Opt-in only.** Only `TypeWeb` queries reach the web view (VBML `SET type "web"`).
  `WLoaderNetwork` and every other query are untouched.
- **Backends limit its use by design.** A backend sets `type "web"` only on the queries a site
  actually protects (usually the page or search query), and keeps its API, media and cover
  queries on the default loader. `doc/plan/loader-web.md` states this rule for backend authors.
  There is no native solver and no automatic fallback, so `WLoaderNetwork` never pays for it.
- **Minimal web dependency:**
  - Qt WebView only: the QML module plus one backend plugin per platform;
  - WebEngine stays only where it's Qt's only backend, Linux;
  - the deploy drops it on macOS (WKWebView) and on Windows MSVC (WebView2), and `generate.sh`
    stops downloading `qtwebengine` there.
- **No startup cost on any platform:**
  - no app or Sky library links Qt WebView;
  - the view is a QML `WebView`, created from a component string on the first `TypeWeb` request,
    the way `WControllerApplication` creates `Main.qml` (`QQmlComponent` on
    `wControllerDeclarative->engine()`);
  - the QML import loads `Qt6WebView` and its backend only at that point, Linux's WebEngine
    included, so Qt WebView's startup hook runs then and not at launch;
  - the view is deleted 60 s after its queue empties, which frees the engine's memory.
- **Public API only:**
  - the QML `WebView` has the properties, `loadingChanged`, `runJavaScript(script, callback)` and
    `visible` that we need, in Qt 6.10;
  - there are no private headers;
  - the component string adds two signals for C++:
    ```
    import QtWebView
    WebView
    {
        signal loaded
        signal result(int id, variant value)
        visible: false
        onLoadingChanged: function(request)
        {
            if (request.status == WebView.LoadSucceededStatus
                ||
                request.status == WebView.LoadFailedStatus) loaded()
        }
        function run(id, script)
        {
            runJavaScript(script, function(value) { result(id, value) })
        }
    }
    ```
  - C++ sets `url` with `setProperty` and calls `run` with `QMetaObject::invokeMethod`;
  - each script carries an id, bumped for every script and every query, so a late result from a
    former script or an aborted query is skipped;
  - we keep QML over Qt 6.11's public C++ `QWebView`: linking `Qt6WebView` runs its startup
    hook in every app (Linux loads WebEngine at launch), while the QML view costs nothing until
    the first `TypeWeb` request, which most runs never make.
- **Fast after the first page:**
  - the view is a cleared context for one origin: the first request loads the page once, and
    the browser passes the TLS check and runs the challenge;
  - every request, the first included, is then a synchronous `XMLHttpRequest` run in the page:
    the browser's TLS and cookies, no rendering, and the raw response that backends expect;
  - a request to another origin loads that origin first;
  - the engines keep their cookies on disk, so the next launch usually skips the challenge.
- **No rendering and no unnecessary page work.** The engine only has to pass the challenge:
  - **Hidden:** the view is never shown, so nothing is painted or composited. `visible: false`
    isn't enough outside a scene (see Learnings), so the loader also hides the backend's native
    window. WebView2 and WebEngine produce no frames for a hidden view, an unattached Android
    WebView doesn't draw, and WKWebView renders nothing outside a window.
  - **Parked:** once an origin is cleared, the view navigates to `<origin>/robots.txt`, a small
    plain text page with no scripts and no subresources. The heavy page's scripts, ads, timers and
    pending loads die at once. XHRs are then sent from that parked page.
  - **Chromium switches (Windows and Linux):** before the first view is created, and only when
    the user hasn't set it, the loader sets `WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS` (Windows) or
    `QTWEBENGINE_CHROMIUM_FLAGS` (Linux) with `qputenv`, so no plugin code changes. The switches:
    `--blink-settings=imagesEnabled=false --autoplay-policy=user-gesture-required --mute-audio
    --disable-background-networking`. That's no images, no media playback and no background
    update traffic. `--disable-gpu` (no GPU process) is added only if the challenges still pass
    without it, since Cloudflare may check WebGL.
  - **Android:** `getSettings().setBlockNetworkImage(true)` on the WebView, via `QJniObject` on
    the container window's `winId()` and run on the Android main thread (~8 lines,
    `Q_OS_ANDROID`).
  - **Apple:** WKWebView has no simple switch for images, so they load once per origin.
  - **The result:** subresources load only during the one page load per origin, rendering never
    happens, and after that the engine sits idle except for our XHRs.
- **End of a challenge:**
  - after each load, succeeded or failed, a probe runs
    `!!document.getElementById('anubis_challenge') || document.title == 'Just a moment...'`;
  - Anubis and Cloudflare both navigate when they're done, so we wait for the next load, with no
    polling;
  - a 30 s timeout gives an error.
- **Expired clearance:** an XHR answering 403 or 503, or holding `anubis_challenge`, clears the
  origin, then reloads and retries once.
- **Requests** are queued, since there's one view. The script is built with `QJsonDocument`:
  ```
  (function(r){try{var x=new XMLHttpRequest();x.open(r.method,r.url,false);
  for(var k in r.headers)x.setRequestHeader(k,r.headers[k]);x.send(r.body);
  return x.status+' '+x.responseURL+' '+x.responseText}
  catch(e){return '0 '+r.url+' '+e}})(<json>)
  ```
  - it returns `'<status> <url> <text>'`: the url is the final one after redirections, status 0
    is an error with the exception text, 400 and above give the body with an `HTTP <status>`
    error;
  - a script that dies with a navigation answers `undefined`, which reads as status 0 with no
    text: the query fails with `Request failed` and keeps its url;
  - `body` is left out when empty, `send(undefined)` sends nothing;
  - `method` defaults to GET, or POST when there's a body (as `WLoaderNetworkPrivate::getReply`
    does);
  - the headers use the newline form of `WLoaderNetwork::load`.
- **Linux:** WebEngine needs `Qt::AA_ShareOpenGLContexts` before the application exists. That's
  one free `setAttribute` line in `WApplication.cpp`, next to the existing attributes, on Linux
  only.

## Windows: the WebView2 backend with MinGW
Qt builds `qtwebview_webview2` only with MSVC: the condition in `configure.cmake` is
`WIN32 AND MSVC AND WebView2_FOUND`, the same in 6.10, 6.11 and 6.12. The QtWebView QML module
itself ships for MinGW. We build the backend ourselves:
- **Sources:** Qt 6.12.1's `Src/qtwebview/src/plugins/windows` (3 files) goes into
  `Sky/src/3rdparty/qtwebview2/`. `qtwebview2.pro` (`TEMPLATE = lib`, `CONFIG += plugin`,
  `QT += widgets webview-private`) builds it into `Sky/lib/webview`, and the deploy puts it in
  `webview/`, where Qt loads it on first use like any backend. `widgets` is for the headers only,
  the source includes `<QtWidgets/QtWidgets>`.
- **MinGW patch:**
  - mingw-w64 has `wrl/client.h` (`ComPtr`) but not `Microsoft::WRL::Callback`, so
    `qwebview2mingw_p.h` adds a ~50-line `Callback` template (an `IUnknown` ref count around a
    lambda), with the uuids and `Q_ASSERT_SUCCEEDED` (see Learnings);
  - mingw-w64 has no `wrl/implements.h` either, which `WebView2EnvironmentOptions.h` needs, so
    the backend skips its `qrc` scheme registration on MinGW;
  - the NOTE in `qtwebview2.pro` lists the three edits to Qt's files.
- **WebView2 SDK:** NuGet `Microsoft.Web.WebView2` 1.0.4370.26, through `3rdparty/generate.sh`:
  - the headers go to `Sky/include/WebView2`;
  - `x64/WebView2Loader.dll` goes to `lib` and to the deploy;
  - MinGW links the DLL directly.
- **Runtime:** WebView2 comes with Windows 10 and 11. Its data folder is the plugin's
  `AppLocalDataLocation/WebView2`.
- **Dev builds:** Qt's own `plugins` folder has no MinGW backend, so an app's `configure.sh`
  copies `webview/` and `WebView2Loader.dll` from `Sky/deploy` into `bin`. Qt finds the plugin
  next to the executable. Without it the view logs `No WebView plug-in found!` and the query
  times out.

## Files
**Sky** (on a dev branch)
- **`src/SkGui/src/io/WLoaderWeb.{h,_p.h,cpp}`:** new, beside `WLoaderAccount`, and added to
  `io.pri`.
  - Guard: `#ifndef SK_NO_LOADERWEB` (`Sk.h` sets it before Qt 6), `SK_GUI_EXPORT`.
  - Private members: `QObject * view`, `QList<WLoaderWebQuery> queue`,
    `WLoaderWebQuery current`, `QString origin`, `bool parked`, `bool retry`, `int id`,
    `QTimer timer` (the 30 s timeout and the 60 s idle).
  - `WLoaderWebQuery` holds the reply, the url and the script, since `getData` only works after
    `load` returns.
  - Private slots: `onLoaded()`, `onResult(int, const QVariant &)` and `onTimeout()`.
  - **`load`** queues a `QBuffer`.
  - **`abort`** drops the request from the queue, or forgets the current one, then calls
    `complete`, as `WLoaderBarcode::abort` does. A reply that its deleted data has already
    cleared isn't completed.
  - **Errors** go through `setError(getData(buffer), …)`.
- **Remove SkWeb.** The `src/SkWeb` module, its includes, its line in `include/generate.sh` and
  its commented lines in `Sky.pro` all go: the module was never built, and it is the QWebEngine
  version of this loader.
- **Query type:**
  - `src/SkGui/src/media/WBackendNet.h`: uncomment `TypeWeb`, after checking that no stored
    value depends on the enum order;
  - `src/SkBackend/src/media/WBackendUniversal.cpp`, `getTypeQuery`: map `"web"` to `TypeWeb`.
- **`src/SkGui/src/kernel/WApplication.cpp`:** `AA_ShareOpenGLContexts` on Linux.
- **`src/3rdparty/qtwebview2/`:** the MinGW backend, in `Sky.pro` `SUBDIRS` for `win32-g++` on
  Qt 6, tools build included since the tools deploy ships it.
- **`deploy.sh`:**
  - the MinGW branch also copies the QtWebView QML module, `Qt6WebView.dll`,
    `Qt6WebViewQuick.dll`, our `webview/qtwebview_webview2.dll` and `WebView2Loader.dll`;
  - Linux, macOS and Android already ship QtWebView and the plugins;
  - the WebEngine copies (`QtWebEngineProcess`, `resources`, the QtWebEngine QML module and the
    macOS frameworks) are removed on macOS and Windows MSVC, and stay on Linux.
- **`configure.sh`:** copies `include/WebView2` and the loader DLL.
- **`doc/plan/loader-web.md`:** this plan, then the learnings.

**3rdparty:** `generate.sh` changes:
- it adds `qtwebview` to the MinGW Qt modules;
- it downloads the WebView2 SDK (`WebView2_version="1.0.4370.26"`);
- it keeps `qtwebengine qtwebchannel qtpositioning`, and their `resources` and
  `QtWebEngineProcess` moves, for Linux only.

**Sky-runtime**
- **`src/controllers/ControllerCore.cpp`:** under `#ifndef SK_NO_LOADERWEB`, a `WLoaderWeb` is
  registered on `TypeWeb`, like `WLoaderBarcode`. QML doesn't see it.
- **`test/sky-subtitle.sky`** tests it through a real backend (see Learnings).

**Apps:** MotionBox, MotionMonkey and tevolution register it the same way. Their `deploy.sh`
ships the WebView like Sky-runtime's, and `configure.sh` copies the MinGW backend after SSL.

**clientVBML** is a console app, it loads web backends such as OpenSubtitles:
- on Qt 6 it starts with `WApplication::create`, since the view needs a gui application, and
  drops `SK_NO_QML` so `WControllerDeclarative` creates the engine;
- its deploy adds the Gui, Widgets and Quick runtime, the platform plugin and the WebView;
- on Linux it needs a display, or `QT_QPA_PLATFORM=offscreen`.

## Verification (one targeted check at a time)
1. **Test first:** build the MinGW WebView2 backend, then run a throwaway QML file in the
   scratchpad with the component above on an Anubis URL. This validates:
   - the `Callback` shim;
   - the SDK headers with GCC 13;
   - `visible: false` with no window parent.
2. **Build:** Sky, then Sky-runtime. MotionBox and MotionMonkey build unchanged.
3. **Startup:** 10 timed runs of `sky sky-hello.sky quit=0` before and after, within noise.
   `Qt6WebView` is absent from the loaded modules until the first `TypeWeb` request.
4. **Anubis:**
   - the first request logs the challenge time once, then the real title;
   - the next requests take network time only;
   - a relaunch skips the challenge.
5. **Cloudflare:** a URL that `WLoaderNetwork` gets as 403 returns its content.
6. **Resources:**
   - the WebView2 or WebEngine network log shows no image or media requests;
   - the engine processes use about 0% CPU while parked;
   - list the process count with and without `--disable-gpu`, and keep it only if Anubis and
     Cloudflare still pass.
7. **Idle and abort:**
   - 60 s after the last request, the engine processes are gone;
   - quitting during a challenge doesn't crash or hang.
8. **Linux and Android:** the same `sky-subtitle.sky` run, with WebEngine on Linux and a device on
   Android. macOS and iOS come after.

## Risks
- **Hidden views** may be throttled. The fallback is a 1x1 window off screen.
- **Bot scores:** Cloudflare may score a browser with no images or no GPU as a bot. Each switch
  is kept only if the challenges still pass.
- **`robots.txt`** can be missing (404). That's fine, since any small page on the origin works
  for parking.
- **Synchronous XHR:**
  - requests to one origin are sequential;
  - text only;
  - the browser forbids some headers (User-Agent, Cookie).
- **Interactive challenges:** a Turnstile that asks for a click, or a CAPTCHA, times out as an
  error.
- **iOS:** QML imports in a C++ string aren't scanned, so the static build needs `QtWebView` and
  `qtwebview_darwin` imported explicitly.
- **Linux size:** WebEngine stays a large dependency, but it's already deployed today and it's
  loaded only on first use.

## Learnings
- **The native window shows.** A Qt WebView backend creates its own native window, and WebView2
  makes it visible (a frameless `Qt::Tool` window). `WebView` is a `QQuickWindowContainer`, which
  hides that window from `polish()` only when the item sits in a `QQuickWindow`. Ours has no
  scene, so `WLoaderWeb` hides the window itself through the item's `window` property, right
  after creating the view. Anubis and Cloudflare still pass with the window hidden.
- **MinGW backend:** besides `Callback`, the shim needs `__CRT_UUID_DECL` for the 12 WebView2
  interfaces that `ComPtr` and `Callback` query, and `Q_ASSERT_SUCCEEDED`, which Qt defines for
  MSVC only. The plugin links `ole32` for `CoTaskMemFree`, and `L#x` becomes `QStringLiteral(#x)`.
- **Measured** on Windows 11 with WebView2, from a URL test since replaced by
  `sky-subtitle.sky`:

| Case | First request | Next requests |
|---|---|---|
| Anubis, cold profile (git.devuan.org) | 2.8 s, challenge included | 100 to 200 ms |
| Anubis, warm profile (cookie kept) | 0.7 s | about 100 ms |
| Cloudflare challenge (crunchbase.com, `Cf-Mitigated: challenge` for curl) | 0.6 to 1.3 s | 2 ms |

- **Unsupported checks:** freedesktop's GitLab serves a human verification form after its
  Anubis proof of work, and Indeed's own security check fails the XHR with a `NetworkError`. The
  loader returns these as errors, it never tries to get around a human check.
- **QML test:** `String.fromCharCode.apply` reads a typed array as zeros, and `Uint8Array`
  throws on an empty `ArrayBuffer`. The test decodes plain array chunks and skips empty replies.
- **Redirections:** the browser follows them inside the XHR, so the request returns
  `responseURL` and the loader applies it with `applyUrl`, as `WLoaderBarcode` does. Backends
  read it as `urlRedirect`, OpenSubtitles does when a search lands on a subtitle page.
- **OpenSubtitles** (backend 1.0.12) validates the loader with a real backend:
  - only the search and the subtitle pages on `www.` are `type "web"`, the zip on `dl.` has no
    challenge and stays on `WLoaderNetwork`, which keeps the loader text only;
  - a backend's `validate` is also in its `index.vbml` row, and a source is matched against the
    row, so moving a backend to another host means changing both;
  - `Sky-runtime/test/sky-subtitle.sky <query> [label=<language>]` searches, loads the first
    subtitle and logs its first line, after waiting for the backend index;
  - on a cold profile, 2026-12-08: 15 results in 3.8 s, Anubis and Cloudflare included, then the
    subtitle page and the zip in 0.9 s, with real French subtitles for `Modern Times`;
  - clientVBML is a console app without a web view, so the labs test can't cover it yet.
