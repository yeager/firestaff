# PC 3.4 creature profiles

ReDMCSB `DUNVIEW.C` F0115 line 5242 subtracts the active member's
direction from the party direction, modulo four. Lines 5321–5331
select a side bitmap for an odd difference when one exists. Lines
5529–5533 reflect the image only for a difference of one. Facing
north, the party sees an eastbound member looking right and a
westbound member looking left. The host previously reversed those
two cases for ordinary GROUP draws. Some per-member ACTIVE paths
already used the source convention.

The DM1 selector now uses this order for species with side bitmaps.
The host retains its previous convention outside the PC34 viewport.
The Modern mesh validator uses the same camera and member directions
as the indexed draw. The G648 Materializer sparks turn in the same
direction as their source profile. No gameplay directions change.

## DOSBox-X comparison

This is a controlled projection check on the retail executable with
a diagnostic dungeon copy. It does not reproduce campaign movement.

1. Copy the English PC 3.4 installation to a private directory. The
   original MD5s were `766450c940651fc021c92fe5d0d0b3a6` for
   DUNGEON.DAT and `fa6b1aa29e191418713bf2cda93d962e` for GRAPHICS.DAT.
2. In the copy, exchange the 16-byte map descriptors for slots 0 and
   8 starting at byte 44, and exchange their corresponding runs of
   column indices after the descriptor table. Set the little-endian
   party word at byte 8 to `23 + (11 << 5)`. This places the north-facing
   party one square behind the existing Ruster group 0x104c at (23,10).
3. Set only the low two bits of byte 15 in GROUP record 76 to 1 (east)
   or 3 (west). Recompute the final little-endian 16-bit sum of all
   preceding bytes. The two copies had MD5s
   `3d47dcf1995a2aaf7e99d8b3cfbbc30f` (east) and
   `1d5b47d143180ab06746b6106c0bf981` (west).
4. Launch DOSBox-X 2026.08.02 with SVGA Paradise, normal 386 core,
   9,000 fixed cycles, aspect correction off and surface output.
   Run `DM -vv -sn -pm`, enter the dungeon and capture the first
   complete G601 before the group turns to G600. The profile lasted
   about 0.16 seconds here. Sample alternate rows and columns of the
   640×400 client image from the top left.
5. Compare the 80×49 rectangle at (72,96) against decoded G601
   (G0219 line 1632). Exclude transparent index 8. The nonblack
   projected RGB values were 4 → (0,219,219), 7 → (0,36,0),
   11 → (109,73,0), 14 → (0,0,73) and 15 → (73,73,73).
   Compare the cyan fork separately across the entire rectangle.

| Member | Matching G601 | Wrong RGB samples out of 1,601 | Wrong RGB samples if reversed | Cyan mask differences, matching / reversed |
| --- | --- | ---: | ---: | ---: |
| East | Unreflected | 0 | 190 | 0 / 20 |
| West | Reflected | 0 | 188 | 0 / 20 |

The dark scene left 132 nonblack samples, including 12 cyan ones.
The host places the rectangle at (72,103), seven rows lower. The
test compares local columns independently of this open anchor issue.
No emulator images or game data are in the repository.

## Regression scope

`test_dm1_v1_creature_render_pc34_compat_integration` checks both
profiles for every side-bearing species, four camera directions,
D1–D3 and both attack requests. The real-media progressive Ruster
test checks every fork coordinate against native G601. Its lighting
is controlled independently of the dark emulator capture.

Focused CPU and OpenGL runs also cover the G614 torch sidestep,
G820/G821 Mummy trio, G821 portal, map 11 Oitu overlap and G648.
Both map 11 views leave six G654 texels behind the flask. The
[ultrawide tests](../dm1/DM1_MODERN_ULTRAWIDE.md#ruster-turns-in-the-side-bands)
verify both Ruster and Demon orientations against walls. The retail
comparison establishes G601 orientation only. Other species use
the same F0115 rule and the ultrawide extensions are host-only.
