# Chromecast with the FFmpeg player

## Context
With VLC, Sky casts to a Chromecast through libVLC's renderer. The FFmpeg engine, the default on
Qt 6, casts with classes of its own, for every source the player reads (local files, HTTP,
HLS/DASH and live, separate video and audio, torrent, VBML hubs and images), plus the Sky
subtitle as a WebVTT track, which VLC never sends. The apps need no QML change: a Chromecast is a
`ModelOutput` row, and `player.currentOutput` selects it.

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
- A seek restarts the stream and sends a new LOAD, there is no SEEK message.
- A live Matroska or WebM stream over a small HTTP server.
- Copy what the device decodes, otherwise transcode, with a fallback when the device refuses it.

The relay stays protocol-agnostic, so tevolution can later use it to ask a local player to
re-encode and forward a stream.

## Design

| Class | Files | Role |
|---|---|---|
| `WFfmpegRelay` | `src/ffmpeg/WFfmpegRelay.{h,_p.h,cpp}` | Protocol-agnostic. 1 or 2 inputs and a start time become live Matroska/WebM, copied or transcoded, or an image served as is, plus an optional WebVTT file, all over a LAN HTTP server. |
| `WFfmpegEncoder` | `src/ffmpeg/WFfmpegEncoder.{h,_p.h,cpp}` | The H264 encoder and its input path: device frames resized on the GPU, or memory frames. |
| `WFfmpegGraph` | `src/ffmpeg/WFfmpegGraph.{h,_p.h,cpp}` | A video filter graph, shared with the player's `applyDepth`. |
| `WChromecastScanner` | `src/media/WChromecastScanner.{h,_p.h,cpp}` | One per backend, alive while the outputs scan. Emits `deviceAdded(WChromecastDevice)` and `deviceRemoved(id)`. `WChromecastDevice { id, name (fn), model (md), address, port, video (ca bit 0) }`. |
| `WChromecast` | `src/media/WChromecast.{h,_p.h,cpp}` | The Cast v2 client plus the glue to the relay. Its API mirrors `WFfmpegPlayer` (`setSource`, `play(at)`, `pause`, `stop`, `seek`, `setVolume`, `setOutput`, `setTracks`, `setQuality`, `setProxy`, `setSubtitle`), and it posts **`WFfmpegPlayer` events** filtered by session, so `WBackendFfmpeg::event()` is reused as is. |

They follow the Sky conventions: `QObject + WPrivatable`, `*_p.h`, `SK_MEDIA_EXPORT`,
`#ifndef SK_NO_<CLASS>`. No new library: QtNetwork is linked already, and `dns_sd` is in
libSystem. The guards are in `Sk.h`: `SK_VLC` defines `SK_NO_FFMPEGRELAY`, `SK_NO_FFMPEGENCODER`
and `SK_NO_FFMPEGGRAPH`, and `SK_NO_FFMPEGRELAY` or `SK_NO_BACKENDSUBTITLE` implies
`SK_NO_CHROMECAST`, which implies `SK_NO_CHROMECASTSCANNER`. The relay only needs
`WFfmpegDownload`, so tevolution can use it without Chromecast.

**Discovery**
- An mDNS client over `QUdpSocket` on Windows, Linux and Android, from a port of its own: a PTR
  query for `_googlecast._tcp.local` every 3 s while the outputs scan, then SRV, TXT
  (`id fn md ca`) and A records. Bonjour (`dns_sd`) on macOS and iOS, already allowed by the iOS
  `Info.plist` (`NSBonjourServices _googlecast._tcp`).
- `WBackendFfmpeg::backendSetScanOutput` starts or stops the scanner and adds a
  `WBackendOutput(fn, OutputChromecast)` per device. `WBackendManager` relays the outputs to
  `ModelOutput`.

**WFfmpegRelay**
- **Serve thread:** a `QTcpServer` on `AnyIPv4` (any port) with its event loop. It answers `GET`
  and `HEAD` on `/<token>/<session>` (the stream) and `/<token>/<session>.vtt` with `HTTP/1.0
  200`, `Content-Type`, `Access-Control-Allow-Origin: *` and `Connection: close`. A new stream
  client replaces the old one.
