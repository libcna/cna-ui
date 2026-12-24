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
