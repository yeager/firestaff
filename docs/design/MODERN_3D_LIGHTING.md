# Modern 3D lighting and camera

## Implemented paths

DM1 Modern uses bounded four-sample point-light and directional sunlight
scattering with blue distance/height haze. An optional scene-owned 32×32
canopy transmission grid projects gaps onto direct light and the medium.
The grid is disabled by default and is opaque outside its bounds.
The OpenGL path samples light visibility;
the CPU path uses its available shadow approximation. Existing PBR
materials accept albedo, normal, roughness and optional metallic maps.
A missing metallic map uses the material scalar. The reviewed asset loader
validates optional metallic maps before binding them.

The OpenGL renderer can render a mirrored, clipped scene into a separate
target for a horizontal water plane. The scene must explicitly identify the
water material and height. Fresnel blending and world-anchored ripple
distortion are applied before the interface. This is currently an opt-in
renderer capability. Gameplay does not yet assign water ownership.

The OpenGL world pass supports depth-aware depth of field before the HUD.
The nearest visible creature supplies the focus distance. The Wasp mesh
has classified eye geometry, while other creatures use their source center.
Set `FIRESTAFF_DM1_MODERN_DOF=0` to disable the effect. Focus changes are
smoothed over time and reset at camera cuts.

CSB Modern applies distance attenuation and four-sample, shadow-aware
scattering to its torch lighting. This does not establish outdoor sunlight
or forest canopy rendering. Its existing PBR path remains in use.

## Verification and remaining work

The DM1 scene, atmosphere, material loader, bridge and offscreen OpenGL
smoke tests cover the new paths. The GL test uses controlled geometry
for planar reflection and depth of field. These tests establish renderer
behavior, not a complete visual match in a playable dungeon.

Connect water ownership to verified source geometry before enabling planar
reflections during play. Extend eye classification to other models and
verify focus in live scenes. Author canopy grids in matched outdoor scenes and verify sunlight and
atmospheric city views where applicable. Measure GPU and CPU cost at
4K and 32:9 on target hardware. CSB planar water and camera focus remain
open. DM2 Modern still falls back to the existing presentation, and its
experimental GPU preview does not provide these Modern features.
