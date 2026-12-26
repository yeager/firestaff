# Modern floor item imports

The static GLB importer supports PC34 Thing type and subtype identities.

```sh
python3 tools/import_dm1_tripo_glb.py input.glb item_5_05.h --item-type 5 --item-subtype 5 --triangles 1200 --weld-seams
```

The same bounds, embedded texture rules and Y-up normalization described in
[creature imports](tripo-creature-import.md) apply. Keep private media and
generated assets out of Git until their distribution rights have been reviewed.

Register the generated `dm1_tripo_item_5_05_import` in
`src/engine/dm1_modern_item_catalog.c` for the matching type and subtype.
The chest is registered as type 9, subtype 0. Unregistered or invalid imports
retain the original sprite presentation.

The Modern floor path matches the live Thing, its source graphic, square and
cell to an authenticated F0115 receipt. The mesh faces the source camera to
match the original front-facing item graphic. CPU and GL share the imported mesh, material samples and the
source cutout. Later opaque F0115 writers mask earlier item geometry. The
original source cutout bounds the mesh silhouette, so geometry outside that
cutout is deliberately clipped. Inventory, held items, alcove variants and
projectiles retain their existing paths.

## Chest provenance

The supplied Tripo GLB has SHA256
`cffe33453f386739bccf0bcde8892565257130ffd99d7f1a60ffe44095e54d00`.
The offline reducer produced 3,000 triangles and 1,498 welded positions with
SHA256 `0e990ad091d11dce1da2a2d0c9a2bda93ca59fe71d9a85143102e5502b00c380`.
The static importer samples the base color and metallic-roughness textures.
The source normal map is not imported. The model has a dark rail behind the
chest in top views. Source cutout masking limits its visible extent in Modern.

## Red flask

PC34 bomb subtypes 16–19 in the potion table share graphic G567. Their Modern floor mesh is a
smooth rotational interpretation of the colored flask and grey stopper.
The black right and bottom pixels in G567 represent a cast shadow and are
excluded from the bottle profile. Other potion graphics retain their sprites.

The supplied Tripo study was rejected because its full-resolution geometry
contained stepped pixel extrusions and the cast shadow. The deterministic
profile is generated with the following command.

```sh
python3 tools/bake_dm1_red_potion.py
python3 tools/bake_dm1_red_potion.py --check
```

The opaque renderer approximates red liquid and tinted glass with a polished
red surface, a dark meniscus and a metallic grey stopper. It does not provide
physical transmission or refraction. The regular live Thing, graphic, draw
order and occlusion checks still own admission. Inventory and projectile
presentation remain on their existing paths.
