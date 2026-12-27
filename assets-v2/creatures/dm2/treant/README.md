# DM2 Tree Gorgon (Treant asset directory)

[Textured model](model.glb) · [Blender Cycles preview](preview.png)

This static Modern art candidate is not yet bound to the Firestaff viewport
or animated. Original-mode graphics remain unchanged.

## Provenance

The reference was the locally decoded DOS GRAPHICS.DAT image for creature
type 18, field 0x12. The CREATURES word at field 5 selects AI row 29,
Tree Gorgon. The directory retains its original authoring name. Greatstone
labels the DOS front-standing image 5429 as TREE GORGON, and distinguishes
it from TREE (type 20). See the [DOS catalogue](http://greatstone.free.fr/dm/db_data/dm2_pc10_en/graphics.dat/graphics.dat.html).
The reference image and original game data are not included here.

Tripo Studio task
[85780dc2-01cb-40a7-83f9-9a2a3707c4b7](https://studio.tripo3d.ai/workspace/generate/85780dc2-01cb-40a7-83f9-9a2a3707c4b7)
used 60 credits. No additional paid processing was requested. The source
GLB remains local. Its SHA-256 is
`2d1b0e3bdf527c83828d466631b7a4b71be9ad4e6608ade517417bb5a351e304`.

Local meshoptimizer reduction preceded a Blender bake of procedural bark
color and tangent-space normals at 2048 × 2048. The exported GLB has 29,982
triangles, one material, base color and normal textures, and constant
roughness 0.78. Its SHA-256 is
`6155d5665bb3dfde0744561acbd7d6c80fe76433ab27d708fadc9ef5ad3f4b2b`.

Bob inspected three components, nine boundary edges and 47 non-manifold
edges. This visual mesh is not suitable for collision or printing without
further repair. The Cycles preview shows the exported model offline.
Runtime rendering, animation, occlusion and frame time remain unverified.

To reproduce the material bake from the locally reduced source, run

```sh
blender -b -P tools/bake_dm2_treant_pbr.py -- --input /path/to/treant-30k.glb --output /path/to/new-treant-pbr.glb
```

The source must contain one mesh with a base-color texture and usable UVs.
Blender versions may produce different binary exports. Validate the output
and update the asset hash and test expectations when replacing the model.
