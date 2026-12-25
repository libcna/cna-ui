# 19. Light per pixel on the device, with CNAUI's own shaders

Status: accepted (2026-12-25); amends [decision 18](0018-3d-through-cna.md)

## Context

Decision 18 drew 3D through CNA's graphics device, but lit it per vertex on the processor: JavaFX's light (Lambert's
diffuse light, Phong's (R·V)^power, attenuation and range of point and spot lights, the cone of a spot light, the
specular and self-illumination maps) is more than `BasicEffect` can express. To come close to JavaFX's light per
pixel, faces were divided, finely where a highlight is, and the highlight and the self-illumination map were added in
passes of their own. An audit (2026-12-25) counted 2 batches for a cube without a highlight and 4097 with one: the
passes alternate per part. A scene of a few lit shapes costs more than a game can give, and the owner wants 3D that
carries far more than a few models.

CNA's `ShaderEffect` executes source of its renderer's dialect: GLSL on EasyGL (`OPENGLES3`, `OPENGL33`, `WEBGL2`),
WGSL on WebGPU, HLSL on DirectX9, SPIR-V on SDLGPU; the SOFTWARE and FNA3D renderers execute none
(`cna/docs/shader-effect-vs-fx-bytecode.md`). `ExecutesShaderEffectSourceEXT()` and `GetShaderDialectEXT()` tell which.

The same audit found that the depth buffer of the game is cleared and overwritten where CNAUI draws a 3D view.

## Decision

- **Meshes in the `DrawList`.** A shape in space becomes one batch that names its mesh (positions, normals, texture
  coordinates, indices, kept with a revision), its transform to the view, the material, the lights that reach it, the
  eye, the cull face, the draw mode and the depth test, as decision 18 planned. The mesh is uploaded into a vertex and
  an index buffer once and drawn again from there while its revision stays.
- **CNAUI's shader lights per pixel.** Where the device executes shader source of a dialect CNAUI has a shader for, a
  mesh batch is drawn with one draw call by that shader, which has JavaFX's formulas of the processor's path, per
  pixel instead of per vertex and without divided faces. GLSL (EasyGL) is the first dialect; others follow.
- **The processor's path stays.** Where the device executes no such shader, and for layers, snapshots and the build
  without CNA, the processor lights the mesh as before; a renderer gets lit triangles from CNAUI then. The highlight
  and self-illumination passes are gathered per shape, so that they no longer alternate per part.
- **A view has a target of its own.** CNA's renderer draws the triangles of a 3D view into a render target with a
  depth buffer of its own and puts the result over the target of the game, so that the game's depth buffer stays as
  it was. Where the game's target would lose its content when CNAUI binds another one (a render target with
  `RenderTargetUsage.DiscardContents`), the view is drawn in place as before.
- **Equal shapes are drawn together.** Boxes, spheres and cylinders of equal size share one geometry. Mesh draws with one
  geometry, material, light, culling and depth test go to the device as instances of one draw, with their transforms and
  opacity per instance; within a run of opaque, depth-tested shapes, whose order does not change the picture, equal ones
  are gathered from the whole run.

## Consequences

A lit shape costs one draw call on EasyGL, whatever its highlight, and nothing per vertex on the processor once its
mesh is uploaded. The pictures of the device and of the processor are the same formulas, one per pixel and one per
vertex of divided faces; tests compare the two. Renderers without a shader of CNAUI keep the processor's light until
their dialect is written. A view costs a render target and a draw of its picture.
