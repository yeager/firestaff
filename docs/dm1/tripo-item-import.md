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
The catalog is intentionally empty until reviewed assets are available.
Unregistered or invalid imports retain the original sprite presentation.

The Modern floor path matches the live Thing, its source graphic, square and
cell to an authenticated F0115 receipt. The source cell selects a stable
orientation. CPU and GL share the imported mesh, material samples and the
source cutout. Later opaque F0115 writers mask earlier item geometry. The
original source cutout bounds the mesh silhouette, so geometry outside that
cutout is deliberately clipped. Inventory, held items, alcove variants and
projectiles retain their existing paths.
