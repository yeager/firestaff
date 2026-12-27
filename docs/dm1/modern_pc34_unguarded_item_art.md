# Original PC34 unguarded floor-item art

A bounded original PC34 map-0 scan found a source-visible floor item in the
current Modern eligibility cone at controlled party pose `(1,16,W)`. The
unmodified dungeon owns JUNK Thing `0xe8f2`, absolute cell 3, at `(0,16)`.
F0115 selects GRAPHICS.DAT graphic 527 and draws its native `27×10` indexed
bitmap at source-screen `(72,119)` with transparent index 10. Its source plan
has scale index `-1`, scale units 32, depth palette index 0, and no mirror.

The focused original-media test checks the source Thing and cell, the
no-sensor visible cone used by the Modern host, the exact F0115 plan, and a
bounded RGBA copy. It compares all 129 opaque source pixels with the final
`0x10` viewport bank and active original RGB8 palette; all 129 match. The
copy returns alpha zero for source index 10 and rejects an undersized buffer.

The host now admits this exact source sprite only when both
`FIRESTAFF_DM1_MODERN_3D=1` and
`FIRESTAFF_DM1_MODERN_SOURCE_ITEM=1` are set. It verifies the source Thing,
cell, F0115 graphic and rectangle before copying the in-memory RGBA data.
The camera-facing billboard inverts the current 448×272 preview projection
for this source rectangle. Other visible item poses under this sprite flag
return to classic presentation; the default Modern placeholder path remains
unchanged. This is a one-pose binding, not a general F0115 placement model.

A controlled original-media route ended at map 0 `(1,16,W)`, one champion,
game tick 205 in the classic and both Modern captures. At 640×400, the
sprite's colored silhouette and the classic source art have the same visible
bounding box `(144,238)..(181,251)`; the item remains in front of the floor
and inside its source cell. The sprite-enabled and neutral Modern captures
have zero changed pixels in the top HUD (`y<66`) and right HUD (`x>=448`).
Only the viewport item/placeholder region changed. The capture uses real
PC34 media and public pointer/key inputs, with an offscreen SDL presenter.
With `--debug`, the final item-pose source outcome took 18.668 ms from draw
start to present return on this offscreen host. The 59 route outcomes span
classic fallbacks and other camera poses (0.580 ms median), so this is one
item-pose sample, not a steady-state preview benchmark or a measured delta
against the neutral placeholder.

A separate temporary read-only host timer sampled the last 50 Modern
presentations after the same route settled at `(1,16,W)` (55-second run,
offscreen SDL, CPU renderer, fixed exposure, no TAA/GPU/PBR preview). The
neutral placeholder measured 16.200 ms median and 19.117 ms worst; the source
sprite measured 15.616 ms median and 19.207 ms worst. This paired run does
not establish a reliable speedup, but shows no material frame-time regression.
The two final frames differ in 8,010 viewport pixels, all inside the old
placeholder and new sprite region `(112,237)..(203,337)`; both HUD regions
remain bit-identical. The timer was removed from production source after the
measurement.

At the adjacent source-visible pose `(2,17,W)`, the sprite flag does not
admit the one-pose transform. Its original-media 640×400 presentation is
pixel-identical to the same V2.2 host mode with the Modern flags unset
(zero changed viewport or HUD pixels). The neighboring wall ornament and
floor item therefore retain source ordering and occlusion at this pose.

## Other source poses

The focused original-PC34 test now verifies F0115 graphic 527, scale,
palette, transparent index, RGBA copy, and every opaque pixel in the final
source viewport at five controlled poses:

| Party pose | Source rectangle | Scale index/units | Palette | Opaque pixels surviving |
| --- | --- | --- | --- | --- |
| `(0,16,S)` | `(147,153) 27×10` | `-1/32` | 0 | 129/129 |
| `(0,16,W)` | `(55,153) 27×10` | `-1/32` | 0 | 129/129 |
| `(1,16,W)` | `(72,119) 27×10` | `-1/32` | 0 | 129/129 |
| `(1,17,W)` | `(192,124) 18×6` | `1/21` | 1 | 48/48 |
| `(2,17,W)` | `(166,106) 12×4` | `3/14` | 2 | 26/26 |

The production sprite remains admitted only at `(1,16,W)`. A live Modern
attempt at `(2,17,W)` placed the sprite behind a large Modern wall; the wall
cut off its left half although those source pixels survive in the original
frame. At `(1,17,W)`, Modern geometry hid the item entirely. The same-cell
poses `(0,16,S/W)` are omitted by the current Modern primitive extraction,
which only visits cells ahead of the party. These are geometry and coverage
limits; source ownership alone does not justify admitting those poses.

