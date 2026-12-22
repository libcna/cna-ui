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

## Limits

- A layer whose content changes in every frame is expensive: 800 x 600 pixels take about 7 ms, with a blur of radius 10 about 17 ms (one
  core of a desktop processor, optimized build). A layer has at most 4096 x 4096 pixels.
- The `DropShadow` of an opaque box, such as a popup, is drawn without a layer. It is always a Gaussian blur.
- `Node.blendMode` does not exist; the effect `Blend` does.
- Text with a stroke is drawn without the stroke.
- A `Canvas` keeps its commands instead of pixels, so there is no reading back and there are no blend modes.
