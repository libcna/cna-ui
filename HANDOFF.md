# Handoff: continuing the work on CNAUI

Written on 2026-12-23 for a session that continues this work on another machine, without the notes and the build
trees of the machine it was done on; brought up to date on 2026-12-27 at the end of the hosted session that worked in
`claude/cnaui-2d-parity`. Everything such a session needs is in this repository; what is not, is named in
the last section. When the state changes, change this file in the same commit.

## 1. The task

CNAUI is a native C++23 implementation of the public API and the concepts of JavaFX, licensed under MIT, drawn and fed
with input by CNA (a C++ implementation of XNA 4.0, the sibling repository `cna`). The owner's goal:

- **Programs written for JavaFX can be ported.** `javafx.x.y.Z` is `cnaui::x::y::Z` in `CNAUI/x/y/Z.hpp`, with the
  same names of classes, methods, enumerators and constants, and as far as it can be found out, the same behaviour.
- **Two ways to use it**: `cnaui::application::Application::launch<MyApplication>(argc, argv)` with
  `start(stage::Stage&)`, which hides a CNA game; and `cnaui::cna::UiComponent::attach(game)` with `setScene(...)`
  inside a game of one's own.
- **An independent implementation.** Nothing is copied or translated from the source of OpenJFX (GPL): not code, not
  `modena.css`, not tests, not comments. Behaviour comes from the public documentation and from watching JavaFX run.
- **The standing order** is to keep working through the brief: compare 2D with JavaFX until the open findings below
  are worked through, then add 3D (section 8).

Read `CONTRIBUTING.md` (binding), `AGENTS.md`, `docs/architecture/overview.md` and the list of decisions in
`docs/decisions/README.md` before changing anything.

## 2. State

- Branch `develop` up to the commit that added this file; the hosted session of 2026-12-23 to 2026-12-27 went on in
  `claude/cnaui-2d-parity` (pushed; the owner merges). `git log --oneline | head -30` tells what the last steps were,
  each commit message says what was measured and adopted.
- `ctest` (build `build/`): 771 tests, all pass, no compiler warnings (the unit tests in `cnaui_unit_tests`, the rest draw
  with CNA's software renderer or run whole programs, `SamplesShowEveryPage` among them; two more are disabled on purpose,
  they print tables for comparing by hand). `ctest --preset asan` (ASan and UBSan, `build-asan/`) last ran after the fixes
  of the owner's code review (3dd81c1, c21fdc8, 510de1c): 707 tests, no sanitizer report; it was not run again after the
  later steps listed in "Last steps" below.
- `samples/` (README there): CNAUI's own samples, one program with a page for each JavaFX class, made to show the API
  that CNAUI has in all its cases. 125 pages; `tools/samples_coverage.py` writes `samples/COVERAGE.md` (all 594
  classes, 3007 of 7115 members used by name). Writing and clicking through them found faults that were measured in
  JavaFX and fixed: labels cut with CLIP, word ellipses, the content of a TitledPane, repeating radial gradients, a menu
  that a click on its title reopened, style sheets as base64 data URIs, the count of ROUND tiles of background and border
  images, the value of a list spinner when its items change, `Binding.unbind` of one dependency, and a list property's
  report of an empty list put in place of an empty one. Go on with the members of the packages that COVERAGE.md lists as least used (charts 17 %, media 27 %, animation
  29 %, javafx.scene 31 %).
- The style sheet properties that JavaFX 21 keeps private in skins are read (Pagination, ColorPicker, ProgressIndicator,
  ProgressBar, TabPane), held as private members of their controls.
- API inventory (`docs/api-compatibility/javafx-compatibility.md`, written by `tools/api_compat.py`): 419 classes
  implemented, 177 partially, 15 unsupported (Preloader and media), 189 left out on purpose; 7118 of 7644 members. Every
  "partially" entry now carries a reason (a C++ difference such as `copyFor` or boxed types); no member is missing by
  name without one.
- Ensemble8 in `cna-ui-samples` is ported but for what CNAUI has not (media, Swing, WebView and HTMLEditor) and the two audio
  charts; each sample was compared with JavaFX 21 by pictures, and what they showed was fixed here.
