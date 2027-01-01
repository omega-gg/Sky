# Unit tests for the Sky QML

## Context
The C++ of Sky has its tests (`doc/plan/unit-test.md`), its QML has none. A mistake only shows up
later, in MotionBox, MotionMonkey or Sky-runtime. A quick try already found one:
`SkyComponents/ButtonExtraFull.qml` doesn't load, and `ButtonWideExtraFull.qml` with it.
Sky-runtime ships both, so a script that uses them fails.

We add a `SkQml` module to the existing tests, that:
- loads every component and fails when one is broken;
- tests the functions, signals and events of the components with real logic;
- measures the heavy components, and fails when one gets slower;
- counts the functions that the tests call, so the coverage never goes down.

**Size:** 281 files and 40,000 lines. They make two sets that never mix, 32 files have the same
name in both.

| Set | Folders | Files | Used by |
|---|---|---|---|
| Components | SkyBase, SkyComponents, SkyPresentation | 215 | MotionBox, Sky-runtime |
| Touch | SkyBase, SkyTouch | 106 | MotionMonkey, HelloSky |

Rules: efficient, minimal, clean and simple; faithful to the codebase; 99 columns.

## Decisions
- **In Sky, not in Sky-runtime.** The commit that breaks a component fails, and Sky-runtime
  doesn't have `SkyTouch`. Whole scripts run with `sky --cli` are a later plan, in Sky-runtime.
- **Same tools.** C++ and Qt Test, with `all.sh`, `benchmark.tsv`, `coverage.tsv` and the three
  platforms of the CI. No new dependency.
- **Logic first.** About 45 components have real logic, we test these. The ones that only set
  colors, sizes and aliases are loaded, nothing more.
- **Public interface only.** We call the functions, set the properties and send real mouse and
  keyboard events. We never change the Sky QML for a test.
- **No waiting.** `st.animate = false` turns the animations off. The module stays under 10 seconds.
- **Qt 6 on the CI**, like the other modules.

## How it works
1. **Preparing the QML.** The Sky QML needs the `deployer` tool, which sets the imports and applies
   the `//#` blocks. `build.sh` already builds it in `bin`. `all.sh` runs it once per set, into
   `build/test/qml/components` and `build/test/qml/touch`, with `DESKTOP` for Components and
   `MOBILE` for Touch. Only three files depend on the platform, so it's the same QML everywhere.
2. **A real context.** Each set has a small `Main.qml`: a `SkyWindow` with its style. The
   components are created in its context, so they find `st`, `window` and `sk` as they do in an
   application.
3. **The types.** The applications register the C++ types, Sky doesn't. The test registers the
   ones that the QML uses, about 35 of the 70 in `ControllerCore.cpp` of Sky-runtime. The loading
   test fails when one is missing.

A test looks like this. `run` evaluates a line of QML on the component, with a `QQmlExpression`:
```cpp
void TestBaseLineEdit::select()
{
    run("text = 'Hello world'; selectAll()");

    QCOMPARE(run("selectedText").toString(), QString("Hello world"));
}
```
- Signals use `QSignalSpy`. The mouse and the keyboard use `mouseMove`, `mouseClick` and `keyClick`
  of `WView`, as `TestDeclarativeMouseArea` does.
- Handlers like `onKeyPressed(event)` are redefined in a few lines of QML inside the test.
- A behavior test fails on any QML warning, with `QTest::failOnWarning`. The loading test only
  fails on errors: many components warn when they are alone, without their parent.

## Performance
- `QBENCHMARK` and callgrind count the instructions, with the same limit of +10%.
- **What we measure:**
  - creating and deleting the heavy components: `BaseWall`, `WallVideo`, `TabsBrowser`,
    `StyleComponents` and `StyleTouch`;
  - scrolling a list of 1000 items;
  - loading a whole set, which is part of the startup time of an application.
- **Stable counts:** `QV4_FORCE_INTERPRETER=1` turns off the QML compiler that works while the
  application runs, and `QML_DISABLE_DISK_CACHE=1` its cache on the disk.
- **A benchmark protects nothing until its reference is in `benchmark.tsv`**, it's only listed as
  `NEW`. Today only `TestYamlReader` has one. We add the missing ones with the new ones, from one
  CI log.
