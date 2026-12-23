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
