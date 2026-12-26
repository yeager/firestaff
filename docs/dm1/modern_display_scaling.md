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
HUD. The presenter tries OpenGL and can render the same side scene on
the CPU. The cached image ranges from 712×200 to 2848×800. SDL fits its
outer bands to the drawable. The middle of this image never replaces
the central canvas or receives pointer input.

## Single floor items in side views

The PC34 side pass accepts a chest (G498), drumstick (G504) or cheese
(G525) when it is the only Thing on all side rays. The original dungeon
record supplies the square, quarter cell, type and subtype. The renderer
checks the PC34 graphic mapping and the reviewed mesh catalog. The original
game has no side viewport at this angle, so the position within the cell
and projected size are estimates. The mesh stands on the floor at the
quarter-cell center, sized from the native image at one cell distance.
Its bounding circle must project outside the central canvas. World depth
determines visibility. Moving or changing the item invalidates the cache.

An item view requires a matching party pose, no central floor-item draws
and no Thieves’ Eye effect. Additional Things, creatures, doors, special
terrain, drawn projectiles or an unsupported side item retain the fitted
central canvas and pillarboxes. These conditions apply to the optional
side presentation. They leave the source game and pickup rules unchanged.

The original-media test compares GPU output with the same view cleared
of the side mesh and checks that changes overlap the CPU item material.
It verifies the full central canvas and HUD with the bands enabled and
disabled. The poses cover map 1 (3,29,W), map 2 (11,20,E) and (26,18,S),
and map 10 (23,16,W). A controlled change to the last item also checks
cache invalidation and rejection of an unsupported subtype.

The aspect tests cover 4K and 7680×2160 drawable dimensions, HiDPI mapping
and the central input transform. The PC34 integration test exercises a
source-empty side view at map 0 (0,5,S) and rejects a special-terrain control.
The scene tests compare off-center projection and depth with an independently
rendered wide reference.