- **Mux thread,** one per start: a stop or a new start sets `abort`, wakes the condition and
  joins the thread. The interrupt callback makes FFmpeg return at once.
- **Buffer:** a custom `AVIOContext` writes into it. The writer waits 2 MB ahead of what was sent,
  and 10 MB of sent data stays for an HTTP reconnect, as VLC. TCP backpressure paces the inputs,
  so a paused receiver idles them.
- **Mux:** an image is read into memory and served as is. Otherwise the inputs open with
  `openFormat`, their streams picked with `getStream` as the player's. A copied stream starts on
  the keyframe at or before the time asked, a transcoded one at that time. A stream is copied
  when the device decodes it (`setCodecs`): video H264 up to High, HEVC (not on the first model,
  "Chromecast"), VP8 and VP9, in 8-bit 4:2:0; audio AAC with its config and 2 channels or fewer,
  MP3, Opus and Vorbis. The container is `webm` when every stream is VP8, VP9, Opus or Vorbis,
  otherwise `matroska`, both live. A VBML hub loops with a continuous timestamp offset.

**Transcode**
- The decoder takes the player's device (`createDevice`: D3D11VA, VideoToolbox, VAAPI) or the
  Android `*_mediacodec` decoders, otherwise it decodes in software.
- **Zero copy** when the encoder takes the frames of the device: they stay on the GPU, resized by
  the filter of the device. Otherwise the frames come to memory and `sws_scale` runs only when the
  size or format differs.
- The encoders, from the last one that opened, then the ones before it:

  | Platform | Order |
  |---|---|
  | Windows | `h264_nvenc`, `h264_amf`, `h264_mf`, `libopenh264` |
  | Apple | `h264_videotoolbox`, `libopenh264` |
  | Android | `h264_mediacodec`, `libopenh264` |
  | Linux | `h264_vaapi`, `h264_nvenc`, `h264_amf`, `libopenh264` |
- **Caps:** 1920x1080 on desktop and 1280x720 on mobile, on both axes. Above 31 fps the rate is
  divided evenly. A keyframe every 2 s, no B frames, 8, 4 or 2 Mb/s by height, and the colors of
  the source.
- **Audio:** decoded, resampled to stereo 48 kHz through an `AVAudioFifo`, then the native `aac`
  at 192 kb/s.
- **Fallback:** `LOAD_FAILED` or IDLE ERROR restarts with the video transcoded, then with the
  audio as well, then posts `EventError`. An audio-only device (`video == false`) gets an
  audio-only stream.

**WChromecast**
- **Connection:** a `QSslSocket` with `VerifyNone`, 4-byte big-endian framing, a `CastMessage`
  written by hand (no protobuf library, no device auth) and `QJsonDocument` payloads. CONNECT
  `receiver-0`, LAUNCH `CC1AD845` (the Default Media Receiver), the `transportId` of its
  `RECEIVER_STATUS`, then CONNECT to that transport. The LAN address is the socket's
  `localAddress()`. A PING goes every 5 s with a `GET_STATUS` while a media session is bound, a
  PONG answers each PING, and 15 s without a message loses the connection.
- **`play(at)` and `seek()`:** start the relay with a new session. When it's ready, LOAD sends the
  relay URL (never the loopback one), its content type, `streamType` BUFFERED or LIVE, the
  duration, `autoplay`, the subtitle track and its style.
- **`MEDIA_STATUS` of the current session:** `EventPlaying` goes out when the relay is ready.
  PLAYING starts a 250 ms timer that posts `EventTimeChanged(start + currentTime + elapsed)`,
  BUFFERING stops it and posts `EventBuffering 0`, PAUSED stops it. IDLE ERROR falls back, any
  other reason (FINISHED, CANCELLED, INTERRUPTED) posts `EventEndReached`.
