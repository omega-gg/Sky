# Unit tests for Sky

## Context
Sky has no tests. A regression only shows up later, in MotionBox or MotionMonkey. The last weeks
gave three examples: items deleted while loading, items never deleted, a cached source not
cleared.

We add a unit test suite, based on Qt Test, that:
- calls every public function of every class, module by module;
- measures the functions that do real work, and fails when one gets slower;
- runs on each push to `master`, on Linux, Windows and macOS.

**Size:** about 3,700 public functions and 120,000 lines, without the 3rdparty code.

| Module | Classes | Functions |
|---|---|---|
| SkCore | 36 | 844 |
| SkBackend | 12 | 207 |
| SkGui | 71 | 2241 |
| SkMedia | 17 | 264 |
| SkTorrent | 6 | 87 |
| SkBarcode, SkMultimedia | 8 | 83 |

Rules: efficient, minimal, clean and simple; faithful to the codebase; 99 columns.

## Decisions
- **Scope:** all modules, SkCore first. One module at a time, each one reviewed and committed
  before the next.
- **Unit tests only.** No internet, no sound, no real window or device. Functional tests come
  later, from Sky-runtime.
- **Coverage never goes down.** Each module has a minimum in a file, raised as tests are added.
  The goal is 100% of the functions. Lines that only run on an OS failure stay uncovered, and we
  add no exclusion comments to the Sky sources.
- **Performance fails above +10%.** We count CPU instructions with Qt Test and valgrind, not
  time, because timings vary too much on CI machines.
- **Benchmarks are for functions that parse, search, convert or copy.** Every function is tested,
  but measuring a getter would only add noise and minutes to the CI.
- **Qt 6 on CI.** The tests build with Qt 5 too. Qt 4 is not supported by the tests.
- **Exported API only.** We test through the public headers. Private classes get covered through
  their public class.

## Files
All in `Sky/test/`. The normal build doesn't change, `Sky.pro` only adds the folder when `build.sh`
passes `TEST=true`:

- **`Test.h`**: the Qt Test include and one macro, `W_TEST(Class)`, which adds a test class to the
  list.
- **`main.cpp`**: shared by every module.
  - It creates the application once with `WCoreApplication::create`, then runs each class of the
    list with `QTest::qExec`. It fails when a test fails, or when nothing ran.
  - SkGui uses `WApplication::create`, with the `TEST_GUI` define.
  - The storage path is a `QTemporaryDir`, so the user's files are never touched.
  - `SK_TEST=TestYamlReader` runs a single class. It's an environment variable because Qt Test
    restarts the program under valgrind and rewrites its arguments.
- **`Test.pri`**: the common settings (`QT += testlib`, include paths, `-L$$SK/lib`).
- **`SkCore/SkCore.pro`** and **`SkCore/Test*.cpp`**: one file per class, `TestYamlReader.cpp`
  tests `WYamlReader`. The same layout for the other modules.
- **`all.sh`**: `sh test/all.sh <test | bench | coverage>`, called by `build.sh`
  - `test`: runs the tests;
  - `bench`: compares the instruction counts to `benchmark.tsv`. The new counts are printed and
    written to `build/test/benchmark.tsv`, we copy them for an intended change;
  - `coverage`: runs the tests and compares the coverage to `coverage.tsv`.
- **`benchmark.tsv`**: class, function, instructions. A row of a data table is in parentheses.
- **`coverage.tsv`**: module, minimum % of functions, minimum % of lines. The QML folders only
  have the functions.

A test file looks like this:
```cpp
class TestYamlReader : public QObject
{
    Q_OBJECT

private slots:
    void extractInt_data();
    void extractInt();

    void benchLoad();
};
```
- One slot per function, with the function's name. `_data()` tables hold the cases: normal, empty,
  invalid, limits, unicode.
- Slots starting with `bench` hold a `QBENCHMARK`. The normal run does one pass on them, so they
  can't break silently.

**Changed files:**
- **`build.sh`**: the `test` and `coverage` options build Sky with the tests and run `all.sh`.
  The coverage has its own objects, so it never mixes with a release build.
- **`Sky.pro`**: adds the `test` folder with `TEST=true`, and the new files in `OTHER_FILES`.
- **`.github/workflows/build.yml`**: see below.
- **`README.md`**: a short "Test" section.

