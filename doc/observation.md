# Sky observations

Measures and findings, as recorded.

## Torrent playback: seek, resume and disk backends (2026-12-19)

libtorrent 2.1.3, Windows, MinGW 15.1.0, Qt 6.12.1. Sky-runtime plays an 8 Mbit/s H.264 MP4 of
300 MB from a local seeder and tracker, in 4 MB pieces. The file starts 3.9 MB inside a piece,
which is close to the worst case for a seek. The builds only differ by `WTorrentEngine`.

### Seek

`prioritize` took the position in the file for a position in the torrent. When a file starts
inside a piece, Sky asked for up to one piece too early and waited for data it did not need.

25 identical seeks at 3 MB/s, until 500 ms have played, on the memory mapped backend:

| | Before | After |
|---|---|---|
| Average | 5.4 s | 4.3 s |
| Median | 5.3 s | 4.1 s |

- The average gain is 1.1 s, with a 95% interval of 0.15 to 2.1 s: the runs are noisy.
- A file that starts on a piece, like the one of a single file torrent, gains nothing.

### Resume

- **Finished pieces:** playback starts in 0.6 s from the cache, against 10 to 16 s without it at
  3 MB/s. Since 2.1 the resume data (`file-version` 2) stores `pieces` as one bit per piece and
  `loadResume` expects a byte, so it skips them. Sky still gets them, because libtorrent posts a
  `piece_finished_alert` for each one when the torrent loads.
- **Unfinished pieces:** libtorrent 1.1 stores the first block in the lowest bit, 1.2 and later
  in the highest one. `loadResume` read them all from the lowest. On a filled mask, the new code
  matches the disk exactly, where the old one claimed 5 missing blocks and ignored 5 others.
- **No gain yet:** with the default backend the masks were empty in every file we checked, so the
  blocks of an unfinished piece are downloaded again.
- **Absolute paths:** the resume data stores the path of each file (`mapped_files`). A cache
  copied to another folder kept on downloading into the first one, and played zeros.

### The player can read zeros

`piece_finished_alert` comes when a piece passes its hash check, which can be before it is
written to the disk. `block_finished_alert` comes after the write. Sky moves the buffer on the
first one, so `WHookTorrent` can read a part of the file that is still empty: FFmpeg logs
`Invalid NAL unit size (0 > ...)` and the picture breaks, mostly after a seek.

libtorrent 2.1 comes with three disk backends. The default one on Windows is `pread`:

| | `pread` | Memory mapped | `posix` |
|---|---|---|---|
| Errors, 2 runs at 3 MB/s | 80 and 204 | 0 and 0 | 0 and 0 |
| Average of 8 seeks | 5.0 s | 3.1 s | 4.7 s |
| Buffer moves inside a piece | no | yes | yes |
| Downloaded in 20 s, no limit | 300 MB | 300 MB | about 110 MB |
| CPU, 10 MB/s for 25 s | 8 to 10 s | 15 s | not run |
| CPU, 300 MB with no limit | 11 s | 21 s | not comparable |
| Peak working set, no limit | 190 MB | 430 to 480 MB | 183 MB |
| Private part of it | 97 to 99 MB | 90 to 92 MB | not run |

- **Memory mapped:** the extra memory is the pages of the video file. The CPU is the backend
  itself: without the buffer updates of Sky it still takes 20 s. It also needs a 64 bit build,
  and can hash a piece from memory before its last blocks are written.
- **`posix`:** it writes each block before reporting it, but it is too slow.
- **Conclusion:** keep `pread`, and only take a piece into account once it is written.

`isWritten` in `WTorrentEngine` looks for the piece in the download queue of libtorrent, where it
stays until its last block is written, and `onWrite` checks it again 10 ms later. `have_piece`
does not work for this: it is documented as "written to disk", but it is also true for a piece
that only passed its hash check. The bytes sent to the player, compared with the source file:

