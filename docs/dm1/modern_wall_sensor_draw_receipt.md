# Source wall sensor draw receipt

The read-only `M11_Dm1WallSensorDrawFrameReceipt` records each F0172-selected sensor ornament that reaches the F0107 host material blit in a dispatched F0128 frame. Each entry contains the source cell, sensor thing, view-wall index, and the number of destination pixels changed by that blit. The frame tuple and overflow flag make an absent entry meaningful only for the matching complete source frame. The receipt resets with the other inscription material receipts. It does not change dungeon state, discovery, or Modern eligibility.

An original PC34 public-input Hall route reached map 0 party (5,9,W), with floor junk `0x2894` visible in front. The full source plan dispatched without receipt overflow. Sensor `0x4c3f` at (3,9) reached F0107 view wall 8 and changed 644 pixels at that point. Sensor `0x0c40` at (1,4), which independently triggers the current conservative Modern guard, had no F0107 blit in that frame. The 644 changed pixels are before later source draws; this receipt alone cannot establish their contribution to the final viewport. The Modern guard remains unchanged, and CPU/GPU/classic captures at this pose still use the identical classic fallback.

The original-media wall-ornament test checks that a known sensor-owned ornament at map 0 party (4,15,N) appears in the receipt as thing `0x4c07` with the correct source cell and view wall. The ordinary receipt's change count is zero when source debug capture is disabled; the optional final comparison probe measures 526 actual changed pixels at that pose. This shows why an unpopulated change count cannot be read as no draw. This validates the instrumentation path; a later final-frame visibility proof is still required before any guard refinement.

The dedicated `m11_dm1_wall_sensor_draw_receipt_pc34` CTest executes just the original-media receipt path. The older mixed Atari/PC34 test originally exited at its fake-wall case before the receipt route. The verified PC34 DUNGEON.DAT has raw `0xc8` at map 2 (29,25), `0xc0` at map 1 (14,29), and `0xc4` at map 11 (24,9); its fixture named Y coordinates two rows early. ReDMCSB DUNGEON.C F0172 also skips random ornaments on 3.x fake walls, even when the square carries the random-ornament bit. A separate original-PC34 fake-wall CTest now checks those source coordinates and the absent random ordinal. The broad mixed-media test has another later failure and is not the gate for this correction.

The later PC34 C127 front-mirror fixture also had a stale RGB assumption. Its original GRAPHICS.DAT (MD5 `fa6b1aa29e191418713bf2cda93d962e`) records 1093/737 locate the native mirror and portrait at `(112,51)`/`(0,35)`, and the raster comparison matches. On Hall map 0 the original DUNGEON.DAT allows no creature types, so ReDMCSB DUNVIEW.C F0093/F0097 installs VIDEODRV.C G8175 default replacement sets 8 and 12 for viewport colors 9 and 10. VIDEODRV.C G8175 row C00_LIGHT0 supplies set 8 color 9 as six-bit `(0x38,0x28,0x00)` and set 12 color 10 as `(0x30,0x20,0x18)`; DUNVIEW.C F0093/F0097 installs them in the dungeon palette. The fixture had compared color 10 to the unreplaced G9010 table. It now checks the source six-bit replacement values and runs its presentation check with SDL's offscreen driver in a separate original-PC34 CTest.

The later live Hall wall-ornament fixture was stale too. At original-media party pose map 0 `(4,15,N)`, source sensor thing `0x4c07` at `(3,14)` selects ordinal 8. The Hall map's ordinal table maps slot 8 to global ornament 46. ReDMCSB DUNVIEW.C F0107 selects the following front native bitmap for PC34 view-wall 10, so GRAPHICS.DAT graphic 352 draws at `(34,67)` with size `24×53`; an isolated original-pixel oracle finds 534 opaque pixels. The old fixture expected ordinal 7, global 38, side graphic 335, and `(36,74)` size `20×40`. Its palette comparison also missed the Hall's source color 9/10 replacements. The focused `m11_dm1_live_wall_ornament_pc34` CTest checks the corrected source receipt, original raster, and palette. Production rendering and the Modern guard are unchanged.

