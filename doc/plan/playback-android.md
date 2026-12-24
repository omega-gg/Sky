# Background playback on Android

## Context
On Android, playback stopped as soon as an application went to the background, for local
playback as well as for a Chromecast or tevolution output. Three things stopped it:
- MotionMonkey and tevolution called `pause()` when their window went inactive.
- Qt for Android stops the event loops of every thread on `ApplicationSuspended`, unless
  `android.app.background_running` is true. That includes the audio thread's timer of
  `WFfmpegPlayer`, the `WChromecast` socket and `WHookOutput`.
- Android freezes a background process that has no foreground service.

Now playback goes on in the background, with its controls in the notification, on the lock screen
and on Bluetooth buttons: previous, play/pause and next. An application turns background
playback on or off: MotionMonkey turns it on when MonkeyPlus is connected, tevolution always.
Picture in picture is out of scope.

Rules: efficient, minimal, clean and simple; faithful to Sky; the code lives in Sky so every
application reuses it.

## Design

It extends the playback API of `WControllerApplication`, which already existed for iOS
(`MPNowPlayingInfoCenter` and `MPRemoteCommandCenter` in `WControllerApplication.mm`):

| Item | Role |
|---|---|
| `enum Playback { Play, Pause, Stop, Previous, Next }` | The commands. `Previous` and `Next` are new, at the end. |
| `showPlayback(title, author, cover)` | Shows the controls. `cover` is new. On Android it starts the service, or updates it. |
| `hidePlayback()` | Hides the controls. On Android it stops the service. |
| `updatePlayback(playing, currentTime, duration)` | New. The controls show play or pause, and the progress. Empty outside Android. |
| `playbackUpdated(Playback)` | The signal of a command from the controls. |
| `playbackSeek(msec)` | New. The signal of a seek from the controls. |

On Android the calls follow the `WActivity` JNI pattern, as `share` and `scanFile`:
`W_ANDROID_ACTIVITY` and `callMethod` on the C++ side, and the natives
`Java_gg_omega_WActivity_playbackUpdated` and `Java_gg_omega_WActivity_playbackSeek`, which emit
the signals, as `updateIntent` does. These natives run on the Android thread, so the signals are
queued, and `Playback` is registered with `qRegisterMetaType` in
`WControllerApplicationPrivate::init`.

**WActivity.java**
- `showPlayback`, `hidePlayback` and `updatePlayback` run on the UI thread. They store the title,
  the author, the cover and the state in `WServicePlayback`.
- `showPlayback` starts the service with `startForegroundService` when it is not running, and
  updates it otherwise. Android forbids starting a foreground service from the background, so the
  next track updates the running one, and a first call from the background is ignored.
- `hidePlayback` stops the running service. Android requires `startForeground` from a service
  started with `startForegroundService`, even when the playback got hidden meanwhile: a starting
  service goes to the foreground, then stops itself. `WServicePlayback.visible` holds the last
  call, and `WServicePlayback.instance` is set once the service is in the foreground.
- `onDestroy` calls the native `quitApplication`, which runs `sk->quit()`, unless the activity
  only changes its configuration. Qt's `terminateQtNativeApplication` only quits the application
  when its event dispatchers are stopped, which `background_running` prevents, then waits for it:
  without this, an activity destroyed in the background (swiped from the recent apps) hangs in
  `QtActivityBase.onDestroy` and Android reports the application as not responding.

**WServicePlayback.java** (new)
- A foreground service of type `mediaPlayback`. It keeps the process running in the background.
- A `MediaSession`. Its callbacks (`onPlay`, `onPause`, `onStop`, `onSkipToPrevious`,
  `onSkipToNext`) call `WActivity.playbackUpdated`, and `onSeekTo` calls `WActivity.playbackSeek`.
  It serves the lock screen, Bluetooth buttons and the Android 13 media controls.
- The cover loads on a thread, from an http or a file URL, scaled down to 512 pixels because the
  session sends it to the system, which limits its size. It becomes the session artwork and the
  notification's large icon. A cover that changed during the loading is dropped.
- A `Notification.MediaStyle` with previous, play/pause and next. Each action is a
  `PendingIntent` to the service carrying its status, and `onStartCommand` passes it on.
- Framework APIs only: the gradle files use the old support library, and androidx would clash
  with it. The icons come from `android.R` and the application icon from `getApplicationInfo()`,
  so Sky never references an application `R`.
- The progress: the duration goes in the metadata, the time in the `PlaybackState`, and Android
  moves it on with the speed. The application only updates it on a change of state, not on every
  tick.
- `update()` posts a single rebuild of the session and the notification, so the calls of a same
  event (`showPlayback` then `updatePlayback`, or a load that changes the state, duration and
  play state at once) make one update.
