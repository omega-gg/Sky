# Chromecast with the FFmpeg player

## Context
With VLC, Sky casts to a Chromecast through libVLC's renderer: `WVlcEngine` discovers the devices,
`WBackendVlc` adds them as `OutputChromecast` outputs, and VLC remuxes or transcodes the stream
and serves it. The FFmpeg engine, the default on Qt 6, has none of this
(`doc/backend-ffmpeg.md`: "Everything VLC does is supported except Chromecast").

We add it to Sky, for every source the player reads (local files, HTTP, HLS/DASH and live,
separate video and audio, torrent, VBML hubs and images), plus the Sky subtitle as a WebVTT track,
which VLC never sends. The apps need no QML change: a Chromecast is a `ModelOutput` row, and
`player.currentOutput` selects it.

VLC 4 is the reference, at this revision for a later resync:

| Item | Value |
|---|---|
| Repository | `https://code.videolan.org/videolan/vlc` (GitHub mirror `videolan/vlc`) |
| Revision | master `046110d8488aeeefcd31f102235d7d853d252e2a` (2026-12-03) |
| Last Chromecast change | `bcfee03e6f6f72d2e1512dd4884c5a7bafc91eed` (2026-11-24) |
| Files | `modules/stream_out/chromecast/` (`cast.cpp`, `chromecast_ctrl.cpp`, `chromecast_communication.cpp`, `cast_channel.proto`) |

To resync, diff that folder from the Chromecast revision to the new one:
`git log bcfee03e6f..origin/master -- modules/stream_out/chromecast`.

What we take from it:
- Cast v2 over TLS on port 8009: the connection, heartbeat, receiver and media namespaces.
- A seek restarts the stream and sends a new LOAD.
- A live Matroska or WebM stream over a small HTTP server.
- Copy what the device decodes, otherwise transcode, with a fallback when LOAD fails.

Rules: efficient, minimal, clean and simple; reuse Sky; faithful to the codebase; casting in its
own classes. The stream server stays protocol-agnostic, so tevolution can later use it to ask a
local player to re-encode and forward a stream. Copy this plan to `Sky/doc/chromecast.md`.

## Decisions
- **Subtitles:** the Sky subtitle is served as a WebVTT side track (LOAD `tracks` +
  `activeTrackIds`), so it costs no re-encode.
- **Discovery:**
  - our own small mDNS client over `QUdpSocket` on Windows, Linux and Android;
  - Bonjour (`dns_sd`) on macOS and iOS, already allowed by the iOS `Info.plist`
    (`NSBonjourServices _googlecast._tcp`).
- **Test device:** "Room TV", picked by its friendly name in the output list.
- **No protobuf library and no device auth:** the 6 `CastMessage` fields are encoded by hand, as
  minimal senders do, and the payloads use `QJsonDocument`.
- **No Range and no SEEK message:** as VLC, a seek restarts the stream and sends a new LOAD, and
  the time is `start + receiver currentTime`.
- **Audio:** copied when the device decodes it, otherwise AAC. Our FFmpeg has no MP3 encoder, which
  VLC uses.

## Classes (`Sky/src/SkMedia`)
| Class | Files | Role |
|---|---|---|
| `WFfmpegRelay` | `src/ffmpeg/WFfmpegRelay.{h,_p.h,cpp}` | Protocol-agnostic. 1 or 2 inputs and a start time become live Matroska/WebM, copied or transcoded, or an image served as-is, plus an optional WebVTT file, all over a LAN HTTP server. |
| `WChromecastScanner` | `src/media/WChromecastScanner.{h,_p.h,cpp}` | One per backend, alive while the outputs scan. Emits `deviceAdded(WChromecastDevice)` and `deviceRemoved(id)`. `WChromecastDevice { id, name (fn), model (md), address, port, video (ca bit 0) }`. |
| `WChromecast` | `src/media/WChromecast.{h,_p.h,cpp}` | The Cast v2 client plus the glue to the relay. Its API mirrors `WFfmpegPlayer` (`setSource`, `play(at)`, `pause`, `stop`, `seek`, `setVolume`, `setOutput`, `setTracks`, `setQuality`, `setProxy`, `setSubtitle`), and it posts **`WFfmpegPlayer` events** filtered by session, so `WBackendFfmpeg::event()` is reused as is. |