With these focused fixture corrections and `SDL_VIDEODRIVER=offscreen`, the broad mixed-media test proceeds through the live ornament and PC34 door checks. It then exits in its separate `check_original_pc34_d0_walls` production-route check. That failure was not investigated in this bounded ornament audit; the focused source-ornament gate passes.

The remaining PC34 D0 wall route failed at its palette assertion before checking wall pixels. Its `G9010` comparison also omitted ReDMCSB's F0093/G8175 replacements for Hall colors 9 and 10. The corrected original-media check still compares the complete source C716/C717 D0 rasters and exposed C710/C711 pixels at `(1,3,S)` and `(1,4,S)`, including both parity states and the accepted move. It passes through both the catalog and direct DUNGEON.DAT launch paths; the focused `m11_dm1_d0_walls_pc34` CTest checks both. Production wall rendering is unchanged.

## Final F0128 comparison probe

Set `FIRESTAFF_DM1_SENSOR_FINAL_THING` to a source Thing ID to opt into one read-only probe. The host captures the 320×200 indexed framebuffer immediately before and after that sensor's F0107 blit, then compares changed viewport pixels with the fully composed F0128 page before palette transport. Its entry reports changed pixels, final pixels with the same index, and final pixels with a different index. The default path does not copy pixels. The comparison never affects dungeon state or Modern admission.

A different final index proves that a later source step replaced that changed pixel. A matching index is only a possible survivor: a later wall, object, or UI blit can write the same index. The current source scheduler does not publish per-pixel last-writer identity or an alpha/coverage mask for every later blit, so this receipt cannot prove positive final ownership. The Modern guard remains fail-closed even if a candidate's far sensor has no F0107 entry.

Original PC34 public-input captures produced complete, non-overflowed source frames at two guarded primitive poses:

| Pose | F0107 sensor draw | Changed pixels | Same-index candidates at F0128 end | Definitely replaced pixels | Guard sensor F0107 draw |
| --- | --- | ---: | ---: | ---: | --- |
| Hall item, map 0 `(5,9,W)` | `0x4c3f` at `(3,9)` | 644 | 644 | 0 | `0x0c40` absent |
| Mummy, map 1 `(6,1,S)` | `0x0e6d` at `(6,4)` | 23 | 5 | 18 | `0x8c03` absent |

The Hall count does not establish that the sensor owns 644 final pixels. The Mummy count proves that at least 18 of its 23 changed pixels were overwritten by later source drawing. Neither result proves the final source viewport omits the far guarded sensor's visual contribution, because F0107 absence only covers sensor ornament blits, and matching indexed pixels lack last-writer identity. Both poses retain classic fallback. The focused `m11_dm1_wall_sensor_final_compare_pc34` CTest checks the probe with original PC34 media at `(4,15,N)`: 526 changed pixels, 521 same-index candidates, 5 definitely replaced pixels.

## Opaque F0107 store count

`opaqueWritePixelCount` records every store made by the PC34 F0107 ornament
raster after scaling, clipping, palette mapping, and transparent-color testing.
Unlike `changedPixelCount`, it includes stores that write the existing palette
index. It is source write evidence for that ornament draw, not final-pixel
ownership: later F0128 operations can still replace those pixels, even with
the same index. The test for sensor `0x4c07` checks that the count is nonzero
and at least the changed-pixel count.

The authentic map1 `(0,19,E)` five-creature diagnostic has a complete,
non-overflowed sensor draw frame. Sensor `0x0c20` at `(3,15)` has no F0107 draw
entry, so it makes no F0107 ornament raster stores in that frame. This does
not prove all possible sensor-related or later visual writes absent; the
Modern guard remains closed at this pose.
