# Modern creature draw receipts

ReDMCSB `DUNVIEW.C F0115/F0128` selects each PC34 creature bitmap and
projects it in source draw order. With
`FIRESTAFF_DM1_MODERN_CREATURE_DRAWS=1`, the opt-in Modern presenter reads
the bounded same-frame F0115 draw list. Each cutout is matched to a live
C04 group Thing and its creature ordinal at the receipt's source map cell.
The source rectangle and projected RGBA become the camera-facing primitive.
The binding also requires `FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1` and a
current source ownership page.

The presenter rejects list overflow, invalid or duplicate identities,
unbounded rectangles, insufficient sprite storage, and any source draw that
cannot be matched to a live group. After CPU or GPU rendering, it compares
the complete creature material mask to the source cutout union at doubled
resolution. A mismatch falls back to Classic. A zero-draw source list
removes generic creature billboards for that authenticated frame. Without
the flag, the existing exact T447 and Arrow bindings remain active.

The hash-pinned original PC34 archive verifies these admitted views:

| View | Source creature | Rendered mask | Result |
| --- | --- | ---: | --- |
| T447 first Mummy `(6,0,S)` | `0x10a9`, G613 | 7,520 pixels | Exact source mask; floor RGB MAE 52.919, Mummy MAE 22.646, unchanged HUD |
| Arrow T11 `(11,5,W)` | `0x1002`, G603 | 8,056 pixels | Exact source mask; 26,532/26,532 source floor pixels restored |
| Arrow T12 `(11,5,W)` | `0x1002`, G603 | 8,056 pixels | Exact source mask; projectile mask remains 348 pixels |

The Arrow CPU and hidden GPU object owner pages match exactly on both
flight frames. T11 CPU/GPU presented floor RGB MAE is 4.115. The original
throw still reduces the Screamer from 56 to 31 HP and transfers Arrow
ownership through the source C14/C49 lifecycle. The isolated T447 GL
fixture also retains its exact Mummy mask.

A separate authentic map1 camera pose `(0,19,E)` records five ordered
source creature draws from two C04 groups. The current Modern host rejects
that visual state even without this flag. Those five receipts establish
multi-creature source capture, not live Modern admission. Broader geometry
and object presentation still need verification before default use.
