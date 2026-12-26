# Rendering

`detail::Painter` offers transforms, clips, opacity, filled and stroked paths, rounded rectangles, images, text and shadows. It
produces a `DrawList`: triangles with colors and texture coordinates, grouped into batches by texture. The CNA renderer draws the
batches with `BasicEffect` and `DrawUserIndexedPrimitives`. It knows nothing about nodes.

- **Shapes** are flattened and rasterized to coverage masks, which gives the same antialiasing on every renderer.
- **Text** is shaped by HarfBuzz and rasterized by FreeType into a glyph atlas at the size in physical pixels.
- **Repainting.** A change repaints the whole scene into a new list. Without a change the old list is submitted again.
- **Scale.** Coordinates are logical; the painter multiplies by the scale of the window before rasterizing.

- **Layers.** A node with an effect, with a clip that is not a convex opaque shape, or with an opacity over parts that cover each other is
  painted into a layer. The processor draws the layer into memory, applies the effect and hands the picture to the renderer as a texture.
  A layer whose content stays the same is kept, so fading or moving a complicated group costs nothing per frame. See
  [decision 13](../decisions/0013-layers-by-the-processor.md).
- **Pictures of the application.** A `cna::CnaView` is one quad in the list that names a picture; the renderer has the application draw the
  picture into a target first, if it is out of date. See [decision 21](../decisions/0021-cna-view.md).

## Limits

- A layer whose content changes in every frame is expensive: 800 x 600 pixels take about 7 ms, with a blur of radius 10 about 17 ms (one
  core of a desktop processor, optimized build). A layer has at most 4096 x 4096 pixels.
- The `DropShadow` of an opaque box, such as a popup, is drawn without a layer. It is always a Gaussian blur.
- Blend modes: the renderer does `SRC_OVER`, `ADD`, `MULTIPLY` and `SCREEN`. If a node uses another mode, the whole scene becomes a layer,
  because a graphics device cannot read the pixels behind. Inside a layer every mode is possible.
  `ADD` stays with the device although translucent colors come out a little too bright, because glowing particles are its usual purpose.
- A `Canvas` keeps its commands instead of pixels, and turns them into an image when an effect or a
  `PixelWriter` needs pixels. With a global blend mode the canvas is a layer.
