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
