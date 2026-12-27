# Authenticated map1 floor color study

ReDMCSB `DUNVIEW.C F0098:2962-3002` selects the original map1 floor
graphic G78. Modern DM1 uses a PBR floor material whose base color is too
bright in the authenticated PC34 poses below. The opt-in
`FIRESTAFF_DM1_MODERN_MAP1_FLOOR_CALIBRATION=1` scales that material's base
color to 20%. It requires `FIRESTAFF_DM1_MODERN_SOURCE_SURFACE=1` and a
same-frame source ownership receipt at T447, the floor Arrow, the two-weapon
pile, or the Arrow projectile. The normal and roughness maps remain active.

The reference is the hash-pinned original PC34 archive. Error is mean
absolute RGB difference per channel on pixels classified as floor by the
source ownership page. `FIRESTAFF_DM1_MODERN_CAMERA_KEY_LIGHT=1` was active
in both columns.

| Pose | Before | Calibrated |
| --- | ---: | ---: |
| T447 first Mummy, (6,0,S) | 94.014 | 52.919 |
| Two floor weapons, (7,5,E) | 107.312 | 48.013 |
| Arrow flight, (11,5,W) | 124.417 | 99.494 |

The initial Arrow view had only 11,400 of 26,532 source floor pixels on
the floor material. The missing 15,132 pixels were all generic Screamer
material 4, not door geometry. The source cutout fix described below
restores all 26,532 floor pixels; the two-weapon view has 25,356 of 25,356.

The live original-media test preserves the two-weapon 728-pixel and Arrow
348-pixel object masks, with zero CPU/GPU owner mismatches. HUD pixels
outside the dungeon viewport are unchanged. CPU/GPU presented floor RGB
MAE is 4.099 in the weapon view and 2.161 in the Arrow view. The original
Arrow throw still moves the source C14/C49 projectile and reduces the
Screamer from 56 to 31 HP. The T447 capture keeps the Mummy MAE at 22.646
and outside-view pixels unchanged. The calibration stays opt-in while
broader gameplay parity is investigated.

At the Arrow T11 frame, F0128 owns Thing `0x1002`, G603, destination
`(80,84)` at 64×60. The projected RGBA FNV-1a hash is `dfcc51e3` with
2,014 opaque source pixels. The bounded live Modern cutout produces the
exact 8,056 doubled-pixel mask. With it, calibrated floor RGB MAE is
48.427 on CPU and 51.834 on hidden GPU, compared with 99.494 before the
cutout. CPU/GPU floor RGB MAE is 4.115; object owner mismatch remains zero.