- **Image:** 10 s on a local clock, as the player's `FFMPEGPLAYER_IMAGE`.
- **Volume:** `SET_VOLUME` on the media session, applied again after each LOAD.

**WBackendFfmpeg**
- `applySource`, `applyPlay`, `applyPause`, `applyStop` and `applySeek` call `cast` or `player`.
  The output, quality, tracks, volume and proxy go to both, so the switch back is in sync.
- `backendSetCurrentOutput`, as `WBackendVlc`'s: an `OutputVbml` output belongs to `WHookOutput`.
  Otherwise it stops the transport, creates or deletes `cast`, and restarts at the current time
  when something played. The local frame stays cleared while casting.
- A torrent goes through the same events: the relay reads `WHookTorrent`'s loopback URL, and the
  `stateLoad` of `EventTimeChanged` keeps the hook's `filterStateLoad` and its resume seek.

**Subtitles**
- `WBackendManager` passes its subtitle to its first backend on `subtitleChanged`, as
  `WHookOutput` follows it, and `WBackendFfmpeg` sets it on `cast`. `WBackendSubtitle` parses it,
  and the VTT is written at each stream start, shifted by `-start`. The tracks are fixed at LOAD,
  so a change restarts the stream.

## Testing
The test lives in `Sky-runtime/test`, with its media and logs in `test/chromecast` (`media` and
`log`, ignored by git). `sky.exe` needs the Qt bin folders on its PATH.

**`sky-cast.sky`** runs on top of the player:
`bin/sky.exe <absolute path>/test/sky-cast.sky <video> [options]`, a relative script path fails to
load. The video is a URL, a path, or a file name of `chromecast/media`. It scans, selects the
device by its name, plays the video and logs each event with a `CAST` prefix: start, playing,
stateLoad, duration, the time every second, ended and error. While the device plays, it calls
`getFrameGray` and `getFrame` every 3 s (`CAST peek`).

| Option | Effect |
|---|---|
| `device=<name>` | The device to cast to, "Room TV" by default. |
| `local` | No scan, the video plays locally: the baseline of the performance table. |
| `switch=<ms>` | Starts locally, switches to the device after that time, and back 14 s later. |
| `scanstop` | Stops the scan once on the device: its output goes, the cast plays on. |
| `subtitle=<file>` | Sets the subtitle at 15 s. |
| `quality=360` | Sets the quality at 15 s, for a variant list. |
| `pause=<ms>` | Pauses right after play, then plays after that time. |
| `quit=<ms>` | Quits after that time, the cast stops with it. |

A dev runtime (`SK_BACKEND_LOCAL`) copies its backends again once the index loads, a VBML source
opened meanwhile misses its backend (`youtube.vbml`): run it again.

**`chromecast/`**
- `cast.py <address> status|media|stop|launch <appId>`: a second sender. `media` gives the
  receiver's status with its `videoInfo` (the size the device decodes), `stop` stops our media
  session as another sender would, and `launch 233637DE` takes the device over with YouTube.
- `media.py [folder]`: the test media, in `chromecast/media` by default, with PyAV, numpy, qrcode
  and Pillow. H264 High and MPEG-2 1080p25 (copy and transcode), a QR code per second (`getFrame`),
  HEVC 10-bit, 50 fps MPEG-2, SVT-AV1, FFV1 4:4:4, H264 1440p60 (the fallback), H264 High 4:4:4
  (the upload path), H264 with ADTS AAC in MPEG-TS, an MP3 with a cover, AAC from 5.1 to stereo at
  20 s, an HLS master of two variants (serve its folder with `python -m http.server`), two SRT
  files, a PNG and a VBML hub looping the HEVC file.
- `measure.ps1 -Video <file> [-Log <file>] [-Options ...] [-From 15] [-To 45]`: runs the test
  and gives the CPU and memory of `sky.exe` between two times, its log in `chromecast/log`.