| | Before | After |
|---|---|---|
| Wrong bytes, 3 runs of 4 seeks at 3 MB/s | 2.9 to 3.1 MB per run | 0 |
| Wrong bytes, 3 runs with no limit | 0.46 MB, 0 and 0 | 0 |
| Average of 12 seeks | 5.4 s | 5.5 s, within the noise |
| Start from the cache | 0.6 s | 0.6 s |
| CPU, 20 s with no limit | 9.3 to 10.0 s | 10.6 to 11.3 s |

The buffer also moves inside a piece now, while its blocks are written.

### Start (2026-12-20)

With nothing cached, up to 9 unrelated pieces came before the first ones of the file:

- **Random pieces:** libtorrent picks the first 4 pieces of a torrent at random
  (`initial_picker_threshold`) and ignores the priorities and the deadlines meanwhile.
- **File priorities:** a deadline works by raising the priority of its piece. `prioritize_files`
  ends later, on the disk thread, and resets the priority of every piece.
- **Order:** pieces with the same priority are downloaded in any order, so the third urgent piece
  could come before the first one.

The random pick is now off, the file is selected when the torrent is added, and the 3 urgent pieces
have decreasing priorities. Each change is needed: 13.2 s at first, 9.1 s without the random pick,
4.6 s with the file selection and 3.5 s with the order.

| Average start | Before | After |
|---|---|---|
| 1 peer at 3 MB/s, 4 runs | 13.5 s | 3.6 s |
| 6 peers sharing 3 MB/s, 5 runs | 17.8 s | 7.9 s |
| 1 peer with no limit, 4 runs | 1.7 s | 0.9 s |

- **Seeks:** 5.0 to 3.5 s with 1 peer at 3 MB/s, the same in the two other cases.
- **Data:** no wrong bytes sent to the player, and 6 downloads identical to the source.
- **Resume data:** it stores the priority of each piece. `createTorrent` clears them, otherwise a
  cached torrent opened on another file would keep the pieces of the first one.
- **Local peers:** uTP times out after 1 s on the loopback, then Sky waits 10 s for a peer that is
  gone. The tests with several peers need seeders in TCP only.
- **Next file of an open torrent:** no clear change, 3 to 7 s. libtorrent first receives what it
  already requested.

### Slow peer (2026-12-20)

Piece 0 sometimes came after 100 or more pieces. A slow peer that unchokes first gets its first
blocks, and libtorrent asks another peer for a late block only if that peer has at most 2 s of
requests queued. With the default `request_queue_time` of 3 s, fast peers usually have more, so
the block waits for `request_timeout` (10 s in Sky, one block per timeout).

`request_timeout` 5 with `request_queue_time` 1 helped on local peers, with no network delay:

| Average time to piece 0, 4 or 5 runs | 10 and 3 | 5 and 1 |
|---|---|---|
| 6 equal peers | 2.5 s | 2.5 s |
| 1 peer at 10 KB/s | 7.9 s | 7.1 s |
| 1 peer at 1 KB/s | 16.5 s | 7.5 s |
| 1 peer at 1 KB/s in a fast swarm | 15.2 s | about 8 s |
| 3 peers at 1 KB/s of 6 | 25.0 s | 8.2 s |

Each setting alone helped less. More urgent pieces, `whole_pieces_threshold` or no deadlines
changed nothing.

On the Debian 13.8 netinst and DVD swarms, 20 s per run, the gain isn't proven:

| 17 runs that reached peers | 10 and 3 | 5 and 1 |
|---|---|---|
| Runs | 10 | 7 |
| Piece 0, median | 0.86 s | 0.75 s |
| Piece 0 after 10 s | 2 (after 209 and 212 pieces) | 0 |
| First 10 pieces, median | 14.9 s | 12.3 s |
| Longest stall, average | 8.9 s | 10.1 s |
| Download speed, average | 6.0 MB/s | 5.9 MB/s |

- **No change:** Sky keeps 10 and 3, too few runs to tell 2 of 10 from 0 of 7.
- **No peer:** 23 of 40 runs got none, most likely the tracker refusing announces that close
  together. Runs should be spaced out.
