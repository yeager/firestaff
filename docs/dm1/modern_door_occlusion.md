# Modern closed door side-wall depth

At original PC34 map0 party `(1,3,N)`, the source square `(1,2)` is a closed
door, the party square is an inactive teleporter, and the neighboring x=0/2
cells are solid walls. The recorded classic viewport
`/home/yeager/Dokument/ChatGPT/Github/firestaff/.codex-scratch/modern-door-classic/firestaff-presented-20261222-223137.png`
shows side walls framing the door. ReDMCSB `DUNVIEW.C` F0116 and F0128 draw
near wall squares over more distant content; the
`docs/reports/dm1-v1-redmcsb-viewport-occlusion-probe-2026-05-08.md` receipt
documents the far-to-near order and early return on blocking wall squares.

The CPU ray marcher previously entered the door cell and advanced the hit
to its center without checking the other axis. On oblique rays, this put a
stone jamb through an adjacent near wall. The GPU depth buffer correctly
kept the wall in front, creating the right-side color and depth difference.
The CPU marcher now checks the other grid boundary before the recessed door
plane and chooses a solid side wall if it is nearer. The door remains at the
cell center where no wall blocks it. This changes only the optional Modern
scene renderer; the classic path and host door fallback are unchanged.

The 448×272 exact-grid hidden GL fixture reports 120,063 shared pixels,
0.0077 tile mean depth difference, 0.0070 linear HDR RGB difference on
shared materials, 536/121,856 material mismatches, and 45 matching near
side-wall pixels on the right. Twelve warm iterations averaged 11.403 ms
CPU and 3.901 ms GPU including readback on local software GL. The fixture
tests source cell geometry, not original-media textures or final HUD. The
host should keep routing closed doors to CPU until a live original-media
same-pose full-frame comparison confirms appearance and visibility.

## Original-media live comparison

An isolated Release build of integrated main `46c73d9e22` used the original
PC34 archive and two real HUD left-turn clicks to reach map0 `(1,3,N)`.
The captured classic, Modern CPU, and GPU diagnostic images are local scratch
evidence under `dm1-modern-door-live/.codex-scratch/door-live/{classic,cpu,gpu}.png`.
A temporary diagnostic flag bypassed only the GPU door
gate for the GPU capture; it was removed after testing and is not committed.
The regular `FIRESTAFF_DM1_MODERN_GPU=1` run still produced a pixel-identical
CPU fallback image (RGB SHA-256
`a839ae538b290a419c56ba17c5aba36917c5baee8f486a84f4bd44ce3a4b7275`).

At the 448×272 viewport `(0,66)` the prior CPU/GPU RGB MAE was
12.486/255; after the CPU depth fix it is 5.396/255. The prior right-side
region `(370,100)-(448,300)` was 37.486/255; it is now 9.993/255.
The GPU image is byte-identical to the prior GPU capture. HUD RGB is exact
across classic, CPU, and GPU. The classic image visibly draws both near
side walls around the closed door. In the new Modern images the dark right
side wall begins at x=407 in CPU and x=413 in GPU across y=100–299. Their
dark-wall masks overlap 7,000/8,200 pixels (IoU 0.854). The door center
region CPU/GPU MAE is 1.821/255.

The remaining six-pixel right edge and different frame width are visible;
GPU door replacement is not yet admitted. The GPU stone jamb's projection
and depth need a source-aligned correction and another live comparison.
The default closed-door CPU gate remains in place.

## GPU stone-frame projection correction

The remaining six-pixel edge came from the GPU frame vertices being advanced
0.035 tile toward the camera. The CPU stone depth adjustment does not move
its ray's x/z projection, so the GPU frame became wider and covered the
near side wall until x=413. Keeping GPU stone vertices on the door center
plane lets the adjacent wall win at x=407. A temporary live depth probe at
row 136 measured x=407 as 0.9955 tile in CPU and GPU after correction;
before correction GPU reported 0.9650 tile there. The diagnostic host probe
was removed after capture.

At the same original-media pose, viewport CPU/GPU RGB MAE improved from
5.396 to 2.335/255 and the right region from 9.993 to 2.507/255. The
right dark-wall mask starts at x=407 in both images and overlaps exactly
in the sampled y=100–299 span. The center door region remains 1.821/255.
The corrected GPU capture is local scratch evidence at
`dm1-modern-door-live/.codex-scratch/door-live/gpu-flush.png`.
The exact-grid 448×272 hidden GL fixture now reports 0.0089 tile depth MAE,
0.0023 linear HDR RGB MAE on shared materials, and 536 material-ID
mismatches of 121,856 pixels. Twelve warm iterations averaged 11.163 ms
CPU and 3.127 ms GPU including readback on local software GL. The test
asserts the x=407 wall-depth match. The host still gates visible closed
doors to CPU; admitting GPU doors requires broader door variants and source
object state coverage.

## Authenticated PC34 door variants

A read-only census of the original PC34 `DUNGEON.DAT` through the loaded
Firestaff world found 170 door squares on 14 maps: 160 in closed state 4
(82 with orientation bit 3 clear, 78 set) and 10 in open state 0 (4 clear,
6 set). The common authored adjacency is a passage flanked by side walls:
74 closed orientation-0 squares have north/south walls and east/west
corridors; 59 closed orientation-1 squares have east/west walls and
north/south corridors. Other cells include pits, stairs, doors, or map
boundaries next to the door. Map 0 contains closed raw `0x9c` at `(1,2)`
and `(1,14)`, and raw `0x94` at `(5,9)`.