They follow the Sky conventions: `QObject + WPrivatable`, `*_p.h`, `SK_MEDIA_EXPORT`,
`#ifndef SK_NO_<CLASS>`.

## Phase 0: reuse without runtime cost
- Promote the file-static `getHardware()` and `FFMPEGPLAYER_DEVICE` of `WFfmpegPlayer.cpp` to
  `WFfmpegPlayerPrivate` statics.
- Extract the track loop of `applyReady()` into `static getTracks(AVFormatContext *, video,
  audio)`.
- Make the open step of `WFfmpegDownloadPrivate` a static `openFormat(url, proxy, header,
  interrupt, remote)`, shared by the download and the relay.
- Existing helpers to reuse: `WFfmpegPlayerPrivate::getOptions`, `getHeader`, `getProxy`,
  `getStream` (tracks and HLS variants), `getBase`, `getTime`; `WFfmpegDownloadPrivate::getUrl`,
  `readInput`, `getPacketTime` and its earliest-packet interleave loop.
- **Guards** in `Sk.h`:
  - the `SK_VLC` block adds `SK_NO_FFMPEGRELAY` and `SK_NO_CHROMECAST`;
  - `SK_NO_CHROMECAST` implies `SK_NO_CHROMECASTSCANNER`;
  - the relay only needs `SK_NO_FFMPEGRELAY`, so tevolution can use it without Chromecast.
- **Files:**
  - the 3 classes go in `SkMedia/src/ffmpeg/ffmpeg.pri` and in each app's `src/ffmpeg/ffmpeg.pri`
    (MotionMonkey, MotionBox, HelloSky, Sky-runtime, tevo, tevolution);
  - regenerate `include/SkMedia` with `tools/includeGenerator`;
  - no new library: QtNetwork is already linked, `dns_sd` is in libSystem, and `QJniObject` is in
    QtCore.

## Phase 1: discovery
- **mDNS:** a `QUdpSocket` on `AnyIPv4:5353` (`ShareAddress|ReuseAddressHint`) joins
  `224.0.0.251` on each multicast interface, or binds port 0 when 5353 is taken. It sends a PTR
  query for `_googlecast._tcp.local` every 10 s while scanning and parses PTR, SRV, TXT
  (`id fn md ca`) and A records, with name compression. A device goes after 3 missed rounds or a
  goodbye (TTL 0).
- **Android:**
  - a `WifiManager` MulticastLock via `QJniObject` while scanning;
  - `CHANGE_WIFI_MULTICAST_STATE` in `MotionMonkey/dist/android/qt6/AndroidManifest.xml`.
- **Apple:** `DNSServiceBrowse`, then `DNSServiceResolve`, then `DNSServiceGetAddrInfo` (IPv4).
  Each ref gets a `QSocketNotifier` on `DNSServiceRefSockFD`.
- **`WBackendFfmpeg::backendSetScanOutput`:**
  - starts or stops the scanner;
  - adds `WBackendOutput(fn, md, OutputChromecast)`, and removes it, never while casting to it;
  - `WBackendManager` already relays the outputs to `ModelOutput`.

## Phase 2: protocol and copy mode
**WFfmpegRelay**
- **Serve thread:** a `QThread::create` lambda with a `QTcpServer` on `AnyIPv4:0` and a
  `QEventLoop` (like `runAudio`). A `.cpp`-local socket class answers `GET`/`HEAD
  /<token>/stream|subtitle.vtt|image` with `HTTP/1.0 200`, `Content-Type`,
  `Access-Control-Allow-Origin: *` and `Connection: close`. A new stream client replaces the old
  one.
- **Mux thread,** one per `start()`: a stop or a new start sets `abort`, wakes the condition and
  joins the thread. The interrupt callback makes FFmpeg return at once.
- **Buffer (mutex + wait condition):**
  - the header is kept, and the data with its absolute offset;
  - a custom `AVIOContext` (64 KB, `seekable = 0`) writes into it;
  - the writer waits beyond 2 MB ahead of what was sent, and 10 MB of sent data is kept for a
    reconnect (as VLC);
  - TCP backpressure paces the inputs, so a paused receiver idles them.
