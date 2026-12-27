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

## Central GPU resolution

The host checks the fitted rectangle in drawable pixels and selects the
smallest supported even scale from 4× through 12× that covers it. The
large progressive renderer requires a working GPU backend. It retains
the original 224×136 ownership page and 320×200 control coordinates.
Mouse, touch and source-to-window mapping use the canvas actually sent
to SDL. The HUD repeats the 2× EPX image. It has no additional source
detail at higher scales.

| Offscreen drawable | Scene target | SDL canvas | Fitted center |
| --- | --- | --- | --- |
| 800×500 | 896×544 | 1280×800 | 800×500 |
| 1600×900 | 1344×816 | 1920×1200 | 1440×900 |
| 3840×2160 | 2688×1632 | 3840×2400 | 3456×2160 |
| 3840×1080 at 32:9 | 1344×816 | 1920×1200 | 1728×1080 |

The original-media host regression checks every HUD pixel, the fitted
rectangle, the GL target dimensions and a pointer and touch round trip.
A failed GPU presentation retries the established 4× path. Set
`FIRESTAFF_PROGRESSIVE_TEST_4K=1` for the two largest cases in
`m11_dm1_modern_progressive_gpu_real`. Fixed scaling that would crop
the larger canvas also keeps the established presenter.

A local offscreen measurement used PC34 map 7 at (30, 20) facing south,
two floor flasks, two warm-up repeats and eight timed presentations of
the same indexed frame. The 1600×900, 3840×2160 and 3840×1080 cases
averaged 10.75, 54.47 and 11.41 ms respectively. Timing included host
composition, GL presentation, SDL upload and the input probe. It excluded
the game simulation and source draw. These numbers describe one scene
on one host. The 3840×2160 case exceeded the 16.67 ms budget for 60 fps.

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