- The web: the examples build as pages with CNA's `WEBGL2` renderer (decision 20, `docs/development/building.md`) and were
  played in headless Chromium through `tools/run_in_browser.js`.
- Compared with JavaFX by generated tests: 1313 getters of new objects, 2142 setter calls, 1407 styled values, the
  writable members of FXML. Sizes with the same font: 38 of 39 controls have exactly the preferred and the least size
  of JavaFX; of 28 controls that hold something, those that differ are named in `tests/unit/FilledSizeTests.cpp`.
- The examples of the book Learn JavaFX 17 are ported in the private repository `libcna/learn-java-fx-17` (branch
  `claude/learnfx-ports`); its README has a row for each chapter with what was compared and what differs. Chapters 1 to
  25 are done; what they found was fixed here step by step (slider ticks and axes, chart and pie layout, the UI thread,
  window sizes, stroked bounds, empty image views).
- What differs on purpose or is not done is in `docs/api-compatibility/differences.md`. Keep it true.
- An untracked file `glyphs.ppm` lies in the root of the checkout of the hosted session. It is not CNAUI's: it was never
  committed or deleted, and the owner has not yet said what to do with it (keep, delete or ignore). Leave it alone.

### Last steps (hosted session, 2026-12-26 and 27)

Each was measured in JavaFX 21 with a probe in `tools/javafx-probes` (the `-fx.txt` next to it is its log) and pinned by a
test that embeds the log; differences that stay are in `differences.md`.