- **`runMux()`:**
  1. An image (`WControllerFile::urlIsImage`) is read into memory and served with `image/<ext>`.
  2. Open the inputs with `openFormat` + `getOptions(proxy, getHeader(options))`, picking the
     streams with `getStream`. It follows `output` like `WFfmpegPlayerPrivate::start`.
  3. `avformat_seek_file(at)`, then drop the packets before the first video keyframe. That
     keyframe is the exact `start`.
  4. Copy a stream when its codec is allowed by `setCodecs()`: video H264, HEVC (not the
     first-gen model "Chromecast"), VP8, VP9, 8-bit only; audio AAC (2 channels or fewer), MP3,
     Opus, Vorbis.
  5. Container: `webm` when every stream is VP8/VP9/Opus/Vorbis, otherwise `matroska`, with
     `live=1` and timestamps from 0.
  6. Post `EventReady { contentType, start, duration (-1 = live), tracks }`, then run the download
     interleave loop. A VBML hub loops with a continuous timestamp offset.

**WChromecast**
- **Connection:**
  - `QSslSocket` with `VerifyNone`, 4-byte big-endian framing and a hand-written `CastMessage`;
  - the sequence is CONNECT `receiver-0`, then LAUNCH `CC1AD845`, then the `transportId` from
    `RECEIVER_STATUS`, then CONNECT to the transport;
  - the LAN IP comes from the socket's `localAddress()`;
  - a PING goes every 5 s and a PONG answers each PING; a 15 s timeout posts `EventError`;
  - `GET_STATUS` goes with each PING while a media session is bound.
- **`play(at)` / `seek()`:** start the relay with a new session. On `EventReady`, send LOAD with
  the relay URL (never the loopback one), `contentType`, `streamType` BUFFERED or LIVE,
  `duration`, `autoplay` and the subtitle track.
- **`MEDIA_STATUS` of the current session:**
  - `EventPlaying` goes out when the relay is ready, PLAYING starts a 250 ms timer that posts
    `EventTimeChanged(start + currentTime + elapsed)`;
  - BUFFERING stops the timer and posts `EventBuffering 0`, so the time keeps the state;
  - PAUSED stops the timer;
  - IDLE ERROR falls back, any other reason (FINISHED, CANCELLED, INTERRUPTED: another sender
    stopped it) posts `EventEndReached`.
- **Image:** 10 s on a local clock, the player's `FFMPEGPLAYER_IMAGE`.
- **Volume:** `SET_VOLUME` on the media session, applied again after each LOAD.

**WBackendFfmpeg**
- **Transport helpers:** `setSource`, `play`, `pause`, `stop` and `seek` call `cast` or `player`.
  They replace the direct `player->` calls in `playAt`, `playMedia`, `restart`, `backend*` and
  `event()`.
- **Settings:** output, quality, tracks, volume and proxy go to both objects, so the switch back is
  in sync.
- **`getMode()`:** returns `SourceSafe` when casting video, as `WBackendVlc::loadSources` does. It
  is used in `loadSources`, `backendSetSource` and `backendSetOutput`.
- **`backendSetCurrentOutput`** (as `WBackendVlc`):
  - an `OutputVbml` output belongs to `WHookOutput`, so it's ignored when not casting;
  - otherwise it stops the transport and creates or deletes `cast`;
  - then it returns when nothing started, else calls `reload()` when the mode changes, or
    `restart()` at the current time;
  - the local frame stays cleared while casting.
- **Torrent:** works through the same events. The relay reads `WHookTorrent`'s loopback URL
  locally, a seek is a new Range read, and `stateLoad` from `EventTimeChanged` keeps the hook's
  `filterStateLoad` and its resume seek working. `WAbstractHook` needs no change.

## Phase 3: transcode and fallback
- **Decode:** the player's hardware device (D3D11VA, VideoToolbox, VAAPI, Android
  `*_mediacodec`).
- **Copies:**
  - **zero-copy** when the encoder takes the hardware format and no resize is needed (nvenc, amf
    or mf on D3D11; videotoolbox; vaapi);
  - otherwise `av_hwframe_transfer_data` to NV12, then a single `sws_scale` only when the size or
    format changes.
