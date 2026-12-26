# Modern scene material coverage

This is an audit of the optional Modern DM1 scene inputs, not an admission of
all original game art or object states. The CPU reference uses a shared
`shade()` path for static surfaces and billboards. The authored preview pack
can replace material maps 0–2 only; object materials remain scene-owned
placeholders or the guarded source item bitmap.

| Source presentation | Material | Albedo input | Normal input | Roughness input |
| --- | ---: | --- | --- | --- |
| Wall and ceiling | 0 | Procedural or admitted authored map | Procedural or authored map | Procedural or authored map |
| Floor and pit/stair tread | 1 | Procedural or admitted authored map | Procedural or authored map | Procedural or authored map |
| Closed door slab | 2 | Procedural or admitted authored map | Procedural or authored map | Procedural or authored map |
| Projectile placeholder | 3 | Scene-owned neutral map | Scene-owned placeholder map | Scene-owned placeholder map |
| Creature placeholder | 4 | Scene-owned neutral map | Scene-owned placeholder map | Scene-owned placeholder map |
| Item placeholder | 5 | Scene-owned neutral map | Scene-owned placeholder map | Scene-owned placeholder map |
| Authenticated F0115 floor-item sprite | 6 | Source RGBA sprite | Scene-owned flat 1×1 map | Scene-owned uniform 1×1 map |

ReDMCSB `DUNVIEW.C` `F0115_DUNGEONVIEW_DrawObjectsCreaturesProjectilesExplosions_CPSEF`
starts at line 4547 in the local reference copy. The host's separate F0115
receipt admits the source item sprite only at its authenticated pose. This
change does not alter that visibility guard or source bitmap RGB/alpha. The
flat normal and roughness maps supply explicit PBR inputs without inventing
surface relief. Scene initialization now supplies the same base colors for
materials 3–6 that the opt-in host already assigned. The host assignments
remain in place, so its established values and gameplay path are unchanged.

The focused 448×272 CPU test renders projectile, creature, and item
placeholders, then compares a source-item billboard with scalar roughness and
no normal map against the new neutral maps. All three placeholder classes
have positive radiance and bound albedo/normal/roughness maps. The source
item's material and depth buffers are identical; HDR mean absolute error is
0.0000009 and zero LDR channels change after tone mapping. Sixteen render
passes averaged 13.35 ms with scalar inputs and 13.71 ms with bound maps on
the local machine. This is a synthetic focused scene, not an original-media
frame-time claim. The 1×1 flat normal uses a CPU fast path to avoid a per-pixel
tangent transform.

The object maps are neutral placeholders. Most source creatures, items, and
projectiles still lack authenticated art/placement. Environment specular is
sampled for every material. The default CPU path scales a sharp sample by
roughness; a separate caller-owned, opt-in prefiltered cache and BRDF lookup
now provide a closer GPU reflection match. The opt-in live HDRI preview builds
and binds that cache when its manifests are admitted. This document does not
claim full source art or CPU/GPU reflection parity.