- **Web seeds:** removed, to measure the peers alone.
- **HTTPS trackers:** the Ubuntu 26.04.1 torrent got no peer in 30 s with its HTTPS trackers and the
  DHT. Our libtorrent build has no OpenSSL, not verified as the cause.
- **`load_torrent_file`:** it fails with "Invalid argument" in our Windows build, where
  `load_torrent_buffer` works. Sky loads from a buffer.

### Open points

On a real swarm, the stream stalls for 4 to 16 s on one of the first pieces while the rest comes at
about 6 MB/s, with both settings. Which peer holds the late block, and why no other peer is asked
for it, is not known yet.

With 6 peers in TCP only, the start takes about 4 s more than with 1 peer. Sky probably tries uTP
first, not verified. FFmpeg gave up before the start in 2 runs of the old engine, most likely
because of the zeros.

Read in the code, not measured:

- A resume plays from 0 and then seeks, where FFmpeg can open at the right time.
- The resume data is only saved when the torrent is removed, so a killed application loses it.
- The last piece is not urgent at the start, though an MP4 or MKV can have its index there.
- The urgent window is 3 pieces whatever their size.
- The DHT state is not saved between two launches.

## Local objects: a new one is never deleted (2026-12-28)

**Status:** open, to fix later. Found while writing the unit tests of `WLocalObject`.

A new `WLocalObject` starts with `locked = true`, and only a save, a load or a delete lock updates
it. Until then `tryDelete()` returns true and waits for an unlock that never comes, so the object
stays in memory. `TestLocalObject::deleteNew` marks this case with a FIXME.

**Where it happens** (read in the code, not measured): `WTabTrack` creates `playlistTrack` when it
loads or reloads a track that has no playlist, and calls `tryDelete()` on it afterwards. That
playlist has no parent and is never saved, loaded or locked, so each call leaves a playlist with
one track in memory until the application closes. Nothing crashes and no data is lost.

**Fix:** call `playlistTrack->deleteLater()` instead of `tryDelete()`, in the three places of
`WTabTrack.cpp`: the destructor, `checkPlaylistTrack` and `onTrackLoaded`. This is safe because
nothing else uses this playlist, and its destructor aborts the queries that are still running.

**Not in `WLocalObject`:** starting with `locked = false` would fix every case at once, but objects
that stay in memory today would then be deleted everywhere, and some code may still use them.

## Downloads: deleting a loader (2026-12-28)

**Status:** open. Found while writing the unit tests of `WControllerDownload`.

**Deleting a loader:** deleting a `WLoaderNetwork` with a running request can crash in Qt, because
the reply outlives its `QNetworkAccessManager`. No application does it for now: MotionBox keeps its
proxy loader until the end.

**Deleting a loader with its own `abort`:** it crashes on macOS when it's loading, `WLoaderBarcode`
for instance. `~WAbstractLoaderPrivate` calls `abort` when the loader is already destroyed. GCC
calls the empty one of `WAbstractLoader`, but Clang can keep the one of the loader. No application
does it for now, they keep their loaders until the end. To fix later: we shouldn't call `abort`
from this destructor.

**Proxy password:** it is sent as the user name. That works around Qt, which sends nothing when the
user name is empty.

## Bash manager: a pending script without a file crashes (2026-12-28)

**Status:** open. Found while writing the unit tests of `WBashManager`.

When all the places are taken (8 by default), `WBashManager::run` puts the script in the queue
without checking its file. If the file doesn't exist when its turn comes, `processJob` calls
`onScriptFinished` directly, `sender()` is NULL there and the application crashes. This takes 8
running scripts and a wrong file name, we haven't seen it in Sky-runtime, the only application
that uses this class.

## Backends: two findings in the updates and the sources (2026-12-28)

**Status:** open. Found while writing the unit tests of SkBackend, where each one has a FIXME.