| Commit | What |
|---|---|
| 3dd81c1, c21fdc8, 510de1c | The owner's code review: no exception out of `Binding::freeze()` in destructors, a property reads again after its binding threw, integer bindings wrap as Java's (no UB), FXML keeps 64-bit integers exact and an expression binding lives with its target, `launch()` without arguments, the doc of `init()` |
| 8b69f5e | Text bounds of `Text` (`TextLayoutLab`); `LOGICAL_VERTICAL_CENTER` is laid out as `LOGICAL` (JavaFX's whole-pixel metrics there are not reproduced) |
| e522a39 .. 71a22ce, 26a10d4 | Samples for the last classes: all 594 are shown |
| 3aded9b | CSS cascade (`CascadeLab`): specificity, order, origins, `!important`, `inherit`, lookups, parent sheets: same |
| e30648a | Pseudo-classes of controls (`PseudoClassLab`): `:fitToWidth/Height`, no orientation on split pane dividers, the cell of the focus model is `:focused` always |
| 0e45982 | Tab traversal (`TraversalLab`): same |
| c5da92f | Arrow keys (`ArrowLab`): toggle buttons of a group move and select like radio buttons; tool bars have JavaFX's own arrow rules |
| 2ccf9ed | Keyboard in a menu bar (`MenuKeysLab`, 77 keys): F10 lights titles, lit title while open, Alt opens without a mark, disabled items are marked, Home/End do nothing |
| 5878625 | `SubScene.userAgentStylesheet` (`SubSceneStyleLab`); styles inside a sub scene now follow changes made inside it |
| a908199 | Nothing of CSS crosses the border of a sub scene (`SubSceneInheritLab`): same |
| a77e915 | Events and Tab at a sub scene (`SubSceneEventLab`): filters and coordinates were the same; a sub scene is now a traversal cycle of its own, as in JavaFX |

## 3. Setting up a new machine

The numbers and the sizes in the tests were measured with GCC 14.2, HarfBuzz 10.2.0 built from source, FreeType of
Debian 13 and the bundled DejaVu Sans. Another HarfBuzz or FreeType can move a text width by a hundredth of a pixel;
if size tests fail on a fresh machine before any change, look there first (`cmake` prints which HarfBuzz it took: an
installed `libharfbuzz-dev` wins over the sources in `~/deps`).

```sh
tools/setup_environment.sh            # packages (root or sudo), HarfBuzz sources, the sibling repositories
tools/setup_environment.sh javafx     # the OpenJFX 21.0.5 jars, for measuring JavaFX
```

The script says at its end what failed and whether GCC 14 has to be named when configuring. `all` ran without a
failure in a hosted session (Ubuntu 24.04, 2026-12-23, see below); its cloning of siblings that are not there at all
has still not run on a clean machine, so read its output.

The build needs four sibling repositories of the same organization next to this one: `../cna`, `../sharp-runtime`,
`../easy-gl`, `../meta-gl`, and of `cna` the submodules `third_party/SDL`, `third_party/SDL_mixer`,
`third_party/draco`, `vendor/googletest`. The script clones them at the commits CNAUI was last built with. In a hosted
session the access to other repositories has to be given when the session is started; if they cannot be had, the
script fetches googletest alone and the modules below the adapter can be built and unit-tested with
`-DCNAUI_BUILD_CNA=OFF -DCNAUI_BUILD_EXAMPLES=OFF -DCNAUI_GOOGLETEST_ROOT=~/deps/googletest`. That covers 497 of the
524 tests and nearly all of the comparison with JavaFX. Siblings that are checked out somewhere else:
`-DCNAUI_CNA_ROOT=<path to cna>`; `cna` itself looks for the other three next to it.

```sh
cmake --preset default                          # CC=gcc-14 CXX=g++-14 in front if the script said so
CNAUI_JOBS=4 tools/build_target.sh build cnaui_unit_tests
build/tests/cnaui_unit_tests
CNAUI_JOBS=4 tools/build_target.sh build all
ctest --test-dir build -j4 --timeout 120
```

The first build compiles SDL, CNA and its runtime as well and takes long (about half an hour with three jobs and no
compiler cache on the machine of origin). Run it in the background and wait for it; do not start a second build in
the same directory. A few translation units need several GB of memory each: when the compiler is killed, build that
target with fewer jobs. `ccache` is used when it is installed (the presets name it as the launcher). In the hosted
session the first build took 23 minutes with four jobs; `ctest` then takes a few seconds.

### In a hosted session

What a hosted session was like on 2026-12-23, when this was first done there:

- The machine: Ubuntu 24.04, 4 processors, 15 GB of memory, no swap, root; GCC 13.3, CMake 3.28, Ninja, OpenJDK 21,
  valgrind and `xvfb-run` installed. `tools/setup_environment.sh all` took half a minute and installed GCC 14.2
  (`CC=gcc-14 CXX=g++-14 cmake --preset default`), the HarfBuzz sources and the jars; nothing failed.
- The five repositories lie side by side (`/home/user/cna-ui`, `/home/user/cna`, ...), so no `-DCNAUI_CNA_ROOT` is
  needed. They are **shallow clones of the default branch `main`**, which in the siblings is an older release than the
  `develop` CNAUI is built with. The step `siblings` now moves such a clone to the commit named in the script (when it
  has no local changes) and leaves a newer one alone; before that change it left them on `main`.
- The JVM of a hosted session finds `JAVA_TOOL_OPTIONS` and `_JAVA_OPTIONS` set and writes "Picked up ..." to the
  standard output; `tools/javafx-probes/run.sh` and `jshot.sh` give those options on the command line instead, so
  the logs of the probes stay clean.
- JavaFX's default font (`System`, 13) is DejaVu Sans there. On the machine of origin it was another font: what
  JavaFX measures with its default font rather than with the font of the scene (the popup of a `ChoiceBox`) came out
  2 pixels narrower there. Every probe log of this repository was written on the machine of origin, except those of
  the hosted session; `sizes2-fx.txt` was measured again there, as the width of a fitted column of a table and the
  numbers of a slider follow the default font.
- A command may run for ten minutes at most: start builds and `ctest` in the background and wait for them.
- Work is handed back by pushing to a branch of `cna-ui`; the owner names it (this session: `claude/cnaui-2d-parity`).
- This file and `AGENTS.md` are read from the checkout; nothing else of the earlier sessions is there.

A first message for such a session:

> Read HANDOFF.md and AGENTS.md. Run tools/setup_environment.sh all, configure, build everything and run ctest;
> tell me what did not work on this machine and repair the script. Then go on with section 7 of HANDOFF.md, one
> tested commit per step, and keep HANDOFF.md current.

### What is different from the machine of origin

- There, a file of rules above this repository limits builds to protect a shared disk: one shared `ccache`, a closed
  list of build directories, never more than three jobs, no builds under `/tmp`. Those rules are about that machine.
  What still holds everywhere: use `build/` (with CNA), `build-asan/` (without CNA, sanitizers) and `build-web/`
  (Emscripten, allowed by the owner on 2026-12-25), do not create others, and do not delete a build tree without need. The number of jobs is what the machine at hand can carry.
- The helpers `build-asan/b.sh` and `build/shot.sh` named in old notes are `tools/build_target.sh` and
  `tools/shot.sh` here.
- The probes lived in `~/deps/cnaui-javafx-probes`; they are in `tools/javafx-probes` now, with a `README.md`.
- Paths under `/rv` and `/media` in old notes or commit messages do not exist elsewhere.

## 4. Agreements with the owner

These were decided by the owner and are not to be asked again.

- **Commits**: on `develop`, one commit per step that was built and tested, no attribution trailer, never to `main`.
  On the machine of origin the owner alone pushes. A hosted session can hand its work back only by pushing: push
  to the branch the session was given, not to `develop` or `main`, unless the owner says otherwise.
- **Sibling repositories are read-only.** A gap in CNA is described in `docs/architecture/cna-integration.md` and
  worked around inside `modules/cna-adapter` through CNA's public API only.
- **No source of OpenJFX**, see above. The jars are used to list names (`javap`, `tools/api_compat.py`) and to run
  programs, nothing else. The book "Learn JavaFX 17" and the public API documentation may be used for behaviour, not
  copied.
- **Names are those of JavaFX**, exactly. When C++ forces a difference: `differences.md`, a rule in
  `tools/api_compat_rules.txt`, and `tools/api_compat.py` again.
- **No class or method that does nothing.** No claim of success for what was not built and tested.
- The documents of this project say nothing about policies on the use of AI.
- Bundled third-party files (DejaVu Sans, `stb_image.h`) are approved and recorded in `THIRD_PARTY_NOTICES.md`; a
  new dependency needs a decision record.
- The owner writes Czech and is answered in Czech; code, comments, commit messages and documents are English.
- When the owner is away: do not wait for answers. Decide, write the decision down (`docs/decisions` for a
  lasting one, `differences.md` for a difference to JavaFX), go on.
- Windows and GPU programs are never tried on a desktop somebody works on: `xvfb-run -a`, `tools/shot.sh`,
  `tools/run_in_window.sh`.
- `ctest` runs the tests of native windows on SDL's dummy driver; after a change in `modules/cna-adapter`, run them on
  a real X server too, which is where the window system can take the keyboard away:
  `xvfb-run -a env CNA_GRAPHICS_RENDERER=OPENGLES3 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy
  build/tests/cnaui_render_tests --gtest_filter='NativeStageWindows.*:SystemClipboard.*'`. The test of the clipboard
  exchanges data with xclip and ImageMagick there (`apt-get install xclip imagemagick`); without them it says so.
- The order of work: 2D parity first, 3D after it (owner, 2026-12-23).
- Sample applications of others ported to CNAUI are standalone programs in their own repository,
  `libcna/cna-ui-samples` (next to this one, it builds CNAUI from `../cna-ui`), not part of CNAUI (owner, 2026-12-23).
  Only permissive licenses, the original next to the port. Ensemble8, whose samples lie in `openjdk/jfx` under the BSD
  license, is ported there on the owner's decision (2026-12-23), from a checkout of `apps/samples/Ensemble8` alone; for
  CNAUI itself the rule "no source of OpenJFX" stays. A gap that a port shows is closed here, measured in JavaFX and
  tested as any other step.

## 5. How a step is done

1. **Ask JavaFX.** Write or extend a probe in `tools/javafx-probes` that prints what happens for a fixed script, and
   run it (`tools/javafx-probes/README.md`). Use the same font as CNAUI, or sizes cannot be compared.
2. **Write the test** with the same script against CNAUI; the expected text is the log of the probe, embedded as a
   raw string or stored in `tests/data`. What differs on purpose goes into the `known` list of the test with a
   comment that says why.
3. **Change CNAUI** until the test passes. Prefer the rule behind the numbers to the numbers: measure with several
   fonts and contents until one rule explains all of them (see `TextLayout::controlLine()` for an example).
4. **Build and test**: the unit tests first, then everything and `ctest` before the commit. After a change of how
   something is drawn, look at a picture (`echo shot | tools/shot.sh <example> <prefix>`).
5. **Write it down**: `docs/api-compatibility/differences.md`; after a change of public headers
   `python3 tools/api_compat.py ~/deps/openjfx-21.0.5`; this file when the state or the open list changes.
6. **Commit** with a message that says what JavaFX does and what was changed.

Tools worth knowing:

| Command | What it does |
|---|---|
| `tools/build_target.sh build cnaui_unit_tests` | builds one target, prints errors only; `CNAUI_JOBS` jobs |
| `build/tests/cnaui_unit_tests --gtest_filter='PublicSkins.*'` | some unit tests |
| `build/tests/cnaui_unit_tests --gtest_also_run_disabled_tests --gtest_filter='*PrintDefaultSizes'` | our sizes in the form of `tools/javafx-probes/sizes-fx.txt`, to compare line by line; `*PrintStructure` does the same for the parts of controls |
| `python3 tools/gen_defaults_test.py` | writes `tests/unit/Getters*Tests.cpp` and `Styled*Tests.cpp` from `tests/data/javafx-defaults.txt` and `javafx-styled.txt` |
| `python3 tools/gen_setters_test.py` | writes `tests/unit/Setters*Tests.cpp` from `tests/data/javafx-setters.txt` |
| `tests/support/GettersKnown.cpp`, `SettersKnown.cpp`, `StyledKnown.cpp` | the differences those generated tests accept, each with its reason; `*` as the class means every class |
| `python3 tools/api_compat.py ~/deps/openjfx-21.0.5 [--missing 'scene.control.*']` | the inventory of names |
| `echo shot \| tools/shot.sh pickers /some/prefix` | a picture of an example in a private X server |
| `tools/run_in_window.sh` | several windows, a window manager, Wayland (its head comment lists the commands) |
| `valgrind -q build/tests/cnaui_unit_tests --gtest_filter=...` | when a test aborts or the next one crashes |
| `tools/check_headers.sh build [headers]` | compiles every public header alone (15 minutes), or only those named (seconds); the named ones after a change, all of them every few commits |

Conventions of the code that are not obvious: properties are declared with `CNAUI_PROPERTY`,
`CNAUI_BOOL_PROPERTY`, `CNAUI_READ_ONLY_PROPERTY`; styleable ones are `css::StyleableProperty<T>(owner, bean, name,
cssName, initial, onChange)` and enumerations read from CSS need `CNAUI_STYLE_ENUM`; a number is written as Java
writes it with `detail::javaText(double)`; types that FXML can build are described in `reflect::TypeRegistry`
(`P(name)`, `L(name, Name)`, `CNAUI_DESCRIBE_P/L`); internals are in `cnaui::detail`; only `modules/cna-adapter`
includes CNA headers. The default style sheet is CNAUI's own (`modules/controls/src/Styles.cpp`).

## 6. Rules found by measuring

They are in `docs/api-compatibility/differences.md` and in the tests. The ones that are easy to break:

- Lengths in `em` and `ex` are rounded to tenths of a pixel, font sizes too; other units are exact.
- Insets: `Region`, `Pane`, `StackPane`, `BorderPane`, `FlowPane` count them as given in their sizes; `HBox`, `VBox`,
  `GridPane`, `AnchorPane`, `TilePane` and the skins of controls count them in whole pixels. With `snapToPixel` off
  nothing is rounded but the lines of text; the circle of a radio button is such a region.
- Text has no kerning and no ligatures; a width is the sum of the advances.
- The line of a control (`TextLayout::controlLine(font)`): with `whole(x) = floor(x + 0.75)`, a line is
  `whole(capital height) + 2 * whole(descent)` high, its baseline is at `whole(capital height) + whole(descent)`, and
  lines are `whole(line gap)` apart. A text area counts its rows with the unrounded line height.
- The padding of a label is rounded up and not counted when the label shows nothing.
- `-fx-cell-size`: 24, the default, means "as high as the content"; a list cell is the greater of both otherwise.
- A row of a menu: the padding of the row in whole pixels, then columns that all rows share, each as wide as its widest
  part rounded up (mark, graphic, text, accelerator or arrow); the accelerator and the arrow stand at the right edge.
- Setting a property compares with `==` (`detail::settingChangesNothing`), change listeners and collections compare as
  Java's `equals()` (`detail::valuesEqual`): NaN set again invalidates again but is no change, 0.0 and -0.0 differ.
- A scene refuses a root as JavaFX does but keeps its old one (JavaFX keeps the refused one); a node is in the scene of
  its parent, even when it is still named as root by another scene.
- A window counts as showing from `WINDOW_SHOWING`; windows owned by a hidden window hide. A node is in one place
  only (child, root or clip). The scene knows the new focus owner before the listeners hear of it.

## 7. Open in 2D

Areas already compared with JavaFX by a probe and a test, so that a new session does not measure them again: sizes of
all controls, getters, setters and styled values (generated tests), text editing and its keys, sliders and scroll bars,
tab, menu, list, tree and table behaviour, sorting, focus and disabled states, bindings and collections, animations and
their states, charts and axes, CSS (cascade, pseudo-classes, lookups, URLs, gradients), Tab, arrows and the menu bar
keyboard, mnemonics, text bounds, sub scenes (styles, events, traversal), 3D. `ls tools/javafx-probes/*Lab.java` lists
the probes. Not yet compared, as candidates for the next steps: keyboard of `ContextMenu` shown by a node (assumed the same
as a menu of a bar), arrow keys inside a sub scene (assumed to stay in it, not measured), drag and drop between nodes and
from outside, windows (owner, modality, positions, events), `Dialog` and `Alert` layouts, `HTMLEditor`-free text such as
`TextFlow` with mixed fonts, the members of charts, media and animation that the samples do not use yet.

Sizes, each named with its numbers in `tests/unit/PublicSkinTests.cpp` (`different`) and `FilledSizeTests.cpp`
(`known`); ours first, JavaFX second, font DejaVu Sans 13:

- `TextLayout::lineHeight()` is still used in places where JavaFX uses the line of a control; find them with grep
  and measure each before changing it.

Behaviour and structure:

- Style classes of parts that differ from JavaFX (`StructureLab.java`, the disabled test
  `PublicSkins.DISABLED_PrintStructure`): the text of a text input is a node `content`, not `text`; lists, trees and
  tables hold their cells without JavaFX's `virtual-flow > clipped-container > sheet`.
- All CSS properties of JavaFX 21's nodes and skins are read but `-fx-skin`, `-fx-use-system-menu-bar` and the third
  dimension (differences.md). The tab headers grow and shrink steadily in 150 ms as in JavaFX
  (`TabGrowLab`, frame by frame).
- A `Text` in a `TextFlow` keeps its place at the corner of the flow; JavaFX moves it to its first run
  (differences.md). Moving it needs the part of the flow to be drawn from that place.
- `Region::contains()` asks only for its own box, JavaFX also for children outside it; changing it changes picking.
- An axis without a chart tells side `BOTTOM` where JavaFX tells null.
- Native Wayland: an undecorated stage cannot be moved by a title bar of the application; leaving full screen puts
  the window at 0, 32; a stage as large as the visual bounds reaches below the screen at first. A size asked twice
  leaves stage and scene larger than the window when the window manager gave less.
- Left as they are on purpose (in `differences.md`): where the focused row of a tree goes when items change later, a
  cell edited with a combo box, `BLOCK_DECREMENT` of a scroll bar.
- Not there at all: `MediaView` and video, `Preloader`, printing, `WebView`. 3D is there (decisions 18 and 19).
- Inconsistent JavaFX states that are recorded but not copied: the cell marked by a focus model makes its control
  `:focus-within` in JavaFX; F10 and Down marked the first item of a menu only the first time.
- `AudioSpectrumListener` of `MediaPlayer` is there, made from CNA's last 256 samples (`SpectrumLab`); Ensemble8's audio
  charts could use it, but they stream an MP4 from the network, which CNA does not play.

The web (decision 20):

- A page is drawn at one pixel per CSS pixel; on a screen with more the browser enlarges it. The primary window has no
  output scale natively either (`CnaToolkit` resizes its host with scale 1); both want the back buffer in pixels and the
  scene in CSS pixels.
- Threads: a page built with `-pthread` and served with cross-origin isolation would give `Service` its threads.
- Not tried in a page: file choosers, `HostServices.showDocument`, the clipboard with other programs, sound, drag and
  drop of files from the desktop, the Ensemble8 browser of `cna-ui-samples`.

## 8. Then 3D

Decided by the owner after the 2D list, and asked for in full on 2026-12-24 together with chapter 16 of Learn JavaFX
17. How it is drawn: [decision 18](docs/decisions/0018-3d-through-cna.md), on the GPU through CNA's `BasicEffect` (decision 17,
on the CPU, was replaced the same day). The order of the steps:

1. z coordinates of nodes and depth in bounds and transforms (`translateZ`, `Rotate` about an axis, `Point3D`).
   Done: 3D transforms and bounds (`3a1cc5b`), nodes with z (`a819fc7`), cameras, depth buffer and `SubScene` (`fb03fbe`),
   drawing through the camera on the CPU and on the device (views in `DrawList`, `SpaceRenderer`, `AlphaTestEffect` in
   `CnaRenderer`; verified on CNA's SOFTWARE renderer and on OPENGLES3 under xvfb with Mesa), 3D shapes with JavaFX's
   light without lights, computed per vertex (step 3), lights and the specular and self-illumination maps (step 4),
   `Node.depthTest`, `RotateTransition.axis` and cameras outside the graph (step 5a); the nine programs of chapter 16 of
   Learn JavaFX 17 run in learn-java-fx-17; picking along rays as JavaFX's (step 5b). Open: light of shapes scaled
   unevenly, coordinates of events inside a sub-scene drawn through its camera (see differences.md), and hard edges of flat
   nodes in space without antialiasing: the smoothed edge of a plane's picture writes depth and leaves a seam a pixel wide
   over what lies behind (`DepthSeamLab`); it needs pictures painted without smoothing, which the rasterizer cannot yet do.
2. Cameras (`ParallelCamera`, `PerspectiveCamera`) and `SubScene` with a depth buffer; `SceneAntialiasing`; 3D batches in the
   `DrawList`, drawn by CNA's renderer and by CNAUI's software renderer.
3. `Shape3D`: `Box`, `Sphere`, `Cylinder`, `MeshView` with `TriangleMesh`; `CullFace`, `DrawMode`.
4. `PhongMaterial` and the lights (`AmbientLight`, `PointLight`, `DirectionalLight`, `SpotLight`).
5. Picking in 3D (`PickResult` with the point, the face and the texture coordinates).

After an audit (2026-12-25), done and pushed: 3D views drawn into a render target of their own, so that the game's depth
buffer stays (`acae78f`); parents' backgrounds and picking in their plane, picking between the clipping planes and
`isOverNode()` picking as the scene does (`4c8bad5`); highlight passes gathered per shape (`a17754d`); light per pixel on
the GPU with CNAUI's GLSL `ShaderEffect` where CNA's device executes GLSL, meshes uploaded once with equal corners shared
([decision 19](docs/decisions/0019-light-on-the-device.md), `d7dde66`): `examples/many-shapes` and
`tools/javafx-probes/ManyShapesBench.java` draw the same scene, on Mesa's llvmpipe CNAUI 20.5 / 6.0 and JavaFX 20.7 / 5.7
frames per second with 400 / 1600 lit shapes; `SceneAntialiasing.BALANCED` and 3D types in FXML (`550dc43`); the bump map
as measured (`BumpLab`); equal shapes share their geometry and are drawn as instances of one draw, with the device's
state kept between mesh draws (`8ca7666`): `many-shapes 6000 8 boxes` draws 6000 small lit boxes at 41 frames per
second, JavaFX at 18 (before, CNAUI 9). Open: shaders for the other dialects of CNA (WGSL, HLSL, SPIR-V), so far only
GLSL; lines of `DrawMode.LINE` and 3D inside layers stay on the processor; equal shapes of different sizes (a box of 8
and one of 9) are different meshes, where a unit mesh scaled per instance would draw them together.

What is known and what is not: CNA's public API has vertex and index buffers, `BasicEffect`, depth and rasterizer
states and `RenderTarget2D`. `BasicEffect` has ambient light and three directional lights only, so point and spot
lights and specular or bump maps need an approximation or a shader of their own, and whether CNA offers shaders in
its public API was not checked. The software pipeline of JavaFX, which the probes use, cannot draw 3D: numbers
(bounds, picking, transforms) can be compared, pictures only if the OpenGL pipeline of JavaFX runs in the private X
server, which was not tried. Since tried: JavaFX's ES2 pipeline runs on Mesa in the private X server with
`-Dprism.order=es2 -Dprism.forceGPU=true` (`PRISM=es2` for learnfx's `tools/fxjava.sh`), so pictures of JavaFX 3D
can be compared.

## 9. Traps

- **Listeners in tests outlive the test.** The scene of a `UiTest` is torn down after the body and after the members
  of the fixture; it still changes things then. A listener that writes into a member or a local writes into freed
  memory, and the *next* test crashes. Keep what listeners write in a `std::shared_ptr<std::string>` captured by
  value and unsubscribe in `TearDown()` before `UiTest::TearDown()`.
- **Headers that everything includes** (`Node.hpp`, `Control.hpp`, the headers of `base` and `graphics`) rebuild
  nearly everything. Collect such changes into one step and prefer the `.cpp`.
- **Edit scripts that stop halfway** leave half an edit. After a scripted edit, check that every replacement was
  applied before building.
- **The generated setter tests give NaN, infinities and negative numbers to every setter.** A crash there is a
  handler that sets its own property again.
- **A probe with the system font** measures another font. Rules found that way were wrong twice. JavaFX's own default
  font (`System`) differs between machines too, and some sizes follow it whatever the scene says: the popup of a
  `ChoiceBox` is measured with it (72 on the machine of origin, 74 where it is DejaVu Sans). Print `Font.getDefault()`
  and the width of a text with it when a size does not follow the font of the scene.
- **Templates in headers that many tests include** (`ChoiceBox.hpp`, `ComboBox.hpp`) need much memory; with four jobs
  on 15 GB a compiler was killed. Build `cnaui_unit_tests` with two jobs after such a change.
- **A stale test binary**: when a build ends with an error, the old binary is still there and still passes.
- Do not edit sources while a build of the same tree runs in the background.

## 10. What is not in this repository

- The notes of the sessions that did the work so far (their content is in sections 4, 7, 8 and 9).
- Build trees and the compiler cache.
- A second working tree `cna-ui-native-stages` on the machine of origin; its work is merged, it is not needed.
- The JavaFX jars, the HarfBuzz sources and the sibling repositories: `tools/setup_environment.sh` fetches them.
- The raw logs `defaults-fx.txt` and `setters-fx.txt` of the probes: `tests/data/javafx-defaults.txt` is the first
  without the warnings of JavaFX, `tools/javafx-probes/setters-clean.txt` the second without them. How
  `tests/data/javafx-styled.txt` was reduced from `styled-fx.txt` is not recorded; when `StyledLab` is run again,
  compare its output with `styled-fx.txt` first and carry only the changes over.
