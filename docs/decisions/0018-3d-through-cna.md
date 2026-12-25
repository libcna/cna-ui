# 18. 3D is drawn by CNA's graphics device

Status: accepted; replaces [decision 17](0017-3d-on-the-cpu.md)

## Context

The owner wants the 3D of JavaFX 21 drawn by the graphics device, not by the processor (2026-12-24). CNA is XNA 4.0
and draws 3D: vertex and index buffers, depth and rasterizer states, render targets and `BasicEffect`, which every
renderer of CNA executes (EasyGL, WebGPU, SDLGPU, DirectX9 and FNA3D on the device, the SOFTWARE renderer on the
processor). `BasicEffect` lights per vertex or per pixel with an ambient light, three directional lights and specular
highlights, takes a texture, and has CNA's extension `PunctualLightEXT` for one point or spot light per draw
(`cna/docs/basiceffect-support.md`). It has no specular, bump or self-illumination maps.

Layers (effects, opacity of groups, clips of any form) and snapshots are drawn by CNAUI's own software renderer
(decision 13), and the build without CNA has no device.

## Decision

The `DrawList` gets 3D batches besides its triangles: a mesh (positions, normals, texture coordinates, indices), its
world, view and projection matrices, the material, the lights that reach it, the cull face, the draw mode and
whether it is depth-tested, at its place in painter's order. CNA's renderer draws a 3D batch with `BasicEffect`
(per-pixel lighting) and the depth buffer of the target: `AmbientLight` becomes the ambient light, up to three
`DirectionalLight`s the directional slots, one `PointLight` or `SpotLight` the punctual light, and `PhongMaterial`'s
diffuse color and map, specular color and power the effect's material. The depth buffer is cleared where a
`SubScene` or a 3D scene begins.

CNAUI's software renderer draws 3D batches too, by the same model on the processor, for layers, snapshots and the
build without CNA, so that tests check 3D without a device.

## Consequences

3D runs on the GPU wherever CNA has a device renderer, with the numbers of JavaFX for transforms, bounds and
picking. What `BasicEffect` cannot express is approximated and listed in `docs/api-compatibility/differences.md`:
more than one point or spot light on a shape (the nearest is the punctual one, others become directional from the
shape's center), the specular, bump and self-illumination maps, and the attenuation of JavaFX lights beyond what the
punctual light has. 3D inside a layer is drawn by the processor, as 2D is there.

## Amendment: what came of it (2026-12-24)

Built so far, and decided for what comes next, where it differs from the plan above:

- **Views in the `DrawList`.** A scene or sub-scene with a `PerspectiveCamera` or a depth buffer adds a view: the
  projection of its camera, measured against JavaFX (`tools/javafx-probes/ProjectionLab`, `ParallelClipLab`), and a
  scissor box. Triangles in space (`Vertex3D`: position, texture coordinates, colour) are drawn in a view with or
  without the depth test. CNA's renderer draws them with `AlphaTestEffect`, so that what is transparent hides nothing,
  as in JavaFX (`DepthLab`); CNAUI's software renderer clips, projects and depth-tests them on the processor.
- **2D in space** is painted into a picture per plane by the processor and drawn as one rectangle in space, as JavaFX
  draws a 2D node in a 3D scene.
- **Light is computed per vertex by the processor, by the formulas of JavaFX**, not by `BasicEffect`, for the light
  without lights and for every kind of light (LightLab, LightScopeLab, LightCountLab, MapLab, SpecularMapLab). Measured
  (`DefaultLightLab`): without lights JavaFX lights a shape from the eye of the camera, with no ambient part, and its
  highlight is Phong's (R·V)^power, while `BasicEffect` has Blinn's (N·H)^power, directional lights only, and the
  point light of `PunctualLightEXT`, which not every renderer of CNA executes. Lit colours per vertex reach every
  renderer the same way and give the processor the same picture as the device. Large flat faces are divided finely
  enough that the light across them is close to JavaFX's per-pixel light (every 10 units, every unit where a
  highlight is, as finely as the light strays from a straight line between the corners, every 2 units where the
  range of a light ends); the highlight and the self-illumination map are drawn in added passes, whose depth equals
  that of the first, after all faces of the shape, so that a shape costs a batch per pass (the audit of 2026-12-25
  counted 1152 batches in space for a turned cube with a highlight while the passes alternated per part). The device still
  transforms, clips, rasterises and depth-tests everything; lines of `DrawMode.LINE` are drawn as lines.
