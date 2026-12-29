# DM1 creature palette audit

The PC 3.4 source has several distinct color operations. Treating every
creature as one fixed RGB swatch loses information.

## Native source

ReDMCSB DUNVIEW.C G0219 contains the per-type replacement-set selectors.
G0220 defines replacement colors, G0221 and G0222 define the D3 and D2
indexed remaps. F0093 first restores color slots 9 and 10 using sets 8 and
12, then visits the current map's allowed-creature list in order. Each
nonzero selector replaces its corresponding slot. The last writer for each
slot wins, even when that creature is not currently visible. D1 copies
indices directly. D2/D3 use the corresponding derived bitmap remap.
F0337 selects a dungeon-view light palette for the whole viewport. Light
level and distance remapping are separate operations.

The native PC 3.4 creature draw adapter now uses the current map's F0093
owners for D2/D3. Previously it selected replacements from the creature being
drawn. The shared PC 3.4 selector table is checked against all 27 DM1
aspect entries by `tests/test_dm1_creature_palette_source.py`. The existing
F0093 tests cover ordered ownership and restoration. Other platform profiles
retain their existing paths.

## Modern rendering

Modern creature materials are authored linear RGB/PBR values selected by
creature and material slot. Both CPU and GL paths use
`dm1_creature_pose_material`. Some pose-specific colors are authored from
native graphics, including Vexirk attack colors. These materials do not yet
carry a source palette index for every surface, so the native map-owned
replacement and viewport light palettes are not automatically applied to
all Modern surfaces. A global tint would also alter unrelated materials.

For a faithful future mapping, identify each material region's original
indexed colors, retain its map and depth context, and validate both the
native reference and Modern output under different map owners and light
levels. Keep physical lighting and exposure separate from authored albedo.
The present check validates source selectors and tables, not mesh appearance
or visual equivalence.

Run `ctest -R '^dm1_creature_palette_source$' --output-on-failure` in a
configured build, or run `python3 tests/test_dm1_creature_palette_source.py`.
