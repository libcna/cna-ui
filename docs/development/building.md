# Building and testing

| Option | Default | Meaning |
|---|---|---|
| `CNAUI_BUILD_CNA` | on | build the CNA adapter |
| `CNAUI_BUILD_TESTS` | on at top level | build the tests |
| `CNAUI_BUILD_EXAMPLES` | on at top level | build the examples; needs the adapter |
| `CNAUI_WARNINGS_AS_ERRORS` | off | for CNAUI's own code |
| `CNAUI_SANITIZE` | off | AddressSanitizer and UBSan |
| `CNAUI_CNA_ROOT` | `../cna` | CNA checkout |
| `CNAUI_HARFBUZZ_ROOT` | `~/deps/harfbuzz-10.2.0` | HarfBuzz source |

The first build with the adapter also builds CNA and takes a while.

## A clean machine

`tools/setup_environment.sh` installs the packages (Debian or Ubuntu, as root or with sudo), fetches the HarfBuzz sources
into `~/deps` and clones the sibling repositories `cna`, `sharp-runtime`, `easy-gl` and `meta-gl` next to this one at the
commits CNAUI was last built with; `tools/setup_environment.sh javafx` fetches the OpenJFX 21.0.5 jars for
`tools/javafx-probes` and `tools/api_compat.py`. It leaves alone what is there and names what failed.

```sh
tools/setup_environment.sh
cmake --preset default
tools/build_target.sh build all        # CNAUI_JOBS jobs, 3 unless set; errors only, the whole output in build/b.log
ctest --test-dir build -j3 --timeout 120
```

Without CNA the modules below the adapter and the unit tests build with
`-DCNAUI_BUILD_CNA=OFF -DCNAUI_BUILD_EXAMPLES=OFF`; googletest is then taken from `-DCNAUI_GOOGLETEST_ROOT=<checkout>` or
from an installed package.

## Tests

- `cnaui_unit_tests` needs neither CNA nor a display. The `asan` preset runs it with sanitizers.
- `cnaui_render_tests` draws with CNA into an offscreen target and compares pixels, and runs a small game with an embedded user
  interface. `ctest` uses the `SOFTWARE` renderer. To test with OpenGL:

```sh
CNA_GRAPHICS_RENDERER=OPENGLES3 SDL_VIDEODRIVER=x11 xvfb-run -a build/tests/cnaui_render_tests
```

## Windows

What a stage looks like as a native window, where it is and which window has the keyboard cannot be seen in the tests above.
`tools/run_in_window.sh` runs a program in a private X server, plays a script of user input and takes pictures:

```
printf 'mousemove 400 404\nclick 1\nsleep 1\ntree\nshot\n' | tools/run_in_window.sh build/shots/dialog build/examples/stages
printf 'key Tab\ntype abc\nshot\n' | tools/run_in_window.sh --weston build/shots/typed build/examples/stages
```

The first form has no window manager: windows are where the program puts them, which is right for checking places and sizes, but
nothing hands the keyboard from one window to another. The second form runs the program under Weston, a real window manager, for
everything about focus; there the place of the pointer does not reach the program, so the script has to use the keyboard. With
`--wayland` in place of `--weston` the program is a Wayland client of that Weston, with mouse and keyboard. The comment at the top
of the script lists its commands. Never try such things on the desktop that somebody is working on.

## Examples

The executables are in `build/examples`: `hello-world`, `button-label`, `text-input`, `text-editor`, `menus-sliders`, `panes`, `lists`, `tables`, `charts`, `effects`, `dialogs`, `pickers`, `animation`, `layouts`, `css`, `bindings`, `fxml`, `drag-and-drop`, `blending-gestures`, `sounds`, `stages`, `ported-contacts`, `ported-sketch`, `ported-notes`, `ported-dashboard`, `ported-library` and `ported-settings` (JavaFX applications and their ports, see [porting.md](porting.md)), `embedded-game`. CNA chooses the renderer; set
`CNA_GRAPHICS_RENDERER=OPENGLES3` if no window appears.

## The web

CNAUI builds for the browser with Emscripten, as CNA does (decision 20). With an activated emsdk (`source emsdk_env.sh`) and
the directory `build-web`:

```
emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release -DCNAUI_BUILD_TESTS=OFF -DCNA_GRAPHICS_RENDERER=WEBGL2 \
    -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache
ninja -C build-web -j3 cnaui_example_button-label
```

Each example becomes `build-web/examples/<name>.html` with its `.js`, `.wasm` and `.data`; serve the directory over HTTP
(`python3 -m http.server -d build-web/examples`) and open the page. An application of your own gets the same with
`cnaui_web_application(<target> RESOURCES <directories>)`. FreeType is Emscripten's port, which it builds into its cache when it
is first used; HarfBuzz is compiled from `CNAUI_HARFBUZZ_ROOT` as natively.

`tools/run_in_browser.js` plays a page in headless Chromium, with WebGL 2 from SwiftShader, as `tools/run_in_window.sh` plays a
window; positions are in the canvas:

```
printf 'sleep 4\nclick 56 60\nsleep 0.5\nshot\n' | node tools/run_in_browser.js build-web/shots/buttons build-web/examples/button-label.html
```

In a page the stages are inside the primary stage, a `Service` needs an executor of its own unless the page is built with
`-pthread`, and the page is drawn at one pixel per CSS pixel.

## Compatibility table

`tools/api_compat.py <directory>` needs a JDK and a directory with the jars `javafx-base`, `javafx-graphics`, `javafx-controls` and
`javafx-fxml` of JavaFX 21, for example from Maven Central. `--missing 'scene.control.*'` lists the missing names of classes.
