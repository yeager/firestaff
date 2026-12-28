# DM2 Thorn Demon

[Textured model](model.glb) · [Blender Cycles preview](preview.png)

The shipped model is a static Modern art candidate. An optional local
authoring script adds a grounded breathing study. Neither is bound to the
Firestaff viewport. Original-mode graphics remain unchanged.

Generate the study with
`python3 tools/bob/rig_dm2_thorn_demon.py /dev/shm/thorn-idle.glb`
from the repository root. Check the export with `bob inspect --json` and
run `python3 -B tests/test_dm2_thorn_demon_rig.py`. The motion is a Modern
interpretation. It keeps the feet anchored and does not establish DOS timing.

## Provenance

The reference was the locally decoded DOS GRAPHICS.DAT image for creature
type 0, field 0x12. The CREATURES word at field 5 selects AI row 19, Thorn
Demon. The reference image and original game data are not included here.

Tripo Studio task
[be063762-1ba6-416d-9760-7f53ccc3b2c3](https://studio.tripo3d.ai/workspace/generate/be063762-1ba6-416d-9760-7f53ccc3b2c3)
used the HD Geometry & Texture option quoted at 60 credits. No additional
Tripo processing was requested. The source GLB remains local.

The source had 4,991,622 triangles and three embedded textures. Local
meshoptimizer reduction produced 30,000 triangles, 14,990 welded positions
and retained the base color, metallic/roughness and normal textures.
The source SHA-256 is
`a8afdc845d364d60597778618e396033003324bb4f945fccc7e5b3f3b832a837`.
The reduced SHA-256 is
`315399128102fbb09146f755ce0c4629e38ec1dd478be1269ca3da9824c7bdc0`.

Bob inspected the reduced mesh as one component with 20 non-manifold
edges. This is a visual mesh and has not been approved for collision or
printing. The preview is a Cycles render of the reduced GLB. Runtime
rendering, animation, occlusion and frame time remain to be verified.
