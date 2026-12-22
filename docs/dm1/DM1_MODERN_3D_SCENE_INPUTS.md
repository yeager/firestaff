# DM1 modern 3D scene inputs

This is an implementation map, not a visual parity claim. DM1 gameplay,
collision, timers and item ownership remain in the native source runtime; a
3D view should consume its current dungeon and entity state for presentation.

## Geometry and source textures

`m11_v22_shape_for_cell()` in `src/dm1v2/dm1_v22_shapes.c` already maps the
source square type to wall, floor, pit, stairs, door, or teleporter parameters.
It uses PC34 `GRAPHICS.DAT` records: floor 78, door frame 86, wall faces
93–107, stairs 109/116 and teleporter 76. The wall variant also depends on
view depth and lateral position. Preserve the underlying square type and
door/pit state when constructing world geometry; the current shape parameters
describe a view, not a complete mesh or collision system.

`include/dm1_v22_shapes.h` defines additional shape classes for creatures,
items, projectiles, explosions, fluxcages, inscriptions, ceilings and UI.
The cell bridge does not create renderable instances for those classes. They
need a separate pass over live source-owned things and events, with cell,
facing, animation, depth and visibility taken from the runtime. In particular,
a door frame texture alone is not a door leaf, and an item icon is not a 3D
model.

## Materials and fallback

The shape material library currently specifies stone wall roughness 0.85,
stone floor 0.90, door 0.60 with metallic 0.15, metal 0.30 with metallic 0.90,
magical field 0.50 with emission 1.0, and crystal 0.10 with emission 0.8.
Its normal and specular texture IDs are `-1`; wall variants also have no
normal map. These values are useful defaults, not measured original material
properties. Use flat geometric normals and the source diffuse image first.
Derived normal/roughness maps may be optional presentation assets, never
inputs to gameplay or collision. Keep sprites and UI as camera-facing or
screen-space fallbacks until reviewed meshes/materials exist.

The V2.2 asset descriptor in `include/dm1/v2/modern/dm1_v22_asset_pipeline.h`
already distinguishes walls, floors, ceilings, doors, creatures, objects,
projectiles, explosions, fields and UI, with V1 indexed, V2.0 paletted, V2.1
RGBA/EPX and V2.2 PNG/TGA provenance. `src/dm1v2/dm1_v2_modern_assets_pc34.c`
loads `~/.firestaff/assets/dm1/modern/modern_asset_manifest.json`. The
finished-art gate documented in
`docs/source-lock/dm1_v22_finished_art_material_gate_pc34.md` treats the
shipped procedural pack as placeholders; reviewed external art must pass its
manifest and file checks before admission. Missing or placeholder assets
should fall back to source graphics and simple geometry, with their provenance
visible to diagnostics. Do not silently label those surfaces as finished art.

The existing `dm1_v2_viewport_renderer_pc34.c` transforms framebuffers with
palette, scaling, lighting, fog and overlays. `dm1_v22_shapes.c` explicitly
defers texture loading, material instantiation and GPU rendering. A genuine
geometric scene therefore needs a renderer and live-world instance bridge in
addition to the current V2.2 shape catalog.
