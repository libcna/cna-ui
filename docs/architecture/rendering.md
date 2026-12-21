# Rendering

`detail::Painter` offers transforms, clips, opacity, filled and stroked paths, rounded rectangles, images, text and shadows. It
produces a `DrawList`: triangles with colors and texture coordinates, grouped into batches by texture. The CNA renderer draws the
batches with `BasicEffect` and `DrawUserIndexedPrimitives`. It knows nothing about nodes.

- **Shapes** are flattened and rasterized to coverage masks, which gives the same antialiasing on every renderer.
- **Text** is shaped by HarfBuzz and rasterized by FreeType into a glyph atlas at the size in physical pixels.
- **Repainting.** A change repaints the whole scene into a new list. Without a change the old list is submitted again.
- **Scale.** Coordinates are logical; the painter multiplies by the scale of the window before rasterizing.

## Limits

- Clips are convex. A clip with another outline is replaced by its convex hull.
- Opacity is multiplied into every node. Overlapping children of a translucent parent shine through each other.
- `DropShadow` is the only effect. It is exact for regions and follows the bounding box of other nodes.
- Text with a stroke is drawn without the stroke.
- A `Canvas` keeps its commands instead of pixels, so there is no reading back and there are no blend modes.
