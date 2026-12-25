# 20. CNAUI on the web, as a page of CNA

Status: accepted (2026-12-25); amends [decision 15](0015-native-windows.md) for pages

## Context

The owner wants CNAUI to run on the web, as CNA does. CNA builds for the browser with Emscripten: its `WEBGL2`
renderer draws with EasyGL into a canvas, SDL3 delivers the events of the page, and a game keeps XNA's blocking
`Game::Run()` because CNA links its executables with Asyncify and waits for `requestAnimationFrame()` inside the frame
(`cna/docs/emscripten-mainloop-game-lifetime.md`). A program linked without Asyncify cannot wait inside a frame.

A standalone CNAUI application runs its own loop: `Application::launch()` asks the toolkit for frames, a stage's
`showAndWait()` runs nested frames, and the toolkit paces them by sleeping. Stages have native windows (decision 15).
CNAUI's default font is put into the library by the assembler (`.incbin`), and `Service` runs its work on a thread of
its own.

## Decision

- **A page is the application's window.** `cnaui_web_application(target)` (`cmake/CnauiCna.cmake`) makes an
  application an `.html` page beside its `.js` and `.wasm` (`cmake/cnaui-web-shell.html`: only the canvas), links
  CNA's Asyncify target through the adapter, applies the browser context that CNA's renderer needs and puts resource
  directories into the browser's file system under the paths that the application uses natively.
- **Waiting gives the browser its turn.** Between frames the toolkit waits with `emscripten_sleep()` instead of
  sleeping the thread: the browser shows the frame and delivers events meanwhile. Nested frames of a dialog suspend
  the same way, so `showAndWait()` keeps JavaFX's blocking form.
- **One canvas, stages inside it.** A page has one canvas, and a further SDL window there would draw into the same
  canvas through a 2D context that takes it from the renderer. The toolkit opens no native window in a page: stages,
  dialogs and popups are shown inside the primary stage, as they are in a game (decision 15's fallback).
- **The fonts are embedded by the compiler.** WebAssembly has no assembler directive that includes a file; the bundled
  DejaVu fonts are put in with `#embed`. FreeType is Emscripten's port.
- **No threads without `-pthread`.** A page built without threads has none to give: `Service::start()` refuses with an
  explanation instead of failing in `std::thread`; a `Service` with an executor of its own works. Threads in a page need
  `-pthread` and a page served with cross-origin isolation; that is not done yet.

## Consequences

- The examples of `examples/` build as pages in `build-web/` (`docs/development/building.md`) and were played in
  headless Chromium with SwiftShader through `tools/run_in_browser.js`: drawing, mouse, US and other keyboard layouts,
  text fields, menus, a modal dialog and its result.
- Keys and characters arriving in one frame, as a browser delivers what is typed fast, made the order of keys and text
  matter; the input pump keeps it now (on every platform).
- A page is drawn at one pixel per CSS pixel: on a screen with more, the browser enlarges it. The primary window has no
  output scale of its own natively either; both wait for that work.
- What depends on the native desktop (file choosers, `HostServices.showDocument`, opening several windows, the system
  tray) is not offered by a page in the same way and has not been tried there.
