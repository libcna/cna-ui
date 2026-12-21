# CNA integration

Checked against CNA 0.3.0. Only public CNA API is used. CNA itself needs sharp-runtime, easy-gl and meta-gl.

## Embedded in a game

`UiComponent::attach(game)` creates a `DrawableGameComponent` and adds it to the game.

- **Drawing.** It draws in `Draw()`, over what the game has drawn before `Game::Draw()`. The blend, depth and rasterizer states, the
  first sampler state, vertex buffers and indices are restored afterwards. Render targets, viewport and scissor rectangle are not
  touched.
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
refuse. Frames without a change use `SuppressDraw()`.

## Gaps in CNA and what they mean

| Gap | Consequence | What would help |
|---|---|---|
| One window per `Game` | further stages and popups are drawn inside the one window, with a frame of their own | creating additional windows |
| The back buffer does not follow the window size | the adapter compares sizes and calls `ApplyChanges()` | – |
| `SOFTWARE` renderer shows nothing | good for tests, not for users | – |
| No stencil-free clipping by a path | clips are done on the CPU against convex outlines | – |
| No accessibility interface | screen readers see nothing | – |