- `START_NOT_STICKY`: without the application, the service has nothing to control.

Nothing changes in the player:
- On Android the decoders are MediaCodec writing to memory. The audio leads the clock, and the
  video thread drops late frames without waiting for the renderer, so the audio goes on with
  nothing drawn.
- `WPlayer` routes the commands to the backend or the hook, so a Chromecast or tevolution output
  needs no extra code.

## Applications

An application declares the service in its manifest, and decides in QML when to call the API.

**AndroidManifest.xml**
- The `FOREGROUND_SERVICE` and `FOREGROUND_SERVICE_MEDIA_PLAYBACK` permissions.
- `<service android:name="gg.omega.WServicePlayback" android:foregroundServiceType="mediaPlayback" android:exported="false"/>`.
- `<meta-data android:name="android.app.background_running" android:value="true"/>` in the
  activity.

Without the service in the manifest, `startForegroundService` finds nothing and the calls do
nothing.

**MotionMonkey `content/Gui.qml`**
- `hasMonkeyPlus` is `core.account.isConnected`, the condition of MonkeyPlus features such as
  background playback, downloads and casting, on every platform.
- `onHasMonkeyPlusChanged` shows the playback when MonkeyPlus connects. When it disconnects, it
  hides the playback and, on mobile, pauses when the application is in the background, since
  nothing could control it there.
- `onActiveChanged()` pauses on mobile without MonkeyPlus. That includes iOS, which plays in the
  background by default (`UIBackgroundModes` `audio`).
- `pUpdatePlayback()` calls `sk.showPlayback` and `sk.updatePlayback` with MonkeyPlus, once the
  playback has started. The title goes through `st.getTabTitle`, as the UI shows it, with the tab's
  author and cover. It sends them again, which the track may only have once loaded. It runs from
  `pUpdateHistory`, and from the player's `onIsPlayingChanged`, `onDurationChanged` and, on mobile,
  `onStateLoadChanged`, which also covers a seek.
- `onPlaybackUpdated` maps `Sk.Previous` and `Sk.Next` to `player.setPreviousTrack()` and
  `player.setNextTrack()`, and `onPlaybackSeek` calls `player.seek`.
- The `pauseTimeout` of the player (10 minutes) stops a paused playback, and `hidePlayback` then
  ends the service.

**tevolution `content/Gui.qml`**
- The playback always goes on in the background: `onActiveChanged()` does not pause.
- `pUpdatePlayback()` calls `sk.showPlayback` and `sk.updatePlayback`, once the playback has
  started. The title goes through `st.getTabTitle`, as in MotionMonkey, with the tab's author and
  cover. It runs from the player's `onHasStartedChanged`, `onSourceChanged`, `onIsPlayingChanged`,
  `onDurationChanged` and `onStateLoadChanged`.
- `pHidePlayback()` hides the playback once it stops, from `onHasStartedChanged` and when the
  remote device disconnects. While a device is connected it keeps the service with a paused
  state: Android forbids starting it again from the background, and without it the application
  loses its network a few seconds later, and with it the connection.
- `ControllerCore` registers `LocalObject`, which `st.getTabTitle` reads.
- `onPlaybackUpdated` and `onPlaybackSeek` are the same as MotionMonkey's. tevolution holds a
  single track, so previous and next do nothing.

## Downloads
A download also needs the application running in the background, and the playback service only
covers it while a track plays. Without a foreground service Android blocks the network and
freezes the process a few seconds after Home, so the download stalls.

- `WControllerApplication::showDownload(title, progress)` starts the service, or updates its
  notification. `hideDownload()` stops it. Both do nothing outside Android.
- `WServiceDownload.java` follows `WServicePlayback`: the same `visible` and `instance` start and
  stop, with a notification that shows the progress in percent. Its type is `dataSync`, which
  Android 15 limits to 6 hours a day: `onTimeout` stops the service.
- The manifest declares the service with `foregroundServiceType="dataSync"`, and the
  `FOREGROUND_SERVICE_DATA_SYNC` permission.
- Android 13 hides the notification without `POST_NOTIFICATIONS`: the application declares it and
  calls `sk.checkPermission("notification")`. When refused, the service runs all the same.
- MotionMonkey `content/PanelDownloads.qml`: `pUpdateDownload()` shows the service while a
  download runs, from `onIsActiveChanged` and `onProgressChanged`.

## Later
- iOS: the cover as `MPMediaItemArtwork`, and the seek as `changePlaybackPositionCommand`.
- The audio focus, and a pause when the headphones are unplugged.
- Chromecast: Samsung's shade shows Google's cast card in place of ours. Its seek goes straight
  to the device, which cannot seek the relay's live stream, and its time starts again at each
  LOAD. `WChromecast` would turn the device's time jump into our seek.
