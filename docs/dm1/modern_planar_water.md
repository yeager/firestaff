# Modern DM1 planar water

## PC34 puddles

ReDMCSB DUNVIEW.C:916 names floor ornament 8 Puddle. The D1C entry in
G0191 and F0108:3995–3998 selects increment 5. The PC34 graphic is
385 + 8 × 6 + 5 = 438 (DEFS.H:2384). Wall ornament 35 is the fountain.
Its vertical artwork provides no horizontal surface to reflect the room.

Both Modern presenters check the local floor ornament ordinal against
the map's original metadata and the decoded 50 × 15 G438 bitmap. All
217 opaque samples must still belong to the floor, match the current
F0108 marks and agree with the presented indexed frame. The 181 blue
samples (ink 14) can reflect the room. The 36 green samples (ink 6)
keep their previous shading. The renderer checks the central path for
pits and stairs. A wall clips the visible floor.

DUNVIEW.C:8521–8533 draws the item two squares ahead (F0115:7368)
before the nearer floor ornament (F0108:7926). One such item can
remain on the original sprite layer when its rectangle ends above
G438. Every opaque sample must match the final item writer and the
indexed frame. Transparent holes must also agree. The reflected room
excludes this sprite.

DUNVIEW.C:8486 calls F0677:6353 for D3R2 before the nearer walls.
The cheese in this view projects to a 16 × 8 rectangle crossing the
right edge. The G525 check requires 15 clipped opaque samples and a
later wall owner on all 79 remaining opaque samples. Even one surviving
item sample disables this case. Creatures, projectiles, overlapping
items and scenes with mesh primitives still disable the effect.

A D3C chest can remain behind a D2C teleporter. DUNVIEW.C:8499–8521
draws G498 through F0115:6816 before F0113:7386 draws G076. Two
spare overlay values record the actual field inks 4 and 14 when
they overwrite the chest. The original item page still reports only
surviving item samples. Both sets of samples must match the current
indexed frame and together cover the 159 opaque chest samples. The
field and chest remain on the original foreground layer.

The source mask uses a 32 × 32 crop of the 224 × 136 viewport, starting
at (105,96). It applies only to actual horizontal floor hits. A source
floor sample projected over a vertical wall remains dry. Side views
discard this screen-space mask. Scenes without source ownership can
instead specify world cells in `planarWater[z][x]`.

## Reflection

OpenGL mirrors the scene across the floor at Y = −0.5 into a depth-tested
HDR target. This pass uses geometric materials and disables the original
camera's source projection. The floor samples the result with ripple
distortion and a dielectric Fresnel response. The CPU traces reflected
rays against static dungeon walls and ceilings. Both use
`waterTimeSeconds` for the ripple phase.

## Verification

The original PC34 map 0 host test views (16,17) from east and west
and (4,10) from the south. At 896 × 544, CPU and offscreen OpenGL each
changed 2,440 fragments per view before postprocessing. All changes
were on blue samples. Looking north from (4,11), the G526 apple at
(4,9) retained all 28 source samples. All 448 output pixels matched
the dry reference at 4×. Looking south from (4,9), the clipped G525
cheese remained hidden. CPU and OpenGL each changed 2,896 blue
fragments. With the same fixed camera, all 1,264 wall pixels over the
cheese matched the dry output after postprocessing. Comparing a fixed
camera to the live OpenGL view would also measure temporal jitter.
The test rejects altered item and wall ownership, an added primitive,
modified indexed samples and a pit. It checks the lateral mask reset.

On map 1, looking east from (24,29), the field at (26,29) covered
16 chest samples in one phase and 7 in the next. CPU and offscreen
OpenGL changed only the 2,896 blue fragments of the puddle at (25,29)
before postprocessing. All 2,544 output pixels over the projected
chest matched the source EPX colours in both phases. Changing a
field or chest sample or hiding the teleporter disabled reflection.
Distant and side puddles, items overlapping the water and hardware
frame costs remain open.
