# DM1 Modern creature reference inventory

The [inventory](dm1-creature-reference-inventory.json) lists the front, side,
back and attack references for every DM1 creature ID (C000–C026). Each
`graphic_id` is a native GRAPHICS.DAT graphic index for the PC 3.4 I34E
edition. It is not a file path or a promise that four independent images exist.

## Source and interpretation

The roster and masks come from
[`dm1_v1_creature_render_pc34_compat.h`](../include/dm1_v1_creature_render_pc34_compat.h).
The native base indices and GraphicInfo values come from the G0219/G0243
aspect table in
[`dm1_v1_creature_render_pc34_compat.c`](../src/dm1/dm1_v1_creature_render_pc34_compat.c).
The ordering follows its `dm1_creature_native_bitmap_index` implementation
and the ReDMCSB DUNVIEW.C F0115 reference documented there.

`native` identifies a separate bitmap selected by the corresponding flag.
`front_reused` means the flag is absent and the original selection falls back
to the front graphic. A mirrored side is not a separate native image. Actual
in-game selection also depends on facing, depth, attack state and mirroring;
the inventory describes available source bitmaps, not animation timing.

## Modeling use

For each creature, inspect all available native views before sculpting. Keep
the original silhouette, anatomy, palette and attack gesture consistent across
views. Where a view is marked `front_reused`, document any artist-authored
interpretation as such. Do not present it as an original reference. Obtain
original pixels only through the authorized local game-media workflow.
This inventory contains indices only and does not distribute game graphics.

Validate with `python3 tools/dm1_creature_reference_inventory.py --check` or
`ctest -R '^dm1_creature_reference_inventory$' --output-on-failure` in a
configured build. After a deliberate source-table change, review the source
and regenerate with `--write`, then rerun the tests. The check verifies
reference metadata. It does not evaluate mesh quality, photorealism, texture
fidelity or runtime rendering.