A read-only initial-dungeon census found no group on map 0. Map 1 contains
group `0x10a9` at `(6,2)`, the first Mummy seen in the public route, but its
nearby live view is still sensor-guarded. Other map 1/2 groups lack a
controlled public-input, guard-eligible source-art pose in this bounded
check. No creature sprite admission changed.

## Wall depth at the two side views

The original map has item corridor square `(0,16)` raw `0x38`, wall `(0,17)`
raw `0x0c`, and corridor squares `(1,17)`/`(2,17)` raw `0x28`. A read-only
448×272 CPU scene receipt, built from these original cells, found the wall
ahead of the item in the source rectangle at both side poses:

| Party pose | Preview item depth | Wall depth/material in item rectangle | Original item pixels surviving |
| --- | ---: | --- | ---: |
| `(2,17,W)` | 2.22 | 1.50 / wall material 0 at x330–342; floor begins x346 | 26/26 |
| `(1,17,W)` | 1.22 | 0.50 / wall material 0 across x382–422 | 48/48 |

ReDMCSB `DUNVIEW.C` F0128 draws the right-side D2R square before the D2C
center wall, and D1R before D1C (`F0120→F0121` and `F0123→F0124`). The
PC34 D2C wall bitmap occupies source x59–164 (zone 709); its item rectangle
starts x166. The D1C wall occupies x32–191 (zone 712); its item rectangle
starts x192. The later center-wall draw therefore cannot overwrite those
right-side item pixels. The focused test asserts these source wall specs and
the final item pixels. The Modern ray wall extends to preview x345 at D2C
and across the full item interval at D1C, exceeding the source bitmap's
right edge.

A single fixed-width wall segment cannot reproduce both source widths under
the Modern camera. At the measured front-face distances 0.50 and 1.50,
perspective would make the nearer wall three times as wide. The source D1C
and D2C bitmaps are 160 and 106 pixels wide, a ratio of about 1.51. A safe
hybrid would need a per-view-square source clip/visibility rule and a
review of adjacent wall seams; changing only this item's depth or one wall
segment would fail another pose.

A bounded CPU prototype clipped only wall cell `(0,17)` to the source D1C
and D2C horizontal zones, then let the ray continue to the next wall. At
both live original-media poses the item silhouette became visible and its
HUD remained unchanged (zero pixels changed outside the viewport versus
paired V2.2 source captures). In both captures the green item pixels had
the same bounding boxes as the source: `(402,250)..(417,259)` at D1R and
`(344,212)..(355,219)` at D2R. The D1C result opened a horizon beside the wall.
At D2C, the wall's right edge became a hard vertical break into open
floor/sky, whereas the source shows adjoining side-wall art. Treating the
map's west boundary as a wall replaced the horizon with a detached second
panel; it did not match the source corridor seam. The prototype was
removed. A correct hybrid needs the source side-square wall material and
compositing order across the full seam, not only the center-wall clip.

## The adjacent side-square layer

ReDMCSB `DUNGEON.C` F0151 returns a wall square beyond the map boundary.
From `(1,17,W)`, source F0128 reaches `(-1,16)` as D2R and draws its wall
zone x149–223 before D1R draws the item x192–209. From `(2,17,W)`, the same
out-of-bounds wall is D3R, zone x134–216, drawn before the D2R item x166–177.
The subsequent D1C/D2C center wall ends immediately before each item.
This far side-square wall bitmap is the surface that visually fills the
right side in the original frames. The focused real-media test now asserts
the D2R/D3R zones overlap their respective item rectangles.

An isolated host prototype copied the original source's complete right
strip after the Modern center-wall render, including that side-wall material
and item. Paired V2.2 original-media captures at both poses showed correct
source pixels on the right, but an abrupt grey source-art/tan Modern-material
seam at x384 (D1C) and x330 (D2C). It also lacked consistent perspective
and lighting across the seam. The prototype was removed. A viable Modern
surface needs a reviewed side-wall material/geometry bridge that matches the
source layer's placement while retaining coherent shading on both sides.

This is a mismatch in the projected center-wall boundary, rather than a
case for changing the item's depth. Moving the billboard in front of the
wall would change its source cell depth; bypassing
depth only for this item would place a sprite on a wall whose Modern shape
already disagrees with the source view. Neither is admitted as a geometry
fix. The one-pose binding and classic fallback remain unchanged.
