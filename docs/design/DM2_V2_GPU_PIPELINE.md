# DM2 V2 GPU viewport

DM2 V2 currently presents an indexed 2D dungeon view. The optional
`FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE` target is a separate SDL3 GPU experiment;
it does not replace the game viewport or change V1 game state, input, HUD, or
timing. It accepts caller-owned compiled shaders and records a depth-tested
cube into a caller-owned color target. Its fragment shader has a single
direct GGX light and exposure mapping. This is a rendering foundation, not a
playable 3D dungeon or a complete PBR pipeline.

## Rendering contract

- The gameplay runtime owns map tiles, party pose, object placement, and
  interaction hit regions. The renderer consumes a read-only snapshot.
- Original indexed artwork and the V1 presentation remain available. 3D is
  opt-in and must fall back when the GPU or required shaders are unavailable.
- The game HUD is composited after the 3D viewport. Rendering must not advance
  game ticks, RNG, events, or AI.
- All visible geometry must use one color space, material representation,
  camera, light list, and depth convention. Alpha-cutout sprites need explicit
  depth and shadow behavior; transparent objects need separate sorting.

## Remaining work to meet the requested quality bar

1. Build authenticated map geometry and object placement from read-only DM2
   state, with a matching interactive viewport and HUD composition.
2. Add material textures for base color, metallic/roughness, normal, and
   occlusion; import only project-created or locally authorized art. Validate
   tangent space, color-space conversions, and texture mipmaps.
3. Add an HDR environment, diffuse irradiance and prefiltered specular
   reflections, plus local lights, shadow maps and contact shadows.
4. Render to linear HDR targets and add cinematic tone mapping, restrained
   bloom, atmospheric depth, and a consistent exposure policy.
5. Add temporal anti-aliasing with motion vectors and history rejection;
   apply velocity-based motion blur only to moving scene geometry. Keep UI
   sharp and provide controls for users sensitive to blur.
6. Measure frame time and memory on supported GPUs. Use bounded light and
   shadow counts, material batching, mipmaps, resolution scaling, and quality
   tiers. Check visual results against the original scene at the same pose.

The shader source under `shaders/dm2_v2_scene.*.glsl` requires offline SPIR-V
compilation for the Vulkan backend. Other SDL3 GPU backends need their own
compiled shader formats. Do not treat shader compilation or a submitted GPU
command buffer as proof of the final image or gameplay parity.
