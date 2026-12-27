# Partial Modern creature ownership

The progressive presenter can retain verified volumetric creatures when full
scene admission fails. It records the last opaque F0115 creature writer at each
source viewport pixel. Later tracked wall, door, ornament and object writes clear
that ownership. Each admitted mesh is bound to the source group, member,
directions and attack state. The visibility masks permit the union of admitted
creature and item pixels plus proven static surfaces. Actual mesh depth resolves
overlap. Unrepresented source pixels remain protected.

The final source color is checked against the projected creature receipt as an
additional guard. Unknown nearby Things, special terrain, overlays, receipt
overflow or inconsistent group data leave creatures on the source fallback.
The original presentation and strict Modern admission remain unchanged.
The display GPU path accumulates temporal history while the camera and source
ownership remain stable. Camera cuts, scene-size changes, presenter changes
and GPU failures discard history. GPU failure rebuilds the scene on the CPU
without jitter.

The optional original-media test uses `FIRESTAFF_DM1_PC34_ARCHIVE`. It checks
source fallback pixels, stale frames, unsupported overlays and a four-member
group. The GL variant also checks a successful GPU presentation and forced CPU
fallback. These checks do not establish coverage for every map or overlay.

## Floor items in partial scenes

The same path records the last opaque F0115 floor-item writer separately from
creatures. A reviewed non-weapon item can use its existing volumetric mesh
when the live Thing, source graphic, square and final source color agree.
Later tracked writes clear the item ownership. Weapons and unreviewed items
retain the source presentation. Unknown nearby Things, special terrain,
projectiles and invalid receipts continue to fail closed.

The PC34 test also exercises a mixed four-creature and item scene at map 2
(28,11), facing west. The GL variant checks that both material classes
rasterize in the CPU renderer, then exercises GPU presentation and forced
CPU fallback. A separate weapon pose verifies that no weapon mesh is admitted.

## Closed door panels in partial scenes

A single centered, closed D1C–D3C panel may use the existing PC34 C696/F0635
panel bitmap and geometry when the source square, door Thing, graphic IDs and
every final F0111 panel pixel agree. Button rectangles remain on the source
lane. The panel overlay uses the shared CPU PBR shader after either CPU or GPU
scene presentation. This preserves the source frame and button while allowing
the panel to receive material lighting.

Door ornaments are composited from the current map’s PC34 ornament table
into the native panel before checking every final panel writer. An ornament
whose bitmap or final source pixels disagree remains on the source fallback.
The test also covers an ornamented panel at map 1 (5,13,E), ordinal 3.

Vertical door states 1–3 also use the verified F0635 zone placement and
source writer comparison. The test changes only the live square state of
original PC34 doors and verifies all three vertical positions on CPU and GPU.
Split-panel states remain on the source lane because the live compositor
comparison did not match in the tested pose.

Animated door sets, open/destroyed states, multiple nearby doors,
mixed objects and unsupported overlays remain on the source fallback. The PC34
test exercises D1C at map 1 (6,2,N) and D3C at map 3
(0,1,S), including GPU presentation, forced CPU fallback and an unsupported
overlay control. D2C uses the same source zone routine but lacks a separately
verified live pose in this test.

## Source-owned doors alongside meshes

A door button or ornament in the view no longer prevents independent creature
and floor-item meshes from being bound. The final ownership page excludes
door pixels and conservatively protected button rectangles. Unbound panels
remain on the source lane, and closed-panel admission retains its separate
bitmap verification. The PC34 test exercises an ornamented door and a
creature at map 5 (18,27,S), checking that the creature changes while the
door's source pixels remain unchanged. CPU, GPU and forced CPU fallback are
covered.

## 4K mixed encounter

Set `FIRESTAFF_PROGRESSIVE_TEST_4K=1` for the PC34 progressive GL test
with `FIRESTAFF_PROGRESSIVE_TEST_GPU=1`. The map 2 (28,11,W) check
compares the complete 3840×2400 GPU canvas after warm-up with and
without material readback. The 2688×1632 viewport uses the same
verified four-mummy and item ownership masks as the 4× check.

The test then enables the Thieves’ Eye admission guard on the same
source frame. It checks every protected pixel against the independently
expanded source image and requires visible RGB differences for both
creature and item materials when the meshes are active. This exercises
the compositor offscreen. Physical display performance remains unmeasured.


## Temporal antialiasing and velocity blur

The live progressive GPU presenter uses Halton jitter and a history weight of
0.85 by default. `FIRESTAFF_DM1_MODERN_TAA=0` disables temporal antialiasing.
Source-identified creature members can carry their previous pose into the
velocity buffer. Discrete party movement and turns are camera cuts, so they
do not create a shutter interval.

Depth-aware velocity blur defaults to strength 0.20. Set
`FIRESTAFF_DM1_MODERN_MOTION_BLUR` to a finite number from 0 to 1 to override
it. Zero disables blur. Invalid values retain the default. Camera jitter is
subtracted from velocity before blur, and the shader rejects invalid
reprojections and samples across depth or material boundaries. Source HUD
and fixed-grid door overlays remain outside the temporal resolve.

The original-media GL test checks the default, disabled and invalid blur
settings alongside temporal cuts and creature pose history. These checks do
not establish perceptual quality or hardware performance for every scene.

## Map 8 Vexirk profiles and casts

ReDMCSB DUNGEON.C F0147 lines 1303–1310 and DUNVIEW.C F0115 lines
5222, 5242–5244, 5299, 5321–5344 and 5529–5533 select a member's
direction, pose and reflection from ACTIVE_GROUP. A centred single
Vexirk has one candidate. The same ownership checks used for the Oitu
require a living GROUP, matching coordinates, one valid active slot
and the matching packed direction. The profile uses world facing.
A reflected frontal cast also reverses the local lateral axis.

The PC34 original-media test uses a mirror recruitment and controlled
party placements. At map 8 (22,25,E) group 0x103b turns and casts on
tick 4 with aspect 0x80. At (1,1,W) group 0x104a casts on tick 6 with
aspect 0xc0. Each route owns 907 G628 samples, then 1088 G627 samples,
then 1471 G630 samples. The indexed Original and Modern viewports agree.
Both full and progressive presentation restore the static background
beneath the original spell trails. Missing wall or floor light there
previously left dark square flecks after the mesh replaced the sprite.

These tests use untouched creature records and native idle updates.
They do not traverse a campaign to map 8 or verify the paired 0x1049.