- **Encoder order:** the first one that opens is cached in a static.

  | Platform | Order |
  |---|---|
  | Windows | `h264_nvenc`, `h264_amf`, `h264_mf`, `libopenh264` |
  | Apple | `h264_videotoolbox`, `libopenh264` |
  | Android | `h264_mediacodec`, `libopenh264` |
  | Linux | `h264_vaapi` (zero-copy), `libopenh264` |
- **Caps:**
  - 1920x1080 on desktop, 1280x720 on mobile, on both axes: a 3840x1920 (2:1) YouTube video
    capped by height only gave 2160x1080, which the receiver failed at every fallback level;
  - frames dropped down to 30 fps;
  - GOP 2 s, no B-frames, 8, 4 or 2 Mb/s by height.
- **Audio:** decode, `swr` to stereo 48 kHz, `AVAudioFifo`, then the native `aac` at 192 kb/s.
- **Fallback:** `LOAD_FAILED`, or IDLE ERROR before the first PLAYING, restarts with the video
  transcoded, then with the audio too, then posts `EventError`. An audio-only device
  (`video == false`) gets an audio-only relay.

## Phase 4: subtitles
- **Forwarding:** `WBackendManager` passes the subtitle to its backend on `subtitleChanged`, as
  `WHookOutput` follows it. `WBackendFfmpeg` then sets it on `cast` and restarts, because the
  tracks are fixed at LOAD.
- **Reading:** the relay reads the URL once with FFmpeg's srt, webvtt and ass demuxers. A packet is
  a cue (pts, duration, text). ASS is stripped of its fields and `{\...}` tags.
- **Serving:** `subtitle.vtt` is written per session, shifted by `-start`.

## Phase 5: docs
- `Sky/doc/backend-ffmpeg.md`: remove "except Chromecast" and link the new doc.
- `Sky/doc/chromecast.md`: this plan, then the learnings:
  - the protocol notes and the encoder table;
  - the source table (file, HTTP, HLS/live, video + audio, torrent, hub, image);
  - guards, permissions, and the Windows firewall prompt for the HTTP server.

Commits are local on a Sky dev branch, with no Claude trailer.

## Risks
- **Seek latency:** a seek costs a relay restart plus a LOAD, 2 to 4 s, as in VLC.
- **Remote control:** a pause from the TV is not mirrored in the backend state.
- **HDR:** HDR to 8-bit has no tone mapping.
- **Weak devices:** openh264 may be too slow at 1080p, hence the 720p cap on mobile.
- **mDNS port:** port 5353 may be taken, hence the fallback to port 0.
- **TLS:** casting is disabled when `QSslSocket::supportsSsl()` is false.

## Verification
- **Build:** Sky and MotionMonkey (FFmpeg) with no regression in local playback, and the VLC build
  untouched.
- **Discovery:** "Room TV" appears within about 2 s on Windows, Android and iOS, and goes when
  unplugged.
- **Casting to Room TV,** for each source kind: a local MP4, YouTube (separate video + audio),
  torrent (start while buffering, resume at a saved time), live HLS, audio-only, a VBML image
  and a hub.
  - Play, pause, seeks (the time matches the TV within 0.5 s), repeat, end and volume.
  - Local to cast to local mid-play, resuming at the same time.
- **Transcode:** an HEVC 10-bit or 4K file. The log shows the fallback chain and the encoder name,
  cached on the next seek.
- **Subtitles:** SRT and VTT in sync after seeks, removed with "none". `curl -I` shows the CORS
  headers.
- **Performance:** no scanner or relay when not casting. The local threads stop while casting. The
  relay stays at or below about 12 MB.

## Implementation
What was built, and where it differs from the plan above.

**Reuse**
- `WFfmpegPlayerPrivate` statics: `getTracks` (the track loop of `applyReady`),
  `getDecoderHardware` (the video decoder of the platform) and `createDevice` (its
  `FFMPEGPLAYER_DEVICE` device, when it decodes that codec, kept from a stream to the next).
- `WFfmpegDownloadPrivate::openFormat`: the open step of `openInput`, shared with the relay, as
  `appendInput` (the input of a video and an audio stream). The relay also takes `readInputs`,
  `getInput` (the earliest packet), `getPacketTime` and `closeInputs`.
