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

## Tests

- `cnaui_unit_tests` needs neither CNA nor a display. The `asan` preset runs it with sanitizers.
- `cnaui_render_tests` draws with CNA into an offscreen target and compares pixels, and runs a small game with an embedded user
  interface. `ctest` uses the `SOFTWARE` renderer. To test with OpenGL:

```sh
CNA_GRAPHICS_RENDERER=OPENGLES3 SDL_VIDEODRIVER=x11 xvfb-run -a build/tests/cnaui_render_tests
```

## Examples

The executables are in `build/examples`: `hello-world`, `button-label`, `text-input`, `text-editor`, `menus-sliders`, `panes`, `lists`, `tables`, `charts`, `effects`, `dialogs`, `pickers`, `animation`, `layouts`, `css`, `bindings`, `fxml`, `drag-and-drop`, `blending-gestures`, `sounds`, `stages`, `ported-contacts`, `ported-sketch` and `ported-notes` (JavaFX applications and their ports, see [porting.md](porting.md)), `embedded-game`. CNA chooses the renderer; set
`CNA_GRAPHICS_RENDERER=OPENGLES3` if no window appears.

## Compatibility table

`tools/api_compat.py <directory>` needs a JDK and a directory with the jars `javafx-base`, `javafx-graphics`, `javafx-controls` and
`javafx-fxml` of JavaFX 21, for example from Maven Central. `--missing 'scene.control.*'` lists the missing names of classes.
