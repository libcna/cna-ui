# 21. A node that the application draws with CNA

Status: accepted (2026-12-26)

## Context

CNAUI's 3D (decisions [17](0017-3d-on-the-cpu.md) to [19](0019-light-on-the-device.md)) is JavaFX's: a scene graph of shapes, lights
and materials. An editor of 3D models, a map or a preview of a game needs something else: buffers, shaders, targets and passes of its
own, thousands of edges drawn as lines of a width in pixels, a shadow map. Such a program is a CNA program, and what it lacks is only a
place in the user interface. A `UiComponent` offers the opposite, a user interface over a game; a native window cannot be nested.

JavaFX has no counterpart. (Its `SubScene` holds nodes, and `Canvas` and `PixelBuffer` take pictures that the processor has made.)

## Decision

- **`cnaui::cna::CnaView`** in the CNA adapter is a `Region`. Layout, clips, opacity, events, the cursor and children over the picture
  are those of every region. `setOnRender()` takes a function that gets the `GraphicsDevice` and the size in pixels.
- **A target of its own.** The function draws into a render target with depth and stencil and, by default, four samples a pixel. Its
  pixels are those of the screen, also when the window is scaled. The target is put over the user interface as a texture, in the order of
  the scene graph. What the function leaves on the device is of no consequence, as CNAUI sets every state it needs and gives a game its
  own back.
- **Drawn on request.** The picture is kept until `requestRender()`, another size, other samples or a lost device. Asking for it paints
  nothing else again: the `DrawList` names the picture, and only the picture has a new revision.
- **Before the frame of the user interface.** All views of a list are drawn before its first batch, so that the target of the window is
  bound once.
- **CNAUI's core knows no CNA.** `DrawList` has a list of opaque pictures, `Painter::drawPicture()` adds one, and
  `UiHost::requestRedraw()` asks for a frame without painting. Only the adapter knows that a picture is a `CnaPicture`.
- **Where the processor draws, a grey area.** Further stages of a standalone application, effects, layers and snapshots are drawn by the
  processor, which cannot run the function.

## Consequences

An application keeps its renderer free of CNAUI and testable without it. It must use the device only within the function: between
frames CNA gives the OpenGL context back, and then draw calls are lost without an error. Whoever needs a picture of the view for a file
takes it in the function, into another target, before drawing the view itself: binding a target again discards its content.

A `CnaView` in a further stage needs a graphics device that can draw into more than one window, the first gap in
[CNA integration](../architecture/cna-integration.md).