- `WBackendSubtitle` parses the subtitle (SRT, the XML formats, any file `WLibraryItem` loads), so
  the plan's FFmpeg subtitle demuxers are not needed. `WChromecastPrivate` reads its cues as a
  friend, and the VTT is written again at each stream start, shifted by `-start`.
- The receiver draws a cue on a black box by default. LOAD sends a `textTrackStyle` matching
  `TextSubtitle` in the apps: bold Arial (`st.text_fontFamily`, sans serif when the device has
  none), #DCDCDC with a #242424 outline, no background and no window. The size stays the
  receiver's: its `fontScale` has no pixel reference for the apps' width / 40.
- The Default Media Receiver draws `OUTLINE` as a soft dark halo, not the apps' 1 pixel outline.
  It stays: the other edge types are offset or embossed shadows, and a true outline needs a
  receiver of our own.
- A subtitle change restarts the stream at the current time, as the tracks are fixed at LOAD. A
  subtitle that fails to load, or none after none, keeps the stream: the restart only comes when
  the track of the last LOAD changes. Tested with a missing SRT (one stream) and a real one (two).
- A transcoded stream begins at the time asked: the relay decodes from the keyframe before it and
  drops the frames and the audio until then. A copied stream begins on that keyframe, so a long
  GOP goes back (2.8 s with a 10 s GOP). A separate audio input seeks back to that keyframe too,
  or the audio would begin at the time asked. Room TV transcodes every YouTube format, so this
  path is not tested on it yet.
- The start is the time of the keyframe's dts, the one the relay shifts the packets by. With its
  pts, a source with B frames put the TV time and the cues 80 ms off (H264 High 25 fps, two B
  frames). The first keyframe of a file can start a little before 0, the cues keep that and the
  time shown stays at 0.
- The apps' `subtitle.delay` maps a VBML segment back to its source time (`start - timeA`). The
  cast runs in the backend, in the source time already, so it takes no delay.
- Until the relay gives its start, the time is the one asked. It was the previous start, so a
  restart in between, like MotionMonkey's subtitle loading right after the cast began, went back
  to 0.

**Discovery (deviation)**
- The mDNS client sends from a port of its own (legacy unicast, RFC 6762 6.7): the devices answer
  that port directly. Nothing binds 5353 and nothing joins the group, so there is no port conflict,
  no Android MulticastLock and no `CHANGE_WIFI_MULTICAST_STATE` permission.
- A query goes out on each running multicast interface, listed once at start, as the default one
  may be a virtual adapter. Windows lets the unicast answer to a multicast query through its
  firewall for 3 s.
- A device that answers without SRV, TXT or A records gets asked for them on the next round. It
  goes after 3 rounds of 3 s without an answer to the PTR query. A goodbye (TTL 0) is multicast,
  so it never reaches our port.
- A device answers the first question of a query alone (Room TV, with or without name
  compression), so SRV and TXT go as two queries.
- Apple: `DNSServiceBrowse`, `DNSServiceResolve`, then `DNSServiceGetAddrInfo`, each on a
  `QSocketNotifier`. Not compiled yet, it needs a macOS or iOS build.

**Outputs**
- Device `i` is backend output `i + 1`, after "Default", so there is no list of output pointers
  to keep in sync with the devices.
- Switching between local and the device at any time plays on from the current time, tested both
  ways mid-play. Leaving the device sends a receiver STOP, and the socket outlives the cast until
  it is written: `flush` then `abort` dropped it on TLS, and the device played its buffer on while
  the local player resumed.
- The scanner lives while the output list scans. When it stops, all its outputs go, as VLC's:
  the cast plays on, the current output is -1, and `WAbstractBackend::addOutput` selects it again
  when a scan finds the device. Keeping the device we cast to left its output in the list for good
  once we switched back.
- The device certificate is not verified, so a message size above 64 KB (the Cast limit) or a
  field past its message drops the connection. A socket error stops the heartbeat, and the STOP
  goes only on a connected socket.
