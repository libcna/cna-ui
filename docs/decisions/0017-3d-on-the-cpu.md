# 17. 3D is rasterized on the CPU

Status: replaced by [decision 18](0018-3d-through-cna.md) on 2026-12-24, before any of it was built: the owner wants 3D on the GPU.

## Context

The owner asked for the 3D of JavaFX 21 in full: z in transforms and nodes, `ParallelCamera` and
`PerspectiveCamera`, `SubScene`, the depth buffer, `Box`, `Sphere`, `Cylinder`, `MeshView` with `TriangleMesh`,
`PhongMaterial` with its maps, the four lights and picking in 3D. The contract between CNAUI and a renderer is a
`DrawList` of textured 2D triangles in painter's order (decisions 5 and 6), drawn by CNA's graphics device or by
CNAUI's software renderer. CNA's `BasicEffect` lights with an ambient and three directional lights only, so point
and spot lights, attenuation and specular, bump and self-illumination maps would need shaders of their own in
every renderer of CNA.

JavaFX 21 draws 3D only with a graphics device. Its ES2 pipeline runs in a private X server on Mesa's software
OpenGL when `-Dprism.order=es2 -Dprism.forceGPU=true` are given, so pictures of JavaFX 3D can be taken there and
compared; the numbers (bounds, transforms, picking) can be compared without pictures.

## Decision

Each `SubScene`, and each `Scene` with a depth buffer or a `PerspectiveCamera`, is drawn by a 3D rasterizer on the
CPU into an image: vertices are transformed and projected, triangles culled and clipped, a depth buffer kept, and
each pixel lit by the Phong model with the lights in scope, as JavaFX lights per pixel. The image goes into the
`DrawList` like any other image, so nothing changes for the renderers. 2D nodes in a 3D scene are drawn into the
same image: their draw list is projected through the camera and takes part in the depth test.

Transforms and nodes become 3D throughout (a 3×4 affine matrix in place of the 2×3 one); a scene with the default
`ParallelCamera` and no depth buffer keeps drawing as before, its matrices reduced to x and y.

## Consequences

The same pictures with every renderer and tests without a GPU, and no shader to write per renderer. The cost grows
with the number of pixels of 3D content and is to be measured when the rasterizer exists; a later decision can add
a GPU path behind the same scene graph.