**Expiry of a source:** `WBackendNetSource` expires after 8 hours by default, but
`applySourceParameters` gives a date to the script and `applySourceResults` reads seconds. Without
an expiry in the script the source never expires. 10 of the 12 backends with an `EXTRACT_SOURCE`
don't set it. A track played again much later can fail once, then the player clears its source.

**Updated backend:** the loader disconnects a backend from the index once it's loaded, so
`backendUpdated` is not sent when a loaded backend is updated. From the code, the applications then
keep the previous items of this backend until the next start.

## Folders and playlists: smaller findings (2026-12-28)

**Status:** open. Found while writing the unit tests of SkGui, where each one has a FIXME. None of
them crashes in our applications.

- **Items of a sub folder:** `WLibraryFolder::onItemLoaded` compares the key with the folder itself
  instead of the sub folder, so the items to load are forgotten when the sub folder is still
  loading. MotionBox uses it to prepare the items of the current tab.
- **Cancelled queries:** when we leave a playlist while its loader is working, the queries in
  progress are cancelled, but their sources stay in the list of the ones already handled. They are
  not loaded when we come back, until the loader is reloaded. Reproduced with a local server, not
  in the applications.
- **A source loaded twice:** with less than 30 sources, `WLoaderPlaylistReply::extract` adds the
  last one twice because `count` is not updated after an insert. In MotionBox, each new track in
  the history loads it again, nothing else.
- **Going back to an item right away:** the item that was just left is about to be deleted, so the
  folder loses its current item. This only happens within the same call.
- **Tabs saved before Sky 2.0.0-6:** `WTabTrack_patch` looks for a `<tabs>` element that is only
  in the list of tabs, so the files older than September 2024 give an empty tab. The playlists are
  not affected.
- **Count of a tab:** `WTabTrack::pushBookmark` only sends `countChanged` when it removes a
  bookmark. Our applications don't use it.
- **Folder without an id:** `getFolderRoot` reads the first id of every folder, so
  `getLibraryItem` crashes when one of them never got an id. Our applications give one to each
  folder that they create.
- **Not used by the applications:** `setSelectedTracks` selects the first tracks, a folder accepts
  two items with the same id, a simple item says it's a folder, the watchers get the type instead
  of the index when a type changes, `moveAt` and `moveTrack` accept an index past the end, the
  label of a playlist without a folder is not loaded, and a track does not support a `vbml:run`
  source.

## Player, hooks and accounts: smaller findings (2026-12-29)

**Status:** open. Found while writing the unit tests of SkGui. None of them crashes in our
applications.

- **Subtitles of a connected player:** `WHookOutput` reads the subtitles that the player sends but
  never adds them to its list, so the list is always empty.
- **Shuffle and new tracks:** the tracks added to a playlist are not played, because the player
  reads them before they are inserted.
- **Shuffle and removed tracks:** the player only follows the changes of its playlist when it got
  this playlist with the shuffle on. Otherwise it can still pick a removed track, and nothing
  plays. When it does follow them, `beginTracksRemove` compares a position in the shuffle history
  with a position in the playlist, so the shuffle can stop too early. Both have to be fixed before
  we register the player in `setShuffle`.
- **Playlist without tabs:** a player that gets its playlist directly crashes when we clear it or
  remove its current track. The applications give their playlists to the tabs.
- **Not used by the applications:** `settingsChanged` is not sent when a setting is removed, the
  values returned by `filterChapters` and `filterAmbient` are ignored, `trackFromString` loses a
  name that contains a separator, removing the timeout during a pause stops the player, and
  `WBackendTrack` declares `trackFromString` and `trackToString` without defining them.

## Models: findings (2026-12-29)

**Status:** open. Found while writing the unit tests of SkGui, where each one has a FIXME. None of
them happens in our applications.

- **Destroyed backend:** `WAbstractBackend` never calls `backendDestroyed`, so `WModelOutput` keeps
  the deleted backend and uses it when it's deleted. Our applications play with a
  `WBackendManager`, which stays in memory until the end.