- A lost connection (the TV off, the Wi-Fi gone) closes the socket and clears the transport and
  the media session, then the next stream connects again: its LAUNCH and status send the LOAD.
  Before, the next play sent its LOAD into the dead socket and waited for good. Not tested on a
  device yet.
- A new transport of our receiver (it started again between two statuses) clears the media
  session, the LOAD gives the new one.
- An image the device refuses posts an error at once, the transcode levels mean nothing for it.
- A restart clears the pending LOAD, so a late answer to the previous one cannot take its media
  session. Once taken, the LOAD is cleared as well: a later status goes through by its session.
- When another sender takes the device over, the transport is cleared, and an error is posted
  when a stream had started. Tested by launching YouTube on Room TV: an error during the stream,
  none after its end. The next stream sends LAUNCH again once ready, and a LAUNCH of the running
  receiver keeps its session.
- A track change restarts the cast when the relay's tracks change. The player's tracks can differ:
  after a quality change while casting, only the relay reset them.
- Switching to the device mid-play clears the local frame, as a cast started from stop.
- A pause or a play asked while the device loads applies on its first status, and only then: a
  later status comes from the device, a pause or a play from its remote stays.
- The quality of a variant list (HLS master) is the relay's while casting: `setQuality` resets
  its tracks when the last stream had variants, as the player's. Tested on Room TV with a
  local master of two H264 variants: 1280x720, then 640x360 after the change.
- A relay restart on that HLS VOD (one 60 s segment) starts again from 0, a seek or a subtitle
  as well. It is not fixed yet.

**Sources (deviation)**
- No `SourceSafe` when casting: the relay takes separate video and audio and transcodes what the
  device can't decode, so it gets the player's sources. `SourceSafe` makes the YouTube hub skip
  its adaptive formats: a 4K video was cast as its 360p progressive stream. The rule in
  `WBackendManager::loadMedia` stays for VLC only (`SK_VLC`), whose renderer reads one input.
- A 4K60 AV1 YouTube stream goes through the zero copy path to 1080p30 H264 at 0.05 cores. The
  GPU work took 3.3 s for 30 s of video, so a stream that buffers waits on the link to the
  device: Room TV on a weak Wi-Fi took about 6.7 Mb/s.
- An HDR source comes out gray on the device: `scale_d3d11` goes to NV12 without tone mapping,
  as the local player shows it through the BT.709 shader.

**Transcode (deviation)**
- The decoder takes the platform device when `createDevice` gives one for that codec, otherwise
  it decodes in software with as many threads as cores. Android uses the `*_mediacodec` decoders,
  as the player. The device stays from a stream to the next one, as the player's, since each seek
  starts a new stream.
- `WFfmpegEncoder` (H264) holds the encoder and its input path, `WFfmpegGraph` a video filter
  graph, shared with the player's `applyDepth`. The relay decodes, encodes the audio (AAC) and
  muxes.
- **Zero copy:** when the encoder takes the frames of the decoder's device, it gets a frames
  context of that device (NV12, the output size) and the frames stay on the GPU, resized by the
  device's filter: `scale_d3d11` (d3d11va, to `h264_nvenc`, `h264_amf` or `h264_mf`),
  `scale_vaapi` (to `h264_vaapi`, first on Linux), `scale_vt` (to `h264_videotoolbox`). nvenc
  registers each texture it gets, so the filter's frames need not come from the encoder's pool.
- A memory frame, when the GPU cannot decode its stream (H264 4:4:4), is uploaded to the device
  by the same graph (`format=nv12,hwupload,` before the filter): a copy costs less than a resize
  on the CPU.
- Otherwise (Android, no hardware encoder, no device) a hardware frame goes to memory with
  `av_hwframe_transfer_data`, and `sws_scale` runs only when the size or format differs.
- An encoder can open on the device and fail on its first frame: `h264_mf` picked Microsoft's
  software MFT ("H264 Encoder MFT"), which has no D3D manager (80004001). The same encoder opens
  again for memory frames then, so the header written from it stays valid. Seen on an Optimus
  laptop where the driver ran the app on the Intel GPU: `h264_nvenc` has no encode device there,
  `h264_amf` no runtime, and our FFmpeg has no `h264_qsv`, so it encodes on the CPU (0.45 cores
  for 1080p).