**Status**
- Tested on Room TV (model "Chromecast", no HEVC), Windows with nvenc: copy, transcode and its
  fallback, the zero copy and upload paths, the memory path of a 4:4:4 source, YouTube (4K60 AV1,
  separate video and audio, and live), a local HLS master and its quality, subtitles in sync after
  seeks, a switch both ways mid-play, the scan stopping while casting, a takeover, a STOP from
  another sender, a cover, an audio layout change, 50 fps, the frames while casting, an image, a
  VBML hub (one live stream across its loops), a torrent while it downloads (Sintel, file `#6` of
  its torrent URL) and a lost connection (the device unplugged: an error 15 s later).
- Not tested yet: the memory path of a full range or RGB source, Android, iOS, macOS and Linux.

## Open issues
- An SVT-AV1 file removes the D3D11 device on the nvenc zero copy path (see the Transcode
  notes).
- A relay restart on a single segment HLS VOD starts again from 0 (see the Outputs notes).
- An HDR source comes out gray, there is no tone mapping (see the Sources notes).
- A STOP from another sender ends the stream, so with repeat on the player plays it again. It
  could stop instead.
- A live timestamp jump (HLS discontinuity, ad insert) is not handled: in copy mode the muxer
  fails and falls back, in transcode mode the video may freeze. Not seen on our sources.
- The Apple discovery is not compiled yet.
- `WBackendManager` crashes when an output goes while it's added: `onOutputAdded` appends the
  output after `addOutput` emits, so a scan stopped from the count change (`outputsChanged`)
  takes an index it doesn't have. `WAbstractBackend::addOutput` isn't re-entrant either: after
  its emits, it restores `currentOutput` to the index it just lost. Reserving the manager's slot
  stops the crash, but the cast stalls. It predates the Chromecast work. The test stops its scan
  once the output is added.
- Quitting the runtime after a load that failed in the playlist loader (a missing `.m3u8`, a 403)
  crashes in the QML engine, after `WControllerApplication` deleted its controllers: a posted event
  outlives them. It happens locally too and predates the Chromecast work. Flushing the deferred
  deletes before the controllers go does not fix it.

## Notes
The decisions, measurements and fixes behind the design, by area.

**Reuse**
- `WFfmpegPlayerPrivate` statics: `getTracks` (the track loop of `applyReady`),
  `getDecoderHardware` (the video decoder of the platform) and `createDevice` (its
  `FFMPEGPLAYER_DEVICE` device, when it decodes that codec, kept from a stream to the next).
- `WFfmpegDownloadPrivate::openFormat`: the open step of `openInput`, shared with the relay, as
  `appendInput` (the input of a video and an audio stream). The relay also takes `readInputs`,
  `getInput` (the earliest packet), `getPacketTime` and `closeInputs`.
- `WBackendSubtitle` parses the subtitle (SRT, the XML formats, any file `WLibraryItem` loads), so
  no FFmpeg subtitle demuxer is needed. `WChromecastPrivate` reads its cues as a friend.

**Subtitles and time**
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
  restart in between went back to 0. A subtitle that loads in between (MotionMonkey's, right
  after the cast began) takes no restart: the relay gets it with its start.

**Discovery**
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
  `QSocketNotifier`.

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
- The device certificate is not verified, so a message size above 64 KB (the Cast limit) drops the
  connection, and a field past its message drops the message. A socket error stops the heartbeat,
  and the STOP goes only on a connected socket.
- A lost connection (the TV off, the Wi-Fi gone) closes the socket and clears the transport and
  the media session, then the next stream connects again: its LAUNCH and status send the LOAD.
  Before, the next play sent its LOAD into the dead socket and waited for good. As a takeover,
  it's an error only when a stream started. Not tested on a device yet.
- A new transport of our receiver (it started again between two statuses) clears the media
  session, the LOAD gives the new one.
- An image the device refuses posts an error at once, the transcode levels mean nothing for it.
- A restart clears the pending LOAD, so a late answer to the previous one cannot take its media
  session. Once taken, the LOAD is cleared as well: a later status goes through by its session.
