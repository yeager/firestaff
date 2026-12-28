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
keep their previous shading. Views with creatures, items, projectiles
or other scene primitives are excluded. The renderer also checks the
central path for pits and stairs. A wall clips the visible floor.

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

The original PC34 map 0 host test views (16,17) from east and west.
At 896 × 544, CPU and offscreen OpenGL each changed 2,440 fragments per
view before postprocessing. All changes were on blue samples. The test
also checks the occupied view of (4,10), a modified indexed sample, a
pit and the lateral mask reset. Distant and side puddles, occupied
views and hardware frame costs remain open.