- Untested yet: Linux and Apple. `scale_vt` has no format option, so a 10-bit VideoToolbox frame
  may stay P010 for an encoder that wants NV12.
- The peak bit rate is capped at the bit rate over a second (`rc_max_rate`, `rc_buffer_size`),
  so a link that takes the bit rate takes the stream. Without it, a busy scene spiked above it.
- A rate above 31 fps is divided evenly (60 to 30, 50 to 25) and the encoder gets that rate: a
  50 fps source went out at 25 while the encoder was told 30. Tested with a 50 fps MPEG-2 file.
  The margin keeps a guessed rate a little above 30 (a variable rate file) from being halved.
- The encoder takes the color space and range of the source, so the device converts its frames as
  the source's. `sws_scale` turns a full range `yuvj` frame to the video range by default, so the
  memory path keeps its range as the stream tells. An RGB source becomes YUV with no color space,
  as before. The GPU path keeps both through `scale_d3d11`.
- A decoded frame sent as is gets `pict_type` NONE: nvenc makes a keyframe of each I frame it gets.
- The encoder index that opened last is kept in a static, one for memory frames and one for device
  frames, and the next stream starts from it. The ones before it are tried last, so an encoder
  that failed once (nvenc at its session limit) can open again.
- The memory and resized frames keep their buffer while their size and format stay and the
  encoder holds no reference (`av_frame_is_writable`), otherwise they get a new one:
  `av_frame_make_writable` copies the old data to write over it, which took the Intel memory path
  from 0.32 to 4 cores. A new buffer per frame costs 0.37 cores. The audio frames are allocated
  once per stream.
- The audio keeps an `AVAudioFifo` between the resampler and the encoder's fixed frames: the
  resampler gives what it buffered only with new input, a call without input flushes its filter.
- An input that ends before its first keyframe posts an error, the device would wait for good.
- `getFrame` converts with BT.709 and the video range, as the local frame. `getFrameGray` is the
  Y plane, as the local one: a frame we send is 8-bit YUV.
- At the end of a file the decoders are drained before the encoders, a threaded or hardware
  decoder holds its last frames. A hub drains them at each loop, before the audio time is reset:
  those frames belong to the previous pass.
- A separate audio source without an audio stream is closed, so the video plays alone. A cover
  (an MP3 or M4A picture) is not a video, as in the download.
- A GPU that cannot decode a codec its decoder takes (AV1 on a GTX 10xx) fails the first packet:
  the decoder opens again in software and takes that packet, as the player's `applySoftware`.
  The device goes as well, after a GPU reset the next stream creates a new one.
- An AV1 file from SVT-AV1 (preset 10, 1080p30) removes the D3D11 device (887a0005) on the
  nvenc zero copy path of the RTX A1000: the first stream fails, the next one falls back to
  software on the dead device and plays, with `h264_mf` on memory frames. The cause is not known
  yet, the local player plays that file without an error.
- A new audio layout or rate (a live stream that switches between 5.1 and stereo) makes the
  resampler refuse the frame with `AVERROR_INPUT_CHANGED`: `swr_close` lets it take the new one.
- **FFmpeg 9:** a filter that creates device frames (`hwupload`) needs `hw_device_ctx` before its
  init, and `avfilter_graph_parse_ptr` initializes the filters. `WFfmpegGraph` uses the segment
  API (parse, create the filters, set the device, apply the options, init, link), and
  `avfilter_graph_segment_link` returns the open pads, linked to the source and sink with
  `avfilter_link`.
- The buffer source takes the color space and range of the first frame. Without them each graph
  logged "Changing video frame properties on the fly", in the player's `applyDepth` as well.

**Frames while casting**
- `getFrame` and `getFrameGray` of the backend return the frame the TV shows, for a QR code scan
  for instance, in copy and transcode modes. The device buffers far ahead of its screen (it took a
  whole 40 s video at once), so the last frame sent is not the one shown.
- The relay keeps the video keyframes it writes, with their time in milliseconds, up to 16 MB. A
  call decodes the last keyframe at or before the TV time in the calling thread, with a decoder
  opened again for each stream. Nothing runs when nobody asks.