- When another sender takes the device over, the transport is cleared, and an error is posted
  when a stream had started. Tested by launching YouTube on Room TV: an error during the stream,
  none after its end. The next stream sends LAUNCH again once ready, and a LAUNCH of the running
  receiver keeps its session. A `LAUNCH_ERROR` is an error only when a stream started too, since
  the cast launches as soon as the device is selected.
- A track change restarts the cast when the relay's tracks change. The player's tracks can differ:
  after a quality change while casting, only the relay reset them.
- A pause or a play asked while the device loads applies on its first status, and only then: a
  later status comes from the device, a pause or a play from its remote stays.
- The quality of a variant list (HLS master) is the relay's while casting: `setQuality` resets
  its tracks when the last stream had variants, as the player's. Tested on Room TV with a
  local master of two H264 variants: 1280x720, then 640x360 after the change.
- A relay restart on that HLS VOD (one 60 s segment) starts again from 0, a seek or a subtitle
  as well.

**Sources**
- No `SourceSafe` when casting: the relay takes separate video and audio and transcodes what the
  device can't decode, so it gets the player's sources. `SourceSafe` makes the YouTube hub skip
  its adaptive formats: a 4K video was cast as its 360p progressive stream. The rule in
  `WBackendManager::loadMedia` stays for VLC only (`SK_VLC`), whose renderer reads one input.
- A 4K60 AV1 YouTube stream goes through the zero copy path to 1080p30 H264 at 0.05 cores. The
  GPU work took 3.3 s for 30 s of video, so a stream that buffers waits on the link to the
  device: Room TV on a weak Wi-Fi took about 6.7 Mb/s.
- An HDR source comes out gray on the device: `scale_d3d11` goes to NV12 without tone mapping,
  as the local player shows it through the BT.709 shader.

**Transcode**
- A software decoder takes as many threads as cores. The device stays from a stream to the next
  one, as the player's, since each seek starts a new stream.
- **Zero copy:** when the encoder takes the frames of the decoder's device, it gets a frames
  context of that device (NV12, the output size) and the frames stay on the GPU, resized by the
  device's filter: `scale_d3d11` (d3d11va, to `h264_nvenc`, `h264_amf` or `h264_mf`),
  `scale_vaapi` (to `h264_vaapi`, first on Linux), `scale_vt` (to `h264_videotoolbox`). nvenc
  registers each texture it gets, so the filter's frames need not come from the encoder's pool.
- A memory frame, when the GPU cannot decode its stream (H264 4:4:4), is uploaded to the device
  by the same graph (`format=nv12,hwupload,` before the filter): a copy costs less than a resize
  on the CPU.
- Otherwise (Android, no hardware encoder, no device) a hardware frame goes to memory with
  `av_hwframe_transfer_data`.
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
  memory path keeps its range as the stream tells. The scaler's range is compared to each frame's:
  a new `sws_getCachedContext` keeps the range of the previous one. An RGB source becomes YUV with
  no color space, as before. The GPU path keeps both through `scale_d3d11`.
- A decoded frame sent as is gets `pict_type` NONE: nvenc makes a keyframe of each I frame it gets.
- The encoder index that opened last is kept in a static, one for memory frames and one for device
  frames, and the next stream starts from it. The ones before it are tried last, when the ones
  after it fail.
- A memory frame goes to 8-bit 4:2:0 for the encoder: nvenc takes `yuv444p`, and kept it for a
  4:4:4 source the GPU does not decode (FFV1), which the device plays with broken frames. Tested
  with an FFV1 4:4:4 file: the relay sends H264 High in `yuv420p`.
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
  opened again for each stream. Nothing runs when nobody asks. A device that fails to decode goes,
  the next call opens a new one (after a GPU reset).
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
- The token of the URL is random per relay, and a request for another session gets a 404. A relay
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
- MotionMonkey, MotionBox and Sky-runtime compile the relay, the encoder, the graph and the two
  Chromecast classes. HelloSky and tevolution compile them with `WFfmpegDownload`, which they did
  not have. tevo (no QML, no `WBackendSubtitle`) defines `SK_NO_FFMPEGRELAY` and compiles
  `WFfmpegGraph` for the player.
