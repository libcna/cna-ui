# Architecture

## Modules

| Target | Directory | Content | Depends on |
|---|---|---|---|
| `cnaui::base` | `modules/base` | properties, bindings, observable collections, events, utilities | – |
| `cnaui::graphics` | `modules/graphics` | geometry, paint, text, CSS, scene graph, input, layout, shapes, windows, painter | base, FreeType, HarfBuzz |
| `cnaui::controls` | `modules/controls` | controls, skins, default style sheet | graphics |
| `cnaui::application` | `modules/application` | `Application`, `Platform`, application life cycle | graphics |
| `cnaui::cna` | `modules/cna-adapter` | the only code that knows CNA: renderer, input, window, `UiComponent` | application, CNA |
| `cnaui::media` | `modules/media` | `AudioClip`, `Media` and `MediaPlayer` for sound, on top of an output that another module brings | graphics |
| `cnaui::cna_media` | `modules/cna-adapter` | the sound of CNA for `cnaui::media` | media, CNA |
| `cnaui::fxml` | `modules/fxml` | `FXMLLoader`, resource bundles, descriptions of classes (`cnaui::reflect`) | controls |
| `cnaui::cnaui` | – | all of the above | |

Everything above the adapter is independent of CNA and is tested without it.

## The two ways to run

**Standalone.** `Application::launch<T>()` asks `detail::createToolkit()` for a toolkit. The function is declared in the
application module and defined in the adapter, so the linker makes the connection; tests define their own. The CNA toolkit
creates a hidden `Game` with a window and runs it frame by frame.

**Embedded.** `cna::UiComponent` is a `DrawableGameComponent` of an existing game. It creates no window, device or loop.

Both hold a `detail::UiHost`. The host is one native window's worth of user interface: it owns the order of the stages and popups
shown there, routes input to them and collects what they draw.

## One frame

1. Input is translated and handed to the `UiHost`, which finds the window, node and focus owner and fires events.
2. `UiThread::pump()` runs actions given to `Platform::runLater()` and timers.
3. `UiHost::pulse()` applies CSS to changed nodes and lays out changed parents.
4. If anything changed, the scenes paint themselves through a `detail::Painter` into a `DrawList`; otherwise the last list is used.
5. The adapter draws the list with CNA.

A standalone application skips the drawing altogether when nothing changed.

## Plan

| Phase | Content | State |
|---|---|---|
| 0 | audit, documentation | done |
| 1 | standalone and embedded application, stage, scene, button, text, mouse | done |
| 2 | properties, bindings, collections, events | done, with tasks and services |
| 3 | scene graph, layout | done |
| 4 | shapes, text, images, canvas | done; limits in [rendering.md](rendering.md) |
| 5 | CSS | done; limits in [differences.md](../api-compatibility/differences.md) |
| 6 | controls | labels, buttons, text input, scrolling, menus, tooltips, sliders, progress, tabs, split and titled panes, tool bars, lists, combo and choice boxes, spinners, trees, tables, tree tables, dialogs, date and colour pickers, pagination, charts |
| 7 | animation | time lines, key frames, interpolators, all transitions, timers |
| 8 | FXML | done, without scripts; limits in [differences.md](../api-compatibility/differences.md) |
| 9 | evaluation of media and web | done, see [decision 12](../decisions/0012-media-and-web.md); nothing is implemented |

## Risks

- CNA is in long-term maintenance: gaps there stay, so CNAUI has to live with one native window.
- Text measurements differ from JavaFX because fonts and rasterizers differ. Layouts must not rely on exact pixels.
- Repainting a whole scene is simple but costs time in very large scenes. The draw list is the place to add caching.