- In transcode mode a keyframe comes every 2 s. In copy mode it's the source GOP: a source with
  a keyframe every 10 s gives the frame at the start of those 10 s.

**Copy check (deviation from VLC)**
- VLC copies any H264. A High 4:4:4 Predictive stream (in yuv420p) loads and plays broken frames
  without an error, so the fallback never starts. `checkCodec` copies 8-bit 4:2:0 only, and H264
  up to High (`profile & ~AV_PROFILE_H264_CONSTRAINED`).
- A stream the device cannot decode may still reach PLAYING, then the device sends `ERROR` with
  `detailedErrorCode` 104 and IDLE ERROR (seen with H264 1440p60 on Room TV). As VLC's, IDLE ERROR
  falls back at any time, and the stream restarts at the current time once the device loaded.
- AAC from MPEG-TS (HLS, YouTube live) is ADTS with no extradata. On a non-seekable output the
  Matroska muxer needs the AAC config in its header ("Error parsing AAC extradata, unable to
  determine samplerate"), so `checkCodec` transcodes that audio, about 1% of a core. Building the
  config from the stream parameters is fragile for HE-AAC, which reports its output rate.
- After IDLE FINISHED the media session is over: a STOP gets INVALID_MEDIA_SESSION_ID, so none
  is sent.

**Performance (Windows, 20 threads, nvenc, Room TV, sky.exe from 15 to 45 s)**

| Source | Mode | CPU, memory path | CPU, zero copy | Private memory |
|---|---|---|---|---|
| H264 High 1080p25 | copy | 0.02 cores | 0.03 cores | 192 MB |
| MPEG-2 1080p25 | transcode, D3D11 decode | 0.16 cores | 0.01 to 0.05 cores | 392 MB |
| H264 High 1080p25 | local playback, no cast | 0.17 cores | | 313 MB |
| H264 High 1440p60 | fallback, transcode to 1080p30 | 1.02 cores | 0.11 cores | 639 MB |
| H264 High 1440p60 | local playback, no cast | 0.39 cores | | 422 MB |
| H264 High 4:4:4 1080p | software decode, upload | | 1.53 cores | 481 MB |

- Copy costs nothing and the local player is idle while casting.
- On the memory path a resize cost the download of each frame from the GPU plus `sws_scale`
  (`SWS_FAST_BILINEAR` did not change it). Zero copy removes both: a transcode costs less than
  local playback.
- With the upload, the CPU cost is the software decode of the source.

**Serving**
- The relay URL is `/<token>/<session>` for the stream and `/<token>/<session>.vtt` for the
  subtitle, with a random token per relay. A request for another session gets a 404. A relay
  that cannot listen posts an error at each start.
- The serve thread owns the sockets. The mux thread waits in the AVIO write callback while it is
  2 MB ahead of what was sent, and wakes the client with a queued call when it waits for data.
- Windows asks once to let the app through its firewall when the relay listens: the device must
  reach that port. Dismissing the prompt adds a Block rule for that exe, per path, so a new
  checkout or bin folder asks again.
- When the device cannot reach the relay, LOAD gets an IDLE status with a new media session, then
  the receiver goes silent: no answer to GET_STATUS or SET_VOLUME until the next LOAD, which
  returns LOAD_CANCELLED for the old one. Check the inbound rules of the exe with
  `Get-NetFirewallApplicationFilter` (on a Public network, an allow on Private is not enough).
- A VPN can block the LAN: no device is found, or the device cannot reach the relay. Turn it off
  or allow local network access in it.

**Builds**
- MotionMonkey, MotionBox and Sky-runtime compile the 3 classes, `WFfmpegGraph` and
  `WFfmpegEncoder`. HelloSky and tevolution compile them with `WFfmpegDownload`, which they did
  not have. tevo (no QML, no `WBackendSubtitle`) defines `SK_NO_FFMPEGRELAY`, which implies
  `SK_NO_CHROMECAST`, and compiles `WFfmpegGraph` for the player. `SK_NO_BACKENDSUBTITLE` implies
  it as well, the cast loads its subtitle with `WBackendSubtitle`.
- With `SK_VLC`, `Sk.h` also defines `SK_NO_FFMPEGGRAPH` and `SK_NO_FFMPEGENCODER`.
