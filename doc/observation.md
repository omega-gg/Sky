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

### Open points

With 6 peers in TCP only, the start takes about 4 s more than with 1 peer. Sky probably tries uTP
first, not verified. FFmpeg gave up before the start in 2 runs of the old engine, most likely
because of the zeros.

Read in the code, not measured:

- A resume plays from 0 and then seeks, where FFmpeg can open at the right time.
- The resume data is only saved when the torrent is removed, so a killed application loses it.
- The last piece is not urgent at the start, though an MP4 or MKV can have its index there.
- The urgent window is 3 pieces whatever their size.
- The DHT state is not saved between two launches.
