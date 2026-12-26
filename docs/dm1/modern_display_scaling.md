# Modern DM1 display scaling

The Modern DM1 canvas retains its authored proportions when the 32:9
preference is selected. Rendering and pointer mapping use the same fitted
central rectangle, including on high-density displays. The saved display
preference remains unchanged. Original mode and other games retain their
existing presentation policy.

On a drawable at least 32:9, the presenter can fill the side bands with
world-space wall, floor and ceiling shading. The central 320×200 source canvas
and HUD retain their existing placement and input mapping. The side pass
projects from the central viewport's optical center, which sits left of the
HUD. It rejects a pose when a side ray encounters source Things, doors,
special terrain or active projectiles. Rejected poses retain the fitted
central canvas and pillarboxes.

The side pass is CPU-rendered at a bounded 712×200 resolution, cached until
the camera, lighting or relevant scene inputs change, and linearly scaled by
SDL. It has no GPU implementation or side-object meshes yet. The central
Modern scene keeps its independent native-scale CPU/GPU rendering. The
side pass is an optional presentation enhancement and does not change
gameplay coordinates or visibility rules.

The aspect tests cover 4K and 7680×2160 drawable dimensions, HiDPI mapping
and the central input transform. The PC34 integration test exercises a
source-empty side view at map 0 (0,5,S) and rejects a special-terrain control.
The scene tests compare off-center projection and depth with an independently
rendered wide reference.