No change is needed in the `.pro` files of the modules: coverage uses qmake's own `CONFIG+=gcov`.

## CI
In `.github/workflows/build.yml`:
- **`win64_qt6`, `macOS_qt6`, `linux64_qt6`**: run `sh build.sh <platform> test` after the build
  and before the upload, as `clientVBML` does. A failed test means no package for that platform.
- **`linux64_qt6`** also runs `bench`, on the same release build that we publish.
- **`linux64_qt6_coverage`**: a new job. It builds Sky with `CONFIG+=gcov` and no optimization,
  runs the tests, checks the minimums with `gcovr` and uploads its HTML report as an artifact.

To keep the instruction counts stable:
- the benchmark job is pinned to `ubuntu-24.04`, since `ubuntu-latest` changes compiler over time;
- `QT_HASH_SEED=0`;
- `benchmark.tsv` is written from CI results, never from a local computer.

## Steps
1. **The whole chain on one class.** `WYamlReader` (29 functions, no dependency): tests, one
   benchmark, `all.sh` on Windows, then the CI changes. This proves valgrind, `gcovr` and the
   three platforms before we write hundreds of tests.
2. **SkCore**, from the simplest to the hardest:
   - pure functions: `Sk`, `WRegExp`, `WList`, `WControllerNetwork`, `WControllerXml`;
   - files: `WControllerFile`, `WCache`, `WZipper`, `WUnzipper`, in a temporary folder;
   - objects: `WLocalObject` (save, load, `addDeleteLock` and `tryDelete`, with the case we just
     fixed), threads, `WControllerApplication`;
   - network: `WControllerDownload`, `WLoaderNetwork`, `WBroadcastClient` and
     `WBroadcastServer`, against a local `QTcpServer` on `127.0.0.1`.
3. **SkBackend**: `WBackendUniversal` with a small VBML file in the test folder, `WBackendIndex`
   and its updates against the local server, `WBackendCache`. The backends of each website are
   not built anymore, so they have no tests.
4. **SkGui**: `WControllerPlaylist`, then `media`, `models`, `io`, `image`, `kernel`, and last
   `declarative` and `graphicsview`, with `QT_QPA_PLATFORM=offscreen`.
5. **SkMedia**, **SkTorrent**, **SkBarcode**, **SkMultimedia**: what works without playback, a
   swarm or a camera. Their coverage will be lower, functional tests will take over.

At the end of each step we raise `coverage.tsv` and update `benchmark.tsv`.

## Bugs found on the way
- A test checks what the function should do, not what it does today.
- Each fix is its own commit, with its test, apart from the commits that only add tests.
- When a fix changes a behavior that the applications could rely on, I ask you first.
- A bug that we don't fix now is marked with `QEXPECT_FAIL` and a FIXME, so it stays visible.

## Verification
- **Step 1, on Windows:** `sh build.sh win64 test` passes. Then I break `extractInt` on purpose
  and check that the test fails with a non zero exit code.
- **Step 1, on CI:**
  - the three platforms run the tests;
  - two runs of the same commit give the same instruction counts within 1%;
  - a benchmark made slower on purpose fails;
  - a test removed on purpose drops the coverage and fails.
- **Each later step:** the new tests on Windows first, only the class being worked on, then the
  full run on CI.
- **Time:** the tests stay under one minute per platform, and `bench` under five.

Checking the CI needs a push. I ask each time, and use a branch with a manual run if you prefer to
keep `master` clean. A manual run would publish packages to the `build` release, so the jobs would
skip the upload outside of `master`.

## Risks
- **valgrind may not accept the Sky application** (threads, OpenGL). SkCore runs with
  `WCoreApplication`. The other modules will use the offscreen platform.
- **Counts can still move** when Qt or the compiler is updated. We then update `benchmark.tsv` in
  the same commit as the version.
- **Shared controllers:** Sky has one global controller of each kind, so a test can affect the
  next one. Each class cleans up after itself, and can run alone with `SK_TEST`.
- **Coverage differs per platform.** Windows and macOS code is tested there, but the numbers come
  from Linux only.
- **The packages of `3rdparty`** contain Qt Test on Windows. To confirm on Linux and macOS at
  step 1.