Map 0's decoded door things demonstrate that square orientation alone is
insufficient: `(1,2)` has art set 0, ornament 1, vertical 0, button 0;
`(1,14)` has art set 1, ornament 0, vertical 1, button 1; `(5,9)` has
art set 0, ornament 0, vertical 1, button 0. `Dm1ModernSourceDoor` now
records the raw square and these decoded fields for each map door. The
record is read-only; CPU/GPU renderers still use their generic prototype
and the host continues rejecting visible button doors and routing all
closed doors to CPU.

Four 448×272 exact-grid fixtures approach a flanked closed door from both
sides of each source orientation. Before the door-cell floor correction,
shared-material depth MAE was 0.0047 tile but material-ID mismatches were
6,581–6,603 of 121,856 pixels (about 5.4%). In the first pose all 6,591
mismatches were CPU floor versus GPU clear background (material ID zero,
depth about 64 tiles); none were door versus wall. The source orientation bit,
vertical door mode, art set, ornament, and button also need validated
view-dependent appearance before any broader door admission.

The new source metadata bridge does not change rendering. An original-media
map0 Modern CPU screenshot after the bridge has the same RGB SHA-256 as
before it: `a839ae538b290a419c56ba17c5aba36917c5baee8f486a84f4bd44ce3a4b7275`.

## Recessed door floor and ceiling

The GPU door-cell mesh had only the recessed slab and stone frame. At a
two-cell approach the CPU ray can hit the floor or ceiling in the front
half of the door cell, before reaching the slab. The GPU then returned
clear depth and material zero. Adding door-cell floor and ceiling quads
is consistent with the classic view's visible floor/ceiling leading to
the door and does not change the source state or door art.

After the correction, the four approach fixtures have 0–50 material-ID
mismatches of 121,856 pixels and 0.0042 tile shared-depth MAE. The fixture
asserts that a bottom-center pixel in the front half of the door cell has
the floor material and finite depth on both renderers. The live original
PC34 map0 `(1,3,N)` GPU screenshot is byte-identical to the prior GPU
capture; its closer pose does not expose the missing surface. The host
closed-door GPU gate stays in place because orientation, vertical door
mode, art set, ornament, and button presentation are not yet source-verified.

## Source front and side aspect

ReDMCSB `DUNGEON.C` F0172 (lines 2693–2707) compares the door square's
orientation bit 3 with the party direction parity. Equal parity produces
`DOOR_SIDE`; unequal parity produces `DOOR_FRONT`. Its `DUNVIEW.C`
F0116–F0127 side path draws floor ornament and things like a corridor,
while the front path draws the door frame and bitmap between two thing
passes. Firestaff's source classifier in
`src/dm1/dm1_v1_dungeon_square_structs_pc34_compat.c` implements that same
rule. The previous optional Modern CPU/GPU renderers treated any solid
sourceClass 4 square as a front slab, regardless of preserved raw bit 3.

The renderers now use `Dm1ModernSourceDoor.rawSquare` when present. A side
aspect traverses the door cell as corridor for the CPU ray and submits
floor/ceiling without a slab on GPU. A front aspect retains the recessed
slab. Four hidden 448×272 raw-square fixtures cover `0x94` and `0x9c`
from front and side axes. Front center depth is 2.000 tile CPU and 1.994
GPU; side center depth is 9.500 or 24.500 tile and agrees across renderers.
The original PC34 map0 `(1,3,N)` front-door CPU screenshot remains byte
identical after this rule, with RGB SHA-256
`a839ae538b290a419c56ba17c5aba36917c5baee8f486a84f4bd44ce3a4b7275`.

The next blocker is authored appearance. Source map0 door `(1,2)` already
has ornament 1 and door thing vertical 0; `(1,14)` uses art set 1,
vertical 1, and a button. The generic Modern slab consumes none of those
fields. The source front path's bitmap and ornament composition has no
validated Modern material binding or equivalent geometry yet. Keep the
host's visible closed-door GPU fallback until that source appearance and
both thing passes are checked in live original-media poses.

## Source panel IDs and appearance boundary

ReDMCSB `DUNGEON.C` F0174 copies `Map.DoorSet0/1`, and `DUNVIEW.C`
F0095/F0111 selects a panel by the door thing's one-bit Type, map door set,
and D1/D2/D3 depth. Firestaff's
`dm1_v1_door_panel_graphic_for_current_map_depth_pc34` is the established
source selector. The read-only Modern source door record now carries the
resolved map set and three graphic IDs. It does not load or redraw the
private panel image, and renderers still use the neutral slab.

An original PC34 map0 runtime receipt resolved `(1,2)` as Type 0,
DoorSet 0, D1/D2/D3 graphics 248/247/246, ornament 1, vertical 0,
button 0. `(1,14)` is Type 1, DoorSet 1, graphics 251/250/249,
ornament 0, vertical 1, button 1. `(5,9)` is Type 0, DoorSet 0,
graphics 248/247/246, ornament 0, vertical 1, button 0. The setter
rejects an invalid or incomplete graphic triple atomically, and a focused
test covers the three combinations. The original-media default Modern
CPU front-door image remains byte-identical because this is metadata only.

The next required slice is a source-owned, palette-correct panel/ornament
image binding with lifetime ownership, followed by source F0110 button
placement and F0115 rear/front object ordering. Current `Dm1ModernTexture`
cannot select a distinct door panel per source square, and the GL material
array is material-wide. The classic renderer owns source index/palette
composition and transparent blits; copying its final viewport pixels into
Modern would not provide a geometric material contract. Keep the host GPU
closed-door gate until those per-door image and visibility paths have
original-media comparisons.
