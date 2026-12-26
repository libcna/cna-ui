# CNA integration

Checked against CNA 0.3.0. Only public CNA API is used. CNA itself needs sharp-runtime, easy-gl and meta-gl.

## Embedded in a game

`UiComponent::attach(game)` creates a `DrawableGameComponent` and adds it to the game.

- **Drawing.** It draws in `Draw()`, over what the game has drawn before `Game::Draw()`. The blend, depth and rasterizer states, the
  first three sampler states and textures, vertex buffers, indices, viewport and scissor rectangle are restored afterwards. Where the
  device executes GLSL, shapes in space are drawn with a `ShaderEffect` of CNAUI from vertex and index buffers it keeps per mesh
  ([decision 19](../decisions/0019-light-on-the-device.md)). A 3D scene or `SubScene`
  is drawn into a render target of CNAUI with a depth buffer of its own and put over the game's picture, so that the game's depth
  buffer stays as it was ([decision 19](../decisions/0019-light-on-the-device.md)); the game's render targets are bound again
  afterwards. Where the game draws into a render target with `RenderTargetUsage.DiscardContents`, which would lose its content
  when bound again, 3D is drawn into it in place and clears its depth buffer: use the back buffer or `PreserveContents` there.
- **Input.** Nothing is taken away from the game. The game calls `processInput()` at the start of its `Update()` and then asks
  `wantsMouse()` and `wantsKeyboard()`. `wantsMouse()` is true while the pointer is over a node that blocks the mouse, or
  while a button pressed on the user interface is still down. Panes without background or border do not block.
  `wantsKeyboard()` is true while a node has the focus.
- **Focus.** An embedded scene is an *overlay*: it takes no focus by itself, a click outside of it gives the focus back to the game,
  and its background is transparent.
- **Dialogs.** `showAndWait()` would have to run the game's loop from inside and throws `std::logic_error`. Use `show()` with
  `setOnHidden()`.

## Standalone

A hidden `Game` runs with `RunFrameEXT()` for the first and last frame and `RunOneFrame()` between them. UI code therefore runs
between CNA frames and may run nested loops, which `showAndWait()` and `Platform::enterNestedEventLoop()` need. When the user
closes the window, CNA clears `RunApplication`; the adapter sets it again and sends `WINDOW_CLOSE_REQUEST`, so a handler can
refuse. Frames without a change use `SuppressDraw()`. The game has no fixed time step, because CNA waits for a fixed step partly by spinning,
which cost a tenth of a processor core or more in an application at rest. The adapter sleeps between frames instead: 60 frames a second,
and 30 after a second without a change. What remains at rest, about 1 % of a core as measured with software OpenGL, is spent in CNA:
every frame polls SDL and takes and returns the OpenGL context, also when nothing is drawn. CNA's public API has no way to wait for an
event.

## CNA inside the user interface

A `cna::CnaView` is a region that the application draws with CNA: `setOnRender()` gets the graphics device, with a render target of the
size of the region bound, and draws whatever it likes. The picture is kept until `requestRender()`. The device is to be used only in that
function. Works in the primary window of a standalone application and in a `UiComponent`; elsewhere the area is grey. See
[decision 21](../decisions/0021-cna-view.md).

## Gaps in CNA and what they mean

| Gap | Consequence | What would help |
|---|---|---|
| One window per `Game`; its loop takes the events of all windows | further stages get windows from CNA's platform, behind a proxy that keeps their events from the game, and are drawn by the processor; a popup that reaches beyond its window is shown in a window of its own; see [decision 15](../decisions/0015-native-windows.md) | a game that leaves other windows alone, and a graphics device that can draw into them |
| A window cannot be moved, raised, kept on top, made translucent, limited in its size, given an icon or made to belong to another | the adapter asks SDL while CNA's platform is SDL3 | `IPlatformWindow::SetPosition()`, `Raise()`, `SetOwner()`, `SetAlwaysOnTop()`, `SetOpacity()`, `SetIcon()`, `SetSizeLimits()` |
| No windows for menus: ones that belong to another window and take neither the keyboard nor a place in task bars | the adapter makes them with SDL and lets CNA adopt them | a popup kind in `WindowDescription` |
| No windows with transparency | a `TRANSPARENT` stage is opaque | a transparent window in `WindowDescription` |
| The back buffer does not follow the window size | the adapter compares sizes and calls `ApplyChanges()` | – |
| `ApplyChanges()` with another size puts the window into the middle of the monitor, and the renderer goes on drawing for the old size when the window had not that size yet | a stage gets its size by resizing the window, which the game then follows as after a resize by the user, and the adapter puts the window back to its place | a window that stays where it is, and a renderer that adopts the size when the window system has applied it |
| `SOFTWARE` renderer shows nothing | good for tests, not for users | – |
| No stencil-free clipping by a path | clips are done on the CPU against convex outlines | – |
| No way to wait for an event, and a frame costs time even when it draws nothing | an application at rest uses about 1 % of a processor core | a blocking wait for events with a time limit |
| No accessibility interface | screen readers see nothing; roles, texts, questions and actions work inside the program only | – |
