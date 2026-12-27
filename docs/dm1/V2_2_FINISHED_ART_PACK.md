# DM1 V2.2 art pack: current admission contract

This document describes the implemented gates, not a completed DM1 art set.
The seven required samples below do not cover every creature, champion, wall,
object, animation or UI state. Approval of the direction in
[DM1 Modern approach](../design/DM1_MODERN_APPROACH.md) does not constitute
review of an installed asset pack.

## Files and required slots

The pack root normally is `~/.firestaff/assets/dm1/modern/`. It contains
`modern_asset_manifest.json`, optional `finish_receipt.json`, category
subdirectories containing PNGs, and the separately prepared
`v22_inplace_cache.bin` used by the in-place pixel consumer.

The authoritative slot tables are `REQUIRED_SLOTS` in
[the preparation script](../../scripts/build_dm1_v22_complete_artpack.py) and
`k_slot_table` in [the material gate](../../src/dm1v2/dm1_v22_finished_art_material_gate_pc34.c).

| Category | Required ID and default PNG basename |
| --- | --- |
| `wall_shapes` | `wall_d3_carved_hero_01` |
| `floor_shapes` | `floor_plain_hero_01` |
| `floor_shapes` | `floor_pit_hero_01` |
| `creature_shapes` | `creature_demon_hero_01` |
| `champion_portraits` | `champion_warrior_hero_01` |
| `door_shapes` | `door_hero_01` |
| `field_shapes` | `field_teleporter_hero_01` |

Each default filename is the ID followed by `.png`, under its category.
The manifest uses category arrays, not a single `slots` array. For example,
this is one entry, not a complete manifest:

```json
{
  "manifestVersion": "1.5.0",
  "packId": "firestaff-dm1-v22-modern",
  "finishedArtGate": "DM1_V22_FAMG_MATERIAL_COUNT",
  "finishedArtRequiredSlots": ["wall_d3_carved_hero_01"],
  "wall_shapes": [
    {
      "id": "wall_d3_carved_hero_01",
      "source_file": "wall_d3_carved_hero_01.png",
      "width": 224,
      "height": 136,
      "generator": "original_graphics_dat_10x_palette_expansion"
    }
  ]
}
```

Dimensions are examples; actual positive dimensions must match the PNG IHDR.
The runtime material gate requires each tracked entry's ID, generator,
source_file, width and height, an existing category-relative file, and a
matching PNG signature/IHDR size. Currently **only** the exact generator
`original_graphics_dat_10x_palette_expansion` classifies as `REAL`; other
labels, including PBR and AI labels, remain blocked. A label and PNG header
check do not themselves authenticate pixel provenance or visual quality.

## Receipt and its limits

[The receipt gate](../../src/dm1v2/dm1_v22_finished_pack_receipt_pc34.c)
reads `finish_receipt.json` beside the manifest. The script emits this schema:

```json
{
  "receiptVersion": "1.0.0",
  "manifestPath": "/installed/pack/modern_asset_manifest.json",
  "manifestHashFnv1a": "12345678",
  "reviewer": "operator",
  "reviewedAtUtc": "2026-12-11T12:00:00Z",
  "gateTarget": "FINISHED_REAL",
  "reviewedSlots": [
    "wall_d3_carved_hero_01", "floor_plain_hero_01", "floor_pit_hero_01",
    "creature_demon_hero_01", "champion_warrior_hero_01", "door_hero_01",
    "field_teleporter_hero_01"
  ],
  "notes": "Review evidence belongs here."
}
```

`manifestHashFnv1a` is eight hexadecimal digits for FNV-1a 32-bit over the
exact manifest file bytes (offset basis 2166136261, multiplier 16777619,
modulo 2^32). It is not SHA-256 or a per-PNG checksum. Promotion requires a
parseable receipt with a nonzero matching manifest hash, every required ID
in `reviewedSlots`, and the sibling material gate already `FINISHED_REAL`.
Missing, malformed, stale, non-real-material and partial receipts have
separate rejection states. The current parser does not enforce the version,
reviewer, timestamp, manifestPath or gateTarget metadata as review credentials;
it hashes the manifest at the resolved pack root, not an arbitrary receipt path.