- **Moving a tab to the same place:** `WAbstractTabs::moveTab` crashes when a `WModelTabs` shows
  the tabs. `TabsBrowser` checks it before the call.
- **Range with a minimum:** `WModelRange` adds the minimum twice when it isn't zero, and the first
  `setScale` divides by zero. Our sliders and scroll bars start at zero and have no scale.
- **Loading after an error:** `WModelCompletionGoogle` stays in the loading state when a query
  fails. `ListCompletion` doesn't use this property.

## Images and cues: findings (2026-12-29)

**Status:** open. Found while writing the unit tests of SkGui, where the first two have a FIXME.
None of them shows in our applications.

- **Cue without a delay:** `WActionCue::start(0)` ends before we set the cue active, so `isActive`
  stays true until the next action. MotionBox does it when it hides the panel to add a track, but
  nothing reads `isActive` and the next actions still run.
- **Size of the image cache:** when an image is shown but already out of the cache, `removePath`
  removes its size a second time. The cache then keeps a few more images than its maximum.
- **Gradient with three colors or more:** `WImageFilterColor` starts again from the exact color of
  each stop, so the colors in between can be off by one pixel.

## Declarative items: findings (2026-12-29)

**Status:** open. Found while writing the unit tests of SkGui, where most of them have a FIXME.
None of them shows in our applications.

- **SVG from the web:** `WDeclarativeImageSvg` never shows a file that it has to download, because
  its header doesn't declare the private slots `onLoaded` and `onProgress`. It works once the file
  is in the cache. We only use local files.
- **SVG data image:** when a data image replaces an address that is still loading, we delete the
  file and keep the pointer. The next source crashes.
- **SVG without a source:** the former image stays until the next update.
- **List view, model first:** a model that has rows crashes when we set it before the delegate.
- **List view, several rows:** moving several rows down puts them too far, because we don't
  subtract them. Our playlists move one row at a time.
- **Contextual page without a selection:** `selectedIndex`, `itemSelected` and the same functions
  for the current item return the first item that has no id, a category for instance.
- **Touch position:** `WDeclarativeMouseArea` gives the position on the screen to the view, so the
  hover is wrong when the window is not at the top left. A phone in full screen is fine.
- **Image that is already loading:** `loadNow` returns before the image is there, it comes a bit
  later. MotionBox calls it in `PanelPlayer.qml`, and `WallVideo.qml` does too.
- **Scale without a delay:** `setScaleDelayed(false)` drops the scale that was waiting, so the
  image stays as it was until its next resize.
- **Vertical tiles:** `TileVertically` divides the width instead of the height.
- **Animation started again:** `WDeclarativeAnimated::start` never stops once the animation has
  ended, `restart` does.
- **Noise:** `WDeclarativeNoise` doesn't initialize its fill mode.

## Views and windows: findings (2026-12-29)

**Status:** open. Found while writing the unit tests of SkGui, where most of them have a FIXME.
Only the first one can show in our applications.

- **Minimized and maximized:** when a maximized window is minimized, `activate` brings it back to
  its normal size. MotionBox and MotionMonkey call it when they get a message, a link opened from
  another application for instance. We saw it in the tests, not yet on a real window.
- **Shot without a size:** `takeShot` and `saveShot` only replace the `-1` sizes on Windows. The
  image is empty on Linux and macOS. Our QML calls `saveShot` this way for the store screenshots.
- **Close without a fade:** `WView` closes itself inside its close event and Qt ignores it, so the
  window stays open. All our applications have the fade.
- **Second item:** `WView::setItem` deletes the former item and keeps its pointer, so the next call
  crashes. Nothing calls it twice.
- **Maximum size:** `setMaximumSize` does nothing when we give both a width and a height.
- **Size signals:** `widthChanged`, `heightChanged`, `xChanged` and `yChanged` are only sent by our
  own functions, not when the user resizes or moves the window. A binding on `window.width` doesn't
  update, our QML only reads it inside functions.
