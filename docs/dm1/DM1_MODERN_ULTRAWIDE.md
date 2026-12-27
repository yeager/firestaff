# Modern DM1 ultrawide presentation

The optional 32:9 Modern presentation retains the original central viewport,
HUD and input mapping. Separate world-only bands are drawn on either side.
A source-map ray walk accepts ordinary corridors with at most one reviewed
floor item or one verified walking Mummy. Additional Things, visible
projectiles, doors and special terrain retain the fitted central canvas.

The lateral image uses an integer scale chosen from the drawable height,
bounded to 4×. Its maximum size is 2848 × 800. The independent OpenGL adapter
renders and presents the bands when the Modern GPU backend is available.
It does not share the central viewport's temporal history. The CPU reference
renders the same world-only scene if the GPU is unavailable or fails. The
CPU scratch allocation is bounded to approximately 83 MiB, plus an RGBA
image of approximately 9 MiB. GPU driver allocations are additional.

The image and its SDL upload are reused while the scene, camera, exposure
and scale remain unchanged. The source visibility gate is still checked
against the current map on every submission. The 4× cap limits memory and
work on large displays. At 2160 drawable lines the bands are still scaled
up for presentation. CPU fallback can be expensive during camera movement.
The bands do not contain source sprites, doors or interactive objects.

## Maximum canvas verification

With the PC 3.4 archive and an OpenGL-capable test build, set
`FIRESTAFF_PROGRESSIVE_TEST_GPU=1` and
`FIRESTAFF_PROGRESSIVE_TEST_4K=1` when running the Modern progressive
original-media test. The additional case exercises the 2688 × 1632 viewport
and 3840 × 2400 canvas used before fitting to a 4K drawable. It verifies GPU
presentation and source admission. It does not measure sustained frame rate
or the final physical display scaling.

## A single Mummy in the side bands

The PC34 224×136 viewport has no lateral sprites to sample here. The
renderer uses the native group on the square and its unique active owner.
GROUP.C F0176 line 86 and DUNVIEW.C F0115 line 5244 identify a single
centred creature by cells 0xff. DUNGEON.C F0147 lines 1303–1310 select
the active direction on the party map. The group must be alive and alone
on its square, and both its position and direction must match the active
records. Any nonzero aspect, including a strike, rejects this pass.

G0219 in DUNVIEW.C line 1637 gives the dimensions of G613. The estimated
world scale uses 64×82 pixels at one square, with feet on the floor.
All 16 walk phases fit a radius of 0.183 squares. A quarter-square
clearance from the central canvas keeps the mesh outside the HUD.
The renderer checks each side ray against the scene's solid cells before
using the depth buffer to clip the mesh against walls. Position, facing
and walk phase participate in the lateral image cache. Unchanged frames
reuse the image. No side-band action or hit target is added.

### Original-media regression

The test recruits Tiggy through the mirror and controls entry to map 1
at (26,17,W). Native idle updates move Mummy 0x1005. At a 1600×450
drawable the side target is 2136×600. The GPU comparison uses the same
scene without the mesh. The CPU reference uses a 712×200 material page.

| Update | Mummy position | Facing | Right band |
| --- | --- | --- | --- |
| 1 | (24,13) | North | Rear view |
| 2 | (24,14) | West | Hidden by the corner |
| 20 | (24,14) | North | Still hidden |
| 52, 53 | (25,15) | South | Visible, walk phase changes |
| 72 | (25,16) | South | Bounds reach the central canvas, so the bands are rejected |

Both hidden poses produced zero CPU creature samples and no changed GPU
pixels. The central 1280×800 canvas was byte-identical with and without
side rendering. The test also checks stale ownership, a dead member,
a second member or Thing, mismatched wall geometry, repeated frames and
forced GPU failure. This covers the right-side route after controlled
map entry. Left-side movement, combat and physical monitor scaling remain
unverified.
