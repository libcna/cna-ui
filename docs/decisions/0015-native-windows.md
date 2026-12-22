# 15. Stages have native windows in a standalone application

Status: accepted

## Context

JavaFX applications place their stages on the desktop: an undecorated window with a title bar of its own that the user drags, a dialog
that is larger than the window it belongs to, a window in the middle of the monitor. Until now only the primary stage was a native window.
Every other stage was drawn inside it and cut off at its edge, places of stages were places inside that window, and
`initStyle(UNDECORATED)` did nothing for the primary stage.

A CNA `Game` has one window. Its loop takes the events of every window for its own: the close button of any window ends the game, and a
window that gets the focus makes the game active. The graphics device draws into the window of the game only. CNA's *platform*, however,
which a game hands out through `Game::GetPlatformEXT()` and takes through its constructor, can create windows, tell their bounds and
their focus, show pixels from memory in a window (`IPlatformSurfacePresenter`), and it reports every event with the window that it
belongs to. What it cannot do is move a window after it was created, raise one, or make one belong to another.

## Decision

- **One host per native window.** A stage other than the primary one asks the platform of its owner for a native window
  (`HostPlatform::openWindow()`), and gets a `UiHost` of its own. Popups, menus and tooltips of that stage belong to that host. Where
  the platform has no further windows, as for a scene embedded in a game or in the tests, the stage is drawn inside the window as before.
- **The game hears nothing of the other windows.** The hidden game is constructed with a `PlatformProxy`, which passes everything on
  to CNA's platform but keeps the window events of the application's own windows to itself. Keys, text and the mouse stay with CNA's
  input state, which is one for all windows; the adapter sends them to the host of the window that has the keyboard or is under the
  pointer.
- **The other windows are drawn by the processor.** Their draw lists go through `drawSoftware()`, which exists for snapshots, and the
  pixels through CNA's surface presenter. A window is drawn again only when its scene has changed.
- **Popups that reach beyond their window get a window, too.** A popup stays a window of the host of its stage, which lays it out,
  paints it and gets its input. When it reaches beyond the native window, the host paints it once more for itself
  (`UiHost::overhangs()`), and the adapter shows that picture in a window that belongs to the native one and takes no keyboard focus
  (`PopupWindows`). A popup inside its window costs nothing.
- **Screen coordinates are those of the desktop.** The place of a stage with a native window is the place of the content of that window
  on the desktop. Places of popups and of stages inside a window, `localToScreen()` and the screen coordinates of events count from the
  same corner, so that a title bar of the application can move its window with `stage.setX(event.getScreenX() + offset)`. When a native
  window moves, the windows inside it move with it. `Screen` is the monitor.
- **What CNA's windows cannot do is asked of SDL.** While CNA's platform is SDL3, `NativeWindows.cpp` calls `SDL_SetWindowPosition`,
  `SDL_RaiseWindow`, `SDL_SetWindowParent`, `SDL_SetWindowModal`, `SDL_SetWindowAlwaysOnTop`, `SDL_SetWindowOpacity`, `SDL_SetWindowIcon`
  and the two functions for the least and the largest size, for windows that CNA has created. The windows of popups are made with
  `SDL_CreatePopupWindow` and then handed to CNA with `IPlatform::AdoptWindow()`, because CNA cannot create a window of that kind. It finds these functions in the
  running program, where CNA has loaded the library, so that CNAUI and its applications are built and linked without SDL; no events are
  read from it. Without SDL a stage is still placed where it is created, but cannot be moved afterwards.
- **X11 is preferred on Linux.** Wayland neither tells nor takes places of windows, so that none of the above could work there. Unless
  the user has set `SDL_VIDEO_DRIVER` or `SDL_VIDEODRIVER`, a standalone application asks for X11 first, which on a Wayland desktop means
  XWayland. JavaFX itself goes through X11 on Linux.

## Consequences

- A dialog may be larger than its owner and anywhere on the desktop; `UNDECORATED` and `TRANSPARENT` stages have no frame of the window
  system, the primary stage included.
- A modal stage keeps input from the other native windows of the application; a click on one of them brings the modal stage to the front.
- The application ends when its last stage with a native window is closed, as in JavaFX. Hiding the primary stage while another stage is
  open hides its native window.
- Menus, lists and tooltips may reach beyond the window of their stage, as far as the monitor. Their windows are rectangles without
  transparency: shadows end at the edge of the popup, and round corners are filled with the color beside them. Without SDL popups
  are kept inside the window as before.
- A window other than the primary one costs nothing while it does not change: an application with an open dialog of 448 x 366 uses
  the same 1 % of a processor core at rest as without it, and 2 to 3 % while a caret blinks in the dialog (measured with software
  OpenGL under Xvfb). Effects and large animated scenes there cost processor time, see [rendering](../architecture/rendering.md).
- A `TRANSPARENT` stage is opaque: CNA creates no windows with transparency.
- A drag-and-drop gesture belongs to the host that it began in, which looks for its targets in the other hosts as well. It does not
  know which of two overlapping native windows is the upper one, and takes the one that was used last.
- On an X server without a window manager SDL gives the keyboard to every window that it shows, and nothing gives it back when a
  dialog or a popup beyond its window closes. A stage counts as focused while one of its popups has the keyboard, but after that
  a window has to be focused again from outside. With a window manager the keyboard stays with the stage.
- On Wayland (when the user asks for it) stages are where the compositor puts them, `getX()` and `getY()` do not follow, and a title bar of
  the application cannot move its window. All else works there: stages in windows of their own, modal stages, popups beyond their
  window.

## What was tried

With `tools/run_in_window.sh` and `examples/stages`, never on a desktop in use: an X server without a window manager (places, sizes,
the mouse), Weston with XWayland (focus with a real window manager, by keyboard) and Weston with the program as a Wayland client
(mouse and keyboard), the last one also on a screen of double density, where the compositor magnifies the windows and the mouse
still hits. Not tried: GNOME, KDE and other window managers, Windows, macOS.
- On an X server without a window manager nobody hands the keyboard on: it goes to a popup window or a dialog when that is
  shown and is lost when it closes. The adapter then gives it back to the stage that the window belonged to, with Xlib itself
  (`takeLostKeyboard()` in `NativeWindows.cpp`), and only if no window has it.
- A place for a stage that the window system refuses, as Wayland does, is ignored: the stage opens where it is put.
- The calls to SDL are a stopgap. `IPlatformWindow::SetPosition()`, `Raise()`, `SetOwner()`, `SetAlwaysOnTop()`, `SetOpacity()`, `SetIcon()` and `SetSizeLimits()` in CNA would replace them; the gap is
  listed in [cna-integration](../architecture/cna-integration.md).
