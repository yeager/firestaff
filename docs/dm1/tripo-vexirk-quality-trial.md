# DM1 Vexirk Tripo quality trial

GPT-6.3 Astra submitted one Tripo HD H3.5 multiview generation using
PC 3.4 Vexirk records G627 front, G628 profile and G629 rear. G630
shows a strike pose and was excluded from the camera inputs. The source
images and model export remain private.

The requested settings were standard geometry, 4K textures and PBR.
The documented estimate was 55 credits against the user's 90-credit
per-asset limit. Tripo did not expose the actual charge. The generation
task was `01a2c14a-dd26-7897-b67c-86923342e7c3` and the model was
`01a2c14c-60b7-7bb3-b5e3-a63c8ab15693`. No paid edits or rigging
were requested.

The private original is stored in
`~/.local/share/firestaff-private/dm1-tripo/Vexirk.glb`.
Its SHA-256 is `fdc2c7995d433afbca9929413d7c65238de385b073f9e045e3facfa2f7b6fc18`.
The GLB declares 859,101 vertices and 1,677,014 triangles. The material
uses three embedded 4096 × 4096 images for base color, normals and
metallic roughness. The export contains no skin or animation.

The original requires `EXT_meshopt_compression` and `KHR_mesh_quantization`.
The reduced visual review found detached cyan artifacts, fused palms and an
indistinct face. The raw model was rejected for runtime use. The native Bob
robe and sash were adjusted in depth using the profile comparison. The
normalized profile overlap rose from 81.4% to 83.2% while the other three
pose measurements stayed unchanged. The native rig and animation remain
in use. See the [creature review](modern-creature-quality.md#vexirk) for
limits and focused original-media checks.