- We don't measure frames per second: the CI has no screen. That stays in `test/pacing` of
  Sky-runtime.

## Coverage
`gcovr` can't read QML. For the coverage run only, an `awk` script of a few lines in `all.sh` adds
one call at the start of each function of the prepared copy, about 580 functions. The test writes
the names it has seen, and `all.sh` compares the % of each set with the minimum in `coverage.tsv`,
then prints the functions that nobody called. Signal handlers and bindings aren't counted.

## Files
In `Sky/test/`:
- **`SkQml/SkQml.pro`**: the module, added to `test.pro`.
- **`SkQml/TestQml.h`** and **`TestQml.cpp`**: the base of every class, with the types, `load` and
  `run`.
- **`SkQml/components/Main.qml`** and **`SkQml/touch/Main.qml`**: the window of each set.
- **`SkQml/TestLoad.cpp`**: one row per component, from the files in the folder, so that a new
  component is tested without changing anything.
- **`SkQml/Test*.cpp`**: one file per component, named like it.
- **`all.sh`**: prepares the QML, then the coverage and the two variables above.
- **`coverage.tsv`**, **`benchmark.tsv`**: the new rows.

Nothing changes in `build.sh` and `build.yml`.

## Steps
Each step is left uncommitted for a review, then is its own commit.
1. **The whole chain.** The module, the loading test for both sets, and `TestBaseLineEdit` with its
   functions, signals and keyboard.
2. **Coverage and performance.** The function count, the benchmarks and all the references.
3. **SkyBase:** `Style`, `BaseButton`, `SkyWindow`, `AreaContextual`, `BasePanelContextual`,
   `FlickablePages`, `ItemSlide`, `ItemWipe`, `CodeInput`, `BasePlayerBrowser`, `BaseConsole`.
4. **SkyComponents, scrolling and buttons:** `ScrollArea`, `SkyScrollBar`, `ScrollerVertical`,
   the lists, `ButtonCheck`, `BaseButtonPiano`, `BaseToolTip`, `ListContextual`,
   `ContextualItemConfirm`, `SliderStream`.
5. **SkyComponents, tabs and walls:** `BaseTabs`, `TabsBrowser`, `BaseWall`, `WallVideo`,
   `WallBookmarkTrack`, `ItemGrid`, `ItemList`, with playlists made in the test.
6. **SkyTouch and SkyPresentation:** `StyleTouch`, `ButtonSlide`, `SliderStream`, the playlists,
   `Slides`, `SlidePlayer`, `SlideParagraph`.

We raise the minimums of `coverage.tsv` at the end of each step.

## Bugs found on the way
Same rule as for the C++: we only fix a bug that an application really hits, with the smallest
change, in its own commit, and I ask first. The others get a `QEXPECT_FAIL` and a FIXME.

`ButtonExtraFull` is the first one. Three of its names come from other buttons: `ButtonPush`,
`buttonText` and `isSourceDefault`. None of our applications or scripts use it, but Sky-runtime
offers it to everyone. So we fix these names in step 1, as its own commit.

## Verification
- **Step 1, on Windows:** `sh build.sh win64 test` passes. Then I break a component on purpose, in
  the prepared copy, and check that the loading test fails.
- **Each component:** I break one line of its logic in the prepared copy, and check that its test
  fails. A test that can't fail is removed.
- **A real regression:** `c598b6be` fixed the order of `value` and the range in `ScrollArea`.
  Without this fix, `TestScrollArea` has to fail.
- **Step 2, on the CI:** two runs of the same commit give the same counts within 1%, and a slower
  component fails.
- **On the way:** one class at a time with `SK_TEST`, and the CI for the three platforms. I ask
  before each commit and each push.

## Risks
- **The counts can move** with threads and timers. A benchmark that isn't stable within 1% is
  removed, a random failure is worse than no measure.
- **`deployer` on Linux and macOS** has to find the Qt libraries from `all.sh`. To confirm in
  step 1.
- **No GPU:** with the software renderer, shaders and blurry text can't be tested.
- **Popups and focus** can differ with the offscreen platform. What doesn't work there stays for
  Sky-runtime.