- **Simulated move:** `mouseMove` with a button is a new press for Qt 6, so the item under the
  mouse doesn't get a drag. A real one has no button and keeps the pressed ones in `buttons`.

## Barcodes and camera filter: findings (2026-12-29)

**Status:** open. Found while writing the unit tests of SkBarcode and SkMultimedia, where they have
a FIXME. None of them shows in our applications.

- **Camera frame that we can't read:** `WFilterBarcode` waits for the end of a scan that never
  started, so it stops reading codes until the page is opened again. We didn't find a case where Qt
  sends such a frame to our camera page.
- **Text with other characters:** a `Text` code throws an exception with Japanese or an emoji for
  instance. We only write urls and base64.
- **Barcode item, `LoadVisible`:** a code that changes while the item is hidden is not updated when
  the item is shown, because `itemChange` calls the `loadVisible` function of the image. Nothing
  uses this item.
- **Camera filter interval:** the `interval` property is a `bool` and never changes the timer.

## Torrents: findings (2026-12-30)

**Status:** open. Found while writing the unit tests of SkTorrent, where most of them have a FIXME.
None of them matters for our users.

- **Second file of a torrent:** `getTorrent` with a url returns the torrent of `url#2` when that one
  is already loading, because the index isn't compared.
- **Torrent that didn't load:** it's not deleted when the engine has no session yet, it stays in
  memory until we quit.
- **Loading again while starting:** `loadSource` with another time keeps the `starting` state
  instead of `resuming`. This only changes the label.
- **File left open:** `WTorrentThread` doesn't close its file when the hook is deleted while it
  plays, only when it stops.

## Medias and subtitles: findings (2026-12-30)

**Status:** open. Found while writing the unit tests of SkMedia, where most of them have a FIXME.

- **Subtitles when going back:** a text that is gone doesn't show again when the time goes straight
  back into it. Our applications don't do this: a seek buffers, which hides the subtitles and clears
  the text.
- **Reload:** `onSourceLoaded` doesn't release the backend when it asks for a reload, so this
  backend stays in memory until we quit. YouTube and Twitch use it.
- **Two modes at once:** a source that is already loading is shared with a second player, even when
  one of them asks for the audio only.
- **Last subtitle:** it's dropped when the file doesn't end with an empty line.
- **VBML with a gap:** a source without a media goes on until the end of the list, so we never play
  the next ones. We found no VBML like this.
- **VBML inside a VBML:** when the second one is longer than its source, we play all of it.
- **Ambient:** it's missing when a timeline comes from the cache after a redirection.
- **Backend manager:** `backendDelete` returns false and nothing calls `deleteNow`, so a deleted
  manager stays in memory. Our applications only have one, until they quit.
- **End of a slice:** `WBackendManager` can start its timer with a negative interval. Qt prints a
  warning and uses 1 ms.
- **Reload timeout:** the comment of `BACKENDMANAGER_TIMEOUT_RELOAD` says 3 minutes, it's 30
  seconds.
- **Audio mode while paused:** the source loads again for this mode but it waits for the play, so we
  look like we are loading and `outputActive` is not updated. The playback goes on from the right
  time.
- **VLC player deleted right away:** when we delete a `WBackendVlc` right after its creation, the
  player has no backend yet and never tells it to delete itself, so it stays in memory.

## QWindowKit: a pull request to send (2026-12-30)

**Status:** open. We changed our copy, we could send the change to
[stdware/qwindowkit](https://github.com/stdware/qwindowkit).

- **The crash:** on macOS, QWindowKit uses the window id as a `NSView`. This is only true on the
  `cocoa` platform. With `QT_QPA_PLATFORM=offscreen` the id is a small number, so the first window
  crashes.
- **Our change:** `createContext` in `windowagentbase.cpp` only creates a `CocoaWindowContext` on
  `cocoa`, and falls back to `QtWindowContext` otherwise. They already check the platform this way
  on Linux.
- **Their side:** the `main` branch still has the crash, and we found no issue or pull request
  about it. Until they have the change, we need to keep it when we update our copy.