There is no signature, reviewer authentication, per-image content binding or
proof that a person inspected the art. The receipt records an assertion about
a manifest. Editing PNG pixels without changing their dimensions and manifest
is outside this hash check. A script-generated receipt is not evidence that
human review occurred.

## What the preparation script actually does

`build_dm1_v22_complete_artpack.py` requires an existing manifest and all seven
existing PNGs. It does not decode `GRAPHICS.DAT`, generate the complete artwork,
build the runtime cache, or perform visual review. Its default `--modern-dir`
is the pack root above. `--install-generated-teleporter PATH` copies an
already supplied PNG into the field slot; it does not generate that image.

The script upserts the seven entries, reads PNG header dimensions, sets the
manifest metadata, writes the manifest, then validates required files and
metadata. `--write-receipt` writes the receipt with `--reviewer` (defaulting to
`USER`, then `operator`). Without that flag no receipt is written.

Crucially, the script currently sets `pbr_hero` for six slots and `gpt-image-2`
for the teleporter. These labels pass its local validation but fail the current
runtime's source-derived-only `REAL` predicate. Successful script output,
even with a receipt, therefore does not demonstrate runtime admission. Changing
labels alone would not establish provenance or complete the Modern art work.

## Pack lookup, cache and presentation

[The shared resolver](../../src/shared/fs_portable_compat.c),
`FSP_ResolveGameModernAssetDir`, derives the asset root from the selected DM1
data directory. Data beneath the configured default originals root, including
its physical symlink target, maps back to that configured profile's logical
asset directory. Custom roots prefer an existing logical sibling manifest,
then an existing physical sibling manifest, otherwise return the logical path.
The material, receipt and modern-asset path setters share this resolver; there
is no search for a `firestaff-dm1-v22-artpack/manifest.json` package.

[The modern asset selector](../../src/dm1v2/dm1_v2_modern_assets_pc34.c)
requires both the material gate and receipt promotion. Its
`m11_v22_best_available_shape_source` additionally checks the installed flag:
V2.2 falls through to V2.1 when unavailable, and a cold EPX cache falls through
to the V2.0 filtered source presentation.

[The in-place consumer](../../src/dm1v2/m11_v22_inplace_draw_pc34.c),
`m11_v22_inplace_draw_init`, independently requires both gates before loading
`v22_inplace_cache.bin` from the selected modern root (or the default HOME path
when no root is set). The binary transports RGBA pixels; PNG presence alone
does not populate it. The loader supports the installed cache layout with
sibling-manifest ID remapping and a legacy test layout, and validates binary
bounds. Neither the manifest receipt nor the preparation script binds the
cache bytes to the PNG contents. Cache availability and correct rendering
therefore require separate verification. No admission here establishes a
complete Modern DM1 art pack or gameplay parity.

## Separate Modern 3D PBR preview admission

The optional Modern 3D renderer has a separate, caller-driven PBR preview
loader in `dm1_modern_pbr_assets.h`. It does not change the V2.2 `REAL`
classification, `FINISHED_REAL` receipt, in-place cache, or Original mode.
The caller supplies an in-memory `Dm1ModernPbrAdmission` descriptor with
`explicitOptIn=1`, provenance `AUTHORED_SYNTHETIC`, and nine PNG paths:
albedo, tangent normal, and roughness for each wall, floor, and door material.
Each descriptor includes exact IHDR dimensions and FNV-1a 64-bit hash of the
whole PNG file. The loader bounds dimensions to 2048 × 2048, file bytes to
16 MiB, checks all nine hashes and decoded dimensions, then owns a 64 × 64
copy of every channel. It binds material IDs 0–2 only after all nine succeed;
otherwise scene procedural maps remain available. The asset owner must
outlive bound scenes and must not be reloaded while they reference its arrays.

The content hashes catch accidental or unannounced file changes. They are
not signatures, proof of source derivation, or human review. The provenance
enum identifies these maps as authored/synthetic, not original
`GRAPHICS.DAT` pixels. No review receipt is written or promoted, and no host
path enables this preview automatically. An operator must provide the
reviewed paths and hashes and explicitly opt in before a host can use it.
