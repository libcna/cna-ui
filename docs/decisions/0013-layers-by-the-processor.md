# 13. Layers are drawn by the processor

## Context

Effects, the opacity of a group and clips of any form need the picture of a part of the scene before it reaches the window. The usual
way is to draw that part into a render target of the graphics device.

In the embedded mode CNAUI draws inside the `Draw` of a game. Changing the render target there and back discards what the game has drawn
into the back buffer, unless the game has asked for `RenderTargetUsage::PreserveContents`. CNAUI must not disturb the game. Blurs and
color changes would also need shaders. CNA takes custom effects as compiled `.fxb` files, and compiling them needs `fxc` from the DirectX
SDK, which would become a tool for building CNAUI.

## Decision

A layer is drawn by the software renderer that snapshots already use, and the effects of `cnaui::scene::effect` work on its pixels. The
result is a texture like any other image. Layers are cached under a hash of their draw list, relative to the position of the layer.

## Consequences

- Effects look the same on every renderer, work in snapshots, and are tested without a device against pixels measured with JavaFX.
- Every effect of JavaFX could be written, also those that would need several shader passes.
- Moving or fading a layer is free; changing its content costs time in proportion to its size.
- If a game shows large layers that change all the time, a renderer could draw layers without effects into render targets before the game's
  own drawing. The draw list would have to carry the layers for that.
