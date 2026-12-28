## CSB Modern HDR world readback

The panoramic HDR presenter can read only the world spans outside the
three source HUD rectangles. It composites the HUD afterward as before.
The path is limited to at least 1080p, at most four spans and at least
35 percent HUD coverage. A failed span read is replaced by a full read.
The float fallback and wide layouts with little HUD coverage retain
the full readback.

The F31E/J original-media GL test compared the complete binary16 image
after HUD composition. All pixels matched the full readback on default
and software GL. Layout tests cover both language layouts at native,
1080p, 4K and 32:9 dimensions, including disjointness and coverage.

A private synthetic RGBA16F texture probe measured readback plus HUD
composition, excluding scene rendering and SDL upload. Across three
warm runs at 3840 by 2160, median five-frame averages were 4.97 ms for
full reads and 4.25 ms for spans on the local default GPU. At 7680 by
2160 they were 9.08 and 9.42 ms. This motivated retaining full reads
when the HUD occupies less of the screen. Physical HDR output and
sustained performance remain unverified.

## CSB Modern G546 rock distance model

GPT-6.3 Astra and Bob corrected the G546 rock's inward-facing cap and
restored its dark seam and pale fracture edges. The CSB source uses
G546 at 13 by 7 pixels in both F31 editions, with FNV-1a `fd6dd8bb`.
The separate distance model uses 728 triangles versus 1,544 near the
camera. Strict Bob checks verified the closed stone and six chips.

The near and far projections matched all 91 source pixel centers
under the documented shadow interpretation. The original F31E/J
floor and flight probes passed on default and software GL, including
restoration after switching back to the near model. Natural throws
and matched Tsugaru motion remain open.

## CSB Modern panoramic HDR timing

The adaptive HDR presenter now measures the private GL draw with
nonblocking elapsed queries when available. Full-size readback and SDL
upload do not shrink with scene scale. Invalid driver results disable
the query path and reset the controller's sample window before falling
back to completed draw and readback wall time.

F31E/J original-media HDR tests passed with both default and software
GL. The default driver returned usable samples of 0.877 and 1.339 ms
in this run. Software GL returned invalid elapsed values and exercised
the fallback signal. The timer validation and M11 build also passed.
These controlled samples do not establish physical HDR output or
sustained 4K performance.

## CSB Modern native-aperture door layers

The F31 Modern viewport now uses the same scene composition at native and
wide aspects. ReDMCSB DUNVIEW.C F0121 draws the frame and calls
F0110 for the button separately. The native path previously omitted these layers at the Tsugaru
door pose on map 0 (17,6) east. Shared-texture output now retains them too.

The original-media GL test passed for F31E and F31J at 448 by 272 and
32:9. It checks matching native and wide composition at equal dimensions,
matching shared-texture output and a visible change when the button is
removed. The previous native path failed the composition check. The Modern
GL tests also passed. This establishes layer coverage at the tested pose.

A private 448 by 272 F31E door probe timed 20 completed readback frames
per run. Three repeat runs averaged 1.93 to 1.95 ms per frame on the new
path and 1.40 to 1.49 ms on the legacy path. The scene grew from 77 to
128 quads. This short controlled test excludes SDL presentation and does
not establish sustained performance or wider scene parity.

## CSB Modern view from the Rockpile stairs

F31E and F31J G114 measure 30 by 44 pixels. F0127 places the two halves
at (0,58) and (194,58) in zones C811 and C812. The former full-width
upward steps hid everything directly ahead. The occupied front-facing
upward stair now uses three steps on each side of an open landing.
The central 164 source columns stay clear. This is a Modern interpretation
of the native artwork. Side views, descents and other cells are unchanged.

The natural Slogar route drew all 27 sampled frames in each edition.
At 640 by 400, the dark landing changed from no visible attack to two
red arcs, then one. The original wide mesh test checks the landing
projection and compares central geometry against the 32:9 mesh.
The focused mesh test covers all four directions, stair orientations,
windings and both slopes. The route and visual limitations are recorded
in [the capture guide](docs/csb/TSUGARU_CAPTURE.md#slogar-and-the-rockpile-stairs).

The landing now follows the opaque outline inside G114 instead of filling
its entire bounding box. After F0104/F0105 transparency, the artwork
spans one column at the tip, 30 in the middle and nine at the foot.
The original wide mesh test checks these widths on both sides. Both
editions passed a second 27-frame route check with shared PBR maps and
HDR lighting active. The red attack count stayed unchanged.

## CSB Modern wide message area

The F31E movement panel ends at row 168. Its four spacer rows and
F0696's 320 by 27 C015 now stay together on the left. F31J retains its
224 by 33 text area and full-height right panel. Rendering, capture and
pointer routing share these rectangles. On wider displays the world
continues to the right of the English message area. Rounding the shorter
right panel can move a control edge by one display pixel.

HUD, pointer, SDL, presenter and both original 32:9 integration tests
passed. The two original tests now select the actual C007 origin for
each language. See the [full HUD replay](docs/csb/TSUGARU_CAPTURE.md#wide-message-area-check).

## CSB Modern Slogar mirror

The wide GL viewport now draws the C127 champion portrait over the front
ornament at D1C. It uses F0107, C026 and C696 zone 737. The frame cache
tracks the portrait ordinal, including zero after resurrection. At (16,2)
east in both editions, the original wall test found portrait index 10
and 3,608 changed pixels at 704 by 216. A controlled sensor swap changed
the face and restoring the sensor produced the original frame byte for
byte through the shared texture path.

## CSB Modern mirrored Rockpile combat

F31 G0243 gives C07 GraphicInfo 0x0220. F0115:5466 flips an attack when
aspect bit 0x40 is set even though the ordinary front never flips. Modern
now reflects that member independently and keeps the mirrored bitmap in
a separate cache slot.

The F31E Tsugaru route and both native editions matched 42 position and
facing checkpoints through Slogar's recruitment and stair descent. The
[route notes](docs/csb/TSUGARU_CAPTURE.md#slogar-and-the-rockpile-stairs)
describe the private captures. The central RadeonSI viewport accepted all
27 sampled frames per edition, up from 23. Ticks 70 through 73 included
group 0x1007 with simultaneous 0x80 and 0xc0 attacks. Previously accepted
frames stayed byte-identical. The original scene Things and wide creature
tests passed. The separate stair landing change above restores its visibility.

## CSB Modern Ant Man wall clearance

F31 G0243:710 gives C16 quarter-square occupancy. Packed copies now
shrink only where they exceed 0.48 square. The front narrows from 0.691
to 0.48 and the side from 0.615 to 0.48. Both retain their original
depth and height. The strike also shortens in depth from 0.560 to 0.48.
Reflected copies have a distinct cache identity. Centered singletons and
the model source are unchanged.

In controlled F31E/J MINI map 6 views looking south from (15,18),
members zero and three of group 0x1073 at (15,19) each put 1,044
submitted vertex entries inside the east wall. Neither does now. The 12
accepted RadeonSI views per edition showed no C16 wall crossings after
the change. These cameras were inside occupied group squares. The same
three over-capacity views were unavailable before and after the change.
The scene Things and wide creature tests passed for both editions.

## CSB Modern four-member group identity

F31 MINI map 6 groups 0x1074 and 0x1075 both produced key 0x41d4 for
their fourth member. The renderer correctly rejected duplicate identities
and marked the viewport unhealthy. All CSB creature paths now encode
zero-based member numbers in two bits. The group type already makes the
key nonzero. The focused test covers 1,024 group indices, four members
and invariance under the four cell tags.

Controlled RadeonSI views at (13,17) east and (15,19) north now draw on
both F31E and F31J. These cameras occupy source group squares. Across
15 fixed views per edition, 12 now draw, up from 10 with viewport recovery
between failures. The remaining three exceed the 16-actor limit.

## CSB Modern Viper Demon group spacing

F31 G0243 gives C22 quarter-square occupancy. F0115 distinguishes the
centered singleton from packed cells. The CSB renderer now fits each packed
copy to 0.48 by 0.48 around its cell pivot, reusing the Rockpile transform.
The rear pose narrows from 0.679 to 0.48 square and depth falls from 0.580
to 0.48. Pose height, the shared mesh and centered singletons stay unchanged.

Controlled RadeonSI captures loaded original F31E/J MINI map 0 and activated
the placed groups through F0195. From (15,26) looking south, group 0x1078
at (15,27) occupied cells 0x6c. Edge tests on the submitted triangles found
crossings between four adjacent pairs before the change and none among the
six pairs afterward. Across 40 fixed views, 14 frames changed around the
packed groups. Centered group 0x1027 at (18,4) retained identical frames
from both sides. The focused scene Things and wide creature tests passed
for both editions. This exercise used fixed cameras and original placements.

## CSB Modern 4K and 32:9 scale benchmark

The original-media wide benchmark rendered a controlled corridor on Mesa
26.2.4 AMD RadeonSI. Three shared-output frames at 3840x2160 had median
completion times of 16.36 ms at 55 percent scene scale and 21.60 ms at
70 percent. At 7680x2160 the medians were 72.52 ms and 99.81 ms respectively.
Readback medians were 21.46/25.94 ms and 89.58/118.42 ms.

This short offscreen benchmark excludes physical display presentation and
does not establish sustained frame rate. The ultrawide case remains below
real-time targets on this device. Measure representative gameplay and
presentation before changing the default scale.

## CSB Modern object-as-projectile wide admission

Wide rendering now admits the source-selected Flamitt, Rock and Stick
object aspects. The existing model paths render them in flight. A controlled
F31E/J wide corridor test failed for each before the admission fix and passed
afterward on default and software GL. The probe's fixed-weapon loop now
uses the actual array length, avoiding an out-of-bounds test read.
Natural flight orientation remains unreviewed.

## CSB Modern Flamitt

G536 and the charge icons support an Astra-authored single dark glove.
The source-selected object and inventory behavior remains unchanged.
Geometry and repeat-export checks passed, as did controlled F31E/J GPU
tests on AMD and software GL. The glove interpretation and orientation
still need review in natural encounters.

## CSB F31E visible front stair verification

A controlled Tsugaru position edit and turn at (19,6,S) exposed the
front stair at (19,7). The production native exporter matched all
30,464 viewport pixels with the F31E LIGHT0 palette. The original-media
route test now retains the indexed digest. Natural traversal and D3 stair
parity remain open.

## CSB F0266 distinct-cell projectile pair

F0266 admits two kinetic nonexplosive C49s in distinct cells of one square.
It scans intrusive order and rechecks F0176 after each impact. The tick
suite passed 4,588 checks, including reversed cell ordering. Eighteen
controlled CDATA/CJDATA probes passed. Mixed-square chains and lethal
outcomes remain unverified.

## CSB Modern depth-aware post effects

Motion blur and depth of field now use the same distance-sensitive depth
tolerance as temporal reprojection. F31E/J standard and wide GPU tests
passed on default and software GL. The tests cover rendering and blur
precision, with natural depth-edge quality still open for visual review.

## CSB F0266 same-cell projectile pair

F0266 admits two nonexplosive kinetic C49s in one source or destination
cell. The impact transaction follows list order and rechecks the creature
ordinal. The tick suite passed 4,568 checks. Fourteen controlled
CDATA/CJDATA probes passed, including paired consumption and C30 requests.
Natural timing and lethal outcomes remain unverified.

## CSB Modern Poison Dart

G547 uses an Astra-authored Bob needle, four collars and split tail vanes.
The source floor and flight colors remain distinct. Geometry and repeat-export
checks passed, as did controlled agent views and integrated F31E/J GPU tests
on AMD and software GL. Natural combat remains unreviewed.

## CSB Modern temporal resolve GPU regression

The production temporal shader now has a focused GPU test. Controlled
textures verify near-depth acceptance, far-depth rejection, close
far-depth acceptance and invalid-motion rejection. Default and software
GL passed, as did the F31E/J wide original-media tests. This checks the
resolve logic, with natural ghosting review still open.

## CSB Modern throwing star

G548 uses an Astra-authored Bob mesh with four curved blades and distinct
floor and flight bevel colors. Geometry and repeat-export checks passed.
The agent's controlled views and integrated F31E/J GPU tests passed on AMD
and software GL. Natural combat encounters remain unreviewed.

## CSB F0266 two active projectile impacts

F0266 now resolves one kinetic source C49 followed by one kinetic
destination C49, rechecking the creature cell after the source impact.
The tick suite passed 4,558 checks. Ten controlled CDATA/CJDATA probes
passed, including both projectile consumptions and C30 requests.
Multiple projectiles in a square and lethal outcomes remain unverified.

## CSB Modern temporal depth rejection

Temporal reprojection now tightens the depth threshold with distance.
A GPU helper test checks the bounded, decreasing tolerance. F31E/J wide
and standard GPU tests passed on default and software GL. These checks
cover rendering and stationary/moving blur. Natural disocclusion and
ghosting quality still need visual review.

## CSB Modern wooden stick

G549 now uses an Astra-authored Bob mesh with a hooked tip and forked
branch. Geometry and repeat-export tests passed. The agent's floor and
flight probes and integrated F31E/J GPU tests passed on AMD and software
GL. Natural encounters remain unreviewed.

## CSB F0266 source projectile grace

F0266 skips a source C48 while retaining its link and event, permitting
one active destination C49. The tick suite passed 4,538 checks. The
agent's eight controlled CDATA/CJDATA probes passed, including a source
projectile left behind by moving Chaos. Two active impacts remain guarded.

## CSB F0266 projectile grace events

F0266 skips destination C48 events before resolving F0217 impacts.
The bounded kinetic case retains the projectile link and its exact event,
including when a source C49 is processed first. The tick suite passed
4,486 checks. Six controlled CDATA/CJDATA probes passed. Multiple active
impacts and natural timing remain unverified.

## CSB F31E controlled viewport edge verification

The production native viewport exporter at (19,2,E) matches all 30,464
pixels of the private Tsugaru capture using the F31E LIGHT0 palette. The
previously recorded 207-pixel difference is absent with the full exporter.
The original-media viewport digest test now covers the controlled pose.
Natural traversal and Modern shading are separate checks.

## CSB Modern wooden club

G542 now uses an Astra-authored Bob mesh with bark ridges, branches and
a recessed knot fitted to the original silhouette. Geometry and export
checks passed. The agent's floor and flight probes and the integrated
F31E/J GPU tests passed on AMD and software GL. Natural encounters remain
unreviewed.

## CSB Modern aperture sampling

Depth of field now samples a balanced disk rather than a square pattern.
The shader uses eight taps for small radii and sixteen above four display
pixels. GPU checks verify the full disk stays within the aperture and has
a centered, balanced second moment. F31E/J wide GPU tests passed on
default and software GL. Natural bokeh appearance still needs review.

## CSB Modern post scale with dynamic resolution

Post-processing now measures blur and DOF in display pixels even when the
scene renders at a lower resolution. F31E/J GPU tests compare stationary
and moving frames at both native and 70 percent scene scale. They passed
on the default and software GL paths. Physical display review remains open.

## CSB F0266 occupied destination cells

F0266 now selects the source creature ordinal from the actual occupied
intermediary cell for a bounded destination kinetic C14. The tick suite
passed 4,318 checks, including cell and group layouts. Controlled CDATA
and CJDATA probes passed with centered and injected noncentered groups.
Natural timing, lethal outcomes and mixed projectile chains remain open.

## CSB Modern Rock identity

ReDMCSB assigns G546 to weapon subtype 30, the Rock. The sling uses G510.
Modern now renders G546 with an Astra-authored Bob rock rather than the
previous sling-shaped mesh. The shared-item geometry test and F31E/J GPU
tests passed on AMD and software GL. The agent's controlled tests covered
floor and flight views. Natural encounter comparison remains open.

## CSB Modern post-processing scale

The motion-blur cap now follows render height above 1080p and clips in
pixel space without changing motion direction. The gather increases from
four to at most eight taps as the streak grows. The DOF radius limit
scales with height as well. Ultrawide width does not change either limit.

The production GLSL helper passed GPU checks at 1080p, 2160p, 32:9 and
a small target. F31E/J wide original-media GPU tests passed on AMD and
software GL, including stationary and moving blur checks. A one-frame
AMD benchmark rendered 3840x2160 and 7680x2160 successfully. This does
not establish sustained performance or visual quality on physical displays.

## CSB F0266 adjacent projectile impacts

F0266 handles one owned nonexplosive kinetic destination C14 against
centered single Chaos. The tick suite passed. Controlled CDATA/CJDATA
probes passed with injected source and destination projectiles, checking
consumption, C30 scheduling and relocation. Natural timing and lethal
outcomes remain unverified.

## CSB Modern Stone Club

G543 uses a Bob-authored nine-part fractured stone head and haft, fitted
to the F31 silhouette and material bands. The shared-item test checks
bounds, normals and bands. F31E/J Modern GL tests passed with default and
software rendering. These tests cover the item pipeline, including flight,
but natural encounter appearance still needs visual review.

## CSB Modern side-track colour and emulator comparison

G86 now receives a neutral stone bounce and restrained lighting chroma.
The F31E/J GPU test checks mean channel spread across the near track.
In the F31E controlled view it fell from 58.47 to 7.28 on the 8-bit scale.
Default and software GL and the source-material fallback passed.

A Tsugaru F31E capture at (19,2,E), reached by a position edit and turn,
matched the complete native indexed viewport using the production exporter.
An earlier comparison reported 207 right-edge differences. This checks
native framing, with Modern shading evaluated separately.

## CSB F0225 source projectile impacts

F0225 now resolves a single owned source C14 through the existing F0217
impact transaction before moving Chaos. Unsupported destination and
multiple-projectile chains remain guarded. The local tick suite and F31E/J
controlled original-dungeon probes passed. The probes check projectile
consumption, C30 scheduling and movement with Chaos defense rejecting damage.
Natural impact timing and lethal outcomes remain unverified.

## CSB Modern rising front gates

F31E/J DUNVIEW.C F0111 chooses the vertical crop by state and view
distance for all sets. G246–254 repeat the same 44×38, 64×61 and 96×88
dimensions. The wide renderer now uses G696's inclusive anchors for
sets zero through two as well. This keeps the panel edges and shadows
aligned at D1C, D2C and D3C.

At the original G248 prison gate (18,6), looking east from (17,6),
the old quarter-height approximation missed the last 2, 1 and 2 display
rows at 704×216. With only the gate state controlled in memory, default
GL now detects 7, 12 and 9 changed pixels on the expected last row
relative to the open gate. Software GL also passed. Neither edition
showed changes above the test threshold on the following row.

A private MINI packet check covered 93 vertical gates in sets zero
through two per edition, with 531 controlled D1C crops from 177 adjacent
views. Some viewpoints were teleporters. These checks cover geometry
and shadow bounds without establishing natural movement or timing.

## CSB Modern damaged door materials

F0111 applies G439 after drawing the door. F31E/J both have 3,270
index-9 pixels that retain the underlying panel and 5,178 index-10
cutouts. Modern now tests the damaged coverage first and shades the
surviving pixels with the corresponding G251, G254 or G257 material.
The full closed relief remains absent and the shadow keeps its mask.

At the original prison door (19,2), the controlled D1C test switches
the door state in memory and substitutes the riveted and Ra sets.
At 704×216, only 10 of 789 expected G257 samples were yellow with shared
PBR and 732 without it. Both paths now preserve all 789 with zero spill
into holes. Both editions passed the G251 board and G254 inset checks,
including software GL with shared PBR. Natural destruction timing and
random flips still need verification.

## CSB Modern Ra door

Closed front set-three panels use 18 faceted highlights fitted to the
dense G257 streaks. The original index-10 cutouts remain authoritative.
Bob verified closed solids and four byte-identical repeat exports.

F31E/J GPU tests selected set three in memory at (19,2). G257 decoded
identically in both editions. Relief adds 468 triangles and the test
checked 2,026 streak samples. Shared output matched readback on default
and software GL.

F31E/J prison maps have no Ra doors. The verified MINI.DAT in each
edition contains nine on map 0 and five on map 1, all vertical and
initially closed. The wide renderer now uses F0111's inclusive bottom
anchors for the three rising states. C696 zones 3791–3793 expose
23/45/67 of 88 rows, 3761–3763 expose 17/32/47 of 61, and 3731–3733
expose 11/21/31 of 38. Both editions agreed. The door faces, edges
and shadow use those fractions. Modern still samples G257 at all three
distances and scales the span between the first and last texel centers.

A private packet check placed the camera at 20 adjacent positions across
all 14 doors, including the closed pit east of map 1 (3,14). All 60
controlled crops per edition passed. The prison tests substitute set
three in memory. At 704 by 216 the first moving state previously lit 359
of 501 expected samples with 111 yellow samples in holes. The revised
D1C mask lit all 501 with no spill. The other moving states also had
zero spill. Shared output matched readback on default and software GL.
Wide F31 center panels now reuse the flip that DUNVIEW.C F0111 chooses
with M004_RANDOM(4). The source page records a choice per depth. A new
pose or leaf state invalidates the previous choice. The renderer reflects
the full bitmap before cropping and uses the same mapping for shadows
and the closed panel's relief. A repaint consumes no random numbers.

For both editions the controlled D1C GL test covered all four masks in
each of four leaf positions, with no yellow spill into transparent holes.
Shared and readback frames matched on default and software GL. The
packet test also checked reflected shadow coordinates at D2C and D3C.
A private boot-to-GL check decoded the original graphics at the same
substituted gate. Each of the 32 cases consumed exactly one source draw.
These checks do not establish natural MINI timing. Side views, destroyed
panels and previews without a committed source page remain outside this
handoff.

## CSB Modern round shield

G553 now has its own Bob-authored disc, forged rim and twin grips.
It no longer scales the G509 wooden shield. The F31E/J full GPU probes
and shared-item test passed on default and software GL. The model has
25 closed solids and 1,952 triangles, with repeatable exports.
Its construction is an interpretation of the source silhouette and
still needs a natural encounter comparison with Tsugaru.

The mirrored-normal GPU probe now samples a uniform atlas region so
source-specific door material overrides cannot replace its test normals.

## CSB Modern forged-metal finish

G254 uses source-coordinate forged-metal normals and roughness with
footprint filtering. Its color uses the existing masked tint filter.
The focused GPU test checks bounded normal and roughness variation in the
production shader, and F31E/J door tests passed on default and software GL.
The surface is procedural and natural views still need visual review.

## CSB Modern riveted door

Closed set-two panels have 20 beveled rails around four stepped recesses
and 44 raised heads aligned to G254. The source mask defines the lower
teeth. Bob verified closed solids and byte-identical repeat exports. G248
and G251 also regenerated without changes.

F31E/J GPU tests closed the doorway at (19,2) and selected set two in
memory. All 44 fastener locations showed local contrast at 704x216, with
1,152 additional triangles over the set-three control. Readback and
shared output agreed, including on software GL. Natural encounters remain
unverified.

## CSB Modern render-scale rounding

Whole-percentage GPU scene scales now use integer ceiling arithmetic.
This avoids an extra row or column when a floating-point percentage
rounds just above an exact integer, such as 1440 at 60%. Fractional
scales retain the existing floating-point calculation.

The extent test checks every percentage from 50 to 100 for common 4K
and ultrawide dimensions. F31E/J GPU door regressions also passed.
The one-pixel correction has no measured frame-rate benefit.

## CSB F0225 projectile movement guard

The initial F0225 guard left Chaos relocation unpublished when either
adjacent square contained a projectile. ReDMCSB MOVESENS.C F0267 invokes
F0266 before moving a group on the party map. F0266 can check both source
and destination. The source case is now partly supported as noted above.

The local tick suite passes with source and destination fixtures. F31E/J
original-dungeon probes reject an injected source C14 on an ordinary
corridor without changing the map, RNG or explosions, then pass the
closed-teleporter case. Destination impact resolution remains open.

## CSB Modern side-facing doorway

G86 at C728 now has four pairs of beveled stone blocks flanking a
recessed track in the wide D0C view. The stone material replaces scattered
source dither. Thieves' Eye retains source framing.

F31E/J GPU tests at the original doorway (19,2) facing east passed with
an in-memory orientation control. The 174 extra primitives changed 9,385
pixels inside C728 at 704x216. Readback and shared output agreed, including
on software GL. Bob verified closed parts and byte-identical repeat exports.
An F31E Tsugaru capture at the same pose, reached with a controlled position
edit and a turn, matched the native indexed viewport across columns 90–130.
The production exporter matches the complete viewport at this pose.
This verifies source framing of the track. Modern shading and a naturally
reached route require separate checks.

## CSB Modern front door button

Wide D1C front doors now draw the source button when the live door
record enables it. The button is mounted on the near frame plane and
retains depth testing. Other door views remain open.

F31E/J GPU tests at the natural (17,6) east pose passed, including
visible contrast and projected bounds. CPU and shared output agree.
A Tsugaru comparison showed the button again, but the source door
jamb and lintel still need a separate Modern representation.

## CSB Modern directional swords

Wide C14 sword variants now use the source direction and the existing
sword model. The same floor graphic can occur on a weapon without a
projectile ordinal, which remains excluded.

F31E/J controlled GPU tests passed for nine variants and four headings,
including an off-center D3 sword and stale-event rejection. CPU and
shared output agree. Natural encounters remain open.

## CSB Modern floor tint sampling

The floor tint filter pairs bilinear samples to reduce its interior
texture reads from nine to four. Atlas edges retain the original
individually clamped kernel. Ceiling filtering is unchanged.

F31E/J GPU tests compared the new filter with the prior filter and
CPU reference across orientations and several extents. Wide GPU tests
also passed. A sustained GPU timing improvement has not been measured.

## CSB Modern iron palette

Source door surfaces now use the source palette to tint shared PBR
detail with the same weighting as masonry. Door color is interpolated
inside the source atlas rectangle. Unmasked materials retain their
previous weighting and source alpha still controls cutouts.

The production GLSL test verified that neutral source iron suppresses
the warm shared-map hue. F31E/J wide GPU tests and the (17,6) east
source-pose renders passed. The visual review showed less brown iron.
Material appearance under other lighting remains open.

## CSB F31 natural door capture

The native viewport probe now exports dungeon color slots consistently.
F31 door buttons use registers 0x10..0x1f while other drawing paths
also use 0..15. The probe normalizes both encodings and rejects
values outside that range.

Tsugaru reached (17,6) east through normal movement. The F31E native
probe matched all 30,464 viewport pixels with zero nonuniform scaled
blocks. The F31J probe also exported successfully. A Modern visual
comparison identified a missing door button, which remains a separate
rendering task. Native capture parity does not establish Modern parity.

## CSB Modern temporal velocity precision

The motion buffer now stores signed UV displacement. History
reprojection reconstructs the previous UV and velocity blur uses the
displacement directly. This preserves subpixel precision at wide
resolutions with the existing half-float buffer.

F31E/J GPU tests at 3840x272 confirmed that stationary blur changes no
pixels and a translated projection still changes the image. The old
absolute-UV encoding failed the stationary check. Full 4K interactive
performance and motion quality remain open.

## CSB Modern distant non-creature Things

D4 source visibility tables omit floor objects, projectiles and
explosions while retaining creature groups. Wide Modern now skips
non-group D4 Things before composing them.

F31E/J GPU tests checked controlled D4 center and lateral projectiles
against empty frames. The original dungeon sampled here has no C14
projectiles. Natural D4 projectile verification remains open.

## CSB Modern directional daggers

Wide C14 daggers now use the source direction and the existing 3D
weapon model. F31E/J controlled GPU tests passed for all four directions,
an off-center D3 dagger and stale-event rejection. CPU and shared
presentation agree in these tests. Natural encounters remain open.

## CSB Modern planar source decals

The optional planar reflection pass now submits source wall and floor
decals with the same depth testing as the reflected scene. Geometry
at or below the reflection plane remains clipped.

F31E/J GPU tests decoded the original G261 wall ornament and verified
reflection-only pixels in a controlled scene. The previous pass failed
that check. Planar reflections remain optional and no water surface
was added to the CSB dungeon.

## CSB Modern distant doors and pits

D4 doors and pits now retain plain floor and ceiling in the wide mesh.
The source F0128 schedule draws objects only at D4, so the floor decal
pass also skips D4. Raw dungeon cells remain unchanged.

F31E/J original mesh tests checked the source door at (7,15) at D3 and
D4. Controlled pit and door GPU tests passed, including a D4 scent.
The sampled original dungeon contains no pit squares, so natural pit
verification remains open.

## CSB Modern darts and throwing stars

Wide C14 darts and throwing stars now use the existing source direction
and weapon models. Other directional weapon classes remain guarded.

F31E/J controlled GPU tests passed for both classes and four directions,
including an off-center D3 dart and stale-event rejection. CPU and shared
presentation agree in these tests. Natural encounters remain open.

## CSB Modern directional arrows

Wide C14 arrows and slayer arrows now select their source direction
and lateral lane before placing the existing 3D projectile model.
Other directional weapons remain guarded.

F31E/J controlled original-format GPU tests passed for both types,
all four headings, stale event rejection and an off-center D3 arrow.
The CPU and shared presentation paths agree in these tests. Natural
encounter verification remains open.

## CSB Modern door footprints

Wide floor scents now follow the source door floor pass. Front doors
allow footprints before the panel, side-lane doors also use the floor
pass, and center side-door views omit it. Existing depth testing
preserves panel occlusion.

Local tests cover headings, lanes, orientations and door states.
F31E/J source anchors and controlled GPU door-state tests passed.
A closed panel hid part of the footprint compared with the open state.
Natural emulator comparisons remain open.

## CSB Modern ceiling normal footprints

Source ceiling normals now lose tangent slope as the world-space pixel
footprint grows. This reduces grazing-angle streaks while retaining
nearby rock detail. Floor and actor shading are unchanged.

The production GLSL normal-filter test passed at near, transition and
far footprints. F31E/J source-pose renders succeeded at 1920x540.
A visual review of (15,6) north showed substantially reduced ceiling
streaks. This is a Modern filtering choice and does not establish
pixel parity or sustained hardware performance.

## CSB Modern distant stairs

The wide D4 mesh now retains plain floor and ceiling at stair squares.
ReDMCSB DUNVIEW.C:8468–8477 draws D4 objects only. Stairs at D3
retain their treads and risers.

F31E/J original mesh tests passed for the source stair at (19,3),
including the D3 comparison. The previous mesh failed this check.
D4 pits remain unverified because the sampled initial dungeon has no
pit squares.

## CSB Modern carried projectiles

Wide Modern now positions source-resolved carried scrolls, keys and the
Firestaff using the wide cell projection. Native graphic checks remain
in place and unsupported carried objects still fall back to narrow.

The F31E/J GPU tests passed with controlled original-format dungeon
records, including an off-center D3 projectile, CPU/shared reference
checks and wall occlusion. Other carried objects and directional
weapon aspects remain open. These tests do not establish natural
encounter or full scene parity.

## CSB Modern distant wall horizon

F0128 draws D4 objects only. Wide Modern now omits D4 wall faces while
retaining floor and ceiling extension. At (15,6) north this removes
the back wall that filled the source's black passage horizon.

F31E/J original mesh tests passed with the D4 exception and checked
the actual source map. A 1920x540 visual inspection showed the black
horizon restored. Peripheral floor and ceiling extension remains a
Modern interpretation. Other distant special surfaces remain open.

At map 1 (18,4) south, both F31 maps contain walls at D4 across
the three central lanes. The [Slogar horizon check](docs/csb/TSUGARU_CAPTURE.md#rockpile-horizon-at-d4)
found a black strip above the Rockpiles in both F31E Tsugaru frames and
the wide SDL replay. The older narrow preview includes the D4 wall
faces and should be used only for foreground comparisons at this pose.

## CSB Modern narrow imaginary walls

The occupied imaginary wall now uses corridor geometry in the narrow
Modern scene, matching the wide camera rule. Neighboring imaginary walls
retain their source wall appearance and the raw square remains unchanged.

F31E/J GPU tests checked all four headings at the original (15,6)
position, controlled corridor and solid-wall comparisons, and neighboring
imaginary walls. The pre-fix mesh failed the occupied-pose check.
This verifies geometry admission, without native pixel equivalence.

## CSB Modern wide fixed projectiles

The six source fixed pseudo-Thing projectile slots now use the wide
placement helper on supported corridor, open fake-wall and teleporter
cells through D3. Directional lightning and carried projectiles
retain fallback.

F31E/J controlled original-format GPU tests passed for all six slots,
energy scaling, an extra lateral lane, wall occlusion and shared/readback
equality. Natural projectile encounters remain unverified.

## CSB Modern temporal fields

Animated teleporter and fluxcage planes now reject temporal history and
velocity blur across the whole depth-visible plane, including transparent
texels. Field animation no longer resets the entire scene history each tick.

F31E/J GPU tests compare two histories with different field ticks and
check for strong ghost pixels. A negative control without the reactive
motion mask produced thousands of differing pixels. Small jittered edge
differences remain possible. This verifies the controlled field case.

## CSB Modern wide explosion effects

The wide scene now admits F0115 C15 fire, spell, poison and smoke
effects on supported corridor, open fake-wall and teleporter squares
through depth three. Source aspect selection and placement feed the
existing Modern effect renderer. Other effect types retain fallback.

F31E/J original-media GPU tests passed for representative types,
off-center placement, attack scaling, occlusion and shared/readback
equality. Projectile composition and natural encounter review remain open.

## CSB Modern visual review at Tsugaru checkpoints

The original F31E captures at (16,3) east and (15,6) north were
reviewed beside the central crop of the 32:9 Modern world. Wall
placement at (16,3) broadly follows the source. At (15,6), the wide
scene shows shaded geometry in part of the left passage where the
source capture is mostly black. The narrow Modern path still draws
the occupied imaginary wall in this case.

The local comparison is a visual diagnostic. Modern uses different
lighting and materials, and the camera placement probe does not run
gameplay. No source-image pixel parity is claimed for Modern.

## CSB Modern stairs and open doors in wide views

F0172 bypasses the floor ornament scan for stairs and doors. Stairs
also disable footprints. The wide renderer now admits these cells
under the same conditions. Visible door footprints still fall back.

The focused original F31E/J GPU floor tests passed. The unmodified
dungeon pose probe now accepts (16,3) east and (15,6) north at
1920x540, alongside the three previously accepted Tsugaru checkpoints.
The probe verifies scene submission, without advancing gameplay or
establishing pixel parity with the emulator.

## CSB Modern ceiling relief

Ceiling source stipple no longer drives screen-projected normal relief.
Its source color remains, and world-space rock normals supply surface
detail. Floor relief remains active.

F31E/J horizontal tint and wide floor GPU regressions passed. A
world-only 1920x540 pose inspection at (11,6) east showed fewer
grazing-angle stripes in the ceiling. This visual judgment remains
subjective and does not establish emulator image parity.

## CSB Modern shallow wall parallax

Near source wall surfaces now use a bounded six-step parallax march.
Original wall luminance controls recessed mortar, with a 0.012-tile
Modern depth estimate. The effect fades with distance and grazing angle.
Source rectangles constrain sampling, and the original UV derivatives
remain the PBR mip gradients. Actors, doors, decals and mirrored passes
retain their existing paths.

The synthetic GPU test checks front and oblique views, bright and dark
height, grazing fade and atlas bounds. F31E/J wall rendering regressions
passed. A 1280x720 controlled-corridor benchmark on local AMD Mesa at
70 percent scene scale measured 3.86 ms median shared completion over
three frames. This is a short offscreen sample and does not establish
sustained performance. The source luminance is an estimated height map.

## CSB Modern panoramic pose inspection

The optional csb_modern_wide_pose probe renders the unmodified source
dungeon at a selected pose and extent. It writes world-only PPM output
and returns 3 for unsupported scenes. Camera placement does not advance
the simulation or establish reachability.

F31E/J at 1280x720 and 1920x540 accepted (11,6) east, (11,3) north
and (16,1) north. Both editions rejected (16,3) east and (15,6) north.
These poses correspond to previously recorded Tsugaru checkpoints.
The probe does not compare the Modern image to emulator pixels or
include HUD. Derived images remain outside Git.

## CSB Modern wide fluxcages

F0115 C15 type 50 now uses graphic 77 in supported wide corridor cells.
Fluxcages precede teleporter fields and respect endgame suppression.
The renderer shares the depth-tested field pass. Unsupported terrain
still falls back to source framing.

Focused selection tests and F31E/J GPU tests passed. The original
textures contain 195 opaque and 829 transparent texels. Tests cover
animation, mixed fields, suppression, wall occlusion and shared/readback
equality. Natural encounters and other C15 effects remain open.

## CSB Modern wide alcove contents

Front-wall alcoves now compose source-selected C05–C10 objects using
F0115 zones, scale and pile shifts. Source graphics are clipped to
the wall and ordered by the source chain. The shared plan supplies the
corrected center/left G2029 row mapping. Planar images and shelf depth
are approximations. Alcove effects still require source framing.

Original F31E/J placement checks covered seven source slots, four
headings and six object classes. Controlled GPU tests verified 51 changed
pixels per edition, shared/readback equality and wrong-face suppression.
Natural alcove encounters and individually modeled contents remain open.

## CSB Modern pit shaft lighting

The source-selected open pit uses an inset shaft in Modern. Direct light
now tests the ray against its opening, and indirect light decreases with
depth. Descending stair risers retain their own lighting. The opening
and soft shadow are Modern geometry and lighting
approximations. Original mode is unchanged.

A GPU test checks the production shader functions across eleven depths,
including symmetric rays and blocked light. F31E/J wide floor and
teleporter GPU regressions passed. The tests verify shader behavior and
scene submission, not a visual match to a natural pit encounter.

## CSB Modern live capture and resize

The M11 original-media test independently checks every source HUD pixel
against the DAC, samples world variation, and verifies capture invalidation
after source changes. F31E/J passed at 1280x360, 1280x720 and 1920x540.
The optional FIRESTAFF_CSB_WIDE_TEST_4K=1 run also passed at 3840x2160
with the scene scale set to 50 percent. These offscreen SDL tests do not
measure physical display performance or verify natural gameplay.

## CSB Modern wide teleporter fields

F0172 selects visible open teleporters and F0113 uses graphic 76 with
transparent source colors 0 and 10. The wide scene now decodes that
graphic and draws a depth-tested translucent field after opaque geometry.
The plane placement, opacity and tiling are Modern presentation choices.
The simulation tick drives the animation.

Local selection tests and original F31E/J texture and GPU tests passed.
The GPU checks cover visibility, animation, wall occlusion and shared versus
readback output. The live M11 boundary also passed with a controlled
teleporter in both editions. Fluxcages and natural wide encounter review
remain open.

## CSB Modern live panoramic presentation

The opt-in M11 presenter now submits the wide GPU scene through the SDL
compositor. Set FIRESTAFF_CSB_WIDE_MODERN=1 to request it. The scene
resolution defaults to 70 percent of drawable size and accepts
FIRESTAFF_CSB_WIDE_PERCENT values from 50 through 100. Source HUD strips
retain their anchors and pointer coordinates map back to the source view.
Unsupported content or backend failures retain source-framed presentation.
Original mode is unchanged.

Local compositor, SDL wide/4K and retry tests passed. Original F31E/J
controlled GPU tests passed. A separately compiled live M11 boundary
test used the existing focused archive and verified 1280x360 capture,
input, fallback and recovery for both editions. The changed main-loop
translation unit also compiled. This was not a clean full application
build or a natural wide playthrough. The live test uses controlled
original dungeon content. Physical display performance remains open.

## CSB wall-sensor discard rollback

F0276 wall-sensor processing now reports failed remote effect publication
to the F0165 discard caller. The existing launcher transaction restores
the object and once-only sensor when the timer queue is full. Wall
processing still visits the remaining sensors after a publication failure.

Controlled F31E/J public wall-click tests verify rollback with a full queue
and successful reclamation and publication with room in the queue. The
full-queue test failed before the change. Natural encounters under timer
exhaustion remain unverified.

## CSB launcher discard rollback

F0165 can remove an object and invoke F0276 before F0166 returns a
reusable record. A failed sensor event publication previously left the
object unlinked when a launcher requested the allocation outside F0190.
The launcher reclaim path now restores the dungeon and runtime snapshot
on an invalid discard, while retaining the source cursor update when
no eligible object exists.

A focused full-timeline test fails on the previous implementation and
passes with the rollback. The queue and tick tests passed 281 and
4,068 checks. Controlled F31E/J discard, fixed-drop and carried-item
checks also passed. Natural launcher encounters under timer exhaustion
remain unverified.

## CSB F0165 sensor-bearing discard squares

ReDMCSB DUNGEON.C F0163 appends Things without sorting, and MOVESENS.C
F0276:1657–1793 scans the full list for sensors. The CSB object-sensor
loop stopped at the first object, missing sensors later in the list.
It now scans the entire list.

Controlled F31E/J tests converted an original sensor square to a corridor
and placed a reclaimable weapon and another object ahead of its C004
sensor. The previous loop missed the removal effect. The corrected loop
queues the fakewall effect. A second ordering confirms that F0165 skips
an enabled sensor preceding the candidate. Natural encounters and other
sensor types remain unverified.

## CSB empty-party arrival with possessions

MOVESENS.C F0267:810–817 calls GROUP.C F0188 before F0189. The focused
original-dungeon check now gives a group two carried weapons and verifies
their order after fixed drops, and separately checks a group without fixed
drops. Both F31E and F31J passed. The square retains its ThingList bit,
the removed group is unused, the next-column count is unchanged and a
later populated square still resolves correctly. These are controlled
in-memory arrivals, not naturally reached encounters.

## CSB fixed-drop pool exhaustion

ReDMCSB GROUP.C F0186:610–643 calls DUNGEON.C F0166 for each fixed
drop. When its pool is full, F0166 calls F0165 to reclaim a discardable
object of the same type. The CSB bridge now uses that fallback for
weapons, armour and JUNK, with separate last-discarded-map cursors.
The existing F0164 compaction and source-square sensor processing run
before the reclaimed record is reused.

The focused input-queue and runtime-tick tests passed 281 and 4,065
checks. Controlled F31E/J original-dungeon tests exhausted each pool
and verified reuse of a distant object for Rockpile JUNK, a substituted
Trolin weapon and substituted Animated Armour. All three exhausted-pool
cases failed on the previous implementation. A protected-JUNK test
verified that an unavailable fixed drop is skipped. These tests do not
establish natural combat encounters or sensor-bearing discard parity.

## CSB F0164 group removal and square compaction

ReDMCSB DUNGEON.C F0164:1880–1898 clears the square's ThingList bit
and removes its first-Thing entry when the last Thing is unlinked.
Group removal after death and on empty-party arrival now uses the same
compaction path as object discard. Previously it left a stale square bit
and cumulative column counts.

The focused input-queue and runtime-tick tests passed 281 and 4,065
checks respectively. Controlled F31E/J original-dungeon arrivals at
map 1 (1,11) verified the cleared bit, removed group, decremented next
column count and lookup of a later populated square. The original-media
test failed on the previous implementation. Natural encounters and
fixed-drop allocation under pool exhaustion remain unverified.

## CSB PC-9801 video vector candidate

The NEC16 static audit now follows the FFh setter call to DOS INT 21h
AH=25h and verifies the shape of the 21 relocated video vector pointers.
Four ordinary instructions passed 64 isolated pcrecomp/Unicorn vector
pairs. Four focused tests passed. Actual vector installation and dispatch
remain unverified. See the [audit guide](docs/csb/PC9801_ENTRY_AUDIT.md).

## CSB PC-9801 NEC16 graphics initialization audit

The original NEC16 driver has a source-matched graphics initialization
sequence at decoded module offset 0x2e83. A bounded static walk reaches
it via a relocated far call. Five ordinary instructions passed 80
pcrecomp/Unicorn vector pairs, and three diagnostic tests passed.
BIOS behavior, driver vector installation and frame output remain unverified.
See the [audit guide](docs/csb/PC9801_ENTRY_AUDIT.md).

## CSB F31J utility text controls

The utility dialog renderer now treats ESC and | as zero-width controls
in Japanese text and measures titles and buttons accordingly, following
ReDMCSB CEDT030.C F0952. A focused regression uses original UTILJ glyphs
with injected controls and a synthetic font ROM. It fails on the previous
renderer. The source strings have not been shown to contain these controls,
and matching emulator framebuffers remain unverified.

## CSB victorious-party archenemy reactions

GROUP.C F0209:1946–1951 returns before scheduling a reaction for the
archenemy after victory. A bump still blocks the party under F0366.
The CSB runtime now preserves that distinction.

A focused test loaded the F31E/J original dungeons and substituted the
archenemy type into one group in memory at map 1 (1,11). Both editions
blocked movement and scheduled C31 only before victory. The previous
implementation failed the victory case. This controlled test does not
verify the complete victory or natural encounter sequence.

## CSB F31 outer-square draw order

F31 now dispatches all D3L2/D3R2 elements before the D3L/D3R
walls, following ReDMCSB DUNVIEW.C F0128:8478-8499. Previously
only outer walls ran early, so a farther stair could paint over a
nearer wall. The live renderer and save probe share F0635 stair
and pit placement. The focused viewport test checks single dispatch
and ordering for both walls and stairs. The stair ordering assertion
fails with the previous renderer and passes with the correction.
The same source-order correction dispatches D2L2/D2R2 teleporter
fields before D2L/D2R, as specified by F0678/F0679 and F0128.
A data-free test checks the field dispatch order. A matched
teleporter capture remains open.

The F31J Tsugaru route reached (9,13), direction 3. The old order
left 1,621 differing pixels in each of two frames. With the corrected
order all 396,032 viewport pixels across 13 frames matched, using
each frame's captured palette and RAM pose. The stair is occluded
by the nearer wall in those two frames. Other stair zones, floor
ornaments and full interactive composition remain open.

Continuing the route to (8,13), direction 3, produced 14 matching
frames (426,496 viewport pixels). The stair remained occluded.

A second F31J route reached a front-wall portrait at (12,14),
direction 2. All six captured frames matched 182,784 viewport pixels
with the same per-frame palette and RAM checks. This covers the
recorded portrait route only.
A third route reached (14,9), direction 1. Its ten frames matched
304,640 viewport pixels with zero nonuniform blocks.
A fourth route reached (14,4), direction 1. Its fifteen frames
matched 456,960 viewport pixels with zero nonuniform blocks.
A fifth route reached (15,1), direction 0. Its twenty frames matched
609,280 viewport pixels. The route tool can now render verified poses
directly from the local save in a private work directory.

## CSB empty-party group arrival

ReDMCSB CLIKMENU.C F0366:283–310 checks square geometry but skips
group blocking when G0305 is zero. MOVESENS.C F0267:810–817 removes
the group on arrival. The native movement path now follows that
distinction, using the existing bounded group-removal transaction.

The focused original-dungeon check passed for F31E and F31J at map 1
(1,11). It verifies movement and group unlinking and tombstoning in
memory. The same check failed against the previous implementation.
The regression fixture also covers a recruited party remaining blocked.
This controlled setup does not establish a naturally reached encounter,
or parity for groups carrying possessions or fixed drops in natural play.

## CSB PC-9801 packed game port audit

ReDMCSB identifies CSB.EXE as the launcher and CSBGAME as the game.
The original packed game was decoded in a private build directory using
the bounded LZ91 reader and independently unpacked with local pcrecomp.
Eight unrelocated entry candidates passed 16 synthetic differential vector
pairs. Three focused port-pattern tests passed. The original module has
one candidate character-generator port sequence at offset 0x25551,
consistent with the port descriptions in ReDMCSB NEC816.C. See the
[guide](docs/csb/PC9801_ENTRY_AUDIT.md) for hashes and limitations.
No PC-98 execution, video trace or matched frame was demonstrated.

## CSB PC-9801 static entry audit

The MZ entry audit found 2,856 candidate instruction boundaries in the
original 3.1 load module with Capstone 5.0.9. It reported 13 indirect
transfers, 33 assumed-return interrupts and 71 returns/stops. It handles
relocated ordinary operands and stops at unresolved control transfers.
Five focused synthetic tests passed. This static traversal does not prove
execution or video parity. See [the audit guide](docs/csb/PC9801_ENTRY_AUDIT.md).

The bounded pcrecomp wrapper also compared eight distinct unrelocated
candidate instructions from the original module against Unicorn. All
16 vector pairs agreed. The harness uses synthetic machine states and
excludes control transfers. Three focused selection/result tests passed.

## CSB Modern actor torch shadows

Modern derives a bounded ellipsoid from the middle-height vertices of
each actor. Torch rays use the proxy for floor visibility,
with a soft edge based on the flame radius. A light inside its own
proxy is excluded. No gameplay state or source RNG is changed.

The local bounds test covers grounded, airborne and invalid meshes.
The F31E/J original-media GL probe isolates source floor triangles
and a source-derived Couatl mesh. Toggling the proxy changed 61 and
59 pixels respectively, and restoring it reproduced the frame exactly
on both tested driver configurations. The complete scene probe also
passed. This first check covered the floor only.

At 640×400 the optional isolated-floor benchmark measured 20 frames
per setting, including readback. RadeonSI p50 was 0.572 ms with the
proxy off and 0.602 ms on. llvmpipe measured 1.476 and 1.504 ms.
This short controlled run does not measure crowded scenes or 4K.

The proxy now retains the body's bottom height for elevated actors.
The source Couatl mesh lifted by 0.22 units produced a distinct floor
shadow under a controlled light, and toggling the proxy restored the
frame exactly. This is a geometric test pose.

## CSB Modern torch shadows on walls and ornaments

ReDMCSB PANEL.C F0337 lines 373–433 selects the dungeon palette.
DUNVIEW.C F0124 lines 7839–7843 draws the F31 front wall and calls
F0107 for its ornament. Modern applies its local torch visibility to
both vertical layers. Identical actor bounds now count once so a
duplicate cannot darken the same soft edge twice.

The wide GL original-media test places a G613 Mummy between a controlled
light and a G097 wall with an optional G261 plaque at 448×272. Moving
the light from left to right moved the shadow to the opposite side.
The previous shader darkened zero wall or plaque pixels. Both F31E and
F31J now showed 658 and 862 darker wall pixels, and 1,467 and 2,043
darker plaque pixels with the default driver. Software rendering gave
655 and 855 on the wall and 1,499 and 2,025 on the plaque. Counts require
a red-channel drop above two levels. A light inside the body produced
identical frames with shadows on and off. Duplicating the body without
adding light also preserved every byte. The Modern GL probe passed on
both drivers and editions, including floor, volume and door-mask checks.

A local timing check placed 16 separate light-bearing bodies in a grid
in the same fixture. Median frame time including readback changed from
2.69 to 2.82 ms on the default driver and 7.09 to 7.67 ms in software
(median of three 20-frame runs after three warm-ups). This controlled
scene does not establish natural encounter quality or 4K frame pacing.

## CSB saved-game Tsugaru palette verification

The F31 save viewport probe loads an authenticated local save and binds
the source portrait blit. A diagnostic camera override allows comparison
with paused emulator poses without advancing the simulation.

The Japanese save matched all 335,104 viewport pixels across 11
captured frames using the dumped video page 1 palette. The static
palette differed at 47 pixels in each of three repeated portrait
frames. The live page has different colors at indices 9 and 10.
Synthetic tests cover malformed palette pages and mismatched dump
counts. The probe rejects front inscriptions and alcove callbacks.
Other ornament geometry, combat and later maps remain open.

## CSB Tsugaru scaled-pixel verification

The F31 viewport comparison now checks every pixel in each scaled
capture block. A nonuniform block fails even if the sampled corner
matches. Synthetic tests cover a single corrupted subpixel, a uniform
wrong color and invalid geometry.

The 13 existing Tsugaru F31E captures were compared again using the
source poses from their memory dumps. All 396,032 native pixels matched,
and all 2x capture blocks were uniform. This covers the recorded early
corridor poses. Combat, other light rows and complex overlap remain open.

## CSB Modern torch flicker and flame motion

Source-lit F31 torches now vary their emissive strength and local
illumination with a bounded, interpolated function of the source game
tick and object handle. The flame mesh also bends along its length
with a bounded displacement and transformed normals. The body stays
fixed. Both effects consume no gameplay RNG and
freezes with the source clock. This is a Modern lighting effect.

The local test checks bounds, continuity, repeatability, independent
handles, unchanged body vertices and unit flame normals. F31E/J hardware and Mesa probes showed a changed lit scene
at a different tick and exact restoration at the original tick.
A temporal test also confirmed history survives a positive torch
intensity change. Restoring the previous renderer made that test fail.
On/off transitions and brightness jumps above the 1.3x ratio still
invalidate history. The probe verifies the abrupt-change reset.

The variation is procedural. Flame deformation has no per-vertex
motion vectors. Natural scenes and long-duration visual
comfort remain to be reviewed.

## CSB Modern Flamitt

ReDMCSB DUNGEON.C G0238 identifies C05 subtype 3 as Flamitt.
F31 G0209 selects G536, a 24x8 aspect with a dark blade and red hilt.
Its attributes select the object-as-projectile path. Modern uses a
short, faceted blade with a wavering edge and a colored metal hilt.

The geometry and texture test passed after correcting the expected
vertex count. F31E/J hardware and Mesa probes passed for the floor
and controlled projectile. All 180 floor objects drew and the
viewport was restored.

The blade shape and materials are interpretations of the source
aspect. Natural motion and close-up appearance remain unreviewed.

## CSB Modern crooked stick

ReDMCSB DUNGEON.C G0238 identifies C05 subtype 33 as a stick.
F31 G0209 selects G549, a 60x11 aspect with a bent shaft and short
offshoot. Its source attributes select the object-as-projectile path.
Modern now renders a tapered, irregular wooden branch in both views.

The local geometry test passed for finite vertices and unit normals.
F31E/J hardware and Mesa probes passed for the floor and controlled
projectile, and all 180 floor objects drew with the viewport restored.
The branch shape, bark relief and flight tilt are interpretations.
Close-up and natural motion review remain open.

## CSB Modern G546 correction

An earlier G546 model interpreted subtype 30 as a sling. ReDMCSB
DUNGEON.C G0238 identifies it as the Rock. The corrected Astra-authored
Rock and its floor and flight checks are recorded in the Rock section above.

## CSB Modern throwing star

ReDMCSB DUNGEON.C G0238 identifies C05 subtype 32 as a throwing
star. F31 G0209 selects graphic 548, a 15x9 floor aspect. DUNVIEW.C
G0210 selects two projectile aspects starting at graphic 480.
Modern interprets the crossing edges as four tapered metal blades with
a faceted center and bevel. The projectile uses a directional 3D pose.

The local geometry test passed for bounds, unit normals, all four
directions and invalid input. F31E/J hardware and Mesa probes passed.
The controlled floor draw changed 77 pixels and the distant projectile
changed 7–9 pixels when turned. All 180 original floor objects drew
and the viewport was restored. Weapon textures are now invalidated
together when the active palette changes, including dart and star.

The four-blade construction and flight pose are interpretations of the
small source aspects. Natural combat and close-up appearance remain
unreviewed.

## CSB Modern poison dart

ReDMCSB DUNGEON.C G0238 identifies C05 subtype 31 as a poison dart.
F31 G0209 selects graphic 547, a 27x5 floor aspect. DUNVIEW.C G0210
provides the directional projectile aspects 474–476. The Modern path
uses a proportionally scaled Slayer mesh with source-palette bands,
and transforms its positions and normals for flight.

The shared-item geometry and texture test passed. F31E and F31J
original-media probes passed on hardware OpenGL and Mesa software
rendering. The controlled viewport changed for the dart on the floor
and across flight directions. The full floor sweep drew all 180
source objects and restored the original viewport afterward.

The mesh and material relief are artistic interpretations of the small
source aspect. Natural combat animation and close-up visual fidelity
remain to be reviewed.

## CSB F31E Tsugaru movement comparison

A second private Tsugaru run captured 13 paused frames after forward
moves and turns. The F31E memory dumps supplied the party direction,
X and Y independently of image matching. Eight distinct poses were
represented. The Firestaff native viewport was rendered for each
pose with the original local F31E data.

The comparison tool reported 0 of 30,464 differing RGB pixels on each
frame, for 396,032 compared pixels in total. Changing one index
produced exactly one mismatch. The comparison uses the LIGHT0 palette
conversion and the 2x viewport crop at (0,106). The captured memory
layout is specific to this emulator run.

These frames cover the early corridor and turns. They do not establish
parity for combat, different light levels, Japanese text or complex
object overlap. Captures and game data remain outside the repository.

## CSB Modern wooden shield

ReDMCSB DUNGEON.C G0237 identifies C06 subtype 30 as the wooden
shield. F31 G0209 selects graphic 509, a 70x20 floor aspect. The
editable Bob model interprets it as a shallow oval projection of a
wooden shield with a metal rim, studs and handle. The floor and
projectile passes share its mesh and palette-based PBR textures.

The Bob export reproduced byte for byte. Local geometry and texture
tests and the original F31E/J dimension test passed. Hardware and
Mesa viewport probes passed for both editions, including the flying
shield. The controlled capture exposed plank overhang and strong
color banding, which were reduced before the final test.

The shield shape, wood grain and flight angle remain interpretations.
Other shield identities and most armour still use the source aspect
path and need separate material and geometry review.

## CSB Modern flying food

F31 C10 subtypes 29–36 now share the floor food meshes in the
projectile pass. The world-space cache distinguishes flight from
floor placement. The transform rotates both positions and normals.

The local shared-item test and F31E/J hardware and Mesa probes passed.
The probes confirm source admission and visible changes for each
food subtype. The flight tilt and close-up materials remain
interpretations requiring natural encounter review.

## CSB Modern flying waterskins and amulets

F31 C10 subtypes 1–3 select graphics 505 and 514. The projectile
pass now uses the same leather body or chain and pendant as the floor
pass, with a tilted transform and rotated normals.

The local shared-item test and F31E/J hardware and Mesa probes passed.
The probes confirm source admission and visible changes in a source
cell for each subtype. Natural flight orientation and close-up
materials remain unverified.

## CSB Modern flying gems

F31 C10 subtypes 26–28 select graphics 559, 560 and 526. The
projectile pass now shares the floor gem geometry and source palette,
with a tilted transform for flight. The normal vectors rotate with
the geometry.

The local shared-item test and F31E/J hardware and Mesa probes passed.
The probes confirm source admission and visible changes in a source
cell for each gem. The flight angle and close-up appearance remain
interpretations requiring natural encounter review.

## CSB Modern amulets

F31 G0209 graphic 514 is shared by the two amulet subtypes. Modern
interprets its 32x9 silhouette as an interlocking gold chain and reuses
the shared faceted gem geometry for the red pendant. Both use the
active source palette.

The local geometry test checks the chain and pendant vertices, normals
and palette generation. The original-media CTest checks the source
dimensions. F31E/J hardware and Mesa probes drew all 180 floor objects
and restored the scene. The chain arrangement and pendant placement
remain interpretations requiring close-up review.

## CSB Modern waterskin

F31 G0209 graphic 505 is the 40x13 waterskin. Modern now uses a rounded
leather pouch, a closure and an outer strap with the active source
palette. The proportions and strap are interpreted from the bitmap.

The local geometry test checks bounds, normals and palette generation.
The original-media CTest checks the source dimensions. F31E/J hardware
and Mesa probes drew all 180 floor objects and restored the scene.
Natural placement and close-up leather detail remain open for review.

## CSB Modern scratch-buffer presentation

The frame bridge now draws into its own transient viewport buffer.
The GL session allocates its separate publication buffer only for callers
that require the original failure-atomic API. The bridge still publishes
the composed page only after a successful draw and context restoration.
This removes one viewport allocation and one viewport copy per frame.

F31E/J hardware and Mesa probes exercised both session paths and drew
all 180 floor objects with exact scene restoration. Large-output
presentation probes also passed. The local 4K timing varied under
concurrent CPU load, so a frame-time improvement remains unproven.

## CSB Modern 4K timing probe

Set FIRESTAFF_CSB_BENCH_LARGE_OUTPUT=1 on the M11 presentation probe
to measure 30 frames after five warmup frames at the 4K target.
The SDL probe includes presentation. The stub probe measures the
rendering boundary without hashing the output during the timed frames.

On the local AMD Radeon integrated GPU, the initial English scene measured
about 51 ms median at the stub boundary and 57 ms with SDL. A repeated
run varied by several milliseconds. This scene does not meet 60 fps.
A trial reducing high-resolution bloom and contact samples did not show
a reliable improvement and was discarded. GPU readback and upload remain
important targets for further measurement.

## CSB Modern floor keys

F31 G0209 graphics 517 and 561 cover junk subtypes 9 through 23.
Modern uses a beveled bow, shaft and teeth based on their source
silhouettes. The iron and gold families retain separate source palette
materials. The two teeth are an interpretation of the small source view.

The local geometry test checks bounds, normals and texture generation.
The original-media CTest checks the source dimensions. F31E/J GPU probes
on hardware and Mesa drew all 180 floor objects and restored the scene.
Individual key shapes within each source graphic and natural placement
remain open for close-up review.

## CSB Modern floor coins

F31 G0237 identifies junk subtypes 6 through 8 as copper, silver and
gold coins. G0209 selects native graphics 503 and 582, which decode to
10x4 and 9x4 respectively. Modern uses a low, circular metallic mesh
with a raised rim and active source palette materials. Copper and gold
share the source floor graphic and therefore share its palette here.

The local geometry test checks bounds, normals and texture generation.
The original-media CTest checks the source dimensions. F31E/J GPU probes
on hardware and Mesa drew all 180 floor objects and restored the
original scene. The embossed rim is an interpretation and needs
close-up visual review.

## CSB Modern rolled scrolls

F31 G0209 native graphic 500 is the 39 by 8 scroll. Modern now renders
a rounded parchment roll with a binding and layered ends. Its materials
use the active source palette. The shape is an interpretation of the
source silhouette and the binding visible in the bitmap.

The local geometry test checks bounds, normals and palette generation.
Its assertions are now enabled in release test builds. The F31E/J GPU
probes on hardware and Mesa exercise the scroll in an original scene
and verify restoration. Close-up comparison with a matched emulator
frame remains open.

## CSB original-media floor-object regression

The F31 floor-object decoder test is now registered with CTest. It checks
both original editions when the local media is present and reports a
skip when a required file is absent. It verifies all 21 potion dimensions
and decodes the 180 supported floor-object mappings, including their
source silhouettes. The test passed with the local F31E/J media.
It does not establish a visual match for the interpreted 3D geometry.

## CSB Modern round potions

F31 G0209 native graphic 566 covers potion subtypes 0 through 5,
including Mon and Ven potions.
Modern now uses a separate rotational mesh derived from the round body,
neck and cap in the source silhouette. The source green and grey palette
roles are retained. The source shadow to the right is excluded because
the scene supplies contact shadows.

The local test checks geometry bounds, normals and palette generation.
F31E/J GPU probes on hardware and Mesa exercise subtypes 0 and 5 and
verify restoration. The profile is an interpretation of the bitmap.
Natural encounter placement and close-up silhouette review remain open.

## CSB Modern empty flask

F31 G0209 graphic 579 is the empty flask, subtype 20. Modern now
reuses the volumetric flask with the source grey and dark palette roles.
The opaque shaded material approximates the original glass appearance.
The source bitmap is 16 by 18 pixels.

The local palette test and F31E/J hardware and Mesa probes verify the
new path and frame restoration. Physical glass transmission and a
matched natural encounter comparison remain open.

## CSB Modern high-resolution output

The Modern scene now selects an internal source-page multiplier from the
configured output size, bounded to 12. A 3840x2160 or 7680x2160 target
selects 11, producing a 3520x2200 page with a 2464x1496 3D aperture.
The source HUD and camera framing are retained on wide displays.
Original presentation is unchanged. The live presenter borrows the
bridge's page buffer, removing one full-page copy and allocation.

Local composition tests cover scales 2, 4, 11 and 12, including both
F31 layouts and rejected short buffers. F31E/J presentation probes
exercise the 4K and 32:9 size requests on hardware and Mesa. The SDL
presentation probe also passes on hardware. These are size requests,
not measurements on a physical 32:9 display. GPU readback and SDL upload
remain per-frame costs. Sustained frame pacing and full-width ultrawide
3D composition remain open.

## CSB Modern flask palette and proportions

F31 G0209 native graphic 567 covers potion subtypes 16 through 19.
The English and Japanese source bitmaps decode to 16 by 17 pixels, while
graphic 501 for subtypes 6 through 15 decodes to 16 by 18. Modern now
uses the shared flask geometry with the shorter height and red, grey and
dark palette roles for graphic 567. The two palettes have separate
texture cache entries and the two shapes have distinct temporal IDs.

The shared-item test checks geometry and palette generation. The original
F31 media probe checks all 21 source dimensions and decoding. The
English and Japanese GL probes on hardware and Mesa check the five
representative flask subtypes, including bomb subtype 19, and exact restoration
after the substitution. Natural encounter scale and material boundaries
remain unreviewed. The round potions and empty flasks have separate paths.

## CSB Modern liquid flasks

F31 G0209 selects native graphics 501 and 567 for potion subtypes 6
through 18. Graphic 501 decodes to 16 by 18 pixels and 567 to 16 by 17.
Modern reuses the shared
volumetric flask and assigns the active F31 blue, grey and dark palette
roles to its liquid, stopper and shaded surfaces. The round potions and empty
flask have separate paths.

The shared item test checks the flask's geometry, height and palette.
F31E/J GPU probes on hardware and Mesa exercise subtypes 6, 15, 16
and 18 in an original scene and verify restoration. The interpreted
material boundaries and natural encounter placement need visual review.

## CSB Modern floor food

The eight F31 junk subtypes 29 through 36 now use the shared volumetric
food models. G0237 identifies apple, corn, bread, cheese, Screamer slice,
worm round, drumstick and dragon steak. The adapter checks each G0209
native graphic and scales the model to the decoded F31 image height.
Material colors select the closest active CSB palette entries, while
corner roughness controls the shader detail.

The shared item test checks every model's bounds, finite vertices and
texture generation. F31E/J GPU probes on hardware and Mesa inserted
each item into an original scene and verified exact restoration.
The controlled substitutions changed 94 or more pixels at the test
viewpoint. Natural pile placement and close-up material review remain open.

## CSB Modern floor gems

F31 G0237 identifies junk subtypes 26, 27 and 28 as blue, orange and
green gems. Their G0209 native graphics are 559, 560 and 526. Modern
uses the existing shared faceted meshes, scaled to the decoded F31
heights of 8, 8 and 13 rows. The adapter selects the closest active
palette color to the shared material and retains its roughness.

The shared item test checks geometry height and palette selection.
F31E/J GPU probes on hardware and Mesa inserted each gem into an
original scene and checked restoration. They changed 84 to 202 pixels
at the test viewpoint. Natural placement and close-up visual comparison
remain open.

## CSB Modern floor chest

The F31 C09 subtype-0 floor chest now uses the existing shared Tripo
chest geometry. ReDMCSB G0209/F0115 selects native bitmap 498 and its
mirror predicate. The 47 by 27 source dimensions set the scene scale.
The adapter preserves imported normals, maps source color luminance to
the active CSB palette, and uses the imported roughness for shading.
Other floor objects retain their existing paths.

The focused test checks the 9,000-vertex triangle stream, reflected
winding, height, UV bounds and palette validation. The F31E/J GPU probes
passed on hardware and Mesa, changing 4,552 and 4,562 pixels respectively
when the chest was inserted into a source scene. Removing it restored
the frame exactly. The controlled capture was visually inspected.
Matched live placement and the palette interpretation remain open.

## CSB Modern actor texture reuse

The viewport assigns a new texture identity when it generates a shared
creature's palette texture. The renderer reuses the GPU upload and
temporal signature by identity, avoiding repeated comparisons and
bytewise hashing of the 576 by 384 image. Callers without an identity
retain exact byte comparison. Palette changes regenerate the identity.

The F31E/J GPU probes passed on hardware and Mesa. They check reuse,
upload on revision and restoration of the original bytes. This removes
repeated CPU work for shared assets. Whole-game frame-time gains remain
unmeasured.

## CSB Modern Swamp Slime and Wizard Eye

Modern now uses the shared imported volumetric meshes for Swamp Slime
and Wizard Eye. ReDMCSB G0219 selects M618+4/5 and M618+10/11.
The slime follows the F31 height change from 64 to 67 rows. The eye
retains the coordinate-set-2 lift. Both use the source mirror selection
and active palette, with corrected triangle winding for reflections.

The local geometry test and F31E/J GPU probes passed on hardware and
Mesa. The probes check direction, attack, mirror and source restoration
on controlled original scenes. The shared meshes and palette mapping
still need matched live visual review.

## CSB Modern Ghost

The shared Ghost mesh replaces the source silhouette extrusion in Modern.
ReDMCSB G0219 selects M618+23/24. The F31 front measures 64 by 13
and the attack measures 64 by 93, so the adapter compresses the front
pose vertically. It preserves the source mirror selection and uses the
active palette. Original mode retains the source image.

The geometry test checks the height ratio and transformed unit normals.
F31E/J GPU probes on hardware and Mesa passed for direction, attack and
mirror changes and exact restoration. The compressed front is an
interpretation of the unusually sparse source image. Matched live
emulator review remains open.

## CSB Modern Black Flame and Water Elemental

Modern now uses the shared volumetric models for Black Flame and Water
Elemental. ReDMCSB G0219 selects M618+33/34 and M618+67/68. The F31
front and attack images measure 53 by 80 and 64 by 99 for the flame,
and 95 by 26 and 85 by 80 for water. The adapter applies the corresponding
height changes and preserves the source mirror bit with corrected normals
and triangle winding. The active palette supplies the material colors.

The local geometry test checks the height ratios and unit normals. The
F31E/J GPU probes passed on hardware and Mesa for front, side, rear,
attack and mirror changes, with exact source-scene restoration. The
models are shared interpretations of the original artwork. Matched
interactive emulator comparisons and material review remain open.

## CSB PC-9801 extended pcrecomp comparison

The local original 3.1 HDM yielded the same SHA-256-verified CSB.EXE
load module documented below. The new verification wrapper runs pcrecomp
on four additional 0x400-byte windows at offsets 0x400, 0x800, 0xC00
and 0x1000. Their 2,768, 2,048, 1,920 and 2,000 Unicorn/C vector pairs
all agreed. Each window is decoded independently and may include data.

The wrapper uses a temporary harness copy with a 32-bit checksum and
excludes instructions referencing CS, whose values differ between the
isolated harnesses. It requires the local pcrecomp checkout, Unicorn,
Capstone and a C compiler. It does not execute the game, establish
instruction reachability or validate PC-9801 video.

Run `python3 tools/verify_csb_pcrecomp.py --pcrecomp /path/to/pcrecomp --exe /path/to/CSB.EXE`
with the original executable extracted locally from the authorized HDM.

A further entry-candidate comparison with Capstone 5.0.7 and Unicorn
2.1.4 compared 32 distinct instructions across 512 vectors, all agreeing.
The static audit found 2,856 candidate boundaries, 13 indirect transfers,
33 interrupts assumed to return and 71 return/stop exits. These are
conservative traversal results, not observed execution. Reproduce with

```sh
PYTHONDONTWRITEBYTECODE=1 TMPDIR="$PRIVATE" \
  python3 tools/audit_csb_pc9801_entry.py --exe "$PRIVATE/CSB.EXE"
PYTHONDONTWRITEBYTECODE=1 TMPDIR="$PRIVATE" \
  python3 tools/verify_csb_pcrecomp_reachable.py \
  --pcrecomp "$PCRECOMP" --exe "$PRIVATE/CSB.EXE" \
  --work-dir "$PRIVATE" --limit 32 --scan-limit 1024 --vectors 16
```

`PRIVATE` is an existing private directory containing the locally extracted
original executable, and `PCRECOMP` is the local checkout. The comparison
uses a temporary harness with the documented checksum and CS adjustments.
It does not establish PC-98 BIOS, device, gameplay or video behavior.

## CSB door PBR coverage

All four intact and four destroyed F31 door sets now use the shared
iron-door PBR material. Explicit texture gradients keep mip selection
stable across the per-fragment atlas selection. The original source
coverage and color tint remain in use.

The optional GPU probe remaps scene geometry to a covered texel in each
door rectangle and checks the shared material changes the result.
English and Japanese passed on hardware and Mesa, including consecutive
frame stability, failed-load retention and source restoration. This
synthetic coverage check does not establish matched visual quality for
every natural door encounter.

## CSB Stone Golem PBR detail

Modern samples the projected Tripo tangent normal and roughness maps for
Stone Golem. The active CSB palette still controls albedo. The Blender
projection converts source tangent frames into the six runtime atlas
frames. The runtime mesh is simplified, so the frame conversion remains
an approximation on its surface.

The focused geometry test checks normalized, varying detail. English and
Japanese original-media GPU probes passed on hardware and Mesa. Separate
normal and roughness overrides changed thousands of pixels, and the Golem
direction and attack checks passed. Matched interactive visual review
remains open.

## CSB mixed inner D3 fields

The F31 3D compositor now handles inner D3 fluxcages alongside
teleporters in F0116/F0117/F0118 order. F0115 fluxcages precede the
corresponding teleporter field. The original-media probe checks a left
fluxcage with a right teleporter and a closed teleporter, in English,
Japanese and Mesa. Objects in later field squares and nearer geometry
remain guarded. Field phase offsets are a presentation approximation
pending a matched source RNG trace.

## CSB 3D aperture expansion avoidance

The F31 bridge now compares and expands only source-owned HUD spans.
The GPU composite replaces the entire dungeon aperture. The original-media
probe mutates both HUD and aperture pixels and checks the full output,
including DAC changes and restoration. English, Japanese and Mesa passed.
A changed aperture origin invalidates the cached spans.

## CSB indexed-page expansion cache

The F31 bridge reuses unchanged source rows and the validated DAC
conversion. A changed palette invalidates every row. The original-media
GPU probe checks changed HUD pixels, aperture pixels, palette changes,
restoration and invalid DAC rejection on English, Japanese and Mesa.
An isolated CPU expansion benchmark measured 0.002–0.007 ms per cached
frame against 0.082–0.127 ms for full expansion with one changed row every
16 frames. End-to-end GPU timings varied and showed no established gain.

## CSB 3D context fallback

A failed F31 GL context creation now retains the indexed fallback without
repeatedly opening hidden windows. A new scale, profile or presentation
session permits another attempt. The focused retry test distinguishes
context failure from a rejected scene with an existing context. Original
F31 English and Japanese real-SDL presentation probes also passed.

## CSB combined inner D3 teleporters

F31 3D composes D3L, D3R and D3C in F0116/F0117/F0118 order when
foreground corridors are clear. The original-media GPU probe passed in
English and Japanese, including rejection of a nearer wall. English also
passed under Mesa. Mixed field types, exact RNG cadence and foreground
occlusion remain open.

## CSB paired inner D3 side teleporters

F31 3D now composites D3L and D3R in F0116/F0117 order when the
foreground is clear. The original-media GPU probe passed in English and
Japanese, with a nearer-wall rejection. English also passed under Mesa.
Mixed field types and foreground occlusion remain unverified.

## CSB paired outer D3 teleporters

The F31 3D viewport now composes both outer D3 teleporter masks in
F0676/F0677 order when nearer squares are empty corridors. The focused
original-media GPU probe passed for English and Japanese, including a
foreground-wall rejection. The English software OpenGL run also passed.
Mixed inner fields, foreground occlusion and exact source RNG remain open.

## CSB F31 3D launch selection

The launcher admits V2.2 for matched F31 English and Japanese editions
when the Linux OpenGL presenter is built. The authenticated boot receipt
selects the live 3D route without requiring a bitmap art pack. Other
editions resolve to V2.1. A focused selection test covers explicit and AUTO
choices, missing media and architecture mismatches. The M11 hook probe and the real SDL texture presentation probe passed
with both original F31 editions on hardware and software OpenGL.
The modified launcher and runtime translation units passed syntax checks.
Full application launch and interactive visual parity remain unverified.

## Amiga object-description eye

The object-description panel now draws native C019 at C503 after text.
Original A33 geometry and raster differences were checked. The focused
trv2 launcher test passed 198 checks; its original-media C019 frame check
was skipped because media is not staged there.

## Amiga food and water panel

An opt-in original-media test checks the native A31 panel, both bars,
the shadow and nine amount boundaries. The focused archive test passed.
This covers source geometry and data, not a complete interactive frame.

## FM Towns pressure-plate geometry

A focused original-media probe compared the production geometry with
C696/F0635 for 44 view/edition pairs. The 36 visible and eight offscreen
cases matched. Both original executables confirm the zero coordinate
prefix used for ornament indices 04 and 07. This does not establish
complete interactive frame parity.

## FM Towns English message right edge

F0047 now wraps and retries when F0646 returns an empty fragment at
the right edge of a previous message. The focused trv2 test reproduces
the previous failure and passes after the fix. Live frame comparison
remains open.

## FM Towns original media checks

The F31 English and Japanese executables contain the same 10,240-byte
game music table as ReDMCSB (SHA-256
63e34c17d85288f77a0f42c2d3bc40f43c7cf3f905623958dbb4968cbb65da27).
The original ZIP range probe matched independent SHA-256 values for CDDA
tracks 2 and 31. The graphics probe passed 387 checks and decoded 673
entries per language. These checks cover media access and decoding;
full live handoff and music timing remain unverified.

## FM Towns side stairs

C826–C833 now resolve their native C14–C17 origins through F0635.
Focused tests and original CDATA/CJDATA geometry checks passed. Full M11
live-render comparison remains pending.

## Atari front wall click zone

MEDIA009 F0107 writes the C05 click zone and facing flags only for
non-inscription D1C walls. Side walls now preserve the existing values.
A focused trv2 test distinguishes the previous predicate. Flag reset
lifetime remains a separate verification question.

## Atari inscription plaque clipping

ST20/ST21 use MEDIA009. F0107 now clips plaque output at the
source G0204 inclusive bottom coordinate for the visible line count,
preserving the source scaling. A focused trv2 test covers 12 views and
one to three lines. Full compositor image comparison remains pending.

## Atari native wall mirroring

F1000 now flips complete 32-pixel groups and shifts partial groups using
the source width remainder. ReDMCSB DUNVIEW.C:2063–2117 specifies this
behavior. Focused trv2 A/B checks distinguish the former D3/D2 offsets
from the corrected 128/144-pixel projections.

## Atari native center wall composition

The native center-wall path now copies all planar colors, including index
10, following ReDMCSB DUNVIEW.C F0118/F0121/F0124 and F0765.
Side walls retain their transparent color key. A focused trv2 test
passed and reproduced the old failure. A full integration test remains
pending because the available build archive was stale.

## Atari shared viewport stair family

The shared ST20/ST21 fallback now selects the global M645 stair family
at 90..107 for all wall sets. DEFS.H places M633 doors at 108.
The native Atari runtime already uses this family. Focused A/B checks on
trv2 found 36 failures before the fix and 6,750 passing checks afterward.

## Atari native stair bitmap placement

ST20/ST21 now bind the F0096 wall-set stair base and use the Atari
F0104/F0105 native frame rectangles, clipping and flips. The focused viewport
test passes 6,702 checks on trv2. Its D3R raster check fails on the previous
implementation. Full original-frame parity remains unverified.

## Amiga D1 wall ornament bitmap selection

ReDMCSB F0107 selects the side bitmap for D1L/D1R and the front bitmap
for D1C. The native Amiga path now follows that selection while retaining
its own scaling. The focused viewport test covers all four Amiga variants,
F31 and the legacy path. Full original-frame parity remains unverified.

## CSB saved movement bindings at startup (2026-12-21)

M11 now loads ~/.firestaff/keybinds.ini after setting its default bindings
and before starting the renderer. Previously the file was never loaded by
the game loop, so saved CSB movement bindings were lost across launches.
Missing files retain the defaults. The isolated remap save/load test passes
on trv2. Live SDL input verification is tracked separately.

## CSB configured keyboard movement (2026-12-21)

The gameplay keydown and held-key paths now resolve the same configured
movement bindings, including keys outside the default layout. Native
modal commands and modified shortcuts retain their dispatch. The default
Clr/Home exception preserves CSB's right turn. The focused CSB binding
and cadence checks passed on trv2. The full bridge test still fails two
unrelated Nexus A/D assertions. Interactive input parity remains open.

## CSB empty wall inscription selection (2026-12-21)

ReDMCSB DUNGEON.C F0172 publishes each visible C02 to G0290 even
when F0168 immediately encounters the text terminator. F0107 still
processes the empty first line. Both front and wall-face receipts now
preserve that selection. A two-C02 synthetic regression failed on the
previous code and passed on trv2 after the correction. Occurrence in
original media and interactive pixel parity remain unverified.

## CSB FM Towns entrance pointer zones (2026-12-21)

COMMAND.C F0673 resolves the entrance mouse boxes from C696.
F31E/J now use the selected layout for Enter, Resume, Quit and Credits,
including the Japanese edition's different vertical bounds. Synthetic
boundary tests pass on trv2. Five points per language also passed with
the original C696 decoded in memory locally.

## CSB F31E native message scrolling (2026-12-21)

TEXT.C F0045–F0047 and DRAWMSGA.C F0696 use a synchronous
seven-pixel scroll and a six-pixel staged row on F31E. The selected
GRAPHICS.DAT supplies M653. Focused source and DSA tests cover the
native C015 bitmap and line-feed ordering on trv2. The original
English M653 record was checked locally. Full interactive raster
comparison remains open.

## CSB FM Towns multiline DSA text (2026-12-21)

TEXT.C F0047/F0646 handles embedded line feeds on F31E/J. The DSA text
adapter now accepts them for both editions, allowing TEXTSAY to complete
and publish the existing message rows. The focused data-free runtime test
passes on trv2. This does not establish full original-font raster parity.

## CSB F31J held champion bones (2026-12-20)

OBJECT.C F0034 selects ESC followed by the referenced champion's name for held bones on F31J. The live M11 name accessor now uses the bones' source charge index and the CSB party name. A data-free M11 regression passes on trv2 and covers the F31E and ordinary-name routes. The original-media handoff test also checks the name receipt. Original Japanese font pixel comparison remains dependent on the local ROM.

## CSB Atari freeze and chest ownership (2026-12-20)

STARTUP2.C F0456/F0457 and PANEL.C F0347 distinguish the normal action-hand chest from the eye overlay. S20 and S21 retain their different close conditions. A synthetic DB9/DB8 test exercises close and reopen across both editions, including the eye overlay. The isolated A/B test on trv2 found four failures before the change and none after it. Original interactive captures and held-eye modal ownership remain unverified.

## CSB F31J GAME save source (2026-12-20)

CEDTINCE F7001 invokes F7052 for GAME in both F31 editions. The shared transaction now opens the matching language handoff and returns the source RNG state after a successful save. The original-media test uses a private save directory and checks the Japanese platform and edited name. Full original-media execution remains pending.

## CSB Amiga rest keys and F31J utility transitions (2026-12-20)

COMMAND.C G0460 limits resting input to wake and freeze. CEDT001 F7001/F7004 and CEDTINCD F7051 govern the F31J portrait write and return to the editor after source cancellation. The portrait write uses the existing language-bound writable medium. The Amiga input regression runs without media. The F31J integrated test requires the original CD and font ROM and remains unverified on the build host.

## CSB native inventory and F31J load transitions (2026-12-20)

COMMAND.C F0380 rejects C007..C011 while G0299 owns a candidate. The CSB inventory-key route now preserves the candidate across Amiga, Atari and FM Towns. C145 closes G0423 before rest on Atari as on the other editions. CEDT001 F7004 choice GAME enters F7051 on F31J as on F31E. Focused source tests cover the inventory transitions. The F31J integrated media test requires the original CD and font ROM, and remains unverified on the build host.

## CSB Amiga movement right-click (2026-12-20)

COMMAND.C G0447/G0448/G0449 separates status boxes from movement and inventory secondary input. Movement-mode right-clicks outside the status boxes no longer reach the PC34 shortcut. The focused Amiga inventory test passes for A31/A35 English and multilingual variants on trv2. Original interactive input remains unverified.

## CSB FM Towns input ordering and Amiga entrance handoff (2026-12-20)

F31E/J champion icon presses, releases and modal commands now share the
source queue. COMMAND.C F0357/F0360/F0380 govern retained releases, pending
clicks and dispatch across disk, rest and freeze boundaries. Frozen and
resting input can be serviced without advancing the world clock. Focused
public M11 tests cover both language variants and blocked movement.

Amiga F0438 does not call F0710 under MEDIA493. The final entrance
composite now hands off immediately while the already-started PCM continues.
The focused M11 test covers A31/A35 with a synthetic sound record. Interactive
original-hardware timing and complete input parity remain unverified.

## CSB native HUD origin and Atari credits input (2026-12-20)

F31J C696 places C007 at (0,31), while F31E uses (0,33). The normal
C017/C040 inventory receipt now publishes at the profile viewport origin.
Atari ST retains a key until the first credits VBlank, including the
boundary immediately after the fade. Mouse buttons are sampled after that
VBlank. Focused regressions cover both paths.
Interactive original-hardware comparison remains open.

## CSB Atari entrance credits pointer (2026-12-20)

ENTRANCE.C F0442 hides the pointer before the credits fade and F0441
restores it after the entrance returns. The focused state test covers
the delay, opening, credits and fades. Physical cursor timing remains
unverified.

## CSB Atari wall ornament geometry and palette (2026-12-20)

ST20/ST21 C558 G0205 and G0198 now match the native geometry and
normalized D3 palette. Focused tests cover the corrected entries; an
original-media audit and sanitizer checks passed. Matched in-game
presentation remains unverified.

## CSB Atari inventory ownership regression (2026-12-20)

The two-champion pointer regression now runs for ST20 and ST21, verifying
that opening an inventory preserves the leader and that clicking its owner
selects that champion. Original-media pixel checks remain outstanding.

## CSB FM Towns lateral door panels (2026-12-20)

D2 and D1 side views now draw the source-defined door panels on both
FM Towns editions. C696 geometry matches the existing Amiga compositor.
Synthetic raster tests cover the four side views; original-scene image
comparison remains outstanding.

## CSB FM Towns side field mask (2026-12-20)

The D3 left and right field lanes use the native 83-pixel mask C071.
The previous plan selected the outer lane mask C070. A plan and asset
binding regression covers both directions. Full original-media raster
comparison remains outstanding.

## CSB object input source clock (2026-12-20)

Accepted floor and alcove transfers now resume the CSB source tick instead
of advancing the DM1 world phase. CLIKVIEW.C F0373/F0374 stop the input wait;
F0372 stops it only when F0275 triggers. A synthetic public M11 pointer test
checks the accepted and rejected Atari floor-drop clocks. Other transfer
routes and original-media interaction still require integrated verification.

## CSB Atari frame-owned clicks and door timing (2026-12-20)

Atari floor and C05 click geometry now requires the current view's completed
F0128 frame. Invalidated or provisional pages cannot authorize old hit boxes.
A valid Atari door click resumes one CSB source pass, with C10 due on that
pass, matching CLIKVIEW.C F0377 and GAMELOOP.C F0002. Other variants retain
their existing timing. The runtime clock regression covers four directions;
interactive pointer timing remains to be verified on original hardware.

## CSB Atari viewport page ownership (2026-12-20)

The Atari presenter retains the last completed F0128 page during the F0002
input wait, even if COMMAND.C changes the party pose. A new source frame
replaces it. A synthetic regression and an original-media boundary test
cover the retained page and RNG ownership. Early mouse-triggered source
frames and interactive timing remain under review.

## CSB FM Towns retail graphics batch verification (2026-12-20)

The original-media graphics regression now decodes every classified image
through the production item lookup for both F31E and F31J. Local matching
media produced 673 decoded images per edition, with no failures. Pixel
receipts also match an independent logical-pixel interpretation of ReDMCSB
IMAGE2.C F0689. This does not verify interactive viewport composition.

## CSB Atari resting keyboard ownership (2026-12-20)

COMMAND.C G0460/G0461 contain no Atari keyboard commands. The native
host translation now consumes keyboard events during Atari rest outside
host-owned overlays, while preserving pointer wake and programmatic
commands. The focused boundary test covers the ownership exceptions.
Interactive original-hardware verification remains open.

## CSB Amiga rest from inventory (2026-12-20)

C145 now preserves the inventory owner until F0355 closes its container
before rest, matching COMMAND.C:2336-2346 and PANEL.C:2315-2322.
A synthetic native pointer regression covers all four Amiga variants.
An A/B test on the build host confirms the previous owner remained open
before the fix. Real container contents and visual parity remain unverified.

## CSB Atari fake-wall ornament selection (2026-12-20)

ReDMCSB DUNGEON.C F0172:2652-2660 passes the closed fake-wall
ornament bit to F0171. The Atari renderer now permits non-alcove random
ornaments on those walls and continues to suppress alcoves outside the map.
The reviewed ST21 original map contains no closed fake wall with this bit
set, so this source behavior is covered by a synthetic boundary test only.

## CSB Amiga status hand frames (2026-12-20)

The Amiga runtime now draws the native C033–C035 status frames for living
champions, with C12 transparency and the original candidate and inventory
ownership guards. A synthetic production-renderer regression covers wounded,
acting, candidate and inventory states. Full original-media visual parity
still requires an interactive check.

## CSB native candidate status frames (2026-12-20)

CHAMDRAW.C F0291:540-547 skips the non-inventory candidate's status
frames. The Atari and FM Towns status panel now applies that guard while
retaining other champions' frames. Isolated A/B rendering of the live
panel passed on the build host. The original-media regressions require
matching media and were skipped on that host.

## CSB Amiga qualified Return (2026-12-20)

INPUT.C F0543 preserves the Control qualifier in the normalized keycode.
COMMAND.C G2195 binds the unqualified main Return only. The CSB Amiga
entrance now ignores Control+Return while credits still accepts keys.
The focused regression and build pass on the build host. Physical input
comparison remains open.

## CSB manifest parsing (2026-12-20)

The manifest line trimmer now handles overlapping source and destination
buffers. An optimized build reproduced the previous failure on the
formatted manifest fixture. The corrected test uses an exclusive,
working-directory fixture and passes concurrently on the build host.

## CSB Atari closed floor pits (2026-12-20)

DUNGEON.C F0172 classifies closed pits as corridors. The Atari viewport
now uses the same open-pit predicate before drawing the pit material.
The focused regression checks all 256 square bytes on the build host.
A matching original framebuffer capture remains outstanding.

## CSB FM Towns alcove rendering (2026-12-20)

The F31 wall pass now calls the native-scaled F0115 alcove object
renderer, including the direction-dependent pile shift. Focused
source-order and synthetic-object checks used both
original C696 language resources. The sampled original maps contained no
matching alcove objects. Full interactive raster and click behavior
remain unverified.

## CSB native viewport layer order (2026-12-20)

Amiga front inscriptions now draw in the F0107 wall pass so nearer
geometry can cover them. Atari F0111 applies the D1C eye after animated
door flips and before the destroyed mask. The source-order regression
and viewport tests passed on the build host. The Atari original mask
was checked locally. Full matching interactive frames remain unverified.

## CSB Amiga dead-champion HUD (2026-12-20)

F0292 draws C008 and then calls F0650 with C13/C01 for a dead champion's
name. The renderer preserves C008 outside the glyphs and prints the name
without filling the entire name zone. The focused regression reproduced
the missing name before the correction and passes afterward. A matching
original screen capture remains open.

## CSB Amiga 3.5 entrance sound wait (2026-12-20)

The native A35 F0710 wait now holds the final entrance composite until
its source-timed rattle completes. A31 retains its immediate handoff.
The focused timing test uses the authenticated sample length and PAL
period. Physical audio-device drain and interactive timing remain unverified.

## CSB Amiga APPB selection bitmap (2026-12-20)

The selected language rectangle is expanded from authenticated APPB.FTL
and presented once before the entrance. Local A31M media and the isolated
A35M bitmap comparison verified all six choices. The host build and
focused handoff test passed. A full interactive original-screen comparison
remains open.

## CSB native startup and resume boundaries (2026-12-20)

Amiga ENDA now restarts the selected session at APPB for the editions
that return there. A31E retains its final frame. The host clears stale
resume/import intent and redraws after the handoff. Missing APPB media
ends the title chain. FM Towns F31E/J distinguishes damaged saves from
missing saves and waits for the initiating credits click to be released.
The full application built on the verification host and focused dispatch,
timing and raster tests passed. Local CHTWE/CHTWJ text checks passed.
Interactive original-media restart and visual comparisons remain open.

## CSB inventory-owner leader selection (2026-12-19)

F0367 selects the open inventory owner before resolving hand boxes. The
real pointer-dispatch fixture passed on trv2 after failing on the previous
path. It uses a synthetic two-champion party.

## CSB Atari inventory panel selection (2026-12-19)

F0355/F0347 now selects the food/water page and opens an action-hand
container for Atari editions as well as Amiga and FM Towns. The Atari
original-media test now enters through the inventory command. Syntax and
16 synthetic guard cases passed on trv2. The updated original-media test
has not yet been run.

## CSB F0341 scroll centering (2026-12-19)

Atari, Amiga and both F31 languages share the source line count after
F0341 clears its first separator. Platform-specific baselines remain separate.
The shared function passed 8,190 synthetic source comparisons on trv2,
alongside the inscription presentation test. Original scroll raster parity
remains unverified.

## CSB mirror possession staging (2026-12-19)

F0280 stages source-cell scrolls, potions, containers and junk in the
candidate inventory. F0282 unlinks them on confirmation and leaves the
source chain intact on cancellation. Other object families remain outside
this implementation. Focused transfer, cancellation and invalid-chain tests
passed on trv2. Original Amiga and FM Towns prison media and two local game saves
contained no supported objects on the inspected mirror-facing cells.
Non-empty transfers remain synthetic-test coverage only.

## CSB F31 dungeon music selection (2026-12-19)

F0743 reads the loaded DungeonID rather than treating every F31 dungeon as
CSB Game. Prison starts physical track 6 once while the source selector is
negative. The original MINI header is checked as C13, and native user saves
admit C12 or C13. The focused selector test and selective M11 object link
passed on trv2. An original C12 save was not used for this runtime check.

## CSB stair collision ordering (2026-12-19)

F0366 handles a destination stair before the group collision check.
The queue-binding regression covers stairs with and without a group and
an occupied corridor. The full focused test passed 273 checks on trv2.

## CSB Atari original title sound timing (2026-12-19)

The original ANIMATE.SCR trace places its first two sound cues at VBlanks
1701 and 1722. F0436 waits eight VBlanks per fade. The corrected original
expectations passed with local media, and the synthetic sound test passed
on trv2. Both cues still overlap in the source timeline.

## CSB empty portrait disks and Atari spell rows (2026-12-19)

F31's file picker now permits an empty portrait disk so New Disk and Cancel
remain available. The picker and the M11 pointer handoff passed focused
synthetic checks on trv2. Atari F0394 now copies the C011 text-bearing rows
over C009 before drawing the live spell symbols. A full-screen synthetic
pixel test passed on trv2, and the original Atari graphics were checked
locally. Full interactive capture comparison remains open.

## CSB F31 source box geometry (2026-12-19)

F7030 paints strips outside its line box. Both F31 renderers now preserve
the line, and the Japanese source chooser uses G2260's bounds and F7034's
baseline. Synthetic full-raster tests passed on trv2. Local UTILE/UTILJ,
portrait and font probes passed for the picker and Japanese source chooser.
Full-screen original runtime comparisons remain open.

## CSB startup edition pairing (2026-12-19)

The scanner now selects the first complete graphics/dungeon edition pair.
It rejects mixed F31/Amiga files and continues to later complete editions.
The boot smoke and simulated loose/container cases passed on trv2. A local
probe also passed mixed, matching and later-match cases with original media.
The native F0268 priority regression passed for all ten CSB variants.

## CSB F31 file-picker frame and arrow bounds (2026-12-19)

F7072 applies a negative width to G2256 before F7030 draws the picker.
F7330 copies G2284's 19 columns from the 32-pixel IMG2 source stride.
Local probes using the original UTILE/UTILJ resources and font verified
the frame samples and raster output for both languages. Focused raster,
scroll and BIOS-gating tests passed on trv2. Full-screen comparison against
an original runtime capture remains open.

## CSB Amiga dungeon probe paths (2026-12-19)

The original-media probe now accepts plain paths and archive member paths.
A local Amiga 3.3 file passed the header and dungeon checks, with two maps
available in that file. A synthetic plain-path test passed on trv2.

## CSB F31J portrait picker and Atari armour descriptions (2026-12-19)

The Japanese F31J picker now renders on the native 640x400 surface and
uses its own G2285 button bounds. The Atari F0342 armour description reads
the source Broken bit 13. Focused picker raster, input, and Atari description
checks passed on trv2. The integrated engine and test objects compiled and
linked there. The original-media handoff test skipped without media.

Local UTILJ disassembly confirms F7196 assigns G7070 to the file-list
title and F7082 passes that title to F7070 at the source coordinates.
A small local raster probe used verified UTILJ resources, a compatible
font ROM and an original CMP portrait with a constructed handoff. It
produced raster FNV-1a `af799af5`. Full application startup and comparison
with an original screen capture remain unverified.

## CSB Atari door-button palette (2026-12-19)

F0110's D3 palette now maps source color 15 to 2, matching G0198.
The focused projection test also checks D2 and the unmodified D1 path.

## CSB light palette source order (2026-12-19)

F0337 sorts four torch values before consuming the first five entries.
The fifth may be any remaining value. The focused eight-slot regression
fails on the previous implementation and passes on trv2.

## CSB boundary walls and Atari message glyphs (2026-12-19)

F0151 now allows directional wall ornaments beside edge pits as well as
corridors. Atari F0040 message glyphs leave the sixth spacer pixel intact.
Both focused regressions passed on trv2. An original Amiga 3.3 map probe
checked 438 boundary positions across three language files without failures.
Those maps contained no boundary pits, so the pit case is covered by the
synthetic element matrix.

## CSB F31J editor buttons (2026-12-19)

The six Japanese editor buttons now use F7030's exterior frame geometry.
A synthetic full-screen raster check and BIOS gating check passed on trv2.
Original-media handoff remains unverified for this change.

## CSB fake-wall footprints and F31J palette (2026-12-19)

F0172 routes open fake walls through corridor ornament and sensor handling.
Footprints require the open and allowance bits. The F31J editor uses the
outward F7030/F7036 palette rims and restores the previous swatch border.
Focused boot, layout and synthetic palette raster checks passed on trv2.
The Japanese original-media handoff was not run for this change.

## CSB native side fluxcages over pits (2026-12-19)

F0125/F0126 draw a floor pit before F0115 draws its field. F0224 permits
fluxcages on pits. The native side pass now admits this composition when
the other side, foreground, projectiles, explosions and ceiling pits cannot
change the source draw order. A focused raster test covers both sides and
the field random-state advancement. This test uses synthetic graphics.

## CSB Amiga ENDA palette presentation (2026-12-19)

ENDA palette changes now become visible with the next frame swap. Sound
events remain in source order. The original-media runtime regression passed
426 frames over 5,408 VBlanks with three sound events.

## CSB A35M language selection (2026-12-19)

The French and English click zones now select the source-defined A35M
language entries. A focused probe compared the production handler against
source-parsed zones across 512,000 coordinate, button and state cases.
The focused A35M original-media handoff passed 408 checks with no failures
using the corrected selector and expander on an existing linked baseline.
Two unrelated fixture checks were skipped.

## CSB Amiga F0466 expansion (2026-12-19)

The CSB title and language selector now use the shared F0466 expander.
Previous-row copies emit the trailing low-nibble pixel, transparent runs
retain the existing bitmap, and output is clipped at the bitmap boundary.
The existing strict DM1 entry point is unchanged.

Executing the original 68000 routine and comparing indexed output gave zero
differences across 32 TITL frames, 287 ENDA frames and both A31M/A35M APPB
images. A31M matched the normalized FS-UAE capture at 63,920 of 64,000
pixels. The 80 differing pixels were in the cursor area. The comparison used
the production raster and palette functions in a small probe, without SDL or
HiDPI presentation. Focused original-media tests passed.

## CSB native eye release and FM Towns picker ownership (2026-12-19)

Atari ST retains the C202 eye-release blit until the inventory is rebuilt,
and clears it at a new session handoff. A combined original-media run passed
the C203/C202 and session-reset checks with 5,494 passes, 9 pre-existing
failures and 1 skip in launcher mode 0. The test linked refreshed M11 and
test objects against existing libraries.

The F31E NEW DISK picker now references the catalogue owned by the view.
An original-ISO test reached and passed the ownership and CANCEL checks.
The full F31E handoff still reports 13 other failures, including a CDDA
check without CUE/IMG media. Full interactive parity remains unverified.

## CSB Atari pressed-eye indicator (2026-12-19)

The native HUD now blits C203 while the eye is held, using the original
C232 atlas. The focused original-media A/B test removed the eye mismatch
(5,484 passes and 5 failures before, 5,485 passes and 4 failures after).
Four existing object-description failures and four skips remain. The test
used an older consistent build with the eye change applied.

## CSB Amiga entrance audio (2026-12-19)

Entrance cues C01/C03 now use the native stereo transport with source
volume 64/64. A focused dispatch probe and the Paula cadence test pass.
An isolated SDL dummy-driver probe also verifies stereo stream arbitration.
Physical audio output remains unverified.

## CSB Atari description icon position (2026-12-19)

The native F0342 object icon now draws at screen x=111 inside C029.
The old x=159 retained the private viewport offset after the HUD moved to
native screen coordinates. The original-media water-panel test now passes,
including independent C020, C029 and icon-atlas pixel checks.

The wider Atari handoff reported 5,484 passes, 4 failures and 4 skips.
The remaining failures are older generic object-description test cases.
Complete interactive and dungeon-frame parity remains unverified.

## CSB native inspection and dialog presentation (2026-12-19)

Atari ST and Amiga eye inspection now waits eight native VBlanks and keeps
the native inventory panel as the input owner after release. Early release is
queued through the continuation. Amiga potion descriptions use the source
skill glyph, attribute and weight, with C506 and F0335 text baselines
corrected. The F31E consumable name uses the same source baseline rule.

CSB dialogs now load C000 and select the version string for the admitted
media profile. A synthetic raster test checks the native six-row cells,
position and colors. Original-dialog image comparison remains open.

The focused A31M handoff passed 439 checks with no failures. Atari passed
5,476 checks, with 11 failures and 4 skips in the wider original-media run.
The focused F0352 and Amiga potion checks passed. F31E reported 12 failures
and F31J reported 2 in the original-media runs. Both new F31E food checks pass,
and the remaining 12 failures match the earlier baseline. These checks do not
establish complete interactive parity.

## CSB Atari ST palette expansion (2026-12-19)

The Atari ST presentation now expands native three-bit channels using the
Hatari ST/STE conversion (0, 34, ..., 238). Focused conversion tests pass.
A paired static Entrance capture matched 255,960 of 256,000 raw RGB pixels
after the change. The 40 remaining differences are at the upper-right
edge. Dungeon and HUD parity remain open.

## CSB FM Towns eye timing and entrance audio (2026-12-19)

F31 F0352 waits eight video VBlanks after sampling the eye button. The
presentation now defers the eye panel until that wait completes and queues
an early release for the continuation. F0441 arms the source CDDA fade after
the switch sound without resetting its current volume. The entrance's
initial delay now uses video VBlank before the Timer-A animation steps.
F31J name raster placement follows the clipped C155/C222 source baselines.
The utility snapshots Undo before a same-color fill and restores name focus
after portrait Undo or Revert. Focused original-media checks cover these
transitions without writing a save.
Interactive Entrance Quit returns to the native SWITCHTW loop. Direct
`--game` sessions exit instead, including after a restart.

The focused original-media handoff runs on trv2 reported no eye-timing
failures. The Atari handoff reported 5,472 checks passed, 11 failed and
4 skipped. F31 English and Japanese still reported 12 and 2 failures
respectively. The focused entrance clock test passed. These results do not establish
complete interactive parity.

## CSB Atari native viewport origin and FM Towns editor (2026-12-19)

The Atari viewport is presented at the source screen origin (0,33), with
inventory and pointer coordinates translated consistently. The internal
working aperture remains separate. Focused geometry and input checks cover
the new origin. Matching original-frame verification remains open.

The F31J utility opens an admitted CSB save read-only and presents its
source-bound editor with roster, portraits, fields, skills and vitals.
F31 utility function keys select champions, quit and undo according to
the source tables. Modal dialogs consume these keys before host shortcuts.
The name field regains focus after champion selection or a read-only load.
Held palette selection follows the source hit box.

Portrait strokes retain a single undo snapshot while the pointer is held.
Text insertion follows the source field limits and preserves complete
Shift-JIS glyphs. Portrait and text input use the Japanese layout. Japanese file operations
remain gated, and host Japanese IME input and original font-ROM raster
comparison remain unverified.

## CSB Atari rest HUD and credits (2026-12-18)

The Atari credits retain a buffered key through the entrance-to-credits
palette transition. Rest HUD hatch composition follows the native menu
rectangles. Focused pixel tests cover the hatch bounds.
A matching Hatari capture remains open.

## CSB FM Towns video clock and Japanese utility dialogs (2026-12-18)

F31 credits use a separate nominal 60 Hz video clock and sample dismissal
after a vertical blank. Deterministic boot probes advance the source CDDA
fade clock while startup is active.

The Japanese utility now presents source-bound file-not-found, loading and
invalid-save dialogs. Native save validation is read-only. The editor handoff is described above.

The Japanese utility now waits five VBlanks after acknowledging a damaged
save. Source-bound editor helpers draw the native buttons, initial panels,
palette and portrait preview. The editor handoff is described above.

## CSB FM Towns startup and Timer A (2026-12-18)

The F31 STORY input path respects the source BR1 marker and returns to the
selected SWITCH language. CDDA pauses at the animation handoff and source
volume fades continue on the Timer-A clock independently of the animation.
The source gain composes with the user's music volume. Gameplay retains the
fractional 166.32 ms source tick across host updates.

The original English and Japanese media passed focused startup, story handoff,
and CDDA checks on trv2. Synthetic tests cover switch button boundaries and
the fractional gameplay clock. Complete interactive parity remains unverified.

## CSB FM Towns inventory preview timing

The F31 inventory preview preserves the source G0349 random seed around
the host's background render. GAMELOOP.C skips F0128 while inventory is
open. Original CUE/BIN comparisons passed the F0029 stable-icon check
in both languages. Normal dungeon frame timing remains a separate gap.

## CSB FM Towns source-bound panel checks

The F31 food, ordinary-item and compass tests now use the native F0342
text baselines. The formation check sets the live CSB party state used by
the presenter. Focused original-media comparisons removed the matching
failure lines without introducing new ones.

## CSB native inventory test coordinates

The F31 load and maximum text checks use the source C554/C555 zones rather
than coordinates from another layout. The Atari HUD checks account for the
separate top-palette bank. The focused original Atari inventory run passed
13,410 checks after four incorrect expectations were corrected.

## CSB Amiga wall-click fixture follow-up (2026-12-18)

The focused F0664 fixture passes with current M11 and inscription objects.
The complete CSBWin original-media HUD test also passes after linking current
CSB boot, runtime, HUD, startup and input objects against older libraries.
A clean full build remains unverified.

## CSB Atari inventory verification (2026-12-18)

The F1/F2 original-media oracle now follows the selected inventory owner,
source text spacing, name and load rendering, and food-panel overlays.
The focused F1/F2 checks pass with the private CSBWin media and save.
The full test remains unverified against a freshly linked runtime.

## CSB Atari rest viewport (2026-12-18)

The S20E/S21E rest screen clears the native viewport and prints WAKE UP
at the source position while retaining the HUD. A focused original-media
check compares the visible viewport with the original font raster. The HUD
overlap is excluded from that comparison.

## CSB Amiga input and presentation follow-up (2026-12-18)

Open-floor drops and door-button clicks now use native click cells. Wall
knocks use native zones and imaginary-wall presses remain active until release.
The rest view uses native text placement and control hatching. Torch selection
for the light palette follows the source inventory order.

Focused source and synthetic runtime checks passed, including linked M11
click and palette probes. Full matching original-frame verification remains
open for the rest view and interactive wall paths.

## CSB DSA targets, timer ownership and scroll glyphs (2026-12-18)

DSA MESSAGE and COPYTELEPORTER consume position overrides according to the
source target rules. Cell queries inspect the matching linked records.
Native TT5/TT6 handles retire after terminal empty, text-only or inert work.

F31E scroll glyph validation and drawing share the source mapping. F31J scroll
text is clipped to the native viewport. DSA count handling preserves the
source unsigned loop boundary. Focused
synthetic tests cover the extended glyph. It was absent from the local
original dungeon text examined so far.

## CSB coordinate, timer and map text parity (2026-12-18)

DSA location conversion uses the source level origin, and fingerprint and
teleporter queries retain their source field widths and bit selections.
Empty and listed-target TT8/TT9 events release their native timer handles.
FETCH uses the requested position and teleporter classification reads the
source field. F31E description and map-symbol text use source-aligned
baselines and skill labels preserve source spacing.

Nine focused CSB regressions passed on trv2, and the engine translation unit
compiled. Full original-media pixel parity remains unverified.

## CSB DSA, timer retirement and F31 panel parity (2026-12-18)

DSA cell aliases, extended cell writes, room types and stack validation follow
the original location and word semantics. Extended STORE and JUMP values
remain unsigned. Terminal native door timers release their handles.

F31 scroll centering, skill labels and message glyph positions follow the
source geometry. Focused synthetic regressions passed on trv2. Original-media
pixel parity remains incomplete.

## CSB timer, DSA and FM Towns text parity (2026-12-18)

Restored native timers release their handles after dispatch, including sound,
door, poison and generator paths. DSA text operations preserve their source
ordering and random choices use the native 24-bit width. Repeated staged
generator writes retain their delays.

FM Towns inventory values are gated on the active panel. F31E messages wrap
at 320 pixels and use six-pixel character cells. The inventory regression now
runs in the platform verification matrix. Focused source regressions passed
on trv2. Cross-action print queue ownership and complete pixel parity remain
open.

## CSB restored action and sight timer retirement (2026-12-18)

TT_11 releases the native timer handle after its action-enable dispatch.
The focused regression preserves a future TT_12 and checks the freed slot.
TT_73 also releases its native handle after dispatch, including when the
see-through-walls count is already zero. The source retirement path covers
TT_11, TT_12 and TT_73.

## CSB FM Towns inventory visibility (2026-12-18)

The native F31 inventory values are drawn only while the inventory panel is
open. A portable regression covers English and Japanese variants with a
synthetic font and party state. The focused renderer check passed on trv2.

## CSB restored damage timers and Amiga sound arbitration (2026-12-18)

Expired CSBWin TT_12 timers release their native handles after dispatch.
Bounded DSA object moves preserve the source random draws for single-cell
corridor moves. Amiga sound priority ties require identical stereo pairs.
Focused runtime and audio regressions passed on trv2. Transit and multi-cell
DSA moves remain outside the bounded random-order correction.

## CSB movement sensors, side doors and damage timers (2026-12-18)

DSA moves use the original object cell and source/destination sensor routes.
Open-room timers process text visibility across inert object lists, while
actuator chains remain guarded. F31 D3L side doors use their native
ornament geometry. Restored CSBWin damage timers refresh their original
TIMER slot even when runtime events share the queue. Focused runtime and
viewport suites passed on trv2. Newly generated damage timers still use
the existing runtime event path.

## CSB open-room text clearing (2026-12-18)

A CSBWin CLEAR timer hides each DB2 in a validated text-only square
and clears the matching party text receipt. Mixed lists remain guarded.
The combined focused suites passed on trv2.

## CSB stone-room text timer (2026-12-18)

The runtime updates each matching DB2 record on a text-only square.
Mixed DSA lists remain guarded. The combined focused suites passed on trv2.

## CSB status values and DELMON fear (2026-12-18)

F31 status values use the correct measured width and top position.
DELMON preserves the source's fear-dependent random and timer behavior.
The combined focused suites passed on trv2.

## CSB native status-value alignment (2026-12-18)

F31 status values use the source's 41-pixel measured width and text
top position. The focused inscription and timer suites passed on trv2.

## CSB F31J name zone and surface clearing (2026-12-18)

F31J leader-hand names use the native 16-pixel zone and clear it before
drawing. CSBWin surface timers clear or open without unnecessary blocking
when the source does not require a wiggle operation. DSA-dependent cases
remain guarded. Combined focused suites passed on trv2. Japanese glyph
framebuffer parity remains open.

## CSBWin monster ITEM16 positions (2026-12-18)

DELMON and INSMON preserve the party-level ITEM16 index and update
the packed position and facing fields in ITEM16 and its live copy.
The combined focused suites passed on trv2.

## CSB Atari C20 sound boundary (2026-12-18)

CSBWin Atari C20 now uses the source's inclusive loudness boundary and
immediate playback. The native S20 path retains its existing behavior.
The combined focused suites passed on trv2.

## CSB FM Towns occupied inventory borders (2026-12-18)

F31 body slots now draw the source-selected normal, wounded or acting
border even when occupied. The active engine passed a synthetic framebuffer
test on trv2. Original CDATA and CJDATA graphics decoded all three 18x18
border assets locally. Original full-frame parity remains unverified.

## CSB timer levels, sensors and F31 alcoves (2026-12-18)

CSBWin timer levels and times are mapped separately during runtime handoff.
The shared queue has a 24-bit time limit, so incompatible clocks are rejected
without wrapping. DSA same-map group and sensor transitions and F31 D1C–D3C
rebirth alcove zones have focused coverage. Combined runtime, viewport,
geometry, timer, inscription and C20 tests passed on trv2.
Full 32-bit CSBWin clock support and original framebuffer parity remain open.

## CSB champion load text bounds (2026-12-18)

The load formatter now reports truncated output. The focused HUD test
covers exact and undersized buffers and passed on trv2.

## CSB D4 explosions and altar requeueing (2026-12-18)

F31 D4 explosions use native zones and raster handling. Materialized
altar events preserve map time and replace their timer through the source
queue lifecycle. Focused combined tests passed on trv2. The fingerprint
branch shares the requeue path and still needs its own sequence test.

## CSB altar and multi-group sensors (2026-12-18)

Materialized altar state 2 creates its cloud and advances the timer.
F31 outer D3 explosions map absolute cells to the native source zones.
DSA group sensors handle multiple creatures without requiring a drop.
Focused tests passed on trv2. Original framebuffer parity remains open.

## CSB carried sensors and rebirth timing (2026-12-18)

The existing C004 callback now filters carried groups against the source
sensor conditions. F31 D3 side explosions use their native zones.
The rebirth event releases its strong sound on the next tick.
Focused source and framebuffer tests passed on trv2. Full visual parity
still needs original framebuffer comparisons.

## CSB D2C explosion source zones (2026-12-18)

F31 D2C explosions now select the native C3020 or C3043/C3044 zone
before the F0791 pass. A focused test covers directions and cells.
The M11 zone resolution compiled on trv2. Original-pixel scaling and
flip parity remain open, as do the separate rebirth and fluxcage paths.

## CSB restored light timer (2026-12-18)

Materialized CSBWin TT_LIGHT now uses its signed source word and
retains the party-level four-tick continuation. The ordinary ReDMCSB
C70 path remains unchanged. The focused test covers three light steps
and timer requeue on trv2. No save format changes were made.

## CSB D2C teleporter and projectile composition (2026-12-18)

F31 D2C visible teleporters now support one matching projectile in
source ceiling, projectile and field order when the nearby lanes are clear.
Explosion anchors and mixed effects remain open. The focused viewport
framebuffer and RNG tests passed on trv2.

## CSB fixed-drop sensor handoff (2026-12-18)

The bounded centered-golem drop route now processes a C004 remote
sensor before placing carried equipment. Matching and nonmatching
sensors retain the source timer behavior. Four focused cases passed on
trv2. Other group and sensor combinations remain open.

## CSB restored timer word values (2026-12-18)

The runtime handlers for materialized CSBWin TT_72/74/75/77/78 now
read the serialized word in source byte order. The focused timer bridge
test covers the source values and poison continuation. No save format
or import/export changes were made. Other timer families remain open.
The combined runtime, viewport, inscription and timer tests passed on trv2.

## CSB saved sound playback and carried drops (2026-12-18)

Restored ST TT_20 events now use the CSBWin loud threshold and direct
sound request path when no sound filter is active. The focused test
covers both sides of the threshold and a pending sound.

The bounded centered-golem DSA drop now places the fixed item before
carried equipment and preserves the full-pool RNG behavior. Other
fixed-drop combinations remain open. F31 D2C visible teleporters also
retain the ceiling pass for validated text/sensor chains. The combined
runtime, viewport and saved-sound tests passed on trv2.

## CSB inventory entry and D2C text chains (2026-12-18)

The direct inventory toggle now uses the same F0355 owner and guards
as native champion input. A media-independent test covers dead and
held-control cases across Atari, Amiga and FM Towns. The launcher
boundary passed 62 checks on trv2 with six media checks skipped.

F31 D2C sensor composition accepts validated text entries before the
sensor and retains the source ceiling pass. Cycles remain rejected.
The focused runtime and viewport tests passed and the engine compiled.

## CSB inventory guards and saved sound (2026-12-18)

PANEL.C F0355 now rejects dead champions and held controls on every
native CSB edition. The focused input test covers Atari, Amiga and
FM Towns. A saved TT_20 sound reads its ID from timerWord8 rather
than the priority byte.

The bounded cross-map DSA fixed-drop case supports one centered
Stone Golem and preserves source allocation, cell selection and sound
ordering. Other fixed-drop combinations remain open. The focused
runtime tests and launcher boundary passed on trv2. Original-media
launcher checks were skipped there because the media was unavailable.

## CSB DSA carried-item sensor timers (2026-12-18)

The bounded cross-map DSA carried-item drop now allocates the source
C004 remote sensor timer in the saved heap. Allocation failure rejects
the candidate transaction. A focused test checks the random state,
reused timer slot and destination group removal. Fixed drops remain open.

## CSB DSA sound requests and D2C sensor chains (2026-12-18)

CSBWin DSA sound requests now preserve native signed IDs and zero
volume without aborting the transaction. The raw request is published
only after a successful transaction. Playback remains unimplemented.

F31 D2C ceiling composition now follows the bounded sensor chain to
select the last floor ornament as F0172 does. Unsupported types and
cycles remain outside this path. Combined focused tests passed on trv2.

## CSB native food bars and D2C sensor composition (2026-12-18)

PANEL.C F0344 shifts the shadow in both coordinates for F31 and Amiga.
The renderer now applies both offsets. The focused source test fails
with the previous vertical position and passes with the correction.

F31 D2C sensor squares now retain the floor-ornament and ceiling-pit
passes when the sensor has no thing sprite. Mixed chains remain
outside the bounded path. A synthetic raster fixture checks ordering.

The combined runtime, DSA, viewport and input-geometry tests passed on
trv2 and the engine object compiled. Original-frame parity remains open.

## CSB native sound and saved sensor timers (2026-12-18)

F31 D2C ceiling composition covers bounded visible overlay cases and
continues to reject unsupported chains. F0407 action sounds use native
selection and spatial volume where the source state is available.

Floor sensor effects allocate and replace saved timer slots according
to the CSBWin heap and duplicate rules. The bounded cross-map DSA
handoff preserves source sensor behavior and destination group removal.
Other sensor types and fixed item drops remain open.

Combined runtime, DSA, viewport and input-geometry tests passed on trv2,
and the engine object compiled. Original-frame parity remains unverified.

## CSB D2C and saved timer follow-up (2026-12-18)

F31 D2C front stairs, open fakewalls and hidden teleporters now share
the bounded ceiling composition path. Focused framebuffer tests cover
the relevant visibility states. The native creature sound selection
uses the MEDIA720 table for F31 and Amiga.

The bounded cross-map DSA party handoff also removes matching group
timers from the saved timer heap and the materialized timeline. It
preserves the remaining timer slot identities. This covers empty
destination groups on sensor-free squares. Fixed possessions and
sensor timer allocation with saved heaps remain open.

The combined runtime, DSA, viewport and input-geometry tests passed
on trv2. A local scan of the installed English and Japanese F31
dungeons found no ordering errors in the collected group overlays.
Those maps contained no object overlays in this scan. Original
framebuffer parity remains unverified.

## CSB native interaction and composition follow-up (2026-12-18)

F31 D2C ceiling composition now admits bounded corridor and open-pit
cases with objects, groups, projectiles or explosions. The projectile
uses the source D2C zone and row. Focused framebuffer tests cover the
supported directions and reject unsupported mixed chains.

Atari status clicks now distinguish champion names and hands and respect
the inventory and movement locks in F0367. Selected environmental sounds
use the native Atari source ordinals. F31J level announcements use the
F0819 name and the source Shift-JIS suffix for each base skill.

DSA party arrival runs destination floor sensors after the map handoff.
Bounded cross-map transfers remove an empty destination group first.
The carried-weapon case also preserves the source random cell and sound
when the random-state owner is unambiguous. Fixed drops and saved timer
heaps remain open.

Focused runtime, DSA, viewport and input-geometry tests passed on trv2.
The engine compiled with the current source headers. These controlled
tests do not establish original-frame or full-game parity.

## CSB Amiga action and item panels (2026-12-18)

PANEL.C F0342/F0335 selects the compass direction, water-skin charge
label and champion name for bones. The native Amiga panel now uses
those values and the source weight layout. F0387/F0768 selects the
action-menu row zone and draws the actor and action labels. Focused
tests cover the supported layouts with synthetic graphics. Original
frame and font comparison remains open.

## CSB panel geometry and front-door visibility (2026-12-18)

The Amiga scroll and object-description paths now share the F0635
C696 panel-anchor parser, removing duplicate geometry code. Focused
inscription and inventory tests cover the supported layouts.
DUNVIEW.C F0124 and the adjacent F0115 callers split the object
traversal around a moving door. The near-side objects now follow
that source cell order. Far-side composition and dynamic groups
remain open.

## CSB Amiga scrolls and native corridor ordering (2026-12-18)

PANEL.C F0342/F0340 and F0292 now supply the Amiga MAGICMAP
composition and native scroll glyph mapping, including CREANAME
substitution. The object-description path covers ordinary junk and its
weight. Focused input and raster tests use controlled fixtures. Special
object descriptions and original-adventure scroll occurrences remain
under review.

DUNVIEW.C F0116/F0117/F0119/F0120 use the same D2/D3 corridor cell
order across native editions. The one-byte corridor path now applies
that order to Atari and Amiga as well. Focused viewport tests cover
both sides and depths. Broader frame composition and interactive
comparison remain open.

## CSB native inventory panels and wall visibility (2026-12-18)

PANEL.C F0345/F0344, F0333 and F0341/F0340 now drive Amiga
food/water, chest and plain-text scroll composition using native
graphics. F0805 resolves creature-name scroll substitutions. Atari
F0353 restores the food/water panel after eye release. The Amiga
MAGICMAP and non-ASCII scroll paths remain open. Controlled input and
raster tests cover the implemented paths.

DUNVIEW.C F0124/F0115 and F0122/F0123 determine front-door
occlusion and D1 corridor cell order. DUNGEON.C F0172 uses the OPEN
bit for the visual fakewall state. Focused viewport tests cover these
cases. Partially open door composition and interactive comparison
remain open.

## CSB native teleporter fields and side-door overlays (2026-12-18)

ReDMCSB DUNVIEW.C F0125–F0127 calls F0113 after the D0 object
traversal. The native F31 renderer now draws those teleporter fields
with the source raster and random sequence. F0115 and its D1–D3
callers traverse side-facing doors even when closed, using the
source cell order for each view. Focused viewport tests cover these
paths. Interactive comparison remains open.

## CSB rear walls and Atari food panel (2026-12-18)

ReDMCSB DUNVIEW.C F0676–F0679 and F0125/F0126 select
native F31 rear and D0 side wall zones without the older bitmap
mirror branch. Controlled raster tests cover both directions and
original CDATA/CJDATA geometry was checked. PANEL.C F0347 selects
the food/water panel for ordinary action-hand contents on Atari
ST 2.0 and 2.1 as well as F31. A focused input test covers the
selection. Interactive comparison remains open.

## CSB blocked archenemy movement (2026-12-18)

ReDMCSB GROUP.C F0209 allows the archenemy's double step after
all single-step candidates fail. F0203/F0204 retain their tested
directions and fluxcage markers. A focused native tick test covers
the landing and sound order.

## CSB native wall composition and inventory (2026-12-18)

ReDMCSB DUNVIEW.C F0765, F0104, F0122/F0123 and F0128
supply the F31 center and side wall zones, side-door object traversal,
and background parity. The native renderer now uses those origins and
bitmap orientations. Controlled viewport tests cover these paths.
PANEL.C F0355 closes the previous inventory chest on Atari and Amiga
as well as F31. CHAMDRAW.C F0291 omits the empty-slot frame for
occupied Amiga slots except the active action hand. Focused input and
raster tests cover the transitions and frame layering. Interactive
comparison remains open.

## CSB wall sensor effects (2026-12-17)

ReDMCSB MOVESENS.C F0275/F0272 handles audible, one-shot, delayed
remote and local wall effects. The native click path now follows those
branches. Controlled tests cover switch sound, disabling and delayed
events. Interactive comparison remains open.

## CSB floor sensor applicability (2026-12-17)

ReDMCSB MOVESENS.C F0276 tests C008 possession on both addition and
removal. Sensors whose source case jumps to the next Thing now skip
the HOLD, revert and sound processing. Controlled tests cover departure
with a carried object and an inapplicable C004 HOLD sensor.

## CSB stair sensors and returns to the source square (2026-12-17)

ReDMCSB CLIKMENU.C F0366 and F0364 remove the entered stair without
an intervening arrival pass. MOVESENS.C F0267 checks the final square
and facing after resolving a chain. A return to the same square follows
the source sensor and scent rules. Controlled input tests cover these
paths. C19 projectile tests now check the intermediate cell steps, and
C25 damage fixtures explicitly seed the shared random stream.

## CSB chained party movement limits (2026-12-17)

ReDMCSB MOVESENS.C F0267:468–472 predecrements 1000 in ST 2.0/2.1
and 100 in later supported editions. A two-teleporter cycle now follows
the edition-specific 999 or 99 iterations. A synthetic native dungeon
test checks the count and final coordinates.

## CSB door retries on an empty party square (2026-12-17)

ReDMCSB TIMELINE.C F0241:751–773 retries a closing door when the party
coordinates occupy its square. Only a nonempty party reopens the door
and receives damage. A focused runtime test covers the empty-party
retry alongside the existing nonempty-party test.

## CSB explosion random stream (2026-12-17)

ReDMCSB PROJEXPL.C F0220:813–819 draws attack on every C25, including
smoke and poison clouds on empty squares. The runtime now advances the
shared random stream for these events. A controlled dispatch test covers
two consecutive ticks of each type.

## CSB group behavior before recruitment (2026-12-17)

ReDMCSB GROUP.C F0209:1908–1940 and F0202:1534 evaluate the
party's coordinates even when it has no champions. Group updates and
destination collision now follow that rule. A controlled C37 regression
checks movement, sound and the next event before recruitment. Natural
encounter verification remains open.

## CSB projectile doors and stairs sensors (2026-12-17)

ReDMCSB PROJEXPL.C F0219 checks the current square on an intra-square
flip. The runtime now resolves door permeability from the map's door
set and projects the associated object's slots and icon for F0217.
Keys retain the source passage roll before colliding. A synthetic native
C49 dispatch test covers portcullises, keys, wooden doors and corridor
flips. Original interactive verification remains open.

MOVESENS.C F0276 C005 skips stairs sensors in the older editions affected
by BUG0_31. Focused tests cover normal and inverted HOLD behavior across
the affected Atari editions and later source routes.

## CSB wall collision return values (2026-12-17)

ReDMCSB CLIKMENU.C F0366:277–310 uses the F0321 damage return to
decide whether geometry blocks movement. The runtime now resolves that
return before committing the step, including the Atari ST no-target
behavior described by BUG0_43. Focused tests cover rejected targets and
zero damage. Original interactive behavior remains unverified.

## CSB door collision and surviving groups (2026-12-17)

ReDMCSB TIMELINE.C F0241:774–788 requests a danger reaction only
when F0191 leaves a surviving creature. The existing runtime scheduling
guard already rejects removed groups. Focused tests now cover live and
restored door events with surviving and killed groups. A natural
original-media encounter remains unverified.

## CSB native poison timeline (2026-12-17)

ReDMCSB CHAMPION.C F0322:1954–1960 writes the continuation to
EVENT.B.Attack, and TIMELINE.C:1991–1993 reads it from that field.
The runtime now preserves the native word byte order in both directions.
Focused tests cover both byte orders, unrelated C bytes and continued
poison damage. This does not establish full encounter or save parity.

## CSB floor ornament clipping (2026-12-17)

F0635 retains bitmap origins that overlap the viewport even when the anchor lies outside it. Both byte orders and fully clipped bitmaps have regression coverage.

## CSB door crush cadence (2026-12-17)

F0241 follow-up events preserve source Map_Time. An occupied door holds open for the additional source tick before closing again. A runtime regression covers the delay.

## CSB shooting sound ownership (2026-12-17)

F0407 now requests the native prioritized M563 sound after ammunition validation. The M11 direct playback is removed. Focused tests cover edition indices and rejected ammunition.

## CSB combat sound ownership (2026-12-17)

F0328 requests M563 for successful throws, with Atari's native index 16 and index 13 for the other supported editions. Failed transactions restore audio state. Focused tests cover edition selection.

## CSB leader-hand throw movement gate (2026-12-17)

F0329 throws now publish the F0328 movement lock and party direction. A public viewport-click regression checks the lock after the click's source tick.

## CSB fountain edition behavior (2026-12-17)

Atari editions no longer refill the leader's water or request a swallow for an empty-hand fountain click. The front-wall sensor remains dispatched separately, and filled-container routes remain available. ReDMCSB CLIKVIEW.C:419–430 and focused runtime tests cover the edition split.

## CSB rope descent stamina (2026-12-17)

F0267 consumes stamina instead of fall damage on the first open pit during F0407 climb down, following ReDMCSB MOVESENS.C:579–603. The native input regression also retains the ordinary fall path.

## CSB final knockout leadership (2026-12-17)

F0319 preserves the last leader and held-object load when the party dies, matching the source return before F0368. The runtime still enters game over. The tick accumulator regression test covers both state and load.

## CSB D1 corridor ceilings and F31 map ownership (2026-12-17)

D1C ceiling classification now accepts native closed pits, open fake walls and nonvisible teleporters. F0347 reads the inventory champion slots for magic map scrolls, while F0342 retains the leader hand.

## CSB cursor throws and side ceiling aspects (2026-12-17)

Cursor throws retain native object state and account for load once. D0 side ceilings follow the source classification for closed fake walls and invisible teleporters.

## CSB inventory dispatch and thrown torches (2026-12-17)

Normal F31J inventory entry now dispatches native item, compass and bone descriptions. Throwing a lit torch refreshes the light palette and clears the acting champion after the successful transaction.

## CSB closed pits and F31J creature scrolls (2026-12-17)

Closed pits use corridor ceiling composition at D0C. F31J CREANAME scrolls expand the group name ahead or the native empty-square text with bounded output.

## CSB stolen light and D0C object ordering (2026-12-17)

Giggler theft updates the light palette after changing a hand or Illumulet slot. D0C ceiling pixels are drawn before the verified object overlay, preserving the native order.

## CSB native palette updates and D0C teleporter ceilings (2026-12-17)

Inventory slot changes trigger F0337 immediately for torch and Illumulet changes. D0C teleporter ceilings draw before the native field when no other things occupy the square.

## CSB F31J scroll controls (2026-12-17)

Correct odd line centering and Japanese glyph alignment. The F0952 separator skips one character rather than the rest of the line.

## CSB front door ceiling (2026-12-17)

D0C also draws C17 ceiling over a sole verified front door. Extra things still prevent the bounded ceiling pass.

## CSB native damage sound and side door ceiling (2026-12-17)

F0230 requests the location-specific damage sound one tick after a positive hit. D0C side doors retain the native ceiling strip only when the verified door is the sole thing on the square.

## CSB F31J consumable descriptions (2026-12-17)

F0342 uses the F0336 Japanese consumable attribute for eligible potion and junk records, while keeping compass and bone descriptions on their own paths.

## CSB F31J equipment descriptions (2026-12-17)

F0342 displays native weapon and armour names, optional suffixes, burned torch labels, F0336 attributes and weight in source order. The suffix table now covers all M564 entries.

## CSB native creature visibility and stair ceilings (2026-12-17)

MEDIA720 creature attacks prioritize invisibility, night vision and the dungeon palette as in F0230. D0C stair ceilings retain the native C069 strip when no intervening objects require another path.

## CSB F31J compass and D0C stairs (2026-12-17)

F31J compass text follows the native primary name, optional suffix and Japanese direction before weight. D0C stairs use the native left bitmap and its mirrored right half with C696 placement.

## CSB native map difficulty in creature attacks (2026-12-17)

Creature attacks now use the current map's doubled difficulty for the native F0230 dexterity calculation. The C38 regression selects a seed whose result differs at zero difficulty and checks the resulting PARRY experience.

## CSB native melee, D2 ceiling and F31 object presentation (2026-12-17)

F0230 now awards PARRY before F0311, consumes the native dexterity draws
before the hit gate, and writes back F0308 Luck on both hit and miss.
Focused combat fixtures verify the source order and state changes.

Empty Amiga and FM Towns D2 corridors draw the native ceiling pit graphics
at the center and side anchors. F31E ordinary junk and compass descriptions
use their source text and weight positions. Original framebuffer comparison
remains open; the media-dependent handoff test is skipped on trv2.

## F31J champion bone presentation (2026-12-17)

F31J bone inspection uses the selected champion's native name and the
source weight position. The ROM-dependent pixel fixture uses a controlled
native junk record because the startup dungeon contains no bones. The
production build passes on trv2; the original font ROM pixel check remains
open.

## CSB wall action vitality (2026-12-17)

F0313 now uses the actual current vitality, including zero, when resolving
a wall action. A source input fixture distinguishes zero from the previous
fallback value. The F31 bone description pixel fixture now uses a controlled
native junk record: the original startup dungeon contains no bones.

## Native CSB D1 ceiling pits and F31 armour (2026-12-17)

Empty Amiga and FM Towns D1 corridors now draw the source C067/C066
ceiling pits at the center and side anchors. F31E armour descriptions
show native names, icons and the applicable broken and cursed attributes.
Champion bones use their source owner name in the object description.
Champion bones use their source owner name in the object description.
The source fixtures and production build pass on trv2. Original F31
framebuffer comparisons remain open.

## Native CSB side ceiling pits and F31 object descriptions (2026-12-17)

Empty Amiga and FM Towns party corridors draw the left and right C068
ceiling pits at their native anchors. F31E weapon descriptions now use
source attributes and weight; F0335 wraps long descriptions and F0342
shows burnt-out torches. Source fixtures and the production build pass
on trv2. F31 original framebuffer tests still require local media.

## Native D0C ceiling pit (2026-12-17)

Empty Amiga and FM Towns party corridors now draw the source C069 ceiling
pit at the C871 anchor when the square above contains an open pit. The
bounded path defers cases with intervening objects or effects. Source
fixtures and the production build pass on trv2; full original frame
comparisons remain open.

## Native CSB rendering and state corrections (2026-12-17)

D0 side fields now follow the native teleporter, flux and object ordering.
F31 spell overlays use the source state; scroll glyph selection follows
F31E/F31J text and font paths. F0307 preserves zero elemental statistics,
F0304 wraps native statistic bytes, and temporary skill experience follows
the edition's word signedness. F0322 leaves dead targets' health unchanged
while retaining the source's statistic and timer effects.

Focused source fixtures and the production build pass on trv2. Original
media dependent M11 pixel comparisons remain unverified where skipped.

## Native F0115 floor mirroring (2026-12-17)

MEDIA720 floor objects now use the G0209 flip flag and G2026/G2028
source lane rather than the shared relative-cell guess. The source fixture
covers left, right and center lanes and unflagged graphics. Alcove paths
retain their existing handling.

## Fluxcage checks after terrain admission (2026-12-17)

F0202 continues through the archenemy Fluxcage check after admitting a
closed pit or open fakewall. The C37 fixture covers all three terrain routes.

## Freeze Life and direct creature reactions (2026-12-17)

F0209 now ignores direct danger reactions for frozen creatures except
archenemies. A door collision fixture covers both the Giggler and Lord Chaos
routes while preserving the separate queued-event retry behavior.

## Atari floor object shifts and creature reaction priority (2026-12-17)

F0115 wraps the floor object shift index after sixteen entries, allowing
large piles to render. F0209 now derives reaction priority from raw movement
ticks before applying the special delay substitution. Focused source
fixtures cover both boundaries.

## Native wake and input queue ownership (2026-12-17)

F0314 now clears the resting flag and discards queued input according to the
selected CSB edition. Native damage and explicit wake paths call the same
boundary. Focused fixtures cover Atari, Amiga release commands and a supplied
awake click resolver. Raw mouse replay still needs a CSB host resolver.

## Diagonal creature approach (2026-12-17)

C32 now uses the source Manhattan distance when deciding whether a visible
group enters the adjacent attack route. A diagonal party position retargets
the group to approach instead. The tick fixture covers both positions.

## Atari inventory hands and resting party combat (2026-12-17)

Atari F0291 places the selected inventory champion's hands in the viewport
instead of the status box. F0230 wakes a resting party before resolving a
valid melee attack, including a miss. Focused routing and timing tests cover
these paths.

## Amiga damage popup and action icons; Atari attack ticks (2026-12-17)

Native Amiga C696 damage popup zones and action icon composition now follow
ReDMCSB placement, palette and hatch rules. Atari F0209 attack delays use
the selected media's native values. Controlled geometry and timing fixtures
and original Amiga framebuffer checks cover the restored routes.

## F31 scent and Atari shield borders (2026-12-17)

F31 and F20 F0201 now check the nearby current party through F0198.
F20 retains the source scent-history fallback after that direct check. Atari F0292 composites native shield borders with their
padded source stride and transparency. Controlled fixtures cover both.

## Amiga champion shield borders (2026-12-17)

F0292 now composites the native physical, spell and fire shield borders
in source order with C10 transparency. A raster fixture checks bounds and
overlap.

## Amiga status boxes and creature sight (2026-12-17)

F0292 restores native living and dead champion status boxes. F0202 rejects
immobile creatures before movement checks, and F0197 resolves closed-door
visibility from the map door set. Controlled CSB fixtures cover these routes.

## Amiga champion status bars (2026-12-17)

F0287 now resolves the native C195 to C206 bar zones from C696 and draws
health, stamina and mana from the native party. Synthetic layout and raster
tests cover placement, fill and bounds. Matched original frames remain open.

## Atari action eligibility (2026-12-17)

The Atari action panel and click routes now share the F0383 compacted
action list from native C560, champion skill levels and F0382 hand charges.
The native acting champion owns the selection. A synthetic C560 regression
covers charge and skill gates; the original-media launcher test covers the
active panel. Interactive comparison remains necessary for full parity.

## CSB Fuse sensors and projectile cell matching (2026-12-17)

Atari F0387 draws C010 and native text using the runtime acting champion
and action hand. The original-media check covers the native panel geometry;
F0383 eligibility filtering was verified in the subsequent Atari pass. Amiga F0354 has a focused M11
test for the selected portrait and invisibility hatch.

Atari F0387/F0386 now composes the idle action area from native icon
material and the original G0498 palette. Disabled, candidate and resting
icons use the source hatch phase. The viewport retention test excludes
this independently updated overlay.
Amiga F0354 now draws the selected champion's packed portrait and applies
the native invisibility hatch. The portrait compositor has a bounded pixel
test; a matched original gameplay capture remains open.

F0225 can move an isolated Chaos group onto a single remote
C001, C002 or C007 sensor. The existing F0276 sensor route applies its effect after
linking the group. Other sensor chains remain unsupported. F0209 passes
the packed ActiveGroup.Cells to F0218 as in the source; values above
three cannot match a projectile cell.
F0209 also performs the preferred back-row random gate before checking
creature size and position, preserving the source random sequence.
An audible sensor requests its switch sound before applying its effect.
F0209 clears group aspects and pending group events before entering C7
from an unsuccessful attack or lost group sight.
Its direct approach route skips a second perception check. F0272 handles
the bounded local C10 experience effect without queuing a remote event.
The final failed approach direction also checks the party square before
choosing whether to enter the blocked branch.

## Atari formation and CSB creature movement (2026-12-17)

Atari C028 retains its 80-pixel storage width while F0622 reads packed
19-pixel frames. F0292 now places icons by relative cell and respects the
native held-icon ordinal. F0291 reads the native acting ordinal for C035.
F0209 retains the projectile target cell and skips F0182 for a singleton;
its stale-group path preserves the source ordering of RNG and attack state.
F0225 also admits an isolated levitating group to an empty door tile;
F0267/F0276 preserve the source tile linkage. Collision impacts, sensors
and teleporters remain separate paths.

## CSB centered creature movement and levitating Fuse (2026-12-17)

F0209 C38 cell changes retain group aspect deadlines, including after
partial kills. Centered creatures normalize their cell before the
source shuffle. F0225 also admits an empty open pit when Chaos has
the native levitation attribute. Falls, teleporters and sensor-bearing
destinations remain separate movement paths.

## CSB turn deadlines and Fuse destinations (2026-12-17)

F0209 C38 turn paths retain the remaining aspect ticks through F0208.
The F0225/F0267 Chaos relocation path also admits empty closed and
imaginary pits without a fall. Open pits, teleporters, doors and
sensor-bearing destinations still require their separate movement owners.

## Atari native skill highlight (2026-12-17)

PANEL.C F0351 colors recently upgraded base skills with C07 instead of
the normal C13. The Atari statistics compositor now reads the selected
champion's skill flags; the original-media HUD test checks the glyph
pixels of an upgraded rank.

## Native F31J messages and CSB creature timing (2026-12-17)

F31J uses its 224x33 C015 region and two 17px ANK rows. Rows retain
their individual F0046 timestamps through scrolling and transactional
updates. The native Atari spell panel uses C009 and clears all four
incantation cells. ReDMCSB F0209 preserves C38 aspect carry and handles
a C33 event that encounters an adjacent visible party. JIS font
rendering still requires an authenticated Towns ROM.

## Native attack continuation and portrait ownership (2026-12-17)

ReDMCSB GROUP.C F0209 now retains the next creature event when F0207
finds no attack target, using F0179 with the nonattacking aspect. Atari
F0354 uses the retained champion portrait bitmap when available. Amiga
C009 spell controls remain visible while the inventory is open. The
original-media handoff checks cover the Amiga transition and the Atari
portrait test checks its retained pixels. The original Atari chest check
now includes F0339’s indicator after C025; all tested pixels match. Full
interactive parity remains open.

## Source-owned sight and inventory input (2026-12-17)

ReDMCSB GROUP.C F0200/F0209 checks the acting creature before testing
group visibility and preserves the edition-specific invisible-party
random draws. Atari C232 inventory and face controls now use the
translated 16x16 source zones, including the native mouth animation
origin. Amiga inventory input follows C696 slot order before the
chest panel route. Amiga original-media tests exercise all 30 inventory
slots; chest clicks are skipped when the loaded dungeon has no readable
container. Atari status icons use the champion cell and facing, and native
face controls and mouth animation use translated coordinates. Original-media
and controlled runtime checks cover these paths; full interactive parity
remains open.

## Native monster timing and platform HUDs (2026-12-17)

ReDMCSB GROUP.C F0205 now consumes the shared random stream for opposite
turns, F0207 selects attack-any targets by source slot order and retains the
edition-specific projectile sound fallback, and F0209 preserves deferred
event ticks while life is frozen. Atari inventory slots use the selected
champion and the acting-hand frame; invisible portraits use the native hatch.
Amiga F0292 status names and F0394 spell controls use native graphics and
font material. Controlled original-media pixel checks cover the HUD paths;
interactive frame comparisons and complete gameplay parity remain open.

## Native Amiga inventory and message rows (2026-12-17)

ReDMCSB CHAMDRAW.C F0290/F0291/F0292 and PANEL.C F0355 now use the
selected champion's native Amiga inventory slots, icon atlases, identity,
statistics and load text zones. F0304 level messages retain each row's
foreground; F0646 wraps supported Amiga dungeon messages at source width.
Original A31/A35 English and multilingual media exercise the panel and native
font paths. F31J text and continuous message scroll animation remain open.

- 2026-12-16: Bind original Amiga M564/C699/C700 text to the selected language. A failed binding restores the previous boot. FM Towns no longer requires C032 when the champion is not poisoned.

## Native skill, statistics and scroll panels (2026-12-17)

ReDMCSB PANEL.C F0351 now draws native Amiga and FM Towns skill ranks and
statistics using the selected edition's text and font. F0304 marks upgraded
base skills and F0353 clears the viewed champion's highlights when the leader
hand is empty. The Atari ST uses its own statistics and scroll composition;
its build does not expand the optional magic-map or creature-name tokens.
Original-media tests cover the Amiga language layouts, FM Towns labels and
Atari panel pixels. Full interactive visual parity remains to be checked.
- 2026-12-16: Restore the F31 English skills/statistics panel and Atari champion-bone names from PANEL.C F0351/F0342. Original-media tests check the source panel, statistics and champion ownership.
- 2026-12-16: Restore Atari inventory object icon and name composition from
  F0342/F0335. Original-media checks cover the icon and text raster.
- 2026-12-16: Restore the F31 native action hatch and A35M entrance Quit
  pointer route. Amiga credits now accept right-click as well as left-click.
- 2026-12-16: Fix the input queue collision fixture's undersized buffer,
  detected by the Linux stack protector.
- 2026-12-16: Correct Atari F0335/F0336 name, attribute and weight placement
  against PANEL.C:1195-1196 and 1245. The original-media pixel test checks
  the direct name position and the separate continuation text origin.
- 2026-12-16: Add F31 English food inspection panel and text. Missing F31
  archives now skip the resume test; rejected boots fail without dereferencing
  an absent runtime dungeon.
- 2026-12-16: Draw the F31 English food name and icon in their native zones.
  Restore Amiga entrance input ownership and accept a key on the credits page.

- 2026-12-16: Restore Atari inventory F0339 object indicator from C018/C019.
  The original-media HUD test checks transparent pixels for both states.

- 2026-12-14: Add an original-media dynamic Atari CSB HUD assertion. The
  authenticated ST 2.1 C04 enters C6 and lands a C38 attack on the original
  C127 champion; the following production M11 frame is checked against the
  ReDMCSB `CHAMDRAW.C F0292/F0287` bar masks using the live runtime receipt.
  The champion's health is 282/300 and the 25-row source bar has 24 filled
  rows. `csb_v1_atari_campaign_group_events_real` passes with the original
  STX and Utility MINI.DAT. This verifies dynamic health redraw after a real
  campaign hit, not complete HUD/viewport pixel parity.

- 2026-12-14: Repair the Atari ST original-capture helper's X11 routing. Hatari
  now uses the helper's private Xvfb display even when the caller inherited a
  Wayland session, and timed mouse/key actions reacquire Hatari's X window ID
  after its title-to-menu mode switch. A TOS 1.62 / Atari ST 2.1 capture run
  wrote native 640x400 frames at 18, 36, 54, 72, 90, and 108 seconds; the
  timed click path also completed without stale-window errors. The source
  media hashes and private frame hashes are in the ignored capture receipt
  beneath `.codex-scratch/csb-original-capture-2026-12-14-x11/` and
  `.codex-scratch/csb-original-capture-2026-12-14-sequence/`. This verifies
  the reference-capture path only, not Firestaff visual parity or menu-action
  semantics. The independent `csb_v1_atari_hud_bar_graphs` test built and
  passed on TRV2, checking original bar masks, heights, colors, and admission.

- 2026-12-10: Verify the A31M live Amiga F0115 creature pass with an
  authenticated original C04 group. ReDMCSB `DUNVIEW.C:F0115:5201-5220`
  traverses this pass, with MEDIA720 M618 beginning at graphic 584. The test
  locks original C04 `0x1003` at map 1 `(1,10)`, independently decodes its
  selected M618 rasters from the chosen ADF, and byte-compares them with the
  loader's source assets. Paired production frames unlink and restore that
  Thing; the source callback draw-count delta is exactly three, all 3,411
  changed pixels stay inside the corresponding native C3200 placements, and
  no marker is drawn. This exposed that the Amiga viewport discarded F0115
  draw counts after a successful frame; M11 now publishes those counts to the
  same runtime telemetry used by the PC34 and FM Towns routes. The
  original-media test passes on A31M, A35M, and A35E with the same 3,411-pixel
  delta. A31E was skipped because no matching English-only A31 package was
  available in the configured data directory. This proves the selected C04
  route only, not full Amiga creature, combat, or pixel parity. Test:
  `csb_v1_m11_launcher_handoff_boundary`.

- 2026-12-10: Restore the Amiga CSB C15 floor-footprint draw in the live M11
  viewport. ReDMCSB `DUNGEON.C:F0172` marks visible current-party scents and
  `DUNVIEW.C:F0108` recursively draws `M639/M749-M753` after ordinary floor
  ornaments. Amiga MEDIA720 graphics 379-384 now resolve through the original
  C696 F0635 floor zones and are submitted by the production CSB viewport;
  G0102[15]'s zero-initialized MEDIA720 coordinate selector is preserved.
  The A31M/A35M/A35E original-media M11 tests create one controlled scent on a
  visible floor square; A31M verifies that native graphic 380 changes 51
  pixels inside C696 zone 1503, with no pixels changed elsewhere. A separate
  ZIP/ADF test verifies nine real C15 placements and the two far-lane
  source-null cases. This proves controlled scent draws across those Amiga
  variants and the A31M source geometry; natural scent accumulation, other
  zones, Atari and a matched original executable capture remain open. Tests:
  `csb_v1_amiga_runtime_graphics_real`,
  `csb_v1_amiga31_m12_m11_real_media_handoff`,
  `csb_v1_amiga35_original_adf_cli_boot`, and
  `csb_v1_amiga35_english_original_adf_boot`.

- 2026-12-10: Add Atari ST CSB footprints to the F0108 floor pass and bound
  dungeon map reads by the header's `RawMapDataByteCount`. ReDMCSB
  `DUNGEON.C:F0172` selects the scent window and `DUNVIEW.C:F0108` draws the
  dedicated 241-246 bitmap bank using G0206 coordinate set 2. Original Atari
  GRAPHICS.DAT/DUNGEON.DAT verifies the nine footprint projections and the
  real-media renderer blits 20 floor ornaments/footprints without writes
  outside their native boxes. Atari and Amiga original DUNGEON.DAT probes
  both pass the stricter map-region bounds. This verifies source selection,
  source crops, and the tested binary regions; natural scent accumulation and
  matched original-executable pixel captures remain open. The dungeon loader
  has 18 focused boundary tests. Test: `test_csb_v1_csbwin_layout_0232`,
  `test_csb_v1_dungeon_loader_pc34_compat`, and
  `test_csb_v1_amiga_dungeon_probe`.

- 2026-12-09: Add Atari ST original-media D1C object receipts for DB6 armour
  and DB7 clothing. The Utility `MINI.DAT` test follows each Thing through
  F0141 ObjectInfo, the Atari G0237 aspect table, and G0209's native graphic,
  then verifies that unlinking the Thing changes pixels in the reported live
  object rectangle. DB6 `0x182b` is tested behind `0xd82a` and weapon `0x145b`
  on map 6; DB7 `0x1c02` is tested behind `0x0d95` on map 5. This covers two
  authentic chain entries and proves live-frame participation only; it is not
  source-pixel or original-executable parity, complete DB6-DB9 coverage, or
  proof of far-cell rendering. Test: `csb_v1_m11_launcher_handoff_boundary`.

- 2026-12-09: Restore the Atari ST F0349 mouth animation layer. The source
  `MEDIA009` path draws C205/C206 directly at screen `(56,46)`, while Firestaff's
  Atari C232 renderer returned before the generic viewport-relative C545 layer.
  The Atari-owned HUD composition now draws an active mouth frame at the
  original screen coordinates. The authentic Utility `MINI.DAT` renderer test
  verifies that a controlled C206 frame changes pixels only within that
  16x16 source rectangle. This proves frame placement on the Atari renderer;
  held-food consumption, all four live animation intervals, and complete HUD
  parity remain unverified.

- 2026-12-09: Extend the authentic Atari ST M11 combat test through a second
  successful pointer-driven PUNCH. Between attempts it advances source idle
  ticks, requires the champion action lock to expire, and confirms that the
  original C04 group's HP decreases again. The original Atari ST 2.1 campaign
  media test verifies two damage events against C04 `0x1003` (HP `411->399`
  and `399->379`). This covers repeated melee input and the tested cooldown
  route only; it does not establish general CSB combat or platform parity.
  Test: `csb_v1_atari_campaign_group_events_real`.

- 2026-12-09: Keep the authentic Atari ST PUNCH check at the current runtime
  party coordinates. On original map 1, the fixture starts two open tiles
  from an attackable C04, then reaches the adjacent square with one actual
  M11 `UP` input through the CSB bridge before activating group AI. The PUNCH
  check searches only beside that current position and does not relocate the
  player. The original STX/MINI test passes with the movement receipt, monster
  C38 damage and two PUNCH damage events. It still uses a controlled map-1
  starting pose; navigation from the campaign start remains open. Test:
  `csb_v1_atari_campaign_group_events_real`.

- 2026-12-09: Extend original-media Amiga floor-pit checks through D2, D1, and
  D0. The A31M test mutates one corridor square in memory, then requires the
  shared viewport renderer to select the original M756-M761 graphic, resolve
  its corresponding C855-C863 anchor from the authenticated C696 layout, and
  place visible nontransparent source pixels at that location. Edge-clipped
  zones are compared only inside the viewport; pixels overwritten by later
  source layers are not treated as pit mismatches. ReDMCSB `DUNVIEW.C:F0120-
  F0127` and `COORD.C:F0635` are the source references. The top-level M11
  production callback controls cover A31M D3L/D3R M754/C852/C854 routes. This
  verifies shared-core source selection and visible pixel placement on A31M;
  it does not establish full M11-wrapper parity at every depth, A35/Atari
  parity, or a matched frame from the original executable. Test:
  `csb_v1_amiga31_m12_m11_real_media_handoff`.

- 2026-12-08: Verify F31 FM Towns F0349 food consumption against the original
  English and Japanese media. The regression selects an edible, mouth-allowed
  Thing from the authenticated DUNGEON.DAT table, assigns it to a controlled
  leader-hand state, then clicks C545 through normal pointer dispatch. Both
  editions verify the exact G0242 food gain/cap, Thing detachment, hand/load
  mutation, input lock, alternating C205/C206 frames, four eight-VSYNC waits,
  and a single C08 request after the final wait. This proves controlled
  FMTowns food use, not natural pickup, potions, waterskins, or Atari/Amiga
  F0349 parity. Tests: `csb_v1_fmtowns_en_m11_real_media_handoff` and
  `csb_v1_fmtowns_ja_m11_real_media_handoff`.

- 2026-12-08: Keep CSB F0402/F0231 melee rolls on the persistent source
  `G0349` stream. `PROJEXPL.C:F0231` consumes `BASE.C:F0027` through the
  M002/M003/M004/M005 random macros; the runtime no longer reseeds a local
  generator from game time and action coordinates. The C38 Giggler regression
  starts at `0x5ca1ab1e` and verifies the exact 14-step F0027 state
  `0x29449814`, along with the native HP delta. A melee action without a target
  leaves G0349 unchanged. This verifies the bounded F0231 route, not complete
  CSB combat or campaign RNG parity.

- 2026-12-08: F0402 now walks heterogeneous square Thing chains using the
  two-byte next-Thing prefix before applying the 16-byte minimum to C04 groups.
  This prevents a short 8-byte type-3 Thing from hiding the following group.
  The authentic F31 EN/JA M11 regression uses the Prison pose at map 4,
  `(22,18)` facing west and the normal C696 PUNCH pointer row. Both editions
  reach the adjacent original group and reduce its HP by one on the real roll;
  the persistent seed advances from `0x7ae3` to `0xab4756c8` in exactly 15
  `BASE.C:F0027` draws. This covers the tested initial Prison encounter only,
  not general melee balance or full campaign combat parity.

- 2026-12-08: Route readable MEDIA720 C02 inscriptions through the complete
  C696 F0635 line anchors. M11 now uses each C1000..C1003 center X as well as
  its bottom Y when placing M648 glyphs, instead of assuming center X=112.
  The authenticated Amiga C696 record and packed F31 English/Japanese C696
  records verify the centers and the M648 line renderer tests pass. All
  supplied retail centers are currently 112, so this removes a hardcoded
  layout assumption without changing their expected placement. Matched
  original-renderer inscription frames and full CSB viewport parity remain
  open.

- 2026-12-08: Correct Atari/M68K saved-dungeon byte normalization. The old
  whole-word swap reversed adjacent `GROUP.Type`/`GROUP.Cells` and map
  `OffsetMapX`/`OffsetMapY` byte fields. The shared field-aware converter now
  serves both compressed DUNGEON.DAT loading and native Atari save handoff. The
  hash-locked `MINI.DAT` regression verifies C04 `0x1086` as Type 16/Cells 108,
  and `0x1047`/`0x1052` as Type 17/Cells 177/198; this confirms the formerly
  misread 108/177/198 values were cell bytes, not creature IDs. The corrected
  save enumerates 145 off-party groups and the controlled C37 chain moves
  original creature 22, Thing `0x1037`, across two source-timed steps. Atari
  and Amiga compressed DUNGEON.DAT probes still pass. The MINI.DAT's final
  calculated map-metadata span exceeds its byte length by six bytes; its square
  ranges and the metadata read by accessors are bounds-checked. Save-mode
  normalization enforces a six-byte maximum metadata tail; a boundary test
  accepts six missing bytes and rejects seven, while strict DUNGEON.DAT loading
  still rejects incomplete metadata. This does not
  establish an untouched campaign timeline or all-edition save parity.

- 2026-12-08: Add ReDMCSB `MOVESENS.C:F0267` group stair-transition
  handling to the C37 consequence chain. A controlled two-map fixture enters
  a creature-scope C05, reaches downward stairs, resolves the aligned lower
  map and F0155 exit, rotates the linked C04 Thing cell, and checks the
  resulting C37/aspect owner and active-group receipt. The focused runtime
  suite passes 1,069 checks. This source-locked fixture does not establish an
  authentic CSB save route through those stairs.

- 2026-12-08: Add a hash-locked Atari ST 2.1 real-save check for the off-party
  C37 route. The original `MINI.DAT` (MD5
  `531ea104a2fbc2011ea73d11f274c57d`) loads 11 maps with the party on map 4
  and 142 groups on other maps. With its saved RNG state and a controlled C37
  trigger, the production runtime moves original Giggler group `0x101c` on map
  1 from `(6,13)` to `(6,14)`, consumes the expected single RNG draw, keeps
  the ActiveGroup count unchanged, removes the source event, and queues only
  one destination C37 at the source 48-tick delay. The new CTest passes against
  the authentic nested `MINI.DAT`. The saved timeline itself had no off-party
  C29-C41 events, so the trigger is a controlled source event; this does not
  claim an untouched save replay or an authentic cross-map route.

- 2026-12-08: Extend the authenticated off-party C37 probe through its next
  source-requeued event. The original Atari `MINI.DAT` dispatches the second
  C37 after exactly 48 ticks, consumes exactly one additional saved-stream RNG
  draw, retains ActiveGroup ownership outside the party map, and leaves one
  correctly prioritized C37 queued at the source delay. This proves two
  controlled transitions from an authentic save state, not a naturally saved
  event chain or complete off-party campaign parity.

- 2026-12-08: Mirror ReDMCSB `GROUP.C:F0209`'s MEDIA240 off-party gate for
  C29-C41. Only C32/C33/C37/C38 now perform one shared-G0349 random F0202
  step, run the group move/floor consequences without creating ActiveGroup
  state, then queue C37 at `max(abs(map gap) * 16, MovementTicks * 2)` with
  source movement priority. All other C29-C41 events are ignored off-party.
  The focused runtime test passes 1,059 checks, including all four admitted
  events, all nine ignored event types, blocked movement, exact RNG state,
  destination chain and deadline. Original-media boot probes reach loaded
  two-map worlds for CSB Atari ST, Amiga 3.1 and FM Towns English. Those probes
  establish startup/data admission only; off-party gameplay on authentic
  timeline states and full F0202/F0267 consequence parity remain open. The
  return-to-party-map handoff now also follows MOVESENS.C F0267 calling
  GROUP.C F0183/F0180: the destination group becomes active, useless behavior
  resets, and a single destination C37 starts at GameTime+1. A deterministic
  two-map teleporter fixture covers party-map entry and deferred party-square
  collision ownership. No matching route has yet been
  confirmed in the hash-pinned original FTL media, so this is source-locked
  fixture evidence rather than authentic-map gameplay evidence.

- 2026-12-07: Restored CSB's M11 query-world snapshot after fresh-game startup.
  F0435's authenticated loader expands the live SFT by 300 rows while retaining
  the original media checksum, so the strict checksum parser rejected the
  already verified runtime buffer. The query handoff now admits only the
  verified current handle with its new-game SFT reserve, parses an exact
  checksumless body copy, and keeps ordinary media/save parsing strict. The
  real-media M12/M11 handoff passed for Atari ST v2.1, Amiga 3.1/3.3, and
  FM Towns English/Japanese; the checksum-strict CSBWin layout unit also
  passed. This verifies startup handoff and mirror-catalog availability, not
  complete gameplay or visual parity.

- 2026-12-06: Restore F0434's 300 free SquareFirstThing rows for normal and
  bonus new-game lifetimes before publication. Preserve the old world on
  allocation failure and keep generic source/save parsing unchanged. The
  final candidate passes 359 checks in Release and strict ASan/UBSan;
  local F31 English/Japanese and Amiga33 payload probes match both modes.
  Rebuilt frontend source-fixture handoff and actual projectile-frame gates
  also pass. Original-media handoff branches and legacy reference resume
  remain skipped, not verified. See
  [bounded evidence](docs/csb/csb_newgame_square_first_thing_reserve.md).
- 2026-12-06: Correct live C49 requeue timing from the admitted CSB edition
  and pre-move map: Atari S20/S21 uses +1 everywhere; Amiga/F31 uses +1 on
  the source party map, +3 elsewhere. All 64 dispatch cases pass Release
  and strict ASan/UBSan; baseline has 56 clock assertion failures. Correct
  the uncalled inactive F0145 accessor's CreatureType interpretation and
  retire the unused invented teleporter whitelist. The real C37 admission
  path passes a tight two-slot physical-ownership test in both versions.
  See [scope and remaining gaps](docs/csb/csb_source_timing_and_admission.md).
- 2026-12-05: Removed signed intermediate overflow from the legacy seeded
  16-bit reincarnation compatibility generator. Unsigned multiplication keeps
  the intended low-word stream without undefined behavior. The existing
  per-stat F0309 reincarnation/max-load regression exposed the overflow under
  UBSan and passes after the fix, within the 150-case integrated sanitizer
  selection. This is a compatibility correction, not original RNG parity.

- 2026-12-05: Corrected the C006 corridor route-guard test prerequisites:
  Local.rawWord now packs ticks2 in bits15:8 while preserving health2 and
  reserved low bits, and the fixture listener is explicitly within range.
  Existing exact C04 ownership, audible BUZZ, event counts, C65 tick and
  wrong-square rejection assertions remain intact and pass Release and
  ASan/UBSan. The
  production CSB runtime already decoded the source fields and distance
  correctly; no runtime behavior or new original-media CSB parity is claimed.

- 2026-12-05: F0252 C60/C61 receipt validation distinguishes an allocated
  detached C04 from a freed pool slot. Original MOVESENS.C:831-843 leaves
  allocated detached groups for retry; DUNGEON.C F0166:2115 uses Next=NONE
  for free records. The regression retains linked admission, adds explicit
  detached admission, and rejects a freed record with an invalid receipt.
  Three focused retry/transaction source fixtures pass Release and ASan/UBSan on trv2.
  This is source/invariant evidence, not a new original-media CSB replay.

- 2026-12-04: Corrected canonical SENSOR.Local.Multiple reads to source
  bits15:4 across CSB local effects, launchers and generators. F0185 receipts
  retain the complete raw word for provenance; health multiplier and ticks
  now ignore reserved low4. Generator re-enable timing uses the same source
  layout. Correct-format Arrow51 fixtures isolate pre-fix rotation/XP failure;
  the fourteen-test shared/CSB source/synthetic batch passes on trv2 with source-SHA
  equality, covering launcher energy/native reload and exact generator health.
  No original CSB media or BIOS was copied, and this is not a new original-
  media CSB runtime/parity result. Existing format fixtures preserve their
  gameplay oracles and now encode the actual high12 field.

2026-12-04 Atari F0115 clipped-object pile regression: the real-media
`csb_v1_atari_f0115_creature_plan_real` test now boots the installed original
Atari ST v2.1 disk and reads its C558 object-coordinate/aspect records plus
native C559 object pixels. The selected aspect-0 D3C cell has G0218 `(125,72)`.
A controlled in-memory pair uses that authentic object twice in one source
cell: the first actual production F0115 draw is clipped by a narrow framebuffer
and returns zero pixels; its positive source Y advances the pile ordinal, so
the second draw uses G0217 shift index 9 rather than index 8. Its complete
320x200 production raster matches an independent expected raster from the
original pixels, ReDMCSB G0217/G0223 shifts, D3 scale, palette, flip and
transparency. The focused real-media test and F0115 cell-order unit test pass.
The original STX SHA-256 remained
`aea724d663554e84393a77c45c010753c5bfb1a3a5a83d1264b5ef2af9aa5c6f`.
This verifies the bounded clipped-draw/ordinal/pixel path; it does not prove a
naturally occurring two-object campaign chain, native display capture or full
Atari viewport parity.

2026-12-03 authentic CSB Amiga ZIP member case: the installed original
English A31 archive stores `Graphics.DAT` and `Dungeon.DAT`, while the
case-sensitive virtual-path reader requires the exact central-directory
spelling. Native companion selection previously constructed uppercase
`DUNGEON.DAT`, causing an otherwise complete archive to be rejected before
launch. The ZIP central-directory resolver now returns the exact sibling
member path and preserves the selected archive owner; the ZIP unit test uses
the installed original archive when present, and nested ZIP virtual paths
retain their existing member chain. The focused Amiga CLI/M12/AUTO
real-media script passed, reaching the authentic runtime from direct startup,
the start menu, and AUTO discovery. This verifies that installed ZIP route,
not loose AmigaDOS, ADF, or complete CSB Amiga parity.

2026-12-02 Current-main authentic no-game menu verification: the CSB-only
FM Towns route scanned a data root containing only the original CSB archive,
reached the first runtime, returned from platform selection, and successfully
reselected CSB. The focused DM1/CSB/DM2 game-picker suite also handed off to
original CSB FM Towns, Atari ST, Amiga 3.1, and Amiga multilingual editions;
the Amiga language/version row accepted Right-arrow selection. Original source
archives were hash-checked. These dummy-driver routes verify the tested menu
selection and CSB-only runtime path, not physical input, native display, or
visual parity.

- 2026-12-02: Re-ran the mixed authentic-media M12 launcher matrix on current
  source. With FM Towns, Atari ST, and Amiga media installed, automatic
  selection chose the FM Towns campaign; platform cards selected the original
  Atari and Amiga campaigns, and explicit CLI platforms retained the expected
  edition identifiers. Bare `--game csb` and the default per-user data root
  also reached the authentic FM Towns title/startup route. The regression
  checked original media hashes unchanged. This covers startup routing and
  first-runtime handoff, not full gameplay or visual parity.

- 2026-12-02: CSB FM Towns CDDA now reads only the selected audio track from
  the original stored BIN member in its ZIP. The previous path allocated the
  full 507,062,976-byte disc image on each track request; the authentic CUE
  track 02 read is 8,467,200 bytes. Deflated ZIP members and other media keep
  the existing fallback. The ZIP range regression matched interior and
  end-of-member bytes against the original image, and both authentic English
  and Japanese FM Towns M11 handoff tests passed while requiring the live
  original track 02 stream. This verifies that source-audio path, not complete
  FM Towns audio or gameplay parity.

- 2026-12-02: Marked `csb_v1_atari_st_m12_m11_real_media_handoff` as skip-safe
  in CTest. Its wrapper returns 77 when the authentic Atari ST game/utility
  disk pair or required archive extractor is unavailable; CTest previously
  treated that intentional media skip as a test failure. This only corrects
  missing-media reporting and does not add Atari startup or gameplay coverage.

- 2026-11-01: Verified CSB Atari player melee through M11's production pointer
  input path. The authentic campaign test opened the C127 champion's source
  G0489 actions and selected PUNCH from the menu; original map-1 C04 `0x1003`
  fell from 411 to 401 HP. Existing monster-to-champion C38/C39 damage and
  MINI.DAT projectile checks still pass. This closes the M11-to-runtime
  dispatch evidence gap for the tested Atari route only. The party pose is a
  controlled setup on original records; campaign navigation, physical mouse
  input, other CSB editions/platforms, full combat and visual parity remain
  open in `TODO-csb.md`.

- 2026-11-01: Fixed the CSB Amiga A31M no-game launch selecting the wrong
  sibling disk for its SWSH prelude. The launcher now reads `SWSH.FTL` beside
  the authenticated graphics member selected by the menu. A Debug build and
  manual `--debug` launch against the original Amiga 3.1 multilingual archive
  logged `startup-source-complete` with 30 source VBlanks, then showed the
  A31M title animation advancing through frame 30. The release v3.0.422 does
  not contain this change. SDL dummy-driver evidence does not prove native
  Amiga display or audible output; remaining editions are listed in
  `TODO-csb.md`.

- 2026-12-10: Added an authentic-media integration gate for the CSB Atari
  MEDIA020 C050 Fluxcage route. The test boots the original Atari ST 2.1
  English package, runs the production M11 F0115 per-square schedule and its
  deferred F0113 field pass, then compares the rendered C074 pixels and RNG
  state with the source-derived expectations. The visible D2C route writes
  1,281 pixels and consumes exactly two source RNG draws; detached C15 and
  invisible D3C controls change neither pixels nor RNG. This verifies a
  controlled live route, not a naturally played Fluxcage encounter or full
  Atari visual parity.

- 2026-10-30: Implemented the CSB Atari MEDIA020 F0113 Fluxcage field route.
  The F0115 pass rescans the authentic C15 chain, binds the last matching C050
  to its live runtime explosion, and applies ReDMCSB visibility, door-pass,
  endgame, and RNG rules. F0133/F0132 composition uses original C074 and masks
  with source-defined G0188/G0163 geometry. The source-plan test passes, and
  the original Atari `GRAPHICS.DAT` test pins masked D3L and unmasked D2C
  compositions. The installed S21E save cannot reach a C050 scenario, so live
  chain binding, RNG progression, ordering, and final in-game output remain
  open in `TODO-csb.md`; this is not full CSB Atari viewport parity.

- 2026-10-30: `csb_v1_fmtowns_native_cli_boot` passed in 138.00 seconds and
  `csb_v1_amiga_native_cli_boot` passed in 71.39 seconds on the current M4
  build against installed authentic media. These checks cover their tested
  menu/CLI startup routes only; they do not establish physical-display or
  complete CSB platform parity.

- 2026-10-30: Added `return_to_menu_rescans_csb_atari_only_real_media` to
  cover the case where authentic Atari ST is the only CSB edition installed.
  The test reached the original Atari runtime, returned to M12, and verified
  that the isolated scan reports CSB available while DM1 and DM2 remain
  unavailable. SHA-256 of the original archive was unchanged. This closes a
  return/rescan test-coverage gap only; it does not prove additional gameplay
  or presentation parity.

- 2026-10-30: Added and ran `csb_v1_atari_only_auto_start` against the
  authentic Atari ST software archive. With an isolated data root containing
  only that archive, bare `--game csb` AUTO startup and the no-game M12 picker
  both selected `st20-21-en` and handed off to `atari-st-animate-ftlcode`.
  The test verifies the source archive hash is unchanged. This closes the
  Atari-only AUTO selection and menu-handoff coverage gap; it does not verify
  further runtime or gameplay parity.

- 2026-10-30: Added and ran an authentic no-game M12 runtime regression for
  CSB Amiga 3.1/3.3 multilingual. It selects the Amiga multilingual edition
  from the original software archive, chooses English in the source language
  screen, and verifies the A31 English runtime reaches its first loaded level
  and viewport receipt at `(9,0)`. The original archive hash remains
  unchanged. CTest: `m12_main_menu_csb_amiga_multi_runtime_real_media`.
  This verifies local macOS arm64 startup only; other hosts and full visual,
  audio and gameplay parity remain open.

- 2026-10-30: Added and ran an authentic no-game M12 startup regression for
  CSB Amiga 3.5 English. An isolated data root containing only the original
  `Chaos Strikes Back for Amiga 3.5 CTRaw.7z` was scanned and selected from
  the game/platform menus. The log identified `amiga35-en` and the exact
  `archive::English.raw::Graphics.DAT` owner; the runtime receipt confirmed an
  active CSB session, loaded level, original party position `(9,0)`, and
  nonzero viewport hash. The source archive hash remained
  unchanged. CTest: `m12_main_menu_csb_amiga35_runtime_real_media`.
  This verifies the local macOS arm64 menu-to-runtime route only; native
  Windows/Linux and visual/audio/hardware parity remain open.

- 2026-10-30: Added an authentic-media M12 pointer regression for selecting
  CSB Atari ST v2.1 while the deferred startup scan is running. The first
  platform click is recorded as safely deferred in `--debug`; after scan
  publication, retrying the same card reaches the original Atari ST launch
  handoff. The test verifies the source archive is unchanged. This verifies a
  bounded menu route, not automatic click resumption or complete CSB parity.

- 2026-10-30: The authentic CSB Amiga 3.5 menu test now covers both keyboard
  and pointer selection. Its pointer session clicks the CSB cover, the Amiga
  platform card, and Custom, cycles the rendered version tile to the matched
  Amiga 3.5 English edition, then clicks Launch and verifies the exact launch
  intent. `m12_csb_amiga_version_menu_real_media` passes against the installed
  original archive. This exercises M12's production pointer handler and real
  media scan; it does not test OS-delivered physical mouse events or gameplay
  parity.

- 2026-10-24: CSB startup title and Entrance now retain elapsed source-VBlank
  debt across a blocking host presentation. The loop advances all due source
  ticks and composes the newest state once, allowing intermediate frames to
  drop when presentation runs below the source cadence. PC/VGA remains at its
  source 70 Hz, FM Towns keeps its Timer-A accumulator, and Amiga startup now
  wakes at its PAL 50 Hz interval. The focused
  `csb_v1_m11_startup_vblank_cadence` test passes. This verifies scheduler
  policy and platform intervals; native 30/60/120 Hz display measurements and
  visual/audio parity remain outstanding.

- 2026-10-21: The original CSB Amiga 3.5 CTRaw archive contains English and
  multilingual disks, but AUTO previously failed to admit the English disk.
  The package gate submitted 257 repeated copies of one digest to a batched
  virtual-file lookup; that API deduplicated the request and returned no
  match. Discovery now resolves the edition-specific graphics digest
  directly, then verifies English APPB.FTL and BJELoad_R beside that disk.
  Six authentic files were hash-checked in both CTRaw disks, and the original
  archive passed direct CSB scanning with English selected. Four authentic
  CLI/menu startup routes passed: AUTO, explicit Amiga, multilingual Amiga,
  and direct raw. The FM Towns progress regression also passed after updating
  its task-label match. These SDL dummy-driver checks verify startup routing,
  not native display, audio or physical-input parity.

- 2026-10-19: CSB FM Towns M12 now accepts `--data-dir` paths naming the
  selected original `GRAPHICS.DAT` or `DUNGEON.DAT` directly. F31 English and
  Japanese files are authenticated against the requested edition before the
  launcher resolves CDATA/CJDATA and its disc-root title/program companions.
  The FM Towns reselector also handles the source installation root that M12
  passes for loose media. The full authentic English CLI/menu regression
  passed for both CLI and M12 paths, through the original MINI.DAT party, and
  verified the closed Entrance in all three presentation modes. Separate
  Japanese original-media CLI and M12 runs passed for both selected files.
  This is functional startup evidence using SDL dummy output, not physical
  display or audio parity.

- 2026-10-15: English Amiga inventory now checks all collected loose graphics
  candidates before choosing a complete original package (bounded to 256,
  sorted, fail-closed on overflow). A root-level A35E orphan previously hid
  a complete child installation. The extended original A35E regression now
  passes root plus nine orphan copies before a complete child, CLI and M12
  runtime with exact chosen graphics/dungeon paths, selected-orphan rejection
  and missing-owned-dungeon rejection despite a matching neighboring file.
  A further original-media reproduction showed a selected incomplete A35E
  graphics file launching a neighboring A33M edition. A final English file
  pin now rejects that replacement in CLI, scoped and unscoped M12, while
  complete explicitly selected English graphics still reach runtime. Required
  English dungeon receipts retain the selected loose or virtual disk owner.
  Final English-pin A31E archive CLI/M12/AUTO regression passes; original
  native A35E CTRaw regression passes in 33.46 seconds. The new scan-only
  257-copy original-file boundary passes in 0.62 seconds, reports
  `media-discovery-incomplete ... reason=candidate-limit`, and publishes no
  arbitrary partial English owner. Allocation failures also report their path
  and clear affected English rows; allocation fault injection was not run.
  Native English Amiga startup consumes M12's verified graphics receipt and
  same-owner dungeon instead of rediscovering a different copy. A31E retains
  its existing required startup-media checks. These are macOS dummy-driver
  functional checks, not visual/audio parity evidence.

- 2026-10-15: English Amiga A31/A35 readiness now requires the authenticated
  APPB.FTL C03 game and BJELoad_R C02 launcher beside the selected graphics.
  One shared check serves M12, native boot-profile admission and the M11
  handoff, replacing the repeated handoff loops. ReDMCSB COMPILE.H:199-213
  and :274-282 establish these program roles; A35E SWSH remains optional.
  Before the fix, an authentic A35E install without APPB still reported
  READY/FOUND. The original A35E regression now passes mixed-case CLI/M12
  runtime, missing/ambiguous/wrong-authentic-hash APPB and missing-loader
  rejection, neighboring-file isolation and original/staged hash checks.
  A mixed incomplete A35E plus complete A33M scan keeps A33M selectable.
  Existing authentic A31E CLI, both presentation modes, runtime input matrix,
  M12 and clean-config AUTO startup also pass after the shared check.
  Native original A35E CTRaw CLI regression passes in 37.41 seconds, covering
  archive and direct raw ownership through the same required-program check.
  These macOS dummy-driver tests do not establish native display/audio parity.

- 2026-10-15: Loose original Amiga companions now resolve by a unique ASCII
  case match beside the admitted graphics file. Boot admission, M12 and the
  native startup owner share this policy for TITL.DAT and startup programs,
  including APPB.FTL; duplicate case-equivalent files reject ownership.
  The shared portable helper also replaces the existing DM1 engine enumerator.
  Original A33M mixed Titl.dat failed inventory admission before this change.
  The focused case-sensitive HFSX regression verifies uppercase baseline and
  mixed Titl.dat/Appb.ftl CLI runtime, mixed-case M12 runtime, both ambiguity
  rejections and unchanged original/staged four-file hashes. These are SDL
  dummy-driver checks on macOS, not native display/audio parity evidence.
  Shared-helper nonregression also passes authentic DM1 Atari full CLI/M12
  case ownership (including unscoped AUTO), Amiga demo startup/ambiguity and
  the four-route loose graphics alias matrix. Original A22G archive CLI and
  M12 startup also pass after the shared-helper change.

- 2026-10-15: Direct original English CAPS raw capture also passes M12
  AUTO to loaded runtime and first movement (35.99 seconds). The regression
  requires raw::Graphics.DAT ownership without a substituted outer archive,
  the original graphics hash, drained input and unchanged source/raw SHA-256.
  This closes direct-raw menu coverage on the Mac dummy-driver route; native
  Windows/Linux, utility gameplay and display/audio parity remain open.

- 2026-10-15: Direct original CAPS .raw selection now follows the bounded
  signature-based Amiga reader instead of the generic raw-CD classification.
  Single/list scans and direct virtual reads preserve raw::Graphics.DAT
  ownership. Before the fix the original English capture was unavailable;
  the four-route CLI regression now passes AUTO/explicit English archive,
  multilingual ZIP and direct original English raw to loaded runtime/movement
  (35.31 seconds). English and multilingual M12 both reach first movement
  (40.17 and 36.70 seconds); all three tests pass in 72.06 seconds at -j2.
  Source/archive SHA-256s remain unchanged, including the original raw capture.
  Localization checks pass. These Mac dummy-driver checks do not establish
  native Windows/Linux behavior, direct-raw M12, utility play or visual/audio
  parity.

- 2026-10-15: Native in-memory CTRaw OFS intake now preserves sector
  presence, accepts identical revolutions and rejects conflicting valid sector
  payloads. Signature-aware nested 7z/ZIP routing keeps exact raw-member
  provenance and existing ISO/Atari transport rules. Original English and
  multilingual graphics plus all eight startup programs match independent
  hashes (1.32-second file test). English AUTO/explicit CLI and multilingual
  explicit CLI reach loaded runtime and movement (30.92 seconds); the original
  English 7z also passes production M12 to first movement (40.11 seconds).
  Multilingual ZIP staging preserves the original raw bytes, and source archive
  SHA-256 remains unchanged. Rolling MFM sync search avoids rereading 32 bits
  for every candidate position. Five shared codec/original-media regressions
  pass in 7.24 seconds, including DM1 A22G CLI/menu; DM2 original Amiga LZX
  recovery also passes (0.45 seconds). SDL dummy tests on one Mac do not prove
  native Windows/Linux behavior, multilingual menu, utility gameplay, audible
  output or visual parity. No SPS library is linked or bundled.

- 2026-10-15: Corrected shared standard Amiga MFM header/data checksums
  and odd/even payload-plane layout. The native CTRaw archive test now recovers
  eleven unique checksum-valid sectors from each of five track-0 variants on
  all four original game/utility disks (220 deliveries), retaining all
  164-track PACK CRC and malformed-input checks. Passed in 1.64 seconds without
  an SPS runtime dependency. Focused codec and authentic DM1 UAE-1ADF checks
  also pass; original DM1 Amiga 2.2 German CLI/menu startup passes in 7.52
  seconds. This establishes native sector recovery, not complete CTRaw intake,
  launch or visual parity.

- 2026-10-15: Shared explicit-file scanner regression: unscoped M12 with
  the original FM Towns ZIP selects CSB and preserves its exact archive owner,
  entering the authenticated F31 TITLE.ANM route. This is a menu-to-startup
  handoff check, not a new completed gameplay/input or native display test.

- 2026-10-13: After the shared M11 frame-pacing change, the Mac mini M4 passed

- 2026-10-15: Reverified direct `--game` exit on source `8939e58fe` with
  authentic FM Towns media and an isolated configuration. DM1, CSB and DM2
  each reached runtime and exited after Return to Menu without reopening
  the launcher. The shared-library M12 session also launched DM1, rescanned,
  launched CSB, returned and rescanned again; both scans rediscovered DM1,
  CSB and DM2. These SDL dummy-driver checks verify launch/exit/rescan
  behavior on the Mac host, not native display, audio or visual parity.
  `csb_v1_fmtowns_native_cli_boot` in 114.55 seconds against authentic FM
  Towns media. This headless test covers original-media startup, menu, audio
  routing, and game-start
  assertions; it does not verify physical display output or audible speakers.

- 2026-10-11: Rebuilt the current macOS source and passed
  `test_csb_v1_fmtowns_native_cli_boot.sh` against the authentic English
  FM Towns archive. Direct CLI and AUTO both retained the F31 `TITLE.ANM`
  route; closed C28 Entrance frames passed in V2.0 and V2.1 presentations;
  the default data root was discovered without `--data-dir`; M12 reached the
  authentic MINI.DAT party; and the 1920x1080 pointer route hit the original
  C004 Enter control. The original archive hash remained unchanged. SDL dummy
  input does not verify physical M5 input or visual parity.

# Firestaff DONE — CSB

## 2026-10-30 — Atari C14 projectile selectors from original C559

- Decoded F0141/G0237 object graphic classes and F0158/G0238 M066 weapon
  ordinals from the selected original Atari GRAPHICS.DAT C559 item. ReDMCSB
  `STARTUP2.C` loads C559 into the global-variable block; Atari v2.1 `csb.s`
  F0142/F0158 offsets establish G0238 at decoded offset `0x690`, before G0237
  at `0x7a6`.
- The live F0115 projectile pass resolves each source C14 slot against the
  runtime Thing and uses its authenticated C559 row. Negative weapon selectors
  go through the projectile planner; positive object selectors use the native
  G0209 projectile-object renderer. No PC34 table values are substituted.
- Verified with the C559 decoder unit test, the real-media Atari C559 cache
  comparison, the real-media F0115 projectile-plan test, and the app/M11 build.
  The installed stock campaign contains no live C14 scenario, so this does not
  establish end-to-end projectile pixel parity. M066 ordinals above the 14
  projectile aspects currently supported by the planner remain fail-closed.

- 2026-10-13: M12 now verifies edition-specific, same-package Amiga startup
  media before enabling A31E or A31M/A33M. A31M/A33M requires the original
  `TITL.DAT`, `APPA.FTL` → `ANIM.FTL` → `APPB.FTL` → versioned `KAOS.FTL`
  chain, `SWSH.FTL`, and the matched dungeon. A31E requires its distinct
  `APPB.FTL`/`BJELoad_R` program pair, `SWSH.FTL`, and the matched dungeon.
  Previously, matching graphics (plus `TITL.DAT` for A31M/A33M) let incomplete
  packages appear available; removing `KAOS.FTL` left A31M startup stalled in
  the title phase. The real-media `csb_v1_amiga33_loose_folder_cli_boot` now
  checks an isolated missing-KAOS copy is rejected by M12 and direct CLI.
  Complete original-media startup passes for A31E, A33M loose folder, and A33M
  ZIP-to-ADF (`csb_v1_amiga_adf_archive_cli_boot`,
  `csb_v1_amiga33_loose_folder_cli_boot`,
  `csb_v1_amiga33_original_adf_cli_boot`). The supplied game data is unchanged.
  Dummy SDL evidence; no physical-display or audible-output claim.

- 2026-10-13: On the Mac mini M4, the authentic A35E English ADF passed byte-
  preserving ZIP, explicit and AUTO CLI startup, and explicit and AUTO
  production M12 menu routes. Each M12 route reached its first movement with
  a nonzero viewport receipt; the A35E M12/M11 boundary test passed 45 checks.
  The DMWeb archive hash remained unchanged. Headless checks do not establish
  native display output or audible playback; native CTRaw PACK decoding stays
  unsupported.

- 2026-10-12: Extended the authentic A35M ADF-over-ZIP regression to cover
  bare `--game csb` in direct CLI and the production M12 menu with no platform
  override. Both AUTO routes selected the original Amiga 3.5 multilingual
  edition, passed its English language handoff, and reached the first movement
  on map 0 at `(9,1)`. The source ADF hash remained unchanged. This verifies
  the archived ADF source; native CTRaw PACK decoding remains open.

- 2026-10-10: Rechecked the authentic CSB startup matrix against the current
  launcher. Atari STX and its nested/original archive routes, Amiga 3.1 ZIP,
  Amiga 3.3 ZIP-to-ADF and loose-folder routes, the Amiga ADF archive route,
  and FM Towns all passed their CLI/start-menu regressions. The mixed M12
  DM1/CSB collection also passed with the installed PC, Atari, Amiga and FM
  Towns packages. The French Atari preservation-ZIP test still skips because
  `/Users/bosse/.firestaff/data/csb/chaos_strikes_back_ftl_france.zip` is
  absent; no French-media result is claimed. These checks use authentic media
  and dummy video, so they verify launcher/runtime receipts rather than
  physical display output or visual parity.

- 2026-10-08: With the current launcher freshly linked,
  `csb_v1_atari_stx_native_cli_boot` passed in 136.02 seconds against the
  authentic Atari STX. It verified title acceptance, the original map-0 start
  pose, first UP movement, remaining directional/action input receipts, and
  the C127 Champion Hall route. Dummy-video runtime evidence only.

- 2026-10-08: With the current launcher freshly linked,
  `csb_v1_fmtowns_native_cli_boot` passed in 111.88 seconds against the
  authentic FM Towns ZIP. The test verified native TITLE.ANM and AUTO
  selection, the first game state, M12 launch, and a captured F31 Entrance
  frame with the authenticated palette; optional save-resume coverage remains
  conditional on an installed original save. Dummy-video evidence only.

- 2026-10-08: Freshly linked the current launcher and reran
  `csb_v1_amiga_native_cli_boot`; it passed in 71.96 seconds against the
  authentic Amiga 3.1 archive. This verifies the native-data CLI startup route
  and its bounded M12/runtime assertions; it does not establish physical M5
  rendering or visual parity.

- 2026-10-08: `csb_v1_atari_st_m12_m11_real_media_handoff` passed against the
  authentic Atari ST v2.1 game and utility disks. Its staging directory now
  uses the test scratch root when `TMPDIR` is unset, rather than defaulting to
  `/tmp`; the original archive is extracted only into that temporary test
  directory.

- 2026-10-08: The persisted-root M12 handoff now selects the authenticated
  Amiga 3.1 English package and confirms the native A31E M11 boot profile.
  The expanded original-media CTest passed against the installed collection;
  the dedicated A31E title-to-runtime handoff also passed. The mixed-platform
  FM Towns AUTO test passed with original Amiga, Atari ST and FM Towns editions
  installed, reaching the source MINI.DAT party through M12.

- 2026-10-07: Seven installed authentic CSB CLI-start tests passed in the
  multi-edition startup matrix, covering Amiga, Atari ST and FM Towns media.
  The Atari R1 campaign/Utility Disk test and French Atari preservation ZIP
  test skipped because those specific archives are not installed; no substitute
  data was used.

- 2026-10-07: Added a mixed-original-media M12 AUTO regression for FM Towns.
  With authentic Amiga, Atari ST, and FM Towns packages installed together
  and no `--platform` option, the menu authenticates all three, selects the
  documented FM Towns default, consumes its source-owned TITLE.ANM and
  SWITCHTW/C004 input path, and reaches the original MINI.DAT party at map 4,
  `(22,18)`, facing south. The first presented dungeon frame has a nonzero
  viewport hash. The focused real-media CTest passes; this verifies routing
  and startup state, not visual parity.

- 2026-10-07: The authenticated Amiga 3.1 M12/M11 handoff regression passed
  with 55 assertions, no failures and no skips. It exercised the source-bound
  CSB SWSH sample through the temporary intro audio owner, checked the
  launcher master/music/SFX preferences, and confirmed mute preserves the
  sample identity, duration and host pause. This covers the original-media
  audio preference path; it does not verify physical speaker output.

- 2026-10-07: Both authentic CSB Amiga startup paths passed: the ADF archive
  route in 10.84 seconds and the native Amiga ZIP route in 70.34 seconds.
  These exercise separate original-media handoffs through the CLI/startup
  flow; neither claims physical M5 output or visual parity.

- 2026-10-07: Corrected `csb_v1_atari_original_archive_cli_boot` to consume
  the installed authentic STX-in-ZIP archive instead of its parallel `.7z`
  copy. The ZIP route passed in 3.28 seconds with external archive tools
  disabled, verifying the original Atari title hash, map-0 start pose, first
  UP movement and M12 start-menu launch.

- 2026-10-07: `csb_v1_atari_stx_native_cli_boot` passed in 134.07 seconds
  against the installed original Atari STX. The normal source-owned startup
  reached the expected CSB entrance route without a synthetic game-data
  substitute. This headless check does not establish physical M5 presentation
  or visual parity.

- 2026-10-07: Corrected the real-media M12/M11 Amiga handoff CTest to match
  the installed ZIP's verified A31M identity. The prior configuration required
  A31E and silently skipped, while the archive's authenticated GRAPHICS.DAT
  hash is A31M (`61fbfd56887c94adc26888a9491c6611`) and its source owner is
  `TITL.DAT`. The corrected test passes 55 assertions with no failures or
  skips and reports the `a31m-titl-dat` handoff from the original archive.
  This verifies the selected-menu handoff into the native title route; it does
  not replace the separate first-runtime-frame evidence or claim pixel parity.

- 2026-10-06: Repacked the authentic Atari ST v2.1 game-disk STX from the
  local preservation archive into ZIP for the native archive route. The direct
  CLI test now waits through the source ANIMATE.SCR sequence before Enter and
  asserts the original map-0 spawn at (9,0), facing south, with a nonzero
  viewport receipt; its first UP command reaches (9,1). Native STX and ZIP
  startup/input/menu routes pass against that original disk. These headless
  checks do not prove physical Mac M5 HiDPI display quality.

- 2026-10-06: Re-ran the authentic Atari ST archive startup/input route and
  FM Towns English start-menu route against the local original media. The
  Towns test confirms the MINI.DAT party at map 4, position (22,18), direction
  2, one champion, and a nonzero source viewport receipt; default bare
  `--game csb` selects the authenticated FM Towns edition in the current data
  collection. These SDL dummy-video tests do not verify physical Mac M5 HiDPI
  output, displayed viewport quality or audible device output.

- 2026-10-05: Bound the local Atari ST v2.1 `csb.s` textual disassembly to
  the PP hard-disk `CMAIN` image with three byte-for-byte code anchors at
  labels `u0000`, `u0006` and `u0624`; the exact `CMAIN` SHA-256 is recorded in
  `parity-evidence/csb_atari_v21_cmain_disassembly_binding.md`. The report
  limits this result to the PP hard-disk binary: retail STX-to-source binding
  and ReDMCSB F-number mapping remain open.

- 2026-10-04: F31 mode-2 gameplay sound requests now create the original
  C20 timeline event for the following game tick, before distance is tested.
  The due event reads C.SoundIndex separately from A.Priority and joins the
  existing per-index PCM queue; modes 0/1 and other editions retain their
  paths. English and Japanese original-media tests pass after the Entrance
  handoff and verify due-tick selection and following-tick playback with
  distinct sound priority and sample index. This test injects a C20 event
  into the authentic live runtime; natural closed-door melee and M5 speaker
  output remain unverified.

- 2026-10-04: The active F31 dungeon viewport now binds the original
  current-level floor-ornament selectors and dungeon seed before F0108/F0128
  rendering. English and Japanese original-media tests pass from the packed
  ZIP and compare the live render transaction's bound metadata with the
  authenticated MINI.DAT level. This checks source handoff, not full
  presented-frame or physical M5 viewport parity.

- 2026-10-03: Bare `--game csb` with a persisted collection root now scans
  its CSB leaf directly while retaining the root for the game menu. The
  original-media scan selects the authenticated FM Towns edition by default.
  This check covers selection and startup scanning, not physical audio or
  dungeon presentation.

- 2026-10-03: FM Towns F31 now retains the loudest pending request for each
  sound index and flushes all requested indices in source order on the next
  tick, following ReDMCSB SOUND.C F0064/F0065. Audible corridor generators
  and wall sensors now use the edition-specific source distance gate. The
  macOS Actions build and an original-media test passed for both F31 English
  and Japanese: two different authenticated sounds complete in one tick, all
  35 source PCM events decode, and the packed M11 runtime starts from the
  preserved ZIP. This is a queue and payload check; physical speaker output
  and full dungeon audio parity remain open.

- 2026-10-03: The original-media FM Towns CLI regression now covers bare
  `--game csb --data-dir <F31 ZIP>` as well as explicit `--platform fm-towns`.
  It requires the authenticated F31 English or Japanese edition, TITLE.ANM
  handoff, and an unloaded dungeon at the first frame. The full English
  CLI/menu/Entrance regression and the Japanese bare-title probe passed with
  the preserved F31 ZIP. This is startup-route coverage, not an audible-device
  or full gameplay parity claim.

- 2026-10-02: Extended the source DB5 weapon pass to the Atari D1C front
  cell with F0129 fixed-point D2 scaling and G0214 palette. The authentic
  Utility STX MINI map-9 pose draws weapon `0x144e` from original graphic 372;
  all 78 opaque scaled pixels match the independent source sampling receipt,
  and 73 pixels change when F0267 unlinks it. The Game/Utility STX boundary
  suite passes 4,554 checks with no failures or skips.

- 2026-10-02: The Atari ST viewport now draws first-and-only DB5 weapons
  in the open D1C and D0C back cells using the 46 source object aspects and
  original GRAPHICS.DAT bitmaps. A real Atari Game/Utility STX test resumes
  MINI map 6, matches weapon `0x1423` against graphic 372 in both positions,
  and confirms the pixels change when source F0267 removes it. All
  admitted presentation modes pass; other item cells and creature classes
  remain open.

- 2026-10-02: A C37 creature group falling through an open pit no longer
  requests the teleporter BUZZ sound. ReDMCSB MOVESENS.C F0267 reserves that
  request for audible teleporters. The existing group-fall fixture retains
  its creature movement sound and fails against the previous extra request.

- 2026-10-02: Atari ST PSG playback now interrupts its preceding queued cue
  when ReDMCSB SOUND.C F0060 replaces the Timer-A sample pointer and count.
  The authenticated v2.1 `ANIMATE.SCR` title cues occur at source VBlanks
  1107 and 1128; the first 3,103-sample cue lasts longer than their 21-VBlank
  separation. A dummy-SDL original-media test verifies that the second cue
  replaces the first queued PCM tail. Physical-device output and the three
  separately unresolved retail SND1 rows remain open.

- 2026-10-02: An authentic Atari ST M12-to-M11 route now recruits two
  champions, then presses F1 and F2. ReDMCSB PANEL.C F0355 keeps G0423's
  inventory owner separate from CLIKCHAM.C's G0411 leader; M11 now does the
  same. The original-media handoff test verifies F1 selects inventory ordinal
  1, F2 selects ordinal 2, and the first champion remains the leader in both
  the M11 mirror and GAMEBLOCK (4,553 checks, no failures).

- 2026-10-02: The production CLI script accepts source F1-F4 champion keys
  through the same SDL-to-CSB input mapping used by live keyboard events
  (ReDMCSB COMMAND.C:245-260). The authenticated Atari ST archive route now
  presses F1 then F2 after recruiting two C127 champions and confirms that
  the inventory panel opens while the two-champion party and map pose remain
  intact. The separate M12-to-M11 receipt identifies the selected champion.

- 2026-10-02: The authentic Atari ST CLI route now continues from its first
  recruited champion to the next source-authenticated C127 mirror. It follows
  open map squares (12,7) → (11,7) → (11,8), faces east toward the C127 wall
  at (12,8), selects its portrait at source screen center (112,82), confirms
  through C160, and resumes movement to (11,7). The final real-media receipt
  shows two champions, a closed candidate panel, and a nonzero viewport hash.
  The extended test uses `wait:32` host loop frames between commands so
  movement cooldowns expire; these waits are not original Atari VBlanks.

- 2026-10-01: The authentic Atari ST M12-to-M11 route now follows production
  input and collision from the untouched empty-party spawn at map 0 (9,0),
  facing south, to retail C127 ordinal 4 at (10,7), clicks its C026 portrait,
  and confirms C160 as party leader. The source viewport origin is (0,33), so
  the portrait click uses source screen coordinates (112,82). C040 command
  handling now precedes the overlapping C017 inventory hit tests, matching
  ReDMCSB COMMAND.C. The Atari handoff passed all four presentation modes
  (4,537 checks); a further original-media route confirms that movement
  resumes with the recruited leader and synchronized GAMEBLOCK coordinates.
  The original Atari 7z CLI regression now also drives this complete path with
  `wait:32` host loop-frame tokens, which let movement cooldowns expire, then
  asserts C127 ordinal 4 and one recruited champion, then verifies another
  eastward movement to (10,7) with a live viewport receipt. These waits are
  not original Atari VBlanks.
  The A31M real-media handoff passed 55 checks.

- 2026-10-01: Retired the CSB FM Towns startup test that required the
  separately supplied RAR and external archive tools. The registered native
  test uses the authenticated FM Towns ZIP and already covers CLI startup,
  start-menu selection, CUE/BIN handoff, and the live campaign route. Both
  English and Japanese ZIP-backed CTest startup/menu rows passed on the
  authenticated bilingual archive (111.57 and 111.16 seconds). RAR ingestion
  is no longer a requirement for this supported startup path.

- 2026-10-01: Re-ran the authentic A31 Amiga CLI suite on the macOS host.
  Original and Modern title handoffs reached runtime movement, the complete
  initial-input matrix passed, the M12 start menu published a nonzero source
  viewport receipt, and AUTO discovered the installed A31E archive. SDL used
  its dummy video/audio drivers, so this does not verify native HiDPI output
  or audible device playback on MacBook hardware.
- 2026-10-01: ReDMCSB confirms the Atari new-game start at map 0 (9,0),
  facing south, with zero champions is intentional. `LOADSAVE.C` initializes
  an empty CSB party, and `CLIKMENU.C` explains that movement without champions
  is safe on original maps that contain champion mirrors and no creature types.
  Firestaff's authentic-media regression verifies a route to a C127 mirror
  and recruitment of the first champion. The supplied Atari save disk contains
  no campaign save files; no party or save was synthesized.
- 2026-10-01: The original Atari ST v2.1 Utility Disk `ANIMATE.SCR` trace
  requires exactly 2,036 source VBlanks (40.72 seconds at 50 Hz) before its
  FTLCODE handoff. The real-media parser verifies the sequence and now prints
  that measured duration for startup diagnostics; host script `wait:N` counts
  loop frames and must not be confused with source VBlanks.

- 2026-10-01: The production CLI also reached CSB Atari ST runtime from the
  authentic ST 2.0/2.1 media in the installed 7z archive. The `ANIMATE.SCR`
  handoff completed, `levelLoaded=1`, the runtime advanced 2,459 ticks, and a
  nonzero source viewport receipt was published. This long source-sequence
  probe used SDL dummy video/audio and does not verify displayed viewport
  quality or audible sound.

- 2026-10-01: Removed the hash-based Atari ST SND1 final-hold approximation
  from production playback and deleted its public decoder API. ReDMCSB
  SOUND.C F0061 lines 1164-1209 disables Timer A when the declared sample
  counter reaches zero; it does not establish a substitute sample when
  packed source data ends early. The authentic hard-disk and retail v2.1
  floppy carriers still agree on all 22 row fingerprints. Their three
  bounded-decoder failures are now explicitly rejected by the real-media
  transport test instead of being presented as original audio. Recovering
  those sounds still requires an
  authentic Atari memory-boundary trace; see TODO-csb.md.

- 2026-09-29: The authentic FM Towns EN/JA Game-handoff regressions now run
  SDL's dummy audio backend and verify that C0_MUSIC_ENTRANCE resolves to
  physical CD-DA track 02 and queues the selected original CUE/IMG PCM in an
  active, unpaused stream with remaining source time. Both real-media tests
  pass. This proves source-track selection and stream acceptance, not audible
  hardware or original-vs-Firestaff sound parity.

- 2026-09-29: Atari ST SND1 playback now maps the F0061 all-zero PSG
  amplitude registers to PCM silence in both loud and soft source modes.
  A bounded source-format regression verifies that a held zero-level source
  remains silent and that a nonzero source-format level remains audible.
  Physical-device sound and captured retail sound parity remain open; the
  supplied Atari archive has three sound rows that the current
  packed-stream decoder still rejects, as tracked in TODO-csb.md.

## 2026-09-29 — Retain Amiga selection after presentation Back

- Verified the menu Back/reselect sequence with the authentic CSB Amiga
  archive and the existing A31E startup handoff checks. Added the sequence
  to the original-media startup script. This verifies launcher navigation;
  it does not establish complete game parity.

## 2026-09-29 — CSB M12 viewport receipt

- The runtime probe now reports the source-owned CSB viewport aperture hash.
  The Atari ST, Amiga and FM Towns real-media M12 regressions require a
  nonzero hash after the launcher reaches runtime. All three pass against
  their authentic STX/7z, Amiga ZIP and FM Towns ZIP data. This proves the
  source viewport renderer ran on the menu handoff; it does not establish
  native macOS display behavior, pixel parity or audible output.

## 2026-09-28 — Read the authentic Atari Utility Disk 7z in memory

- The bounded native 7z reader now handles the multi-member preservation
  archive used by CSB Utility Disk discovery. Authentic `HCSB.DAT`,
  `HCSB.HTC`, and `MINI.DAT` identities are read without unpacking the archive
  or enabling host extraction tools.
- `csb_v1_hint_oracle_native_7z_cli_boot` passes against the installed archive
  through both `--csb-hint-oracle` CLI startup and the normal M12 start-menu
  handoff. This verifies the Utility Disk/Hint Oracle route; it does not claim
  that the separate Atari campaign archive has native 7z startup support.

## 2026-09-28 — Installed-root AUTO start-menu route

- With a clean configuration and the authentic installed data root, AUTO
  selected the Amiga A31E FTL archive, reported its `a31e-appb-bjeload-c03`
  handoff, and the M12 start menu reached the source-owned runtime at map 0,
  position (9,0), facing south, with zero champions. The Amiga real-media CLI
  test now preserves this no-platform route when the original FTL archive is
  available, separately from its curated explicit-platform check.

- 2026-09-27: Corrected the M12 diagnostic for an authentic Atari ST archive
  when 7zz is installed but external archive scanning has not been opted in.
  The launcher now explains that scanning is disabled and names
  `--enable-external-archive-tools`; it no longer tells the user to install a
  reader that is already present. The focused opt-in-popup CTest passes with
  the supplied original archive, and the Atari ST CLI/start-menu regression
  still reaches the original C200 runtime handoff.

- 2026-09-26: The authentic Atari STX M12 launch regression now continues past
  ANIMATE.SCR to the source-owned C004 entrance, sends a primary click at the
  original C200 hit box, and requires the startup receipt to reach the
  inactive/runtime phase. The 1,800-frame script delay lets the retained
  animation finish before input; the 960x600 test surface maps window point
  `(813,156)` to source point `(271,52)`, inside the documented
  `(244,45,55,14)` rectangle. `csb_v1_atari_stx_native_cli_boot` passes against
  the original STX archive. The retail initial party still has zero champions,
  so this proves the entrance-to-runtime transition, not a playable party.

- 2026-09-26: Verified the Atari ST software archive's original save-disk MSA
  using `csb_v1_atari_msa`. The preserved image is a valid 720 KiB disk with
  an empty root directory (SHA-256
  `bca3db90f795c633fcb0cc7a10a4811dae616b7d8e7eb8b65b4f59af10598d29`), so
  it is not an authentic DSA-bearing campaign save. `TODO-csb.md` now
  distinguishes that blank formatted medium from the still-missing save corpus.

- 2026-09-25: Re-ran the authentic native startup checks for the Atari STX,
  Amiga 3.1 and FM Towns original packages. All three CTest routes passed;
  the Atari route covers title, runtime, input and keyboard/pointer launcher
  selection, while the Amiga and FM Towns checks cover their source-owned
  startup phases and native campaign handoff. This run does not establish
  missing save-corpus or original-frame parity items.

- 2026-09-25: Fixed the F31 FM Towns direct CLI save handoff to retain the
  source-owned switch/game bind and apply the selected F0435 startup state in
  explicit sequential steps. The authenticated Japanese `CSBGAME-JP.DAT`
  passes the native M11 handoff test, and the complete FM Towns CLI/menu
  regression confirms both direct launch and M12 Quick Resume restore it. The
  same regression verifies v20/v21 entrance routes; the save corpus is
  external and remains unchanged. No save-writing or other-edition parity is
  implied.

- 2026-09-25: Removed the manual loose-file prerequisite from the native Atari
  STX CLI/menu regression. When the default raw STX is absent, the test stages
  only the authentic English v2.1 STX member from the supplied Atari 7z into a
  temporary directory, then passes those raw bytes to Firestaff's native
  reader. The archive remains untouched and CI still skips cleanly when no
  original corpus is present. The full test now waits through the source
  `ANIMATE.SCR` sequence in the normal M12 loop and verifies the M11 dungeon
  entrance; it passed with automatic staging. The source state has zero
  champions, so it does not establish a playable campaign party.

- 2026-09-25: The A31M title-package search now bypasses single-path inventory
  hits when its batched MD5 request repeats the same hash. The recursive scan
  can therefore return distinct files instead of filling every slot with one
  cached path. The hash-scanner regression passes, and a scanner probe against
  the supplied Amiga 3.1 English/French/German 7z locates authentic `TITL.DAT`
  and `Graphics.DAT` in the same ADF. The archive is read in memory; no game
  data is extracted or written to disk.

- 2026-09-24: Kept explicitly selected Atari ST, STX, and MSA media as the M12
  search root instead of widening the scan to its parent directory. A parent
  scan had spent 23.6 seconds inflating and hashing unrelated neighboring
  archives before the direct Atari start; the same authentic STX now reaches
  the M11 boot probe in under 0.2 seconds after renderer initialization.
  Extension matching is case-insensitive, and the M12 regression preserves
  mixed-case `.St`, `.sTx`, and `.MsA` selections as their exact media roots.
  The Atari animation is held in a hash-verified, process-local session for
  its source VBlanks and SND1 cues; no game files are written to disk. The full
  authentic Atari CLI matrix, including M12 menu start through live gameplay,
  passes. The source state still has no champions, so no playable-party claim
  is made.

- 2026-09-24: FM Towns M11 now validates the selected native save filename
  before preparing a filesystem parent directory. This makes a read-only
  packed `MINI.DAT` fail at the explicit native-writeback boundary instead of
  being misreported as a filesystem save failure. The authentic-media
  `csb_v1_fmtowns_ja_m11_real_media_handoff` regression passes.

- 2026-09-24: M12's Quick Resume gate now validates an external FM Towns
  `CSBGAME-JP.DAT` against the selected, hash-verified F31J C03 program using
  the native F0435 reader. A real-media regression confirms the Japanese save
  path reaches the M12 launch intent, while the incoherent English candidate
  remains rejected. This covers the launcher handoff; Atari/Amiga DSA-bearing
  saves and CSBWin extended saves remain unavailable, as recorded in TODO.

- 2026-09-24: Fixed normal CSB Quick Resume so an authenticated save admitted
  by the complete native resume predicate crosses M12's launch intent without
  requiring the separate optional CSBWin DSA-corpus identity. The regression
  starts from a valid serialized CSB save with that identity unset and checks
  that the exact path reaches the intent. DSA-bearing original-media resume
  remains deferred with the missing source corpus documented below.

- 2026-09-24: Fixed the Atari ST real-media test so it no longer combines
  incompatible `--menu` and `--boot-probe` modes. Direct CLI probes verify
  Original/Modern presentation; the normal menu route verifies that the
  authentic STX reaches the live source gameplay runtime at map 0, position
  (9,0), facing south. This source state has zero champions, so it is not proof
  of a playable campaign party.

- 2026-09-16: Revalidated native launch coverage against the supplied retail
  Atari STX, Amiga ZIP/ADF, and FM Towns ZIP without external runtime
  emulators or extraction. Atari passed campaign title, input matrix and
  CLI/start-menu launch in Original and Modern. Amiga passed source startup,
  title input, runtime movement and start-menu media retention. FM Towns
  passed title, MINI.DAT initial party state and start-menu launch, while its
  captured Original, Modern and Custom Entrance paths retained C28 and closed
  C002/C003 doors without the broad-red C004 regression. These are bounded
  native launch/presentation checks; campaign saves, original emulator image
  pairs, audio comparisons and DSA-bearing saves remain open in `TODO-csb.md`.

- 2026-09-08: Added an authentic FM Towns Entrance screenshot regression for
  the F31 ZIP. It verifies the source C28 palette, closed C002/C003 entrance
  composition and a broad-red C004 failure signature. The verifier accepts
  C28's legitimate 40-pixel red title detail at `(224..233, 8..21)` while
  rejecting a large red field. The real-media result is 59,886 non-black
  pixels and 13 colours; no game member is materialised on disk.

- 2026-09-08: The Swedish F31 FM Towns catalogue is complete at the gettext
  level.  `msgfmt --check po/csb.sv.po` succeeds and
  `msgattrib --untranslated po/csb.sv.po` produces no entries.  This corrects
  an obsolete TODO count of 177 untranslated entries; it is not a claim that
  all languages, Japanese glyph-raster parity, or every live text consumer is
  fully verified.  The authenticated F31 graphics/dungeon identities remain
  `761d6fc588b31aeaaa9caf3725e111b9` and
  `7ca51c17ef8bd542ca5f0273672ec1a5`.

- 2026-09-07: Routed C37 wandering through the creature-owned F0202
  destination gate for wall/stairs, open pits with levitation, closed/
  imaginary fake walls, and the non-material door exception
  (GROUP.C:1500-1564, called from the C37 false-imaginary route). This
  replaces the generic gate's accidental admission of open pits and imaginary
  fake walls. It now also decodes the selected raw C00 door and applies the
  source horizontal threshold of one or vertical `M051_CREATURE_HEIGHT`
  threshold from creature Attributes[7:8]; malformed C00 ownership rejects
  the move. The full native CSB runtime accumulator passes 840 assertions,
  including a state-C2 vertical-door C37 fixture for a height-one creature.
  F0202 also rejects an open group-scope teleporter for a wary creature when
  its raw TargetMapIndex allowed-type list excludes that creature, matching
  F0139 rather than admitting it through the generic C05 gate. Archenemy
  fluxcage remains open work.

- 2026-09-07: C37 wandering no longer creates a local map/time-derived RNG.
  The native runtime advances the persistent `G0349` counterpart once for
  GROUP.C F0209's `M005_RANDOM(2)` gate and, when admitted, once for the
  absolute `M004_RANDOM(4)` direction. Its bounded direction scan now also
  consumes the source prior-square one-in-four draw only for that square.
  The regression seeds G0349 with 29 and proves east is chosen despite a
  north-facing C04, as well as the exact two-step resulting state. This is
  source/RNG evidence, not a claim that all F0202/F0267 C37 movement and
  attack branches or original-capture parity are complete.

- Extended the original-media FM Towns EN/JA startup matrix to include
  Filtered (v20), alongside Original (v1) and Upscaled (v21). Both complete
  scripts pass with optional user saves unset, checking retained mode,
  map 4/(22,18,2), one champion, title and menu admission. Tested against
  the existing public build at runtime 537ca520c; this is mode selection
  and initial-state evidence, not filter appearance or movement parity.

- Rechecked original FM Towns EN and JA archives with the rebuilt native
  executable (runtime 537ca520c): both pass TITLE.ANM, modal SWITCHTW,
  original MINI.DAT initial party state, v1/v21 runtime admission and start
  menu routes. Optional user saves were explicitly unset. Corrected the
  script's PASS wording from runtime/movement to initial party state because
  it does not prove dungeon movement. No pixel/audio/emulator parity claim.

- Rechecked native Atari nested ZIP/STX and Amiga ZIP/ADF startup with
  the rebuilt executable after the DM1 group-event changes (runtime
  537ca520c). Both original-media scripts pass title/entrance, menu launch
  and movement checks. The Atari test now explicitly unsets the diagnostic
  external-extractor opt-in, matching the Amiga contract, and passes when
  invoked with that flag set in its parent environment. These are bounded
  startup tests, not original rendered/audio or complete campaign parity.

- Japanese F31 startup independently passes the same native FM Towns CLI
  suite with FIRESTAFF_CSB_FMTOWNS_GAME_LANGUAGE=ja and no optional user save.
  TITLE.ANM, SWITCHTW and MINI.DAT transitions pass in v1/v21, with map 4 /
  party 22,18,2 and one champion. Keyboard and mouse launcher receipts retain
  variant=csb-fmtowns-ja; the original archive hash remains unchanged. This
  closes Japanese coverage of these startup checks, not Japanese pixel/audio
  parity or a complete campaign verification.

- 2026-09-06 public executable recheck: authentic nested Atari ZIP->ZIP->STX
  CLI title, runtime entry, first UP movement and start-menu launch pass.
  Authentic Amiga ZIP->ADF entrance, CLI/menu, seven fresh-session input
  commands, pointer-only cards and unchanged archive hash pass. English FM
  Towns TITLE.ANM->SWITCHTW->MINI.DAT passes in v1/v21 with original map 4,
  party 22,18,2 and one champion; keyboard/mouse launcher paths and unchanged
  archive hash pass. Ran the existing platform CLI boot scripts against the
  current native binary. No optional user save was supplied. These headless
  receipts do not prove pixel/audio/timing parity or Japanese F31 coverage.

- 2026-09-06: Original FM Towns CDATA/CJDATA GRAPHICS.DAT regression now reads
  all 728 asset spans in each edition, checking contiguous offsets, in-buffer
  bounds and rejection of the first invalid index. ZIP/IMG and both files are
  read in memory. Both real-media cases pass; this proves container indexing,
  not palette correctness or visual parity.

- 2026-09-06: Group pit consequences check source levitation attributes before
  lower-map movement (MOVESENS.C F0264:136-146, F0267:538). The bounded C37
  flying-eye fixture preserves upper-map chain ownership, health and behavior
  scheduling; the non-levitating rat still falls. Disabling the guard fails
  three assertions; restoring and rebuilding passes the runtime regression.

- 2026-09-06: C25 group damage honors Defense=255 after the F0191 random
  damage draw (GROUP.C F0190:826-829, MEDIA720). A bounded Lord Chaos record
  retains health and carried possessions and emits no death smoke. Disabling
  the guard fails all three checks; restoring it and rebuilding passes the
  runtime regression. This does not verify other damage owners or original
  platform captures; the legacy C25 burst timing remains a separate boundary.

- 2026-09-06: The C25 group-damage owner now visits creature slots from Count
  down to zero (ReDMCSB GROUP.C F0191:961-967). The runtime test checks exact
  surviving HP and subsequent fixed-drop cells, including lower-slot death
  and survivor compaction. The existing flee-branch fixture uses seed
  `0xC5B10701` to reach that branch with the corrected draw order; its three
  behavior/active-state assertions remain intact. Runtime, F0191 fall receipt,
  F0266 move/projectile receipt and F0247 teleporter impact tests pass after
  rebuilding. AArch64 debugger rollback observation still passes. These checks
  do not establish original-media campaign or cross-platform parity.

## 2026-09-06 — Fixed and carried drop RNG ordering

- F0186 now allocates before cell RNG and publishes floor effects before the
  next optional decision. F0186/F0188 share F0190's caller RNG rather than
  independently deriving seeds from coordinates and time.
- F0190 rollback restores the external caller RNG as well as profile/dungeon.
  The runtime regression passes 822 assertions, including six fixed-drop cells
  and eight carried-drop cases. Reintroducing F0186 reseeding fails four cell
  checks. AArch64 GDB observes one failed-death rollback preserving its seed;
  removing restoration makes that observation fail, and the restored build passes.
- Evidence and scope: `docs/parity/DM1_FIXED_DROP_ALLOCATION_ORDER.md`.
  These are source-shaped native fixtures, not full original-game RNG parity.

## 2026-09-06 — Scoped combat regression check

- Rebuilt and passed four tests after shared DM1/CSB runtime changes:
  `csb_v1_grey_lord_combat_pc34_compat`,
  `csb_v1_combat_bugfix_helpers_pc34_compat`,
  `csb_v1_f0193_giggler_steal_receipt_pc34_compat`, and
  `m11_csb_f0247_boot_projectile_frame_pc34_compat`.
  These are bounded compatibility/runtime fixtures, not original-media
  playthroughs, full XP-path verification or proof of platform parity.

## 2026-09-05 — Amiga chest material admission

- The original ZIP/ADF graphics test now requires C025 to decode to exactly
  144x73 four-bit indexed pixels, matching CHEST.C F0333 and DATA.C G0032.
  The supplied preservation archive passes without disk extraction.
- Rebuilt Firestaff also passes Atari STX and Amiga CLI startup regressions
  after the Atari chest compositor change. Neither check establishes Amiga
  chest interaction or complete visual parity.

## 2026-09-05 — Atari chest transparency preservation

- Expanded the panel comparison to all 10,512 C025-area pixels, including
  its 848 transparency-key pixels. The oracle retains the pre-open viewport
  underneath key 8, then overlays original atlas crops and M653 text.
- Original, V2.0 and V2.1 pass. The Modern runs each cover 15 nonempty
  original containers. This establishes composition against supplied media
  and background preservation, not same-state emulator pixel parity.

## 2026-09-05 — Atari chest material composition

- Added the original C025 panel and eight original atlas-icon crops to the
  Atari inventory compositor, using retained open-chest slots so holes do
  not compact while the panel remains open.
- Original, V2.0 and V2.1 pass background and icon pixel comparisons for
  every tested nonempty original container, including the existing M653
  life-force overlay, alongside inventory and chest pickup checks.
- Transparent background preservation and same-state emulator comparison
  remain separate verification work; no full visual-parity claim is made.

## 2026-09-05 — Atari native chest pickup routing

- Added the eight open-chest input slots using the selected C232 icon
  coordinates and the Atari viewport origin (48,33). Chest boxes use their
  original 16x16 area, not the 18x18 champion-slot frames, and are inactive
  without an open chest.
- The original STX/MINI.DAT corpus picks up each resident of every nonempty
  container, retaining visible holes until close. This passes with the full
  inventory corpus in Original, V2.0 and V2.1.
- This is input evidence only: the Atari inventory compositor still needs
  its C025 chest background and resident-icon drawing layer.

## 2026-09-05 — Atari cross-slot backpack dragging

- Original, V2.0 and V2.1 pass 7,599 cross-slot drags each: every allocated
  original object is picked up in each backpack slot and released into the
  next slot (wrapping the seventeenth back to the first). Both source and
  destination ownership and the empty leader hand are asserted.
- The complete input corpus still passes its empty-slot and occupied-slot
  checks. Drag coverage is this 17-edge route, not every possible slot pair
  or equipment/chest destination.

## 2026-09-05 — Atari occupied-slot exchanges

- All 447 allocated original objects now also undergo occupied-slot input
  checks across all 30 slots in Original, V2.0 and V2.1. A distinct allocated
  original weapon occupies the destination; C559 bytes decide whether the
  incoming object swaps with it or leaves both owners unchanged.
- All 40,230 occupied-slot checks pass alongside the existing empty-slot
  pickup/replacement checks. Controlled placements are test-only; this does
  not claim all possible object pairs, drag destinations or chest panels.

## 2026-09-05 — Independent Atari allowed-slot oracle

- The original-object inventory test now expands selected GRAPHICS.DAT C559
  directly and reads the big-endian allowed-slot word from each six-byte
  ObjectInfo entry. A separate F0141 index calculation uses original dungeon
  record fields rather than the runtime's ObjectInfo helper.
- All 447 allocated objects agree with the runtime's allowed-slot values.
  Original, V2.0 and V2.1 each pass all 13,410 object/slot checks with this
  byte-derived oracle (40,230 total).

## 2026-09-05 — Atari equipment-slot input coverage

- Extended the allocated original-object corpus to all 30 inventory slots:
  13,410 object/slot checks per presentation, passing in Original, V2.0 and
  V2.1 (40,230 total). Both permitted replacement and rejected replacement
  retain the expected inventory/leader-hand ownership.
- Expected slot masks are transcribed independently from ReDMCSB DATA.C
  G0038; object allowed-slot values still use the runtime media decoder.
  This is input/ownership evidence, not independent proof of that decoder.

## 2026-09-05 — Original Atari backpack corpus

- Expanded the original STX/MINI.DAT pointer regression to all 447 allocated
  weapons, armour, scrolls, potions, containers and junk records across all
  17 backpack slots: 7,599 pickup/replacement roundtrips per presentation,
  passing in Original, V2.0 and V2.1 (22,797 total).
- Unused allocations are excluded using ReDMCSB DUNGEON.C F0166's
  `Next == THING_NONE` rule. Controlled placement is confined to the test
  runtime and each slot is restored; original media remains unchanged.
- Equipment restrictions, occupied-slot swaps, chest-panel interactions and
  pixel comparison with the original executable are separate coverage.

## 2026-09-05 — Atari inventory mouse release

- Fixed same-slot release undoing an Atari inventory pickup. The release
  guard now resolves Atari's native slot coordinates as well as F31's.
- Reproduced the failure and verified the fix in Original, V2.0 and V2.1
  with the original STX and utility MINI.DAT. The utility champion starts
  unequipped; the test temporarily places an existing dungeon weapon in a
  backpack slot and restores the empty slot afterward. No media is changed.
- This proves that pickup/replacement roundtrip, not every Atari item or
  chest slot. Full Atari/Amiga inventory coverage remains open.

## 2026-09-05 — F31 chest owner transitions

- Original EN/JP archive tests pass same-owner reopening with an empty slot
  and switching to another chest while holding the first chest's resident.
  They compare both original linked lists and the held Thing in Original
  and V2.1, using controlled in-memory placement of original records.
- The expected behavior follows ReDMCSB CHEST.C F0333, lines 30–75:
  retain same-owner slots, close the previous owner before loading another.
  These checks do not establish save/resume or pixel-level parity.

## 2026-09-05 — F31J F0168/F0646 inscription byte pipeline

- Implemented the distinct ReDMCSB F31J second decoding pass that restores the
  packed Shift-JIS stream from F0168's A..P representation, including literal
  prefix and terminal inscription-marker rules.
- Implemented bounded F0646 line selection with exact 16-pixel Shift-JIS,
  8-pixel ANK, zero-width control and explicit-break semantics. Truncated or
  malformed pairs fail closed.
- Verified the selected real FM Towns CD ZIP in both sessions: F31E exposes 41
  visible C02 strings with no high bytes; F31J exposes 46 with 557 high bytes.
  The selected CHTWE/CHTWJ dungeon is retained instead of borrowing English.
- Kept F0644 glyph rasterization closed. The retail CD calls the FM Towns EGB
  system font and contains no glyph ROM, so no game-media-only pixel-parity
  claim or M648 substitution was made.

- Bound FM Towns F31 C017 inventory drawing and pointer hit-testing to the
  selected retail `GRAPHICS.DAT` item 696. Both CDATA and CJDATA provide the
  same thirty C507..C536 children of the C105 16x16 record; boot retains the
  decoded same-session receipt and F31 fails closed rather than borrowing the
  PC/Atari table. Real EN/JA archive tests cover the receipt.

## 2026-09-05 — Side-aware F0172 unreadable inscriptions

- Added a source-owned F0172 wall-aspect receipt which selects C02 by the
  exact right/front/left F0107 view wall rather than by map square alone.
- Routed distant/side M615 through the existing wall-ornament blit and applied
  ReDMCSB G0190/G0204 one-to-three-line `0x4000` clipping semantics. D1C stays
  on the readable M648 transaction and unsupported or mismatched faces fail
  closed.
- Added focused face-selection and all-depth shift-table regressions; no
  synthetic runtime surface or post-render overlay was introduced.

## 2026-09-05 — F0373 levitating front-cell group parity

- Replaced the conservative all-group pickup rejection with the authentic
  ReDMCSB F0175 → F0144/F0264 → F0176 chain. A real C04 now blocks a
  front-square object only when its creature lacks the G0243 levitation bit
  and occupies the clicked cell; levitating groups no longer hide reachable
  floor objects (`parity-evidence/csb_v1_floor_pickup_f0373.md`).
- Party-map F0176 resolves C04 byte 5 as `ActiveGroupIndex` through the
  F0145/F0147 owner and reads effective Cells/Directions from that valid
  active slot; a nonzero-index regression prevents the former raw-byte bug.

## 2026-09-05 — Native C02 inscription decode ownership

- Visible wall TextStrings now decode from the selected CSB dungeon with the
  correct Atari/FM Towns and reversed Amiga bitfields. Invisible records fail
  closed and the C07 scroll offset path shares the corrected platform rule;
  no DM1 `world.things` text fallback is used
  (`parity-evidence/csb_v1_visible_wall_inscription_f0168.md`).

## 2026-09-05 — Platform-owned inscription material plan

- Locked Atari S20/S21/F20E to MEDIA020 M648 graphic 120 and authentic fixed
  G0203 geometry, and Amiga A31/A35 plus English FM Towns F31E to MEDIA720
  M648 graphic 258 and F0635 geometry. All admitted glyphs are authentic 8x8
  C10-transparent source material.
- FM Towns Japanese fails closed because ReDMCSB F0107 owns it through F0644
  and a different selected-media font pipeline. No English M648 or DM1 asset
  substitution is permitted.
- Added live F0172 publication from the native CSB front-wall Thing chain,
  including the retail BUG0_76 last-visible-C02 behavior. The Atari MEDIA020
  Original renderer now consumes that receipt and authentic graphic 120 in
  the candidate-page transaction, with CSB gettext applied only at the final
  presentation boundary and decoded retail English as fallback.
- Wired Amiga A31/A35 and FM Towns F31E to raw selected-container graphic 696,
  F0639 range parsing and strict F0635 C1000..C1003 anchors. Their Original
  front-wall draw now consumes selected M648 graphic 258 without PC/Atari
  rectangle or DM1 asset substitution.

## 2026-09-05 — Native F0349 water-potion mouth transaction

- Command 70 now applies the source-proven C15 water-potion branch atomically
  to the CSB runtime: water gain/cap, in-place C08 empty-flask transformation,
  statistics redraw, and leader-hand retention. Unsupported F0349 branches
  fail closed instead of touching the DM1 world mirror
  (`parity-evidence/csb_v1_mouth_water_potion_f0349.md`).
- The deterministic C09 food branch now uses the eight exact G0242 food
  amounts, caps Food at 2048, detaches and consumes the real Thing, clears the
  CSB leader hand, adjusts leader load, and requests the source swallow sound.
- C09 waterskins now use the exact subtype/icon/ChargeCount branch: +800 water
  capped at 2048, in-place charge decrement, charge-dependent load/icon
  update, retained leader hand, statistics redraw, and C08 swallow request.
- The remaining C08 potion family now implements F0348/F0349 stat, stamina,
  mana, health, wound-RNG, antivenin, and stacked YA timeline behavior. Every
  admitted potion becomes an empty flask with retained Power and corrected
  hand load; C72 expiry subtracts its own `B.Defense` rather than clearing all
  stacked shield defense.

## 2026-09-05 — F0375 left/right leader-hand throw cells

- Propagated F0375's explicit left/right side through F0329 into the native
  CSB projectile record. Left and right viewport halves now produce distinct
  source cells while restoring the action hand and clearing the leader hand
  (`parity-evidence/csb_v1_leader_hand_throw_side_f0375.md`).

## 2026-09-05 — Source-owned viewport floor pickup

- Routed C080 floor-pile clicks through the CSB-owned F0373 dungeon-chain
  mutation. Visible Atari/Amiga/FM Towns objects now move from the authentic
  square record into the leader hand instead of falling through the DM1-only
  world snapshot (`parity-evidence/csb_v1_floor_pickup_f0373.md`).

## 2026-09-05 — Live F0302 inventory transaction input

- Ordinary equipment and backpack clicks now refresh the CSB runtime-owned
  M516 party receipt before reading either possession. This closes the stale
  C017-panel path that could write an old mirrored Thing back over a current
  runtime slot; slot and leader-hand writes remain in the CSB runtime.

## 2026-09-05 — Native Eye/scroll text decoding

- C07 scrolls inspected through Eye now decode their platform-correct C02
  reference and authentic dungeon text pool in the CSB runtime. The final
  panel no longer depends on DM1 `world.things`, and localization uses the
  CSB domain (`parity-evidence/csb_v1_eye_scroll_f0341.md`).

## 2026-09-03 — Real-media startup regression audit

- Re-ran the native direct-CLI and start-menu matrix against the staged
  original media. Atari ST/STX, nested and French preservation ZIP routes;
  Amiga ZIP→ADF routes; and English and Japanese FM Towns routes all reached
  the native campaign handoff. The Atari and Amiga M12→M11 source handoffs
  were also exercised from the selected in-memory media owners.

Reviewed 2026-08-29. Completed work only.

- Atari ST CSB gameplay now remains on the `CHANGE7_01_FIX` VBlank path
  after `ANIM.C` hands off to `FTLCODE`: every 50 Hz gameplay tick delivers
  the source VBlank model, whose palette-start callback installs the already
  verified `GRAPHICS.DAT` C232 light palette. The title's original P4B1
  palette remains title-owned. This is in-process scheduling and palette
  selection only; it neither changes simulation cadence nor creates media.

- `SWITCH.DAT` is now verified from the supplied CSB Utility Disk itself:
  `csb_v1_atari_switch_dat_real_media` opens the original STX, retains its
  7,405-byte `SWITCH.DAT` member only in process memory, validates the
  checksum/header/options/palette, and decodes every enabled source graphic.
  The separate compact fixture remains limited to malformed-input boundaries;
  it is not positive game-data evidence and neither route extracts media.

- M11's CSB query-world handoff now consumes the exact verified
  `CSB_V1_DungeonData::raw_data` bytes retained by the selected boot reader.
  It no longer attempts to reopen an STX/ADF/archive locator as a loose
  `DUNGEON.DAT`. Real Atari STX and Amiga ZIP → ADF launcher regressions prove
  title/start-menu handoff, native mirror/candidate flow, and the first
  runtime frame with no extracted game-data file; FM Towns uses the same
  bounded-memory source contract.

- The supplied CSB Utility Disk's supported single-member LZMA2 7z profile
  is now decoded by Firestaff in bounded memory. Its Atari STX member and
  nested files, including `START.PRG`, can be read without `7z`, `bsdtar`, or
  another external tool at runtime and without materializing game data on
  disk. The reader validates both 7z header CRCs, the extracted member CRC,
  declared sizes, and the member name; unsupported 7z structures remain
  closed rather than falling back to an external extractor. The M12
  regression runs against the supplied archive with external archive tools
  disabled.
- The supplied Amiga ZIP→ADF `Graphics.DAT` now has an in-memory native
  runtime-family receipt: inventory/panel, pit and field, stairs, wall and
  floor ornaments, and doors all decode through the big-endian IMG1 consumer
  without a PC3.4 fallback or an extracted game-data file.
- The active CSB Amiga runtime-graphics CTest is now that ZIP → ADF → OFS
  receipt itself (`csb_v1_amiga_runtime_graphics_real`), rather than a
  separate loose-`GRAPHICS.DAT` test that skipped against the supplied media.
- The supplied CSB Amiga A-disk now has a direct native graphics-format
  receipt. `test_csb_v1_amiga_graphics_dat` reads `Graphics.DAT` from the
  original ZIP → ADF chain in RAM through the AmigaDOS OFS reader, validates
  its Amiga record table and known language/version identity, then decodes
  the source C017 inventory panel at its original 224×136 dimensions. This
  is source-format evidence only; composed-screen capture parity remains
  active work.
- Since this original ADF route is staged, its graphics test no longer
  constructs positive IMG1 or `Graphics.DAT` stand-ins. Positive parsing and
  decode evidence comes only from the admitted ADF member; malformed-header
  checks remain as fail-closed boundaries.
- The supplied Amiga A31 archive now has the same first-runtime input matrix
  evidence as the Atari and FM Towns releases. Each direction, strafe and
  action is launched in a fresh native ZIP → ADF session, with the original
  title owner and campaign state retained in memory; no generated save or
  replacement dungeon is used.
- An authentic FS-UAE/Kickstart 1.3 comparison found and fixed Amiga RGB4
  palette quantization. CSB title, entrance, credits and runtime/HUD surfaces
  now expand original 0x0RGB registers directly to RGB8 instead of passing
  through the VGA six-bit DAC path; the screenshot writer also preserves the
  exact presented table. The real A31M handoff regression checks all title
  entries plus dungeon and C005 credits presentation. See
  `parity-evidence/csb_v1_amiga_rgb4_original_capture_20260905.md`.
- The native Atari STX CLI route verifies original title startup, runtime and
  start-menu entry using the supplied campaign media. Its source-owned input
  regression now also covers backward movement, both turns, both strafes and
  action from independent original STX sessions, each retaining a nonzero
  native viewport receipt. The unchanged initial strafe/action position is a
  recorded source result, not synthetic content.
- The supplied French Atari preservation ZIP now follows its original
  `ZIP → STX` path in RAM.  Its protected sector descriptors retain their
  logical order even when capture offsets are skewed, so the verified shared
  `GRAPHICS.DAT`/`DUNGEON.DAT` pair reaches title, start menu, and first native
  movement without a replacement image or disk extraction.
- The M12/M11 Atari STX route now retains the hash-verified original
  `ANIMATE.SCR`/`ANIMATE.DAT` container when the selected runtime cache holds
  only `GRAPHICS.DAT`/`DUNGEON.DAT`; 50 Hz VBlank cadence, final FTLCODE
  handoff and first native HUD/viewport frame are exercised against that media.
  The completed 224×136 source-owned viewport publishes a nonzero FNV-1a
  receipt without being promoted as a PC F0128 runtime-session receipt.
- On that verified Atari route, native Enter/Accept now crosses the retained
  ANIM.C → FTLCODE handoff instead of being lost in the unrelated PC startup
  dispatcher. A requested CSB PC platform is explicitly rejected before any
  media or cache selection, because no original DOS/PC release exists.
- The Atari M12/M11 handoff regression now fails safely and precisely when a
  selected package cannot be opened, instead of cascading or crashing.
- The FM Towns F31 start-menu receipt now identifies its source-owned
  `TITLE.ANM` palette/frame handoff with a nonzero frame hash. An explicit
  F0435 user-save launch is kept distinct and proves the admitted C03
  executable handoff instead of claiming that it replayed the title.
- The current real-media launch matrix covers Atari STX, Amiga ZIP → ADF, and
  both English and Japanese FM Towns selection. Each route was exercised from
  its original source through title, normal start-menu launch, and the first
  native `UP` movement into the campaign. This is launch/runtime evidence,
  not a claim of complete campaign playthrough parity.
- Direct Amiga ZIP → ADF launches now identify A31M from `TITL.DAT` in the
  exact same virtual ADF as the selected `GRAPHICS.DAT`, rather than requiring
  an M12 cache leaf. The start menu publishes the source-owned `TITL.DAT`
  boundary and hash, while unrelated outer-archive or host files remain closed.
- Amiga A31E and A31M original ZIP → ADF media are read entirely in RAM.  The
  A31E direct C03 handoff verifies `APPB.FTL` and `BJELoad_R` through the same
  selected ADF as `GRAPHICS.DAT`, reaches `csb-entrance-0` with the original
  A31E hash, and does not create an asset-cache copy.  A31M's original
  `TITL.DAT`, `APPB.FTL` language page and `KAOS.FTL` continuation now use
  the same source locator and pass the real CLI and start-menu route into
  runtime after the old extracted cache is absent. The focused real-media
  regression uses virtual source locators rather than the legacy
  materialization API.
- The Atari R1 Hint Oracle now reads its hash-discovered `MINI.DAT` member
  directly into RAM before native GAMEBLOCK decoding.  It no longer writes an
  extracted Utility Disk save into an asset cache; a real STX CLI regression
  covers the direct `--csb-hint-oracle` route.
- CSB Utility Disk import now verifies the original archive member directly
  in bounded RAM.  UTIO.C sector 7 is read through the native STX transport
  reader when required, so the supplied Atari Utility Disk neither needs nor
  creates a transient ADF cache.
- The retired game-media disk-materialization switch now fails configuration
  and the media-admission source rejects direct activation.  Packed CSB
  formats therefore remain source-owned and in-memory only; a format without
  a native reader fails closed rather than creating a cache copy.
- A31M's source-owned Utility Disk DB2 instruction is decoded from the live
  selected dungeon, catalogued without the adjacent encoded champion-stat
  payloads, and translated only at the CSB PO presentation boundary. The
  real ZIP → ADF → M11 test proves the Swedish result and original fallback.
- Mixed real-media M12 startup coverage now proves that AUTO chooses the
  installed FM Towns build, while the CSB platform cards launch authentic
  Atari ST and Amiga A31M media into their original first runtime states.
  Pointer launches also emit the selected-platform debug handoff and startup
  frame trace, matching keyboard launches.
- 2026-10-22: Fixed native 7z discovery for full media inventories. The
  launcher can send more than 64 known hashes when scanning a game root; the
  native 7z walker has no fixed-size hash arrays, so its former limit caused
  valid multi-member archives to be reported as requiring an external
  extractor. The authentic CSB Atari ST archive now scans without that false
  diagnostic. `m12_csb_native_7z_archive_scan` passes against the installed
  original archive. This covers archive discovery, not full Atari runtime
  parity.
- 2026-10-24: Kept CSB startup animation timing tied to each source platform
  across host refresh rates. PC/VGA uses its source VBlank cadence, Atari ST
  and Amiga use 20 ms PAL VBlank steps, and FM Towns keeps its Timer-A cadence.
  Atari ST and Amiga title/Entrance advancement now consume the same 20 ms
  scheduler interval instead of the 55 ms gameplay tick. Boundary regressions
  check both 50 Hz title clocks and the Amiga two-VBlank door-step timing.
  Host 30/60/120 Hz measurements remain a separate native-display
  verification.
- 2026-10-24: Fixed the authentic FM Towns ZIP startup regression check to
  accept the current `--debug` scan log's `delta-ms` field. The complete
  `csb_v1_fmtowns_native_cli_boot` test now passes against the installed
  original ZIP, including title selection, authentic MINI.DAT launch, scan
  progress, and three closed-Entrance presentation modes. This is startup and
  first-scene evidence, not full campaign or visual-parity coverage.
- 2026-10-24: The no-game M12 menu test for CSB Amiga ZIP-to-ADF media now
  verifies the authentic first runtime after its Amiga startup, using the
  source-visible click/continue input sequence. It checks the initial party
  position, runtime receipt, viewport hash, one handoff, and unchanged original
  archive hash; the local M4 run passed.
- 2026-10-28: Hint Oracle page decoding now follows ReDMCSB `HINTHINT.C`
  223-254: decompress one hint stream and select each NUL-terminated display
  page from it. The authentic Amiga Utility Disk 3 English `HCSB.HTC` decoded
  all 513 pages across 219 hints. `HINTTEXT.C` 73-103 and `DEFS.H` 4512-4520
  also distinguish the 256x27 ST/AU1 font from AU2's 256x72 raw-ASCII font;
  the data-backed renderer now accepts both. The unit tests pass, and the
  original Amiga `HCSB.DAT` + `HCSB.HTC` render three distinct pages. This
  validates the source surface and text path, not native Amiga UI integration
  or full-screen pixel parity.
- 2026-10-30: Extended `csb_v1_atari_stx_native_cli_boot` with an authentic
  direct-launch exit check. Starting `--game csb --platform atari-st` from the
  installed Atari ST v2.1 STX, the regression now advances the original
  ANIMATE.SCR title, enters the initial dungeon runtime, and sends Return to
  Menu. It requires the direct-session exit trace and rejects a return-menu
  rescan. The complete CTest passed locally in 212.17 seconds; this verifies
  the Atari direct-launch lifecycle, not full CSB parity.
- 2026-10-30: Installed France-region CSB Atari preservation media now passes
  `csb_v1_atari_french_preservation_zip_cli_boot` against its original ZIP.
  The test verifies source-owned title startup, map-0 runtime, first movement,
  and M12 start-menu launch; its receipt reports the English v2.0/v2.1
  campaign, so this proves the preservation archive route and does not claim a
  French-language edition. SDL dummy devices were used; native display,
  physical input, and audio remain unverified.
# FM Towns D1C door source clipping (2026-12-07)

ReDMCSB `DUNVIEW.C:3394-3472` F0791 passes the native bitmap dimensions to `F0132`
after resolving a destination zone. The shared Firestaff source-door-frame
adapter had rejected valid bitmaps smaller than the zone, so F31's 102x4
G2112 top frame blocked its D1C F0111 panel. The adapter now clips drawing to
the available source extent and still requires positive decoded dimensions.

The F31 EN/JA Prison spawn integration test verifies that MAP.D/DB0 selects
IMG2 item 248, that the live renderer loads it, and that cached pixels and
dimensions match an independent decode of the original GRAPHICS.DAT. It also
compares every visible F0111 panel pixel in the final viewport framebuffer
against that original decoded image; both language editions pass. Three DM1
D1C frame and door regressions also pass. Other F31 poses/platforms and
comparison against an original-game capture remain unverified.

# Off-party group teleporter and creature timing (2026-12-08)

ReDMCSB MEDIA357 `DUNGEON.C:438-498` supplies the G0243 creature table for
F20E/F20J. Its C22 Demon has `Properties=0x4344` (Wariness 4) and
`Resistances=0xBDF9`. No creature in this table has Wariness 10 or higher, so
the wary-creature C05 rejection branch cannot be reached by an authentic
MEDIA357 creature. The compatibility profile had placed C22's resistance word
in its `properties` field, incorrectly treating the Demon as wary. CSB F0202
now reads the variant's G0243 Properties values. A controlled F20E fixture
confirms a non-wary Demon crosses an open group-scope C05 even when the target
map's creature list excludes it. The authenticated Atari MINI.DAT has no
matching valid C04/C05 campaign route, so the transition remains covered by a
controlled two-map fixture rather than an authentic route. The focused CSB
runtime accumulator now covers the F20E C37 movement table and non-wary C22
teleporter case.

ReDMCSB CSB `DUNGEON.C:438-498` defines the active MEDIA357 G0243 movement
table for the F20E/F20J builds. Comparison against Firestaff found nine
incorrect entries: C18 14 (was 6), C19 5 (was 10), C20 25 (was 255), C21 7
(was 17), C22 10 (was 15), C23 12 (was 10), C24 13 (was 60), C25 12 (was 10),
and C26 12 (was 10). These values affect C37/C38 priorities and movement
delays. Runtime now selects the MEDIA357 table for F20E/F20J and MEDIA720 for
the corresponding FM Towns, Amiga, and I34 variants; the tables differ at C26,
where MEDIA720 marks the Grey Lord immobile (255). Off-party F0209 reads the
selected CSB value directly instead of the DM1-named compatibility accessor.
A table-driven off-party C37 regression checks priority and delay for all nine
changed MEDIA357 entries and checks the MEDIA720 C26 exception. The focused CSB
runtime accumulator passes 1,104 assertions.

For a successful C05 handoff, ReDMCSB F0267 calls F0183/F0180 to start an
active C37 at GameTime+1. The off-party path now carries F0209's resolved
movement ticks through that handoff; the non-wary C22 fixture verifies its
priority is 245 (255 minus 10).

- 2026-12-09: Restore the Amiga MEDIA720 F0116/F0117 floor-pit routes that
  were being dropped by an M11 geometry callback restricted to C049. The
  callback now admits the source-defined C049/M754..M767 and C850..C863
  graphic-zone pairs from `DEFS.H:2332-2355`; F0635 still owns native placement.
  The A31M original-media handoff now opens in-memory Prison cells and checks
  decoded source pixels through the shared F0104/F0105 viewport path for
  D3L2/D3R2 (C049/C850, C049/C851) and D3L/D3R (M754/C852, M754/C854),
  including the right-side source flip and independent C696 anchor calculation.
  The actual M11 production callback is separately verified against original
  M754 D3L pixels at C852. D2-D0 variants, a same-pose original-renderer
  comparison, and full Amiga viewport parity remain open. Test:
  `csb_v1_amiga31_m12_m11_real_media_handoff`.

## CSB F0349 source-route verification (2026-12-09)

The authentic Atari ST 2.1 MINI.DAT route now exercises the ordinary C232 mouth
click with an original map-linked food Thing, source C206/C205 presentation
frames, eight 50 Hz VBlanks per frame, and one C08 swallow after the fourth
delay. The source MINI.DAT starts with only the leader, so the test adds a
second champion by cloning the authenticated leader record in memory. This
controlled setup verifies ReDMCSB's split ownership: F0349 applies food to
G0423 while F0298 removes the held item's weight from G0411. The source disk
and save remain unchanged. The test selects original food Thing `0xe893`
(icon 174, map 0 at `(4,5)`) and compares the visible mouth icon pixels against
the original GRAPHICS.DAT source. `csb_v1_atari_f0349_mouth_route` passes
against the original Atari package. Natural multi-champion gameplay and the
pickup-to-mouth sequence remain unverified.

The F31 FM Towns real-media test also covers original C15 water and C13 mana
potions through C545/F0349. It checks water/mana arithmetic, the 2048/900
limits, C20 conversion with retained Thing identity, leader-hand load/icon
refresh, and one C08 request. Both English FM Towns real-media handoff and this
F0349 path pass.

The Amiga floor-pit matrix now checks visible and hidden source records at
D3-D0, including D3 center and the D2-D0 zones, using original A31M/A35M
GRAPHICS.DAT graphics and C696/F0635 geometry. Source-pixel and geometry
assertions pass through the shared production viewport core. The D0R/C863
aperture is covered by the direct core pixel assertion; its final M11 pixels
are occluded by the C013 movement panel. The latest M11 F0128 frame now
records requested and accepted Amiga graphic/zone pairs, and the A31M/A35M
tests assert the exact D0R/C863 visible and hidden callback routes. This is a
route and geometry receipt, not an unobscured final-pixel comparison or a claim
of full Amiga viewport parity. A31, A35M, A35E, Atari, and FM Towns focused
real-media handoff tests all pass.

## CSB F31 melee RNG ordering and PCM receipt (2026-12-09)

F31 PUNCH now resolves the F0231 dexterity/luck hit gate before invoking
F0312 strength, matching `PROJEXPL.C:F0231`. The strength calculation is
provided lazily to the shared combat resolver, so misses do not consume its
random draw early. Authenticated F31 EN and JA M11 runs both damage the
adjacent original Prison group and commit the same 16-draw F0027 sequence
from `0x00007ae3` to `0xfd81f133`. The fixture's damage receipt and group HP
delta are checked through the normal C696 pointer action. F31 F0308 now uses
the MEDIA029 `M002_RANDOM(Luck)` range; the authenticated variant selects it
from its media identity. The C20 audio test scans the newly completed PCM
sequence for source `C.SoundIndex`, so concurrent gameplay sounds do not hide
the injected event. Tests: `csb_v1_runtime_tick_accumulator` and both English
and Japanese `csb_v1_fmtowns_*_m11_real_media_handoff`.

## CSB Atari player melee and active-group ownership (2026-12-09)

The original-media Atari campaign test now drives M11's action portrait and
PUNCH row against the live C04 group after source-timed monster combat. It
confirms the authentic group's HP falls from 411 to 399 through pointer input.
That test exposed two ownership gaps: `F0145/F0147` treated raw packed C04
Cells as an index into Firestaff's compact active-group array, and CSB idle
ticks advanced the source runtime without advancing M11's `C11` action lock
mirror or dispatching due timeline receipts. The active-group lookup now uses
the exact group identity and map position; idle ticks advance M11's matching
source timeline once. Verification passed for
`csb_v1_atari_campaign_group_events_real` with original Atari ST 2.1 `STX` and
`MINI.DAT`, `csb_v1_f0145_f0148_effective_group_owner_pc34_compat`,
`csb_v1_f0176_f0178_group_cells_pc34_compat`, and
`csb_v1_runtime_tick_accumulator`. This proves the exercised Atari PUNCH route
and C11 re-enablement, not broad combat or cross-platform parity.

The native Atari CLI campaign now exercises the complete path from map 0,
through the button door and stairs, to the map-1 C04 at `(18,5)`. The party
arrives at `(18,4)` facing south; two source-space window clicks select the
champion action portrait and PUNCH row, and `--debug` must record a successful
player-attack receipt against original group `0x1007` before the monster-wait
probe continues. This covers the actual campaign input route in addition to
the focused M11 mirror test.

## CSB FM Towns F31J user-save timeline census (2026-12-09)

The opt-in F31J save-corpus test now checks that F0435's decoded timeline
contains the authenticated save event count and prints the off-party C29-C41
census. The installed `CSBGAME-JP.DAT` (MD5
`3cf785effaf2dab547ad86c5c710157e`) loads at map 0 with zero timeline events
and zero off-party C29-C41 events. The original save remains byte-identical.
This verifies the corpus reader's event-count transfer and establishes that
this save cannot supply a natural off-party replay fixture; it does not prove
F0209/F0202/F0267 gameplay parity.

## CSB C48/C49 champion projectile damage dispatch (2026-12-09)

The C48/C49 path previously applied projectile combat actions only to C04
groups; a champion-hit action was constructed and the projectile retired
without changing champion health. The runtime now resolves the living
champion by the occupied party-cell ordinal, skips dead roster entries, and
queues shared F0321 damage and wounds through the normal end-of-tick path.
`csb_v1_runtime_tick_accumulator` passes paired controls: an empty party cell
leaves health unchanged, while a hit with a dead champion preceding the living
cell occupant consumes the projectile, reduces the correct champion's health,
records `MaximumDamageReceived`, and schedules the C12 HUD hide event. A
synthetic C04 C48/C49 hit now reaches F0216 and advances persistent G0349. A
Swamp Slime fixture verifies the source `SLIME` C14 subtype and both F0217
champion-poison chance outcomes, including the C75 continuation. Original-media
hit parity, death side effects, and cross-platform gameplay remain open.

## CSB natural C04 projectile F0216 source adapter (2026-12-09)

Natural creature-owned C14 movement now enters the source-aware F0219 path with
the persistent G0349 seed. At impact, the C14 subtype is converted to the
corresponding encoded spell Thing and wrapped in a temporary byte-matched C14
record bound to the dispatched C48/C49 event index. The adapter selects
F0216 source branches by CSB variant: Atari ST/F20E/F20J use the older branch;
Amiga 3.1/3.5 use MEDIA722; FM Towns combines MEDIA720's poison-bolt return
with the older lightning formula. Swamp Slime C04 launch preserves the encoded
`SLIME` Thing (`0xFF81`), and F0217 transfers its F0216 poison attack to the
champion hit path, where the source M005(2) chance controls F0322 and C75. It
then commits the updated seed after F0219 damage handling. Champion and
creature hits, plus ordinary door impacts, can resolve the source formula; free
flight and other non-damage targets consume no F0216 draws. The general
projectile path remains unchanged,
including C04 DSA object throws and launcher projectiles whose associated C05
ownership is not yet authenticated here.

Verification: `csb_v1_runtime_tick_accumulator` includes an independent
FM Towns lightning RNG oracle, Amiga 3.1/3.5 MEDIA722 lightning oracles,
free-flight and variant-specific poison-bolt controls, an invalid event-index
rejection check, and a synthetic Swamp Slime C04/C48/C49 hit covering F0216
slime RNG, both F0217 poison branches, and C75 scheduling. It passes alongside
`csb_v1_atari_campaign_group_events_real`,
`dm1_v1_projectile_impact_attack_f0216_pc34_compat`, and the F0219 synthetic
source-phase test. The synthetic Red Dragon fixture carries a C04-created
fireball through C48 into the party square, then dispatches C49 to hit the
champion in its current cell. It verifies the runtime F0216 callback, damage,
and persistent G0349 advancement. Original Atari Utility `MINI.DAT` is absent
from the available `.firestaff` paths, so original-media hit parity, poison,
death side effects, and cross-platform gameplay remain unverified.
## CSB F31 FM Towns F0115 object depth and scale (2026-12-09)

ReDMCSB `DUNVIEW.C:F0115` MEDIA671 assigns D1 objects view depth 1 and scales
them to 21/32; D2 front-cell objects also use 21/32, while D2 back and farther
objects use 14/32. The CSB overlay had been passing `forward - 1` and using the
DM1 MEDIA721 five-bucket rule, which left D1 objects native-sized and selected
the wrong pile-shift set. CSB placement now follows the F31 depth/scale rule,
and the FM Towns M11 path uses `BLTSHRNK.C:F0129`'s six-bit shrink accumulator
with source C10 transparency and authentic C2500 coordinates. The handoff
reads and validates the direct 16-entry OBJ3/OBJ2 maps from the authenticated
CHTWE/CHTWJ executables (OBJ3 at `0x2c7a8`/`0x2c980`, OBJ2 at
`0x2c7b8`/`0x2c990`). F0115 selects OBJ2 for D1 and D2-front, OBJ3 for
D2-back and D3; D0 uses native colors.

Verification: `csb_v1_viewport_phase3_rendering` covers D1, D2 back, and D2
front scale/depth placement; `csb_v1_fmtowns_mini_resume_real` verifies the
original F31 MINI.DAT map4 potion resolves through F0141/G0209 and reaches the
live native F0115 sprite route. `csb_v1_fmtowns_archive_launch_real` and its
Japanese counterpart assert both original executable maps, every depth
bucket, and an F0129 single-pixel OBJ3 remap. All four original-media English
and Japanese tests pass. A captured-frame pixel-crop comparison is still
needed before claiming complete raster parity.

## CSB F31 C2500 object viewport origin (2026-12-09)

ReDMCSB `DUNVIEW.C:F0115` sends F31 floor objects through C2500 and
`F0791`; `F0791` passes `G0296_puc_Bitmap_Viewport` to `COORD.C:F0635` and
uses its shifted, C696-local coordinates. Firestaff was using DM1's baked
C2500 point table and adding the outer viewport Y offset in the sprite drawer,
even though `cfg.viewport_pixels` already starts at C003. This displaced F31
floor objects vertically.

CSB boot now retains the decoded, authenticated F31 C696 layout. The FMTowns
F0115 object path resolves the selected C2500 record through F0635 with the
source pile shift and draws in viewport-local coordinates. The original-media
MINI.DAT raster audit locks the potion to native graphic 566, D1 cell 0, 10x12
output, and screen rectangle `(79,119)` for F31E or `(79,117)` for F31J. It
compares all 69 visible source pixels plus C10-transparent pixels against the
live frame. English and Japanese MINI.DAT tests pass alongside the archive-
launch palette/depth tests and the phase-3 viewport regression.

This closes the exercised single-potion placement and raster path. The
four-object pile verification is recorded below; a same-pose original-emulator
frame remains unverified.

## CSB F31 F0115 object-pile shift row (2026-12-09)

ReDMCSB `DUNVIEW.C:F0115` initializes each view cell's `L0149` pile-shift
index from the absolute cell parity: `((normalize(viewCell + direction) & 1)
<< 3)`. Each drawn object advances that index, which selects a row in
`G0217_aauc_Graphic558_ObjectPileShiftSetIndices`. Firestaff had used only a
per-cell pile ordinal, so objects on odd absolute cells selected the wrong
placement offsets. The runtime now recovers the absolute cell from the
party-relative object cell and direction, then combines its parity with the
pile ordinal before applying G0217 and G0223.

Verification: the phase-3 suite checks even and odd cell rows, pile increments,
table wrapping, and invalid input. Original F31 English and Japanese MINI.DAT
tests both render the selected native potion graphic and match all 69 visible
pixels plus transparent pixels against the source crop, at `(79,119)` and
`(79,117)` respectively. The authentic F31 EN/JA MINI.DAT also contains a
four-object pile at map 4 `(27,14)`. From `(27,15)`, facing north, it is visible
at D1 with four native F0115 overlays and no group overlays. The original-media
M11 test reconstructs all four F0129 crops in Thing-chain order, including
their C696/F0635 origins, G0217/G0223 offsets, palette mapping, scaling, and
transparency, then compares the complete 101x31 composite region with the live
framebuffer. The composite matches for both language variants. A same-pose
capture from the original emulator remains open.

## CSB Atari original-media C14 party hit (2026-12-09)

The original-media Atari campaign test advances a source-owned Swamp Slime
`SLIME` C14 (`0xFF81`) projectile through its party impact after validating
the production F0115 raster against the selected M613 source graphic. The test
binds the projectile owner to the selected source C04 and confirms that the
leader's health changes on that projectile's dispatched C49 event. In this
controlled placement, the leader is aligned to cell 0 so the authentic
projectile lane intersects it; health and poison are reset before impact. The
verified run hit after 82 source ticks, reducing health from 602 to 598 while
poison remained 0, and advancing persistent G0349 from `eb1665fa` to
`6ad16590`.

Correction: an earlier 240-tick report (health 602 to 559, poison 0 to 15) was
caused by a C38 Swamp Slime melee event, not by a C14/C49 projectile impact.

This verifies an end-to-end source projectile hit using original Atari campaign
media in a controlled in-memory placement. Poison damage was not observed in
this run. It does not yet compare every F0216/F0217 draw and damage result with
a paired stock-game run, cover death side effects, or establish parity for
other projectile types and platforms.
- 2026-12-16: Restore CSB F0321/F0322 queued damage and poison timing:
  C38 and C75 queue damage before F0320 applies it, and lethal cleanup
  removes pending poison events. The tick and DSA regressions and two
  original Atari map routes pass; the original routes did not trigger poison.
  Also fix clipped packed literals at the Amiga GRF1 bitmap boundary. The
  boundary regression and original TITL.DAT frame hash pass.

## Amiga native spell table binding (2026-12-16)

CSB now reads G0487 from the selected, authenticated C03_GAME FTL DATA
hunk for A31E, A31M, A33M, A35E and A35M. The decoder verifies the program
fingerprint, FTL checksums and table span before publishing the 29 records.
Original-media boot tests check the selected program and decoded fingerprint
for all five editions. This establishes table ownership; spell effects require
separate runtime verification.

## CSB native save, FM Towns controls and monster timing (2026-12-16)

Firestaff CSB saves now retain the validated dungeon body alongside the party
and timeline. Resume rejects damaged world trailers before changing the live
campaign. Save replacement writes a temporary file and preserves the active
save if its backup fails. Native Atari event slots retain their source ordering.

F31 candidate, rename and inventory controls resolve their hit boxes from the
selected C696 layout, including the Japanese layout. The handoff regression
checks both original language archives and the Japanese saved campaign. Retail
CSB media does not provide a C127 mirror for a successful resurrection, so the
candidate dispatch test also uses a controlled stale receipt.

The CSB runtime follows the ReDMCSB F0209/F0228 target and facing branches,
F0317 scent indexing and the GAMELOOP Freeze Life countdown. Queued groups on
the party map defer while frozen, except archenemies. Focused tick regressions
cover these cases; direct reaction paths and full original-game parity remain
separate work.

The follow-up CSB regressions cover frozen C31 bump reactions, preserved
monster aspect deadlines, F0319 death facing and caster selection, and the
absence of a destination scent after stairs. F31 inventory dispatch now uses
the native hand controls and ignores blank panel pixels. These checks cover
the source paths and original-media handoffs exercised by the tests.


## CSB native death, rest and FM Towns freeze (2026-12-16)

F0318 drops champion possessions in source order; F0319 allocates protected
champion bones through the native dungeon allocator. Focused runtime tests
cover item order, cell placement and champion index. Allocation fails closed
when the dungeon cannot provide a valid record.

The M11 rest state now reaches the CSB runtime before each tick and follows
native wake events. FM Towns C147/C148 stop the source clock and pause/resume
CDDA, with source pointer zones and a retained frozen frame. F31 floor
ornaments use the native footprint flag and cached C696 layout. English and
Japanese original-media handoffs and a saved Japanese campaign are covered.
Japanese frozen text requires a font ROM; without one it remains blank.
Original Japanese glyph appearance has not been verified without that ROM.

## CSB save targets and presentation ownership (2026-12-16)

Native active group target bytes are preserved across Firestaff save and
resume, including the decoder's -1 representation of 0xff and untouched
out-of-map bytes. An original Atari utility campaign was exercised through
death, save and resume with its dungeon and active groups preserved.

FM Towns English front inscriptions now retain native M648 glyph indices,
including control and non-ASCII indices. CSB inventory does not suppress the
primary spell controls. On a champion's death, the presentation closes only
the affected inventory and releases the corresponding pointer holds. Focused
tests cover these paths; Japanese font appearance remains dependent on the
available source ROM.

## CSB F31 inventory, action order and save state (2026-12-16)

F31 inventory controls use the source's right column and action priority.
Pit presentation retains the decoded C696 layout. Native active group slots
and the timeline's unused slot chain are reconstructed on save and load;
F31 retains its own event ordering policy. Original Japanese save corpus
tests cover group and timeline round trips, alongside the English and
Japanese startup handoffs.

F31 saves convert all four portraits between native Atari ST planes and the
runtime's packed pixels. The native payload is 464 bytes per portrait, even
though the shared champion structure reserves a larger buffer. A sanitizer
regression covers saving a real campaign.

The FM Towns CLI screenshot tests scope their capture directory to each
process. Later launches cannot recreate the directory after test cleanup.

## CSB native stairs, inventory and music (2026-12-16)

F31 stair fronts use the active wall set and C696 positions for D1, D2
and D3, with mirrored right-side graphics. Inventory respects dead and
held-control restrictions and native slot ownership on release. Torch light
is recalculated from the source hand slots. F0743 waits for CD playback to
finish, and F0738 resumes on unfreeze. Amiga entrance sound uses the
authenticated graphics cache.

Atari ST stairs use the native 18-image family and direction-specific edge
images. Original-media tests exercise the selected bitmap and its placement.

## CSB native Atari graphics and elemental damage (2026-12-16)

Atari ST F0108 uses the source bitmap stride. Door ornaments are composed
into native door panels before projection, and character damage indicators
are drawn after the inventory and portraits. Inventory values read the live
champion state. Amiga F0093 publishes the map's ordered creature palette
in the dungeon banks while preserving the UI bank. F0321 consumes each
allowed slot's defense rolls before elemental shield checks; magic skips
the armor damage scale.
The C066 Sceptre of Lyf grants five maximum mana. The native equipment
modifier table includes all nine C058 through C066 entries.

## CSB native teleporter, entrance and scroll presentation (2026-12-16)

Atari F0113 draws the source teleporter and fluxcage masks in the native
random draw order. Its phase is still sampled at host draw time; exact
source frame ownership remains to be verified. Amiga entrance playback
includes the rattle, the pause before opening and the credits timeout.
English F31 scrolls use C023 and the source text baselines and black on white
colors from F0340. F31 chest
panels use C025 and the native C537 through C544 item zones.


## CSB native frame ownership and panels (2026-12-16)

Atari F0128 prepares its viewport after F0261 and before F0320 on the
runtime tick. Repaints reuse the prepared page without consuming more
random values. Rest and inventory retain the last page; new boot and
successful load invalidate it. F0113 teleporter and fluxcage draws use
the shared random stream in source argument order. The host still uses
the nominal runtime tick; the original inner VBlank and input wait
loop is not fully modeled.

Atari F0292 draws native load text and the mouth and eye indicators.
The Atari HUD uses heap storage for its temporary party mirrors to avoid
stack exhaustion during nested presentation. The original-media launcher
check covers this path on macOS.
F0345 uses the native panel, labels and inclusive food and water bars.
Amiga F0438 advances two pixels per composite and F0797 preserves the
side corridor in the entrance micro dungeon. FM Towns C503/C546 and
C545 controls use their source panel graphics and layout.

## CSB native inventory details and Amiga controls (2026-12-16)

Atari F0335/F0336 now use separate source coordinates for object names,
attributes and weight. Burnt-out torches retain their native label; potion
inspection uses the source priest skill and power glyph, except for water
flasks. The Atari media checks use controlled changes to original records in
memory where the required subtype is absent from the installed dungeon.

FM Towns English F0342 uses the source inspection panel, icon, name and
consumable text. Releasing the eye restores inventory without opening a host
dialog. Water and potion descriptions use the native panel and source power
rules. Japanese text still requires a verified font source.

Amiga A35M Quit returns to the launcher. Credits accept source keyboard and
right mouse dismissal; only Return or the entrance button opens the entrance.
APPB language selection uses the edition's source order and inclusive bounds.

Atari F0342 now displays the four waterskin charge descriptions and the
compass facing from the live party direction, using source text and layout.
FM Towns displays C019 for any held object while the eye is pressed,
independently of the availability of English description text. Amiga APPB
accepts only the source left-button event mask.

Amiga multilingual startup now binds the selected original Dungeon.DAT,
DungeonF.DAT or DungeonG.DAT before entering C03_GAME. Each sibling is
verified against its native digest; failed reinitialization restores the prior
boot owner. Original A31M and A35M handoff tests cover all three choices.
The remaining localized graphics and UI text still require separate source
binding. FM Towns F0342 now draws the native panel and object icon even when
an English description is unavailable. The saved F31J route permits a
campaign without a nonempty chest while the new-game test still requires one.
## Amiga action movement controls (2026-12-17)

The dungeon action panel now draws native C013 independently of C010,
following ReDMCSB MENUDRAW.C F0395. The inventory path retains its hatch.
A synthetic raster test checks bounds and placement.

## Native champion status and Amiga object palettes

ReDMCSB `CHAMPION.C:F0319/F0349` uses current health for life state;
`0x0800` requests a panel redraw and `0x1000` requests a status box redraw.
CSB no longer treats either flag as death or a persistent rename request.
Focused tests cover living champions with pending redraws and revival.

Amiga F0115 object scaling now applies the source G2031 palette mapping
for the selected scale bucket. The pixel fixture checks both mapping tables
and transparent output. A complete matching interactive capture remains open.
F0115 pile offsets are now counted per view cell. A two-cell fixture checks
that the first object in each cell uses the first shift for that cell.
F0319 now checks all champions for survival even when no leader is selected.
F0127's D0C object pass now includes the two front cells of the party square,
using the source C2544/C2545 zones. D0C projectiles use C2944/C2945 and
the source native anchors, with fixed Y=47. Group and explosion behavior
remain unverified for that square. Full framebuffer comparison remains open.

## F31 startup and restored Vi Altar

FM Towns CSB now reads the FTL logo and PCM from the user's ANIMTW.EXP before
TITLE.ANM. ReDMCSB `ANIMTOWN.C:F2261/F2275` and `SWSHGDAT.C` define the
palette and timing. Synthetic tests cover timing and PCM conversion; a
local original-media probe reached FTL, TITLE and SWITCHTW. The incremental
Mac link does not establish a complete dungeon handoff.
SWITCHTW also uses the Towns scheduler wake interval while its VBlank wait
is active. The cadence remains quantized to the existing host scheduler.

Native and restored Vi Altar events share the `REVIVE.C:F0283` rebirth
mutations, including cell relocation and clearing the champion's load and slots.

F0337 follows the source's four selection passes and hand order when
choosing the fifth torch contribution to the dungeon palette.

## CSB native field, explosion and language ownership (2026-12-17)

ReDMCSB `BLITMASK.C:F0133` uses a black final key for Amiga and FM Towns,
while PC34 uses the supplied color. The CSB field renderer now selects the
native key by edition. A raster fixture checks both cases. `DUNVIEW.C:F0115`
uses a patterned fill for party-square explosions, with two draws from G0349;
the native renderer now uses the source graphic and fill bounds. Original
explosion framebuffer comparisons remain open.

FM Towns SWITCHTW now rebinds the authenticated English or Japanese C03/C06
owner before entering Game or Utility. The original bilingual media test
passes in both directions. A missing sibling leaves the current selection
active. The complete interactive pointer sequence remains unverified.

`PANEL.C:F0349` draws wound-healing random values only for wounded champions;
`CHAMPION.C:F0324` draws the attack value for each party slot before rejecting
dead or candidate champions. Focused runtime tests cover both random streams.

## Native fluxcages, teleporters and damage (2026-12-17)

ReDMCSB `DUNVIEW.C:F0115/F0113` defers the party-square fluxcage until
other things have been drawn. The CSB renderer now draws its source bitmap
and consumes the two source random draws for Amiga and FM Towns. It respects
`G0077` endgame suppression. Other fluxcage distances remain open.
`DUNGEON.C:F0172` treats closed or invisible teleporters as corridors for
rendering; they no longer draw a field or advance its random stream.

`CEDT006.C:F7040/F7037` takes a new Undo portrait snapshot when selecting
another champion in the FM Towns utility. The pointer fixture covers the
selection and Undo; the complete original-media pointer sequence remains open.
`CHAMPION.C:F0321` bypasses wound selection and waking for normal attacks.
The runtime fixture exercises the poison cloud route while the party rests.

## CSB native projectile damage and F31J status names (2026-12-17)

`PROJEXPL.C:F0230` now routes all champion attack types through the CSB
`CHAMPION.C:F0321` damage and wound logic. Poison is adjusted by Vitality
before `F0322`; the source word decrement is retained for a zero result.
The focused runtime test covers native wound selection and the poison route.

F31J status names now select the Japanese ROM path when F0818 detects a
high bit or leading escape. F0644 blits a full glyph at the resolved bottom
anchor, clipped to the native screen. The classifier test passes; matching
original ROM pixels remain unverified.

## CSB D0 side fluxcages and mixed F31J names

The native D0L/R fluxcage path uses the source side zones and mask. When
D0C contains floor things, the bounded interleave draws the side fields before
those things, as in `DUNVIEW.C:F0125/F0126/F0127`. The interleave does not yet
cover active projectiles or ordinary explosions in the same scene.

F31J labels now combine 8-pixel ANK and 16-pixel SJIS glyphs through the ROM
provider. `TEXT2.C:F0644` and `JAPANESE.C:F0952` define the widths. A label
is validated before painting; missing glyphs leave the screen unchanged.
Synthetic tests cover mixed text, control codes, and malformed input.
Original ROM pixel comparison remains open.

## CSB native field, damage and F31 timing (2026-12-17)

The D0C compositor now draws visible open teleporters and interleaves native
fluxcages with projectiles and explosions in source order. The focused raster
tests use synthetic pixels and check hidden and closed fields as well.
F0325 no longer queues stamina underflow damage for dead or candidate
champions or after victory.

F31 SWITCHTW waits for sixty source VBlanks using a fractional clock rather
than counting host wakeups. F31J action, status and spellcaster names read
the native champion bytes before the display mirror replaces high bytes.
The synthetic ROM test covers mixed ANK and ASCII names; original ROM pixel
comparison remains open.

For native Amiga and FM Towns D0 side corridors, visible teleporter fields
now draw in left-to-right source order when the lanes have no dynamic effects
or ceiling pits. Focused pixel tests cover visible and hidden fields. Other
side-field combinations and original-frame comparisons remain open.

F31 action icons now use the native MEDIA609 G0498 palette mapping rather
than the DM1 action mapping. A focused test checks all source color values;
the original-media final-pixel test is updated but still requires F31 media.

## CSB corridor composition, text and stamina (2026-12-17)

D1 and D2 side and center ceiling composition now follows native corridor classification for eligible squares. F31J creature scrolls handle map boundaries and use the native ANK baseline and background; MESSAGE performs the second source decoding pass. Movement stamina and poison follow the native damage gate after victory. Projectile damage wakes the sleeping party through the native champion damage path. Focused viewport and movement checks passed on trv2; the original-media handoff check was skipped there.

## CSB Amiga backgrounds and Japanese messages (2026-12-17)

Amiga floor and ceiling backgrounds use native parity. D0C ceiling composition now also admits open and closed fake walls as in F0127; side stairs retain the native early return. F31J messages preserve Shift-JIS rows and render through the source glyph provider; missing ROM glyphs remain unavailable. Unbroken Japanese text follows F0646 wrapping, and inscriptions draw white ink over a transparent background. The collision fixture now crosses the source shield rounding boundary.

## CSB side fields and spell selection (2026-12-17)

D1L/R and D2L/R visible teleporters now draw their native fields after the side pass. Focused pixel and random-state tests cover visibility. F31 C100 clicks require the source caster selector; closing the spell panel cannot implicitly select the leader. Original-media interaction verification remains open.

Light and darkness casts and C70 decay now refresh the native F0337 viewport palette. Tests cover immediate cast publication and the last decay step across the supported source routes.

## CSB depth order and spell controls (2026-12-17)

F0115 overlays now follow square depth and native side order. Eligible D1C scenes draw the teleporter after the square's objects. F31 action rows use source charge and skill filtering; a dead caster clears runes without spending mana or RNG. The first invisibility cast marks champion icons for refresh. Complex field composition and original-media interaction checks remain open.

## CSB cell order, doors and cast ownership (2026-12-17)

Center-square objects follow F0115 cell order. Closed front doors admit the front object pass while hiding rear objects and groups. Projectile casts respect edition-specific movement locks, mana rejection and statistics refresh. F31 action selection publishes the native acting owner and clears it on exit. Focused source tests cover these routes; partial door clipping and complete original-frame comparison remain open.
## CSB falling group random stream (2026-12-17)

F0191 fall damage now uses and advances the shared CSBWin random state when
available. A teleporter-to-pit runtime regression checks the destination,
damage and final random state.
## CSB native Luck snapshots (2026-12-17)

F0308 combat snapshots now preserve zero and signed byte values for MEDIA722,
and retain unsigned values for MEDIA029. A C38 runtime regression exercises
zero and negative Luck through the native attack path.
## CSB local sensor effects and Atari projectile ordering (2026-12-17)

ReDMCSB MOVESENS.C F0276 rotates the square's wall sensors after
local clear and toggle effects for groups and objects. Controlled
runtime tests cover both paths and C001 occupancy checks for the party,
groups and objects. DUNVIEW.C F0115 scans projectiles
in square-list order for each cell. The Atari renderer now preserves
that order, with a fallback for unlinked runtime slots. Focused tests
cover ordering and overlapping pixels. Interactive comparison remains open.
## CSB sensor inventory, wall events and D4 explosions (2026-12-17)

ReDMCSB MOVESENS.C F0274 checks closed chests in equipped slots and
the leader hand. F0275 requires a selected leader for ordinary wall
clicks and continues generator effects when allocation fails. TIMELINE.C
F0248 handles local targets and filters launcher cells before allocating
objects. Controlled tick tests cover these paths and F0165 junk reuse.
DUNVIEW.C F0128 dispatches F0115 for D4 explosions before D3. The
Atari renderer and explosion planner now include those three squares.
Matched interactive frame comparisons remain open.
## CSB projectile reclamation and field offsets (2026-12-17)

ReDMCSB DUNGEON.C F0165 can reclaim eligible distant weapons when
F0167 exhausts the weapon pool. The runtime keeps a separate weapon
cursor in existing profile padding. Controlled tests cover allocation
and unlinking. BLITMASK.C F0132 reads the source offset M734_X in the
temporary field and mask bitmaps. A planar bitmap test covers offsets
across unit boundaries and mirrored masks.

## CSB Atari projectile side reflection (2026-12-17)

DUNVIEW.C F0115:5767 reflects lateral projectiles when their direction
is the next party direction and the aspect lacks a back image. A
source-plan test covers both lateral aspect types and all directions.

## CSB Atari creature scaling (2026-12-17)

MEDIA009 F0115 uses F0129 and BLTSHRNK.C for creature scaling.
The renderer now samples the fixed-point half-step origin before
reflecting the scaled image. A data-free test covers the sampling
sequence. Matched original frames remain open.

## CSB timeline dispatch and Atari effect sampling (2026-12-17)

TIMELINE.C F0261 executes each extracted event before checking the
queue again. Newly due sensor events now run in the same tick, subject
to the existing dispatch limit. Controlled tests cover local and remote
sensor effects. MEDIA009 F0129 truncates its sampling ratio to ten
fractional bits before shifting to 16.16. Projectile and explosion
rendering now use the same source sampling rule as creatures.

## CSB native square timers and Atari wall ornaments (2026-12-17)

TIMELINE.C F0238 merges native square timers by map, time and position,
including the existing wall cell. Restored CSBWin timer policy remains
separate. Controlled tests cover replacement and distinct wall cells.
DUNVIEW.C F0107 selects different source bitmaps for ordinary wall
ornaments and inscriptions. The Atari viewport now routes these cases
separately, including the front wall patch and native glyphs. Route
tests and renderer compilation cover the implementation. Matched
original-frame pixel comparisons remain open.

## CSB Atari wall ornament sampling (2026-12-17)

DUNVIEW.C F0107 shrinks ordinary wall ornaments with F0129 before
F0099 reflects the derived bitmap. The renderer now uses the fixed-point
source sampler and reflects the destination coordinate. A data-free
test covers asymmetric samples and clipped bounds. Native inscription
bitmaps retain their separate unscaled route.

## CSB audio profile identification (2026-12-17)

The ST_F20 aliases bind Atari ST GRAPHICS.DAT hashes. Preserve the Atari
PSG path for these profiles. ReDMCSB F20 denotes a separate FM Towns
executable and does not establish a Towns audio format for the Atari data.
A separately authenticated F20 media route remains open.

## CSB Atari floor ornament coordinates (2026-12-17)

DUNVIEW.C G0195 selects coordinate set 2 for the round pressure plate
and tiny pressure pad. The Atari renderer now follows that mapping.
A data-free test checks every ornament index and relative cell.

## CSB Atari door button scaling (2026-12-17)

DUNVIEW.C F0110 shrinks the 16×9 D1C button for the other three
lanes with F0129 and the G0198/G0199 palettes. The Atari renderer now
follows that sampling and transparency order. A data-free test covers
all four lanes. Matched original frames remain open.

## CSB FM Towns side bitmap orientation (2026-12-17)

DUNVIEW.C F0115:5466 flips the side bitmap when party direction minus
creature direction is one. The F31 renderer now follows that convention.
A data-free test covers both sides and all party directions. Per-slot
attack and front/attack flip state still require a separate handoff.

## CSB Atari animated doors and FM Towns creature aspects (2026-12-17)

DUNVIEW.C F0111 animates the complete Ra door panel using two random
bits before applying the destroyed mask and F0102 clipping. The Atari
renderer follows this order. A controlled test covers the random state
and pixel flips.

F31 F0115 now receives the active creature slot aspect through the
viewport placement and sprite handoff. The source plan selects attack
and flip bitmaps using those bits. Controlled tests cover the handoff
and bitmap selection. Matched original framebuffer comparisons remain
open.

F31 derived creature surfaces now use F0675 pixel dimensions and
F0129 fixed-point sample origins. The cold path installs the native
source before materializing the derived cache entry. A data-free
scaling test covers rounding and sample positions.

## CSB F31 viewport palette and attack targeting (2026-12-17)

F31 D1 creature pixels retain their source indices. DRAWVIEW.C F0695
updates the viewport RGB6 palette for slots 9 and 10 using the last
map-ordered replacement owners. A data-free test covers the palette
banks and light rows. Matched original-frame comparisons remain open.

CHAMPION.C F0286 uses Manhattan distance and F0229/F0228 to order
attack targets. The runtime now advances the shared random stream for
aligned target searches. Controlled tests cover the distance boundary
and random state.

F31 inventory uses the unchanged C08 palette and HUD pixels retain
the UI bank at every light level. The host achievement overlay also
uses that bank. F0255 preserves disconnected bones records for the
Atari ST 2.0 data aliases as specified by MEDIA346.

A local original-media probe decoded all 87 native creature bitmap records
from each F31 language edition and checked the D2/D3 sample coordinates
for bounds. This verifies source decoding and sampling bounds, with
interactive framebuffer parity still open.

## CSB door timeline and F31 animation (2026-12-17)

F0241 advances the original timer deadline once per step and twice
when the party or a creature obstructs a closing door. Saved timers
now retain their original deadline, including when dispatched late.
Saved door steps also request the native rattle, including the final step.
Controlled tests cover blocked, overdue, and audible events. The final two
24-bit timestamps remain outside the verified scheduling range.

F31 center doors now apply F0111's animated DoorSet 3 random flip
after selecting the panel. A data-free test checks the shared random
stream and composed pixels. Matched original framebuffer comparisons
remain open.

## CSB fake wall retry deadlines (2026-12-17)

F0242 checks the party coordinates even before a champion joins.
A blocked closing event retains its effect and advances its original
deadline by one tick. A controlled test covers an overdue toggle and
closes the wall after the party moves away.

F0244 now requeues the door command as C01 at the original deadline.
This preserves event ordering and F0238 merge behavior before F0241
animates the door. The tick test covers both dispatches.

## CSB F31 door ornament composition (2026-12-17)

F0109 composes the map-local door ornament into the native F31 panel.
F0111 flips that panel before applying the Thieves' Eye and destroyed-door
masks, then clips it. DUNVIEW.C G0196 and C696 determine the coordinate sets and
anchors. F0675 scaling and F0129 sampling use the F31 dimensions.

A targeted test covers map ordinals, the final G0196 entry, corner
anchors, transparency, scaling and the mask. Matched original gameplay
frames remain necessary for full visual parity.

## CSB corridor text messages (2026-12-17)

F0245 now publishes newly visible corridor text at the party square
through the same scrolling message rows as F0276. Repeated SET and
off-party events do not print. F0248 changes wall text visibility
without printing. Tick tests cover these routes and edition formatting.

## CSB melee random stream (2026-12-17)

F0230 and its combat helpers now consume the persisted G0349 stream
before F0209 schedules its follow-up timer. The bounded fallback remains
for profiles without a valid stream. Tick fixtures now derive expected
combat results from the source-ordered draws, including poison.

F31 D3R uses C696's native 44×38 panel and C3740..C3749 zones.
An active D3R test covers mask ordering and all opening states. Local
original-media probes decoded items 439–452 from both language editions
and checked 126 layer/scale combinations per edition without bounds errors.
These checks do not establish matched-frame visual parity.

## CSB wall gates and open-square movement (2026-12-17)

F0248 updates the gate mask even when an unused remote target lies outside
the map. F0249 moves the party from an opened pit or teleporter using its
coordinates before a champion joins. The tick test covers the empty-party
pit transition and the inactive gate.

## CSB corridor group generation (2026-12-17)

F0245 resolves the creature count and direction before F0185 checks
capacity or allocates a group. The bridge now preserves G0349 across
these draws and the health and cell calculations. It uses map difficulty
and the edition's active-group limit. F0185 writes health in descending
creature-index order. Tests cover exhausted slots, the active limit,
and the difficulty fallback.

F31 door buttons now use the native C1950..C1953 center anchors and
F0675 scaling for D3/D2. A targeted test covers all four anchors and
palette banks, including the active D3R door transaction.

## CSB object teleport audio (2026-12-17)

F0267 moves ordinary objects through audible teleporters without the
party/group buzz. A native square fixture covers the transition and sound
request count. The F0505 test also checks the complete directional G1028
volume grid against independently calculated source receipts.

F0185 requests BUZZ after successful group placement independently of
F0245's Audible request. Both requests respect the party-map restriction.
The tick test covers one and two requests for silent and audible sensors.

## CSB F31 food and water bar shadows (2026-12-17)

PANEL.C F0344 copies the proportional box and offsets only its X bounds.
The F31 HUD now uses that horizontal shadow geometry. A focused test
covers both bar positions, both edition offsets, empty bars and warning
colors. Full interactive frame comparison remains open.

## CSB chained object transit (2026-12-17)

F0267 resolves open pits and teleporters before the source and destination
F0276 notifications. Intermediate squares no longer trigger floor sensors.
ST 2.0/2.1 use the source's 999-step limit and later editions use 99.
Tests cover chained teleporters, pit and stair transit, edition limits,
initial stair cell rotation and a self-target that changes the object's cell.
Group transit requires separate verification.

## CSB group movement sound (2026-12-17)

F0267 requests audible teleporter buzzes on the destination map. F0252
and F0267 honor F0064's party-map restriction, and movement sound is
requested after resolving the destination for a surviving group.
Controlled tests cover chained teleporters and off-party-map retries.

Initial stair transit now resolves subsequent stairs, pits and teleporters
before notifying floor sensors. The source's bounded chain applies from
the first stair, with a regression for the intermediate teleporter sensor.

The public F0267 original-object move now resolves transit before either
sensor notification and restores the source link if final linking fails.
A focused fixture covers an intermediate one-shot sensor.

## CSB Atari entrance opening timing (2026-12-17)

ENTRANCE.C F0438 (MEDIA009/140) advances its door edges by four
pixels per vertical blank. The Atari entrance now follows the 32-step
handoff on the existing 20 ms VBlank clock. A targeted idle-tick test
covers ST 2.0 and 2.1. Exact moving-door pixels remain unverified.

The Atari keyboard mapping requires further source verification. The Macintosh
G20/G21 table does not establish the S20/S21 input mapping.

F31 entrance opening uses the Timer-A clock and the source’s 20-tick
delay and three-tick composite cadence. A focused idle test covers both
languages.

F31 status-hand frames now use C12 transparency as in F0291. A
synthetic test verifies opaque black and transparent C12 pixels. The
original-media handoff test includes a frame check, pending a media run.

F31 entrance C03 rattles follow the source’s 40-tick deadline at frame
boundaries. The handoff waits for the entrance PCM duration. A synthetic
fixture checks three rattles and the final wait. Other hardware channels
and overlapping long sounds remain unverified.

The D0 mixed-field pass now handles a left teleporter and right fluxcage
in F0125/F0126 order. A targeted rendering test checks both fields, pixel
output and random-state ordering. Matched original frames remain open.

CSB F0276 C009 version sensors now compare against the compiled edition
version. A movement fixture checks the boundary across editions. ReDMCSB
notes that original dungeons do not use this sensor.

The bounded D0 side-teleporter pass now composes an open ceiling pit on
the same side before the teleporter, matching F0125/F0126. Tests cover
both sides, graphics, geometry and RNG order. Other mixed effects and
matched original frames remain open.

F0377 front-wall clicks now pass the opposite party direction as the
F0275 wall face. Original Amiga and FM Towns prison data contain switches
on all four faces. A focused tick test covers each direction.

Atari ST 2.0/2.1 credits now use C005 and the G0019 palette, with
source-zone clicks, input dismissal and the 1800-VBlank timeout. The
original graphics table was checked locally. A synthetic presentation test
covers both editions. Fade transitions remain unverified.

The bounded D0 side-field pass also accepts an empty party teleporter,
so both side fields precede the party field. A rendering fixture checks
asset ordering and random-state consumption.

Atari ST entrance keyboard lists are NULL in F0441. Return and Space
no longer open the doors; the C200 mouse zone still does. A focused test
covers both editions and credits dismissal.

Atari F0439/F0097 now places the entrance viewport at screen (0,33),
using the VBlank destination from BASE.C. A raster fixture checks two
strides. Full original-frame comparison remains open.

F31 door-button clicks now use C1953 and the native graphic 453 bounds.
Both original language editions contain an 8x9 button. The geometry test
covers inclusive edges and rejects an invalid layout.

The bounded D1C teleporter pass now composes its open ceiling pit first.
A focused rendering test checks the overlap and random-state order.
Other mixed scenes and matched original frames remain open.

Atari F0438 now replays the native C535 rattle at steps 1, 4, through 31
with Timer-A period 145 and the loud amplitude table. A synthetic test
checks all 22 cues across both editions. Original sample identity was
checked locally.

The bounded D1 side-teleporter pass now draws the field after its objects
as in F0122/F0123. Tests cover both sides and overlap ordering. Other
mixed scenes remain open.

F31 F0377/F0664 now handles undecorated wall knocks and the held closed
imaginary wall pointer. Original F31 dungeons contain two such walls.
A public M11 pointer test and a geometry test cover the bounded route.
Decorated walls remain on the existing ornament path.

Atari F0442 credits and return now use F0436 eight-VBlank RGB3 fades.
The credits timeout starts after fade-in. Tests cover palette steps and
input transitions. The initial title-to-entrance fade remains open.

F31 F0115/F0377 floor pickup now expands the first small object zone,
merges pile bounds and checks cells in source order. Tests cover clipping
and overlapping cells. Other platform paths remain unchanged.

D2C ceiling pits now compose before the visible teleporter field in bounded
empty scenes. The regression test checks overlap and random-state advancement.
Complex scenes remain on the existing path.

D2 side ceiling pits also compose before the visible teleporter field in
bounded empty scenes. Tests cover both sides and random-state advancement.

Atari F0439 now fades the final title raster to black before drawing C004
and fading in the entrance. Tests cover both editions and input suppression
during the transition. Other title animation fades remain open.

D2 left and right teleporter fields now share the bounded composition pass
when only one side has a ceiling pit. Tests cover both pit positions and RNG.

Paired D2 fields now also support open ceiling pits on both sides. A
rendering test checks both overlaps and random-state advancement.

Atari ANIM opcode 8 now uses eight VBlanks and advances each RGB3
component toward the target. A synthetic decoder test covers every step.
The initial unknown hardware palette is represented as black.

D2 ceiling rendering now accepts open floor pits in the source corridor
branch. Tests cover side and center pit variants and flipped graphics.

D1 side ceiling rendering also accepts open floor pits in the source
branch. Pixel tests cover visible and invisible pits on both sides.

Atari credits now consume any keyboard key before menu key mapping,
as F0442 requires. Tests cover both editions and repeated keys.

F0190 group deaths now queue F0186/F0188 drop thuds one tick later as
in the original. A timeline regression covers both drop paths.

Atari ANIM reference 2 now selects the zero-initialized G3569 palette.
A decoder test distinguishes it from the unrelated archive item 2.

F0189 now releases creature HOLD sensors after unlinking a non-levitating
group. A C25 group-death fixture verifies the scheduled CLEAR event.

F31 open D3 side corridors now follow F0116/F0117 object cell order
and visibility. Tests cover reversed object lists on both sides.

Atari ANIM now completes an immediate expansion into the selected screen
before sampling its VBlank frame. A decoder fixture covers this boundary.

F0179 animated-armour attack sounds now use the edition-specific M563
index. A tick fixture checks the Atari sound selection.

Atari ANIM Setpalette now preserves the previous colors until the next
vertical blank. Tests cover palette changes from opcodes 7 and 14.
The [Atari Compendium Setpalette reference](https://aresluna.org/ui-style-guides/GEM%20and%20TOS/GEM%20User%20Interface%20Guidelines/340.html)
describes the deferred hardware transfer.

F31 D1L/R corridors now select and order the two source lane cells as
F0122/F0123 require. Tests cover reversed lists and off-lane objects.

Atari ANIM Setscreen now presents the physical page on the following VBL.
The original-media check distinguishes command and display times. The
[Atari TOS system variables reference](https://www.exxosforum.co.uk/atari/mirror/toshyp/003004.html)
describes the deferred physical-screen transfer.

F31 open D2 side corridors now follow F0119/F0120 cell order for all
four cells. Tests cover both sides with reversed object lists.

Atari PSG output now uses measured single-channel YM2149 levels before
mixing. The additive mixer and 20 Hz DC blocker are approximations of
the analog output. A focused SDL audio test checks the logarithmic level.
The [Hatari sound implementation](https://raw.githubusercontent.com/hatari/hatari/main/src/sound.c)
documents the measured levels and alternative mixer models.

Atari F0193 now selects the ready hand for every slot attempt, following
the zero-initialized S20/S21 source table. A seeded tick test covers theft
and leaves the neck slot intact.

F31 D3L2/R2 have no F0115 object or group positions in G2028/G2033.
The viewport skips those overlays while retaining the separate explosion
pass. Focused tests cover both outer positions.

F31 F0115 no longer draws a group on D0C, where G2033 is -1.
The independent object pass remains active. Tests cover both cases.

F31 F0230 melee hit checks now always include the dungeon palette index,
even for night-vision creatures. A seeded tick regression covers two
palette levels. Other edition rules remain separate.

D1 back-cell object piles now use native bitmap scale and shift set zero,
as F0115 requires. Tests cover both back cells and the adjusted marker.

F31's active M11 raster path now uses native D1 back-cell objects without
a palette change. The shared scale selector is covered for all four cells.

F0213 explosion and F0217 projectile impact sounds now honor F0064's
party-map restriction. Dedicated tests cover matching coordinates on
different maps and normal party-map playback.

Atari F0200 uses the fixed, minimum-one sight limit without MEDIA720's
distance-jitter draws. Seeded tests cover adjacent sight and invisibility
for the legacy variants.

C31 and C37 now draw F0228's direction before the source reaction, including
retargeting. Tests cover the random stream and group behavior. MEDIA015
Giggler theft also uses the zero-initialized slot table for F20E/J.

F0241 door and group impact sounds now respect the party map. Atari
ANIMATE.SCR opcode 3 preserves an already allocated slot. A synthetic
script verifies the slot rule. The original script reuses the same item.

F31 object blits clip to the C004 viewport while retaining the screen
stride. Party projectiles use the local aperture origin and preserve
surrounding HUD pixels. Subview tests cover clipping, flipping and C10.

Group state now retains PriorMap across deferred movement and state refresh.
A cadence test checks the previous square. CSB projectile plans use local
viewport coordinates for rasterization, with a test of the plan contract.

Restored C20 sounds now honor the party map. S20/S21 F0331 decays scent
on the party square as the source does; the F20 comparison remains active.
Focused tests cover both edition and map boundaries.

Creature and explosion sprite handoffs now convert screen-space placement
to the local F0128 aperture. Phase 3 tests cover D1/D3 group and explosion
coordinates. Full original-frame geometry remains unverified.

Group behavior synchronization now preserves the F0183 home square.
C31 and C5 tests cover attack entry and movement toward home.

Off-party groups entering the party map now clear and update their
creature aspects through F0183/F0179. Seeded transition tests cover the
initial aspect draws. Other activation paths remain open.

F31 inventory portraits now copy the live packed champion portrait,
including all-black portraits that the compatibility mirror marks invalid.
A focused HUD test covers black pixels, nibble order and hatching.
The original-media integration check is compiled and awaits a matching
local runtime build for execution.

F0195 map activation and F0185 creature generation now initialize aspects
through F0183/F0179 on the party map. Source-oracle tests check draw order
and the generated group's first aspect. Off-party groups remain inactive.

CSB creature drawing clips to the 224×136 viewport while retaining the page stride. F0262 teleporter rotations use active group directions on the party map. F31 inventory changes close the previous chest and expand the new action-hand container. Edge and tick regressions passed on the build host; the F31 chest transition was checked with isolated callbacks.

F31 inventory now draws its music control and English held-item description on the ordinary path, and suppresses the hand name during eye inspection. Readable D1C inscriptions are composed in the wall pass before foreground objects. Tests cover the C568 rectangle and wall callback ordering. Original C017 geometry was checked locally; the full M712 wall patch and pixel comparison remain open.

F31 now resolves parent-relative F0635 bitmap anchors and composes M712 before inscription glyphs or C026 portrait cells after the wall ornament. Original CDATA and CJDATA confirm C712/C735/C737 positions. English CREANAME scrolls use the source names. Atari Couatl idle flips and F0182/F0206/F0209 group reactions use their source-specific state and shared random stream. Focused source, raster and tick tests pass; matched original-frame comparison remains open.

F0209 attack entry now interleaves direction and timeline random draws per creature for C31, C37 and C33. F31 D3L2 door floors omit the M552 footprint pass while D3R2 retains M558. Tick and framebuffer regressions pass on the build host.

F0209 C33 flee and C0 wander now use source-owned behavior transitions and aspect deadlines. F31 D2 outer walls omit the front ornament pass. A35M entrance Ctrl+Q and native Atari/Amiga freeze pointer routes are handled at their source boundaries. Four integrated CTests pass on trv2. A short local original-media probe also checked all 24 C026 portrait cells against the decoded CDATA and CJDATA atlases.

F31 D0 wall teleporters now retain the field pass, and D3 side walls
select the opposite source bitmap before mirroring. F0209 C32 and C37
use the source visibility and direction ordering. Amiga Delete and Help
map to the native turn commands, and resting pointer input follows C146.
The player melee path evaluates F0311 before the F0231 hit gate and
applies map difficulty and edition-specific palette influence. Focused
source, raster and input regressions cover these paths. Matched original
gameplay captures remain necessary for full visual parity.

F31 center walls now use the source's opaque blit, including palette
index 10. The synthetic raster checks cover all three depths. Whether
the original wall bitmaps contain that index remains unverified.
ST21 F0201 checks current party smell before historical scent.

F0231 now persists F0308's Luck change after a missed player attack.
The seeded source test checks the target-direction draw, the miss tail,
and the updated champion statistic.

F0209 now turns ordinary groups after a blocked scent path and consumes
the source's secondary obstacle probe. The ST21 enclosed-group test
covers the direction and random stream. The archenemy double-step case
remains open.

Amiga and Atari inventory now hatch movement arrows in screen coordinates. D1 side
object ordering also follows F0122/F0123 for pits, teleporters, stairs and
open fakewalls. Focused raster tests cover both sides and native editions.

FM Towns floor and ceiling now follow the source’s odd-parity flipped
bitmap selection. D2/D3 side objects follow native cell order for pits, teleporters,
stairs and open fakewalls. Atari C015 messages are repainted with native
cell spacing, row expiry and C02 word wrapping.

F31 wall materials now follow the flipped source cache on odd parity.
Opening a pit or teleporter under the party processes floor sensors and
records scent after the destination chain. Timer and DSA text now updates
the C015 rows transactionally. DSA substitutions and asynchronous text
queue timing remain open.

Party arrivals now drop and remove resident groups before processing the
destination sensors, and map handoffs discard queued input using the edition's
F0357 policy. F0044 expires each C015 row independently. DSA text clears precede
publication of queued text, Atari text accepts source line feeds, and CHAR NAME
resolves verified party and wing identities. F31 uses the live acting champion
for the status-hand frame. The F31 pixel regression requires matching original
media and still needs an original-frame comparison.
F31 inventory entry also hatches the movement controls. A synthetic raster
check covers both language layouts and the ordinary gameplay state.
Same-map teleporters preserve active groups. Cross-map handoff removes the
destination group before reinitializing surviving groups. For opened-square
timeline events, the map handoff waits until the expired-event queue drains.
The focused tick test covers group initialization, random draws and event
ordering. Direct DSA map transitions remain outside this correction.
F0003 also refreshes the dungeon palette for the destination map's light
level. The stair and teleporter tick fixtures cover this handoff.
F31 formation icons now use the native invisibility count when rendering
C028. A synthetic raster check passed. The original-media pixel test remains
unverified on the build host.

Leaving stairs for an ordinary square now passes the source sentinel used by
F0366, so the stair square's floor sensors are not activated as a departure.
The tick fixture covers stair and ordinary departures. Invalid DSA TEXT@
references preserve the existing slot, with a focused handoff regression test.

CSBWin SAY now starts at the first thing, including DB2, and skips empty
or invalid locations without aborting the action. The F31 inventory keeps
the C017 border around occupied non-acting slots. A synthetic raster test
passed and original C017 borders were checked locally. The media-dependent
integration test still requires a matching local build and original data.

DSA TELEPORTPARTY applies LOCATIONREL rotation relative to the current
facing and retains active groups on same-map moves. The receipt validates
the resulting direction. Full DSA MoveObject sensor and transit effects
remain open.

F31 group pursuit now checks historical party scent after the current-party
route, as in GROUP.C F0201. Seeded tick tests cover the source branch.
D0 side ceiling pits follow F0125/F0126 routing for stairs and doors.
The full viewport phase-three test passed 4,292 checks on trv2 with
current CSB and DM1 viewport sources.

DSA TELEPORTPARTY now processes floor sensors for same-map corridor
moves without a resident group, including source and destination HOLD
sensors and their audio. Transit and cross-map DSA moves remain open.
Atari door buttons update C05 only at D1C. The F0110 plan and raster
tests cover all four projection lanes.

F31 D2C front stairs reach the F0112 ceiling pass, while side stairs
and front doors bypass it. The public viewport test covers all directions.
The updated phase-three suite passed 4,308 checks on trv2.

The F31 D2C ceiling pass also precedes verified foreground objects on
an otherwise clear corridor. The public raster test checks the overlap.
The phase-three suite passed 4,312 checks on trv2.

Same-map DSA corridor teleports also remove destination groups without
possessions or saved timer heaps before processing arrival sensors.
A focused DSA test covers the group and active-state removal. Groups with
possessions, saved timers, and transit destinations remain open.

Cross-map corridor teleports now process the source floor sensor before
the map handoff. Destination-side processing remains open. Atari inventory
controls use the literal G0449 screen boxes and reject PC34 fallback hits.
The geometry test covers each boundary and the intervening gaps.

F31 D2C centered explosions now use the native attack-derived even
scale and bitmap dimensions. The viewport regression suite covers the
scale bounds and source-zone anchoring. Pixel parity remains unverified.

Restored TT_12 clears the live damage display receipt when its timer
identity matches. DSA group removal supports bounded C001/C002/C007
sensors after fixed drops. F31 D2C explosion sampling uses the native
six-bit half-ratio accumulator. Synthetic tests pass on trv2. Original
frame comparison and additional group layouts remain open.

Restored shield timers now mark the source-owned portrait status flags
after successful identity checks. Stale timers preserve the flags.
The timer bridge regression passes on trv2.

F31 D2C now applies the source flip after scaling and advances both
source random draws. DSA sensor handling also covers centered groups
without drops. Focused synthetic tests pass on trv2. Packed-zone
clipping and original frames remain unverified.

Restored TT_11 marks the living champion action status. Bounded DSA
party/object sensors distinguish arrival from object removal. F31 D2C
selects native M614 graphic indices and smoke validation. Focused tests
pass on trv2. Original-frame comparison remains open.

DSA C003 sensors now check party arrival direction and preserve HOLD
clearing on a mismatch. Sixteen source-focused cases pass on trv2.

DSA C008 now checks live champion slots and the leader hand after
group removal. F0261 stops draining expired events immediately on
victory. Focused source tests pass on trv2. Original FM Towns graphics
M348, M349 and M350 decode in both languages. Original frame parity
remains unverified.

C009 checks the source version after group removal. Victory exits
before normal frame processing. F31 D1C uses native explosion graphics,
scaling and flipping. Focused tests pass on trv2. Original frames
remain unverified.

F31 D1L/D1R explosions use the native graphic and scale route.
DSA C001/C002/C007 also handle carried drops from centered groups.
Focused tests pass on trv2. Original frames remain unverified.

F31 D2C/D2L/D2R explosions now select the correct native source rows.
Carried-group sensors and the C13 rebirth sound use the source handoffs.
The sensor tests share a fixture setup. Focused tests pass on trv2.

## Atari HUD bar composition memory

The native F0287 bar painter validates all active champion values before
writing pixels. It retains only the calculated heights and avoids a
64,000-byte temporary framebuffer. Invalid later values leave the entire
destination unchanged. A trv2 differential check compared 600 synthetic
frames against the previous painter, including failure cases. The focused
bar test also passed. This does not establish original-frame parity.

## CSB foreground ceilings and F31J text baselines

ReDMCSB DUNVIEW.C F0122–F0127 orders foreground ceiling pits after
their respective floor passes. The CSB renderer now uses square callbacks
for D0/D1. The focused viewport regression passed 6,302 checks, including
an overlapping floor and ceiling fixture that failed before the change.
D2 ceiling and dynamic Thing ordering still need a separate comparison.

TEXT.C F0046 and TEXT2.C F0644 place the F31J ASCII cell one pixel
lower than the previous direct and scrolling message-area model.
The focused test failed six checks before the correction and passed on
trv2 afterward. Japanese glyph placement is unchanged. Matching original
frames remain necessary for full raster verification.

## CSB bounded D2 composition and HUD values

ReDMCSB DUNVIEW.C F0119–F0121 places D2 Things and ceiling pits before
nearer squares. Ordinary bounded scenes now follow that order. The focused
viewport test passed 6,305 checks on trv2, including an overlap regression
that failed on the previous implementation. Special fields, stairs, doors,
custom backgrounds and active effects retain the earlier path.

CHAMDRAW.C F0287 treats nonpositive current values as empty bars. The
Atari HUD now preserves signed values, with focused red/green coverage for
health, stamina and mana. TEXT.C F0818 also selects Japanese for a leading
escape byte, which the ANK-only formatter now rejects. Its extracted
function regression passed on trv2. Integrated original-frame coverage
remains open for these paths.

## CSB viewport plan reuse and Atari panel layering

A per-frame bounded Thing plan avoids repeated dungeon traversal during
F0115 composition. A differential probe compared 856 frames byte for byte
and reduced collections from 976 to 814. D2 ceilings now retain square
order even without visible Things. Two focused overlap regressions passed
after failing on the previous path. Special-effect scenes retain the
existing fallback pending further source comparison.

F0952 skips both escape and vertical-bar controls when rendering Japanese
fragments. Atari F0292 draws the F0290 statistics before the F0345 food
panel. A focused composition probe passed after the previous order failed.
The new original-media integration assertion still requires a full linked
M11 test run.

## CSB D2 field and D1 side-door ceiling checks

The focused viewport regression also checks that a D2 teleporter field
precedes nearer D1 composition and advances the field random state once.
F0124 returns for a side door before F0112, so the D1C side-door path
no longer draws a ceiling pit. The source-shaped tests passed 6,315 checks
on trv2. Matching original-frame comparisons remain open.

## CSB stair ceilings and Amiga sound priority

F0122/F0123 and F0119/F0120 permit both stair orientations to reach
F0112 in side squares. Focused viewport checks passed 6,319 assertions on
trv2 after reproducing the missing ceiling cases.

ReDMCSB SOUND.C F0064 compares F0502 volume classes before priority
even when the stereo channel pairs differ. The focused Amiga arbitration
test passed 14 checks on trv2 after one baseline failure. Audio hardware
output remains unverified.

## CSB Japanese text and ceiling follow-up

F31J F0805 preserves the source font controls across wrapped creature names.
F31J message baselines follow F0046/F0644 for ASCII and Japanese fragments.
Focused source regressions passed on trv2. The Japanese raster remains
unverified.

Ceiling passes now reject a requested view that differs from the runtime
party coordinates. The focused viewport regression passed 6,320 checks.
This covers coordinate mismatch handling, not complete original-frame parity.

A standalone FM Towns Switch decoder check composed both original English
and Japanese pages from the private archive in memory. The Japanese and
English page hashes were 70daab12 and f3a926e8 respectively. This checks
resource decoding and composition only, without an original-frame comparison.

## CSB native entrance and HUD

F31 and Amiga food and water bar shadows use the source's two-pixel
offset on both axes. The focused inscription test passed on trv2.
An additional Amiga audio audit confirmed the previously corrected
F0502 volume-class tie behavior. Full visual and audio hardware
comparisons remain open.

## CSB FM Towns entrance source offsets

F31E/J opening doors now use the F0438 source offsets. A focused startup
API regression passed on trv2. F20E/J are DM1 FM Towns executables and
do not establish a CSB Atari variant. The earlier F20J-only level-message
branch and its synthetic test were removed. Full original-frame timing
comparison remains open.

## CSB Amiga stair graphics

Amiga now binds its native M645 stair family and C696 positions. D0C
uses C06/C13 frames instead of the D1L frames. The focused linked
production probe passed on trv2 after reproducing 16 failures. Original
Amiga GRAPHICS.DAT positions were checked for all four wall sets.
Full interactive visual comparison remains open.

## CSB English statistics spacing

The FM Towns and Amiga F0351 paths preserve the 11-character rank
field from CEDTDATA.C before the separator and skill name. The focused
champion-panel test passed on trv2 after reproducing the spacing failure.
Original raster comparison remains open.

The live M11 F31 entrance renderer now obtains its plan through the
edition-aware host receipt, including the strip redraw after the viewport.
A private original-media pixel assertion was added. The startup API tests
and M11 syntax checks passed on trv2. The full original-media integration
test remains unrun because a clean linked build needs more disk space.

## CSB F31 final entrance frame and Atari movement input

F31 retains the final unobstructed C004/C432 page for the source's
three Timer-A ticks before handoff. Focused timing checks passed on
trv2. The original-media frame assertion is present but has not been
run in a clean linked build.

Atari S20/S21 movement clicks use the inclusive G0448 rectangles and
no longer fall through to generic movement when inventory owns input.
A targeted M11 probe passed for both variants using current M11 and
older libraries with unrelated stop stubs. A clean full-runtime test
remains necessary.

## CSB F31J Utility chooser presentation

The chooser uses the mixed-width strings from ReDMCSB CEDTDATA.C and
native ANK/SJIS widths on the 640x400 surface. Button hit regions follow
G2260. The Japanese source selection does not open a save medium. See
the Shift-JIS mapping section below for original-ROM comparison.

## CSB FM Towns Shift-JIS glyph mapping

The second half of a Shift-JIS row now maps 0x9f to the first JIS column.
A focused original-ROM probe matched all four F31J C06 title and label
regions against the Tsugaru capture after this correction. The shim test
covers original ROM glyphs and synthetic boundary cases. The full linked
M11 original-media integration test remains unrun.

## CSB Atari ST gameplay VBlank

The ST20/ST21 gameplay wait uses the source's eleven PAL VBlanks at
normal speed. Palette interrupts now advance from elapsed host time
independently of game-loop waits. Focused cadence and interrupt tests
passed on trv2. Full host-runtime timing and physical display behavior
remain to be verified.


## CSB Atari ST dungeon palette banks

The gameplay display retains the initial palette for the top and bottom
bands and uses the selected light palette for the middle band, following
BASE.C Timer B. Inventory and dialogs use the unswitched palette.
Focused pixel tests and M11 syntax checks passed on trv2. Matching
original captures and full host-runtime verification remain open.

## CSB Amiga stereo sample timing

Stereo resampling and buffer sizing retain the Paula clock ratio rather
than rounding the source rate first. Focused tests checked each output
sample for four periods and rejected short buffers. The existing
3,579,545 Hz clock assumption remains. Physical playback was not checked.

## CSB F31J held-object name geometry

The held-name clear rectangle is read from the native C696 layout.
F0635/F0644 clipping gives the Japanese glyph its source baseline.
A focused original-media geometry probe and unit tests passed. The full
M11 original-media integration test remains unrun.


## CSB FM Towns switch and inventory text

SWITCHTW retains the previous page during the sixty-VBlank language wait.
A focused original-media probe covered the wait and both language pages.
F31J inventory ASCII uses the source Y-minus-four baseline. F31E/J armour
uses the DEFS.H broken bit. Focused red/green tests passed. Full linked
FM Towns original-media integration remains open.


## CSB Amiga original-media handoff verification

A consistent target-limited M11 build on trv2 passed the focused handoff
suite for A31M and A33 (434 checks each), A35M (402), and A35E (283).
A31E passed 164 checks using verified graphics from a modified disk.
These totals exclude reported skips. The suite required the configured
Swedish catalog path. The earlier mixed-library run is not evidence.

The F0115 test now uses screen coordinates once. C005 checks the
source fade before accepting further input. C017 is checked outside
independently resolved native panel, slot and text rectangles, with
separate overlay checks. Inventory checks run after recruitment, as F0355
requires a living champion. C545 verifies the no-op for an already active
food panel and checks a transition from a native scroll when available.
These checks do not establish complete visual parity.


## CSB Atari ST startup fade test boundaries

The original-media harness checks the title fade-out, the handoff at
eight VBlanks, and the entrance fade-in before sending input. The
consistent trv2 test reached 21,557 passes with 12 failures and one
skip after this correction. The remaining F0438 and HUD/rest checks
are still under investigation.

## CSB Atari ST native HUD and door assertions

The consistent trv2 original-media handoff run passed 21,570 checks with
one skip. The assertions now account for the source door pre-shift, HUD
palette bank, Atari rank color and rest-screen overlays. The rest check
separately verifies the retained viewport cache and WAKE UP glyphs. The
source food-panel no-op and scroll-to-food transition are distinguished.

The Atari statistics renderer now uses the shared source rank formatter,
including the padded rank field. The formatter test covers all 60 rank and
skill combinations. Full interactive visual parity remains unverified.

## CSB FM Towns rest and source text spacing

F31E/J now clear the viewport during rest and draw the native centered
WAKE UP or Japanese label. Disabled menus use the native hatch regions.
The Japanese raster test reads a configured ROM or uses a deterministic
test font. The targeted F0379 test passed in both languages on trv2.

CSB Latin message rows now use the source six-pixel character stride.
An incremental linked test passed the stride check. A/B comparisons
found no new failure lines in the older F31 and message test baselines.
The full F31 handoff suite remains non-green.

The A35M automatic language marker behavior is documented in
[CSB Amiga startup language](docs/csb/csb_amiga_startup_language.md).

## CSB FM Towns CDDA and Atari portrait ownership

Loose FM Towns CDDA playback reads only the selected source track.
The file-range test covers bounded and final tracks and rejects invalid
ranges. The original CUE/BIN passed live CDDA handoff checks for F31E/J.
The first and final tracks also matched their original file boundaries.

Atari inventory portraits now come from the live champion bitmap, including
zero pixels. Original-media A/B testing removed two portrait failures and
added no new failure lines. Four unrelated HUD and palette failures remain
in the focused baseline.

## CSB Amiga status borders and startup language

The Amiga inventory now updates its mouth and eye borders from the live
champion state. The A33 original-media test changed from 297 passes and
three failures to 298 passes and two pre-existing failures. Five checks
were skipped in both runs.

A35M remembers the chosen language in Firestaff's local settings. Holding
Alt opens the source selector again. The original-media A35M handoff
passed 410 checks with five skips. Original disk markers are never written.

The focused F31 palette and inventory hatch assertions follow the source
creature replacements and screen-anchored hatch. Both languages passed
these checks with matching M11 and test headers. Other libraries in that
focused run were older, so the complete F31 suite remains unverified.

## CSB Amiga rollback and consistent FM Towns verification

The A33 rollback test now obtains a private graphics copy from the
loose source when no in-memory archive copy exists. With the Swedish
catalog configured, A33 passed 435 checks with two skips. The earlier
DB2 failure was caused by the missing catalog override.

A consistent trv2 M11 build of the CSB changes confirmed the F31E/J
CDDA, palette and inventory checks against original CUE/BIN media.
Compared with the preceding build, the handoff failures fell from
37 to 33 for English and 17 to 13 for Japanese, with no new failure
lines. Full F31 handoff parity remains open.

## CSB FM Towns held-object label and inventory timing

The F31 HUD now renders the leader's held-object label from native CSB
state before returning from the FM Towns drawing path. The source font
is used for Japanese glyphs. The focused F0034 checks passed for F31E/J
with original ISO media. The ISO-only handoff baseline retains the
expected missing-CDDA failure.

Inventory previews preserve the live source random seed, matching the
source game loop's pause of dungeon processing while the inventory is
open. The F0029 checks passed for both languages with original CUE/BIN
media. Full source-tick ownership during repeated host paints remains
under review.

## CSB Atari skill ranks and portrait verification

Atari skill rows now use the unpadded PANEL.C rank strings. The native
S20/S21 portrait blit is opaque, and the focused test now compares both
portrait states directly instead of requiring a hatch from the MEDIA720
path. The original STX/MINI test passed 21,571 checks with one skip.

## CSB FM Towns source-frame ownership

The F31 viewport now retains the completed source frame and its fountain
and floor-input receipts. Host repaints no longer consume source RNG or
staged runtime handoffs. The initial handoff preview restores the boot
state before publishing its provisional page. The next source frame
replaces that preview.

The focused original F31E/J ISO handoff checks introduced no new failures
against the preceding baseline. CDDA requires the original BIN alongside
the ISO. Full interactive parity remains unverified.

## CSB Amiga English skill ranks

The Amiga English statistics panel now uses the unpadded C700 rank
strings and the source separator. The original A31E font test failed
before the correction and passed all 165 checks afterward.

## CSB FM Towns Japanese message expiry

F31J now expires native C015 message rows on the source tick, even
without a host repaint. The focused runtime test covers the exact
expiry boundary, a paused clock and a subsequent clock restore.
Original F31E/J ISO handoff checks retained their previous failure
lists without new failures.

## CSB FM Towns Japanese direct text baseline

F31J direct ASCII message glyphs now use the F0046/F0053 baseline.
The focused glyph test passed after five assertions failed on the
previous placement. The original F31J ISO handoff retained the same
nine pre-existing failures with no new failure lines.

## CSB native message row expiry

The shared CSB C015 receipt now clears each expired row on the source
tick, following TEXT.C F0044. A cleared row cannot reappear after a
clock restore. Focused runtime tests cover Atari, Amiga and FM Towns
English variants, including paused ticks and independent row deadlines.

## CSB Amiga scroll text baseline

The active scroll panel now places text at the PANEL.C F0341 baseline
and TEXT2.C F0644 glyph origin. Six focused raster assertions changed
from failing to passing. The other 15 inventory fixture failures were
unchanged. A matching original scroll capture remains unavailable.

## CSB FM Towns entrance layout

The entrance now composes the native C432 viewport on the closed page
and beneath the moving doors. C427/C430/C431 origins come from the
original layout, including the English and Japanese vertical offsets.
The layout test passed against both original graphics files. The
F31E/J ISO handoff introduced no new failures, and the A31E smoke test
passed. Matching emulator captures remain necessary for full pixel parity.

## CSB FM Towns startup floor ownership

The F0797 entrance now uses the initial floor and ceiling set alongside
its startup wall set. A focused original-media test varies the preloaded
campaign set and checks that the unobstructed entrance remains unchanged.
The F31E/J ISO handoff introduces no new failures against the prior baseline.
The test establishes isolation from host campaign state, not a matching
emulator capture of every entrance pixel.

## CSB Amiga entrance background parity

F0797 now uses the native Amiga floor and ceiling flip rule without a live
campaign runtime. The original A33 and A31E handoff tests changed from one
failure each to zero failures. The source reference selects the Amiga rule
independently of the startup flag. Full matching capture comparison remains open.

## CSB Atari entrance opening geometry

F0438 now uses the native opening-door boxes after the first step, while
retaining the separate closed-door boxes for the initial page. The original
STX/MINI test changed from four first-frame crop failures to zero. Two
unused CSB inventory text helpers were removed after confirming that the
active presentation routes already use their own implementations.

## CSB FM Towns entrance keyboard exit

F31E and F31J now accept the source C216 Control-Q shortcut at the idle
entrance. Repeated keys and modal credits or opening animations do not
trigger it. The focused input test and M11/main-loop objects compiled on trv2.
The separate mouse exit path remains to be verified.

## CSB temporary media scan ownership

Temporary CSB probes and startup receipts now release their scanned native
media after copying the metadata. Receipt creation rejects paths and hashes
that cannot fit without truncation. The boundary test fails on the previous
implementation and passes with the fix. Original-media checks remain separate.

## CSB native entrance input and sound

The F31 entrance reads the English or Japanese C696 bounds for Enter and
Quit. The focused original-layout probe passes nine checks per language.
The Amiga door rattle repeats at source steps 1, 21, 41 and 61. The timing
test fails on the prior implementation and passes with the correction.
Full interactive entrance verification remains open.

## CSB FM Towns entrance presentation

The native entrance command now passes through the boot runtime bridge so
that opening and handoff receive the staged source plan. The last F0438
composite enters the F0710 sound wait without an additional three-tick delay.
F0442 credits use the original C005 image and C27 palette, with native click
bounds and a 1,800-tick timeout. Original English and Japanese media checks
cover the credits page and palette. Interactive timing still needs comparison
with original hardware.

## CSB FM Towns sector extraction

Memory-backed CD extraction now identifies raw and cooked images from the
volume descriptor, matching the directory parser. A synthetic two-sector
fixture reproduces the previous cooked-image failure and passes for both
formats after the correction.

## CSB FM Towns verification fixtures

The F31 credits accept unmapped key events before normal menu translation.
The focused input test reproduces the previous missing-key behavior. The
original English and Japanese MINI tests now compare pile sprites in the
source's per-cell order and invalidate cached previews after fixture-only
raw-data changes. Both original-media runs report zero failures.

## CSB Amiga entrance keyboard

The source entrance accepts the unqualified Return key. Repeated key events,
keypad Enter and Control-Return no longer start the Amiga entrance. Credits
still accept a fresh key. The focused input tests pass. The original FM Towns
startup/CDDA checks pass in English and Japanese on trv2.

## CSB F31 utility source palette

The English and Japanese F31 editors now share the G2274 swatch mapping.
ReDMCSB CEDT006.C F7036, F7044 and F7046 use the selected palette entry
for the swatch border, pixel painting and flood fill. Full English redraws
also restore swatch zero when another color is selected. The focused palette
test and original MINI.DAT raster/input fixture cover these paths.

## CSB FM Towns English file picker (2026-12-19)

The English file picker restores its native frame and centered two-line
title. A source-font raster probe failed before the change and passed
afterward. The original-media F31E run reached the new title assertion
without failure. The wider F31E/F31J handoffs still report 13 and 3 failures
respectively, including CDDA without CUE/IMG media. Full interactive parity
remains unverified.

## Native CSB startup and presentation, 2026-12-19

- Corrected the Amiga C007 viewport origin to `(0,33)` using four original
  editions. A31M and A33M handoffs passed 444 checks each, and the A35 original
  smoke passed 409 handoff checks.
- Corrected Amiga title timing and startup mouse ownership, Atari frozen-page
  composition and source-driven startup smoke inputs, and F31 utility display
  and text-session ownership. Original FM Towns English and Japanese CLI smoke
  tests passed. Full visual and runtime parity remains open.
- Restore the Amiga C015 message area on live frames. The original-font
  pixel probe matched all 64,000 pixels and the linked A33 handoff passed.

## CSB Amiga entrance keyboard ownership (2026-12-19)

ReDMCSB `COMMAND.C` G2195 binds entrance C200 to main Return on
A31/A35. The host now suppresses Space and keypad Enter before they
enter the host input mapping. Fresh keys still dismiss the credits page.
The focused keyboard test covers all four Amiga variants and repeat events.

## CSB FM Towns English frozen message (2026-12-19)

ReDMCSB `COMMAND.C` F0380 and `TEXT.C` F0649/F0645 center the
65-by-5 measurement in C006. The renderer now passes the resulting
bottom coordinate to the six-row text raster. The pixel oracle has been
updated. The focused CSB startup and presentation selection passed 19 tests
on trv2. The F31 target linked successfully there, but its original-media
pixel check was skipped because matching media was unavailable.

## CSB native statistics rank spacing (2026-12-19)

The Atari and FM Towns game programs store NUL-terminated rank names,
whereas the FM Towns utility programs store padded fields. Game statistics
now use the source's single separator. The formatter test covers all rank
and skill combinations, checked against the original FM Towns executables.

## CSB native candidate panel mouse ownership (2026-12-19)

ReDMCSB `COMMAND.C` F0359/G0457 admits the primary button for
C160–C162. The Amiga and Atari candidate panel now consumes secondary
clicks without forwarding them to the shared input route. The source
geometry was checked against the A33 layout and Atari table. Original-media
handoff assertions cover the secondary-click case and still need execution
with matching media.

## CSB Atari viewport palette table (2026-12-19)

The Atari C232 palette begins at byte 1278. The previous offset skipped
the first color and crossed into the next table at each row boundary. All
96 words from original GRAPHICS.DAT match ReDMCSB `DATA.C` G0021 after
the correction. A scripted viewport capture no longer contains the 8,906
pixels of the erroneous blue color. A matched Hatari gameplay frame was
unavailable, so this does not establish full pixel parity.

## CSB Amiga champion status subzones (2026-12-19)

ReDMCSB `CLIKCHAM.C` F0367 and `COMMAND.C` G0455 distinguish
the name row, hand boxes and gaps within a status tile. The Amiga
route now uses those bounds, retaining the selected-inventory exception.
The updated handoff target linked on trv2. Its original-media assertions
remain unexecuted there because the matching media was unavailable.

## CSB FM Towns palette ownership and inventory input (2026-12-19)

ReDMCSB `DRAWVIEW.C` F0694 writes palette entries by index. LIGHT3
repeats index 0x18 and leaves 0x17 unchanged. CSB now retains the
dungeon registers per session and updates them at source-frame and
inventory transitions, independently of host presentation. The focused
transition test covers separate sessions and skipped presentations.

`PANEL.C` also switches the secondary input table while inventory is
open. F31 movement controls no longer receive clicks through that panel.
The original-media handoff assertion is present but still requires a
matching-media run.

## CSB FM Towns palette replacements and secondary clicks (2026-12-19)

The native F0093 replacements for palette registers 9 and 10 now apply
when F0097 selects the source palette. C0 selects the unmodified C08 row
and C2 leaves the registers unchanged. The focused transition test covers
these paths.

The F31 top-row pointer route leaves secondary clicks outside the
G0447 status boxes to G0448/G0449. Original-media handoff tests cover
opening and closing inventory from the formation-icon area.

## CSB Atari inventory ownership (2026-12-19)

ReDMCSB S20/S21 G0447 and G0448 have no secondary-button entries.
Movement-mode right-clicks are ignored, while G0449 C011 closes an open
inventory anywhere on the screen. The Amiga and FM Towns routes retain
their source-defined per-champion right-button entries. The original-media
handoff test covers status, icon-grid and viewport clicks.

## CSB FM Towns animation music setting (2026-12-19)

ReDMCSB MUSIC.C F0719 gates CD playback on the pending music setting.
Animation track requests now respect the active music setting, including
requests in the original STORY and ENDING animations. The source loop
applies a pending music-off setting through F0743, so two toggles before
the next update do not pause the device. The original ANM parser test
passed 1,773 checks. The integrated M11 handoff still needs a matching-media run.

## CSB Amiga inventory pointer bounds (2026-12-19)

For CSB A31/A33/A35, G0448 C083 and G0449 C011 use C002_SCREEN.
Unclaimed primary status boxes now pass secondary clicks to the shared
leader-inventory or close route, including the top-row seams. The
original-media handoff test covers opening and closing from a seam.

## CSB Amiga edition-specific viewport palette (2026-12-19)

ReDMCSB DUNVIEW.C G0219 selects no replacement for creature type 14
on A33M/A35E/A35M. A31 and F31 retain the original selector. The A33M
distinction is bound to the verified KAOS program because it shares
the A31M graphics family. If that program cannot be verified, the
A31M-compatible selector remains in use.

Focused tests cover all 27 selectors at both depths and the order in
which map entries retain palette ownership. The integrated boot and
presentation paths require a consistent rebuild after the profile change.

## CSB Atari stair ceiling order (2026-12-19)

ReDMCSB DUNVIEW.C F0119–F0127 reach F0112 on different stair
branches. Atari now follows those branches and draws the ceiling pass
after the stair and floor ornament where the source does so.
Eighty directional cases passed in the focused source test. Matched
original-frame pixel verification remains open.

## CSB FM Towns switch menu composition (2026-12-19)

SWITCH.C F2279 registers button bounds. F2280 draws the selected button
after a hit. The switch page now starts with the original page bitmap and
draws only the selected language button during its 60-VBlank wait.
A directed resource probe matched the changed pixels to the selected
button bounds. Full interactive verification remains open.

## CSB Atari near stairs and FM Towns rest ownership (2026-12-19)

Atari D0L/D0R use the source C18 stair drawing paths and the respective
ceiling-pit passes. The focused layout test passed on trv2. F31 closes the
active inventory before entering rest. The isolated English and Japanese original-media handoffs retain 17 and 5
failures versus 18 and 6 on the production baseline. Full interactive parity
remains unverified.

## CSB Amiga C015 raster and PAL scroll, 2026-12-19

Implemented the source-owned message raster, staged row, expiry and PAL
clock integration. Data-free tests and original-media handoffs pass for
A31E, A31M, A33M, A35E and A35M. Timing of intermediate frames during
multiple synchronous waits remains open in `TODO-csb.md`.

## CSB Atari C015 source raster, 2026-12-19

Implemented native Atari message raster, staged rows, source VBlank scrolling
and expiration. Bound the original M653 font and added data-free tests.
Corrected Atari handoff test coordinates to the native viewport origin.

## CSB Amiga message follow-up, 2026-12-19

Corrected direct text handling so it leaves the staged row untouched. Matched the source unsigned expiration comparison at the clock boundary.

## CSB F31 dead status artwork, 2026-12-19

Preserved C008 pixels outside the dead champion name. Original F31E/J media tests cover the short-name case and living status clear.

## CSB FM Towns switch selection, 2026-12-19

F2280 now draws all selected buttons before the action. The original SWITCHTW resource test checks each button in both languages and preserves pixels outside its bounds. No extra delay is introduced for exit actions.

## CSB Atari CLI input coordinates, 2026-12-19

Corrected the campaign test's action-icon and action-row clicks to the
source 320x200 layout scaled to its 960x600 window. The original archive
route then passed its damage receipt and movement checks.

## Atari C015 direct output and expiry, 2026-12-19

ReDMCSB TEXT.C F0046 sets the scroll-pending flag after direct output
when the line counter is -1. F0044 clears Atari rows immediately even
during a scroll. Focused tests cover the subsequent VBlank injection and
the distinction from Amiga's wait.

## Amiga direct text and original font, 2026-12-19

TEXT.C F0046 also sets G0355 after direct output when the scroll counter
is -1. The next VBlank consumes the pending staging row. The focused test
covers consecutive fragments and can check all 95 printable glyphs against
an original A33 Graphics.DAT with FIRESTAFF_CSB_AMIGA_GRAPHICS.

## F31J message expiration sentinel, 2026-12-19

The message model preserves the inactive -1 expiration sentinel at game-time
wraparound. A focused test checks that the row remains visible.

F31J printing and presentation now preserve the bitmap until the game loop
explicitly invokes F0044. The focused test covers the intervening frame.

## FM Towns closed caster panel, 2026-12-19

F31 clears the full C013 zone when no caster is selected. Original CDATA
and CJDATA C696 records give a 87x33 region at (233,42) or (233,50).
The framebuffer handoff test checks all rows of the cleared region.

F31 D2 door ornaments now use ReDMCSB G0201 color mapping. The focused
regression checks all 16 source colors and transparency.

## Wall-ornament face routing, 2026-12-19

The shared viewport now resolves source global ornament IDs before selecting
G0194 coordinates and G0192 alcove types. Native geometry owns its coordinate
sets, including set 8. An authoritative face result no longer falls back to
a square-wide ornament for empty or readable faces. The phase-3 framebuffer
test covers these cases and the legacy ordinal contract.

F31 D3L/R wall panels now resolve C705/C706 through the native F0635
layout. The focused test covers the two graphic/zone pairs and rejects
swapped pairs. The real-media handoff test also records all 31 door offsets.
The latter requires original FM Towns media.

The shared wall-ornament renderer now selects the front bitmap for both D1
side walls and flips the right-side view, matching ReDMCSB F0107. The
source-table test covers all global ornament IDs and view indices.

## Amiga A33/A35 replacement palette, 2026-12-19

The live F0093 owner builder selects the A33/A35 G0219 table for the
corresponding variants. Type 14 no longer overrides an earlier owner of
color 10. PC and A31 retain their source tables. Focused profile tests pass.

## F31 ceiling order and Atari animation blits, 2026-12-19

F31 ceiling pits now follow square order even when the separate thing pass
cannot be inlined. The viewport test checks overlapping distant and near
layers. Atari ANIM.C opcode 6 now uses the destination box and source origin
in source order. The animation test also supports original IMG1 media.

## Atari intro decoder comparison, 2026-12-19

An independent local ReDMCSB-based interpreter matched the complete indexed
320x200 raster and all 16 palette entries for VBLs 9 through 2642 of the
original ANIMATE.SCR/DAT after the blit fix. All 17 original images also
matched independent IMG2 expansion. Original media remains outside Git.
This comparison does not verify SDL presentation cadence.

F31 CDATA and CJDATA independently confirm C728 placement at (96,0) for
G086 and C736's source offset for G041. The existing geometry matches both
originals. The C736 composition was compared pixel by pixel locally.

F31 D0C door-side frames now compose after the D0 side squares, as in
F0127/F0128. A synthetic overlap regression detects the old ordering.
The Atari source clock test exercises 50–144 Hz host timestamps and skipped
frames. It does not measure the actual SDL presentation cadence.

## Amiga consumable descriptions, 2026-12-19

The F0342 panel now accepts ordinary junk with the source consumable slot
bit and prints its attribute and weight. Compass, water and champion-bones
special cases remain separate. The focused panel test passes on trv2.

## F31 center-door native geometry, 2026-12-19

F31 center-door blits now use C696's native zone coordinates, source offsets
and clipping for each opening state. Both original language editions confirm
the 44x38, 64x61 and 96x88 panel dimensions. The phase-3 test covers the
closed, destroyed, vertical and horizontal plans at each depth.

F31 side-door horizontal halves now use the source shifts and destinations.
The shared viewport uses native C718..C734 origins for F31 frames and draws
both D3 side-frame halves. Focused tests cover the 15 frame origins and both
side-door orientations. Original CDATA/CJDATA graphics dimensions match.

## Amiga leader-hand label, 2026-12-19

The native C017 label now follows F0034/F0035, including padding, empty-hand
clearing and the eye-held clear. Original A33 C696 confirms the 233,33 origin;
F0645 measures five pixels high before the F0644 baseline adjustment. The
focused hand-label test passes on trv2.

## CSB FM Towns file-picker names (2026-12-19)

The picker displays uppercase names without non-trailing extensions, following
ReDMCSB F7193/F7079. Catalog names remain unchanged for file access. Six focused
name cases passed on trv2, and the renderer and handoff test compiled and linked.
The full original-media picker raster has not yet been verified.

## CSB FM Towns D3 field masks (2026-12-19)

D3 side fields now use the native 36×49 G070 mask at x=7 and x=181,
with the right mask mirrored. ReDMCSB G0188/G2035 and the original
CDATA dimensions confirm the geometry. The focused viewport suite passed
6,619 checks on trv2. Interactive raster parity remains unverified.

## CSB Amiga caster-tab highlighting (2026-12-19)

The F0393 highlight follows the selected caster and uses the corresponding
C224–C243 zones. The focused trv2 test passed all four selections and 15
health combinations against the A33 zone table. Interactive presentation
has not been compared with an original capture.

## CSB FM Towns file-picker borders (2026-12-19)

F7072/F7030 now use the expanded dialog and inclusive border strips.
Four synthetic raster cases passed on trv2. The original-media handoff
assertions have been updated and still require an interactive media run.

## CSB FM Towns D3 front stairs (2026-12-19)

The front-stair geometry now accepts C802–C804 and C815–C817 and selects
the matching native graphics. Both endian layout variants passed focused
synthetic checks on trv2. Local CDATA/CJDATA geometry agrees with the
source. Full original-media rendering remains unverified.

## CSB F31J utility-button borders (2026-12-19)

The Japanese utility buttons use the native F7030 strips, scaled to 2×2
physical pixels. A synthetic full-raster comparison passed on trv2.
The updated original-media handoff assertions compiled but were not run
with original media.

## CSB Atari entrance-door bounds (2026-12-19)

F0438 draws each source box before moving its edges. The Atari entrance
now uses the corresponding first-frame widths and subsequent positions.
The focused geometry test and integrated engine build passed on trv2.
Physical presentation timing remains unverified.

## CSB F31E utility-button borders (2026-12-19)

F7034 buttons now share the native F7030 border-strip implementation.
Twelve synthetic button geometries passed on trv2. Original-media
handoff assertions remain to be run with matching media.

## CSB F31 D0C door-frame regression coverage (2026-12-19)

Original CDATA/CJDATA confirms C728/C736 and the C041 source dimensions.
The shared viewport test now checks the F31 layer order and transparent
hole over its source frame. The focused source-lock suite passed on trv2.

## CSB F31 side-door CI regression (2026-12-19)

The separate F31 door-ornament test now checks the same source-clipped
horizontal positions as the viewport phase-three suite. The previously
failing test passed on trv2 after updating its stale expectations.

## CSB F31E dialog frames and titles (2026-12-19)

F7072 uses the expanded G2256 frame and F7070 centers each title line
at G7031/G7032 with a 13-pixel step. The game-source, save-medium, save
and load dialogs now follow that layout. Synthetic raster checks passed
on trv2. The original-media assertions compiled but have not run.

## CSB Atari animation VBlank deadlines (2026-12-19)

ANIM.C F1798 opcode 9 clears the wait baseline to zero. Trace and replay
now use the absolute VBlank deadline for opcode 11. Synthetic trace, replay
and fade checks passed on trv2. Original-media playback remains unverified.

## CSB input clock and Atari fake-wall ornaments (2026-12-19)

ReDMCSB GAMELOOP.C ages movement locks before the input wait loop.
Repeated inputs no longer advance the CSB source clock. DUNGEON.C F0172
allows explicit ornaments on closed fake walls while F0171 random
selection remains limited to physical walls. Focused synthetic tests
passed on trv2. Matching Atari original-media raster verification remains
pending.

## CSB Amiga gameplay cadence and map floor ornaments (2026-12-19)

GAMELOOP.C and VBLANK.C require thirteen PAL blanks for the Amiga
idle wait. The scheduler now uses 260 ms at normal speed. The focused
cadence test passed on trv2. F0172 also routes open fake walls through
the corridor floor-ornament selection for the magic map; the isolated
production callback probe passed. Interactive rendering remains unverified.

## CSB Atari wall interaction zones (2026-12-19)

DUNVIEW.C F0107 updates C05 and the facing flags in the D1 branch only.
The Atari route now preserves those values for D2/D3 ornaments. The
synthetic route test and integrated M11 compilation passed on trv2.

## CSB magic-map party ornament tables (2026-12-19)

F0173 selects a sampled map without rebuilding the party-map ornament
tables. F0174 and F0096 own those tables. Magic-map ornament callbacks
now use the party level during remote views. The focused test passed with
NDEBUG on trv2, and the integrated M11 source compiled.

## CSB FM Towns Swoosh palette (2026-12-19)

ANIMTOWN.C G8170 sets palette entries 11–13 to 63, 47 and 31.
The F31 source now uses those RGB6 values. The expanded synthetic FTL
palette and timing test passed on trv2. Original-media color capture remains open.

## CSB Atari food and water panel (2026-12-19)

PANEL.C F0345/F0344 owns the Atari C020/C030–C032 panel and bar
rectangles. The Atari route now draws these native assets and source
bar colors. The focused bar test and integrated M11 compilation passed
on trv2. Matching original raster comparison remains open. The stair
input regression now expects movement locks to age on source ticks.

## CSB Amiga and F31 ornament arithmetic (2026-12-19)

DUNGEON.C F0169 uses platform C integer arithmetic. The Amiga Aztec C
build selects 16-bit integers by default, while the F31 HCD386P build
promotes unsigned shorts to 32-bit integers. The magic-map and Amiga
floor paths now model the respective widths. Independent arithmetic
vectors and the production map callback passed on trv2. This is a
compiler-semantics model. Original machine-code and complete viewport
parity remain unverified.

## CSB FM Towns ANM audio conversion (2026-12-19)

TOWNSIO.C F0060 transforms source bytes into RF5C68 sign-magnitude
samples. The host now decodes that representation to linear PCM. The
source vectors and 372 ANM checks passed on trv2. Original ANM media
was checked locally for byte distribution and was unavailable on trv2.
Physical audio playback remains unverified.

## CSB Atari ornament arithmetic (2026-12-19)

MKSSGAME.BAT invokes Megamax C on DUNGEON.C. The Atari viewport and
boot floor selection now use the 16-bit intermediate arithmetic model.
The eight-profile boot test and integrated M11 compilation passed on
trv2. Original Atari machine-code and raster comparison remain open.

## CSB FM Towns Swoosh PCM polarity (2026-12-19)

SWSH.C F2255 passes its sound bytes to TOWNSIO.C F0060. The Swoosh
path now shares the ANM sign-magnitude conversion. The synthetic FTL
palette, audio and VBlank test passed on trv2. Physical playback remains
unverified.

## CSB F31 animation palette bounds (2026-12-19)

The animation inspection parser now rejects palette indices outside the
16-entry table, matching the frame decoder's bounds. A regression covers
indices 15, 16 and 255. The focused test passed on trv2, and the local
TITLE, STORY and ENDING original-media probes passed. Interactive playback
was not measured in this check.

## CSB native F0171 wall ornament selection (2026-12-19)

The viewport wall-face callback now uses the 16-bit source arithmetic for
Amiga and Atari, retaining the 32-bit F31 path. A focused test on trv2
passed for eight variants, four directions and three visible faces.
Original runtime wall captures remain unverified.

## CSB F31 inventory eye and swoosh cadence (2026-12-19)

F31 F0355 now retains the eye embedded in C017 until the eye is pressed
or released. Original CDATA and CJDATA confirm the one-pixel difference
from C202. The synthetic render check passed on trv2; the media-dependent
handoff test skipped there.

F2255 starts the swoosh after 20 VBlanks. F1374's delay-plus-one waits
place the ten palette updates at VBlanks 20, 21, 22, 24, 26, 29, 32, 35,
38 and 40. The final wait ends at 41. The focused synthetic test passed
on trv2. Physical presentation and audio timing remain unmeasured.

## CSB F0098 viewport black band (2026-12-19)

The CSB viewport now clears the 37-row black band beginning at row 29,
matching STARTUP2.C:579 and DUNVIEW.C:2979. The focused renderer test
checked every pixel and stride padding on trv2. Physical display comparison
remains open.

## CSB F31J Japanese glyph routing (2026-12-19)

F31J F0952 uses EGB_sjisString, including for Shift-JIS EA A1. The
embedded G2216 exception belongs to P31J GAME and P20JB. Both CSB font
paths now request the Towns glyph. The focused raster test passed on trv2;
the integrated original-media handoff test compiled and linked but skipped
without media. Physical EGB glyph comparison remains open.

## CSB F31 Entrance Resume (2026-12-19)

The F31 C409 button now routes M566 to the existing native F0435 user-save
loader. The Entrance remains active if loading fails. The focused synthetic
layout test passed on trv2, and local original CDATA/CJDATA geometry was
checked for both languages. M11 compiled and linked previously; a complete
interactive click-to-save handoff with original media remains unverified.

## CSB F31 compressed-disc CDDA ranges (2026-12-19)

The CDDA path now reads only the selected track from stored or deflated ZIP
members. Deflate uses fixed working buffers and decodes from the start to the
requested range. A read through the member end checks its CRC; partial reads
cannot validate the whole member. Later tracks may still incur synchronous
decoding time, and the audio transport may retain a track-sized copy.

The synthetic range test passed on trv2 for both compression methods and
malformed inputs. Local original-disc probes matched an independent hash for
track 2 and verified the member CRC when reading through track 31. M11 compiled
on trv2. Physical audio playback remains unverified.

The preceding GitHub run exposed two viewport test expectations that still
assumed the native black band retained a sentinel. They now expect the
F0098 clear value; the complete phase-three test passed on trv2.

## CSB FM Towns original CDDA range verification (2026-12-19)

The optional CTest compares the first and final CUE-selected audio tracks
against independently streamed ZIP hashes. It passed with the local original
archive and skips when the archive is unavailable. It exercises the CUE and
ZIP range APIs without testing physical audio playback.

## CSB FM Towns Story input timing (2026-12-19)

F2275 checks the keyboard buffer after the current chunk finishes and only
consumes a key once BR1 permits breaking. Story now retains the key through
the current Timer-A wait and returns to SWITCHTW at the source boundary.
Focused source and input tests cover queued keys and playback reset. Physical
FM Towns input timing remains unverified.

## CSB FM Towns portrait drag boundaries (2026-12-19)

F7045 converts held-pointer coordinates before checking portrait bounds.
The utility now retains the first pixel for the two logical coordinates
immediately above or left of the zoom origin. Initial click hit testing
remains unchanged. The focused boundary check uses the existing utility test.

## CSB Amiga entrance cue timing (2026-12-19)

The C03 rattle now starts with the first door composite and repeats every
40 PAL VBlanks. The production scheduler is covered at ticks 20, 60, 100
and 140 by the existing entrance test.

## CSB FM Towns English movement hit boxes (2026-12-19)

F31E now uses the native C068–C073 movement boxes, including the rightmost
pixels of both turn buttons. Original CDATA/CJDATA geometry was checked
locally. F31J retains its separate layout.

## CSB Amiga SWSH audio completion (2026-12-20)

F0910 waits for both Paula channels before stopping them. The host now starts
its fallback duration after PCM preparation and waits for the SDL queue to
drain, with a bounded wait if the device stalls. Event pumping remains active.
The integrated engine compiled on trv2 and a mocked transport check covered
late drain, stalled device and quit. Physical audio output remains unverified.

## CSB Amiga movement pointer bounds (2026-12-20)

ReDMCSB COORD.C F0638 and COMMAND.C G0448 resolve Amiga C696 to the
same six screen-space movement boxes as ST. The Amiga input path now uses
those full-width boxes, retaining the inventory guard. Original Amiga 3.3
geometry and an isolated production-ingress boundary test passed on trv2.

## CSB FM Towns CDDA clock ownership (2026-12-20)

F2257 polls the CD device while the entrance or other UI is active.
The host now advances the selected track by elapsed milliseconds rather
than gameplay ticks, preserving explicit and focus pauses. The original
CUE places track 02 at sector 4500 and track 03 at 8100, a 48-second span.
Focused clock tests cover startup, pause and completion. Host elapsed time
approximates physical CD status and does not measure device playback latency.

## CSB native viewport and entrance refinements (2026-12-20)

Amiga wall faces now reach their C696 geometry callback before the floor-pit
filter, including the F0797 entrance viewport. Original A33 graphics and
layout were checked for all 15 wall zones and both raster parities.

FM Towns F0441 now draws the selected C011 button row at C435 during the
new-dungeon transition. The existing source presentation test covers both
C435 and C436; the original-media handoff test also checks the visible row.

Loose A31/A33 graphics are retained in bounded, authenticated memory for
sound access, matching the source's resident sound ownership without
reopening GRAPHICS.DAT for each event. Archive-backed graphics reuse their
existing allocation. Session cleanup releases the retained buffer.

The focused presentation test and integrated compilation passed on trv2.
The full FM Towns media handoff was skipped on that host without original
media. Physical visual and audio parity remains unverified.

## CSB Amiga entrance button (2026-12-20)

F0441 now draws the selected C011 row at the native C435 location during
new-dungeon opening. The Amiga source has a 14x26 bitmap and big-endian C696
layout, while FM Towns retains its 14x39 bitmap and little-endian layout.
The focused test covers both rows and padded framebuffer stride. Original
A33 graphics were checked in an isolated source comparison.

## CSB Atari ST 2.1 entrance capture comparison (2026-12-20)

A headless Hatari 2.6.1 run with EmuTOS booted the original ST 2.1 disk.
Its GRAPHICS.DAT matched the authenticated ST 2.1 fingerprint. An older
Firestaff build rendered the same entrance with that graphics file. Of
64,000 sampled pixels, 61,110 matched directly. The remaining 2,822 pixels
outside the pointer area followed the capture's ten-pixel sampling grid;
68 were near the pointer. The top C004 strip matched all 5,400 original
pixels after correcting the sampling coordinates. This comparison checks
one static scene with an older build and EmuTOS. Door animation, physical
presentation and full viewport parity remain unverified. No original media
or captures are tracked in Git.

## CSB Atari ST 2.1 FTL prelude (2026-12-20)

The selected ST 2.1 disk now supplies SWOOSH.IMG before ANIMATE.SCR. The
bounded decoder and palette command reader follow the original 68k program
and ReDMCSB SWSH.C. A Hatari capture matched all 64,000 active pixels after
the palette sequence. The original executes 17 palette writes and waits for
30 VBLs before starting START.PRG. An opt-in original-media test checks the
decoded raster and command sequence without storing game data in Git.

The host uses the existing PAL 50 Hz timing policy. US TOS can run the same
disk at 60 Hz. Physical audio, display cadence and complete interactive
startup parity remain unverified.

## CSB Atari entrance pointer visibility (2026-12-20)

ReDMCSB ENTRANCE.C F0441 waits 20 VBlanks before hiding the mouse pointer
and starting F0438. The host now hides the pointer during the moving-door
steps and restores it on handoff, return to the launcher or shutdown.
The focused test covers the delay, animation and handoff decisions. Physical
SDL cursor behavior remains to be checked on an interactive display.

## CSB FM Towns Swoosh volume and completion (2026-12-20)

The F31 Swoosh now uses the Towns SFX transport with source volume 64,
matching ReDMCSB SWSH.C F2255 and TOWNSIO.C F0060. F0710 waits for
the PCM channels, and the source duration is retained when SFX is muted.
The SDL dummy-driver test covers gain, mute and pause. Physical audio
output and full startup timing remain unverified.

## CSB Amiga PAL audio (2026-12-20)

The Amiga SWSH prelude uses the PAL Paula clock alongside its existing
50 Hz presentation policy. The SDL transport test covers the resulting
sample count. NTSC hardware timing and physical audio remain unverified.

## CSB Amiga formation icon hit boxes (2026-12-20)

The A31M/A33M/A35E/A35M graphics contain C696 cells starting at
x=281 and x=301. The pointer dispatcher no longer accepts the seven
pixels immediately left of C113/C116 for those editions. ReDMCSB
COMMAND.C G0447 and the original C110..C116 layout establish the bounds.
The synthetic dispatcher regression covers both rows. A31E retains its
previous bounds until its original graphics can be checked separately.

## CSB FM Towns magic-map grid origin (2026-12-20)

F0636 resolves C614 to the top-left of a 1x1 zone. Original A33 and
F31 C696 records place that origin at (135,60) in viewport coordinates.
The F31 renderer no longer adds a second pixel to both axes. A synthetic
public-presentation test covers Amiga and both F31 languages, and the
original-media test expectations use the corrected coordinates. Full F31
original-frame comparison remains open.

## CSB FM Towns utility file-picker capacity (2026-12-20)

F31 CEDT013.C F7152 requests up to 200 names from F7316. The utility
portrait catalog now admits 200 entries, and a synthetic picker test scrolls
to the final entry. The Windows and macOS handoff test targets reserve
16 MiB of stack for their nested M11 states. A real user portrait disk with
200 entries has not been compared against the original utility.

## CSB FM Towns utility glyph spacing and map selection (2026-12-20)

F7338 copies six pixels per glyph from the expanded C06 font. The renderer
now includes the sixth pixel from the next glyph's high bit or the zeroed
row padding. Both language paths use the same source calculation. The
focused font probe covers synthetic high bits and the final glyph.

F0347 now reads the native action-hand slot for both Amiga and F31.
The public map test distinguishes that slot from the unrelated host
backpack index. Full original-media UI comparison remains open.

## CSB Atari D2C floor ornament regression (2026-12-20)

Original C558 resolves the type-4 D2C ornament to C274 at x=96..127,
y=80..85 with a 16-byte source stride. The existing layout test now
checks this case in a synthetic fixture and in the original-media path.
The synthetic test passes on Linux. The original-media path remains to be
run with the updated test.

## CSB FM Towns Japanese utility dialog backgrounds (2026-12-20)

CEDTINC4 F7072 and F7070 fill the dialog and text background with C12.
The Japanese file, status and missing-CSB dialogs now use that native color.
A focused synthetic renderer probe checks the frame and glyph backgrounds;
the original-media handoff test also checks the dialog fill. Full visual
comparison with the original Japanese utility remains open.

## CSB FM Towns Japanese source chooser (2026-12-20)

The source chooser also uses C12 for the frame and title background.
A synthetic renderer probe and the original-media handoff test cover
the corrected pixels.

## CSB Atari message expiration (2026-12-20)

TEXT.C F0044 waits for the active message scroll before clearing an expired
row. The Atari message area now accounts for those source VBlanks. The
focused regression checks that subsequent VBlanks do not restore the row.
Matched original presentation remains unverified.

## CSB FM Towns utility box raster (2026-12-20)

CEDT006 F7029/F7030 shrink the line box for negative widths and then
expand the fill strips outside it for either sign. Both language paths
now use the same source geometry, including the negative-width dialog
and selected swatch. A synthetic CTest checks every F31J initial-panel
pixel against the source-coordinate oracle. Focused Japanese dialog
probes and the Linux build pass. Full interactive comparison remains open.

## CSB Amiga door-button layer (2026-12-20)

DUNVIEW.C F0110 uses the shared C1950–53 anchors and C453 button on
MEDIA720. The Amiga variants now enter the button transaction without
using the incomplete F0111 panel compositor. The focused test covers the
four button views and verifies Atari remains unchanged. Amiga door-panel
composition and matching original captures remain open.

## CSB Amiga center door panels (2026-12-20)

The three center views now use the shared MEDIA720 F0111 composition.
A33 C696 zones, source coordinates and bitmap dimensions match the
bounded F31 path. A synthetic transaction test covers open and closed
doors for four Amiga profiles. Lateral views need separate zone dispatch
and remain unverified against original captures.

## CSB FM Towns English utility disk prompt and status (2026-12-20)

F7137/F7178 and F7244 select the native game-save disk prompt.
UTILE supplies the English prompt and F31's shared-drive table selects A:\.
The prompt has no buttons. F7051 and F7243 retain the inverted choice
for five VBlanks before continuing. English missing, loading and damaged
status now follow the same native save validation path as Japanese.
The trv2 M11 build and synthetic live-dispatch timing test pass.
The original-media handoff test requires a local matching run.

## CSB Amiga D2L doors and message wrapping (2026-12-20)

The D2L front-door transaction now uses the native top frame and the
left-clipped C134 panel position. The focused renderer test covers closed,
vertical and horizontal opening. Amiga message wrapping preserves the
pending direct-output VBlank on non-bottom rows, as in TEXT.C F0045/F0046.
The focused message test reproduces the missing wait before the correction.
Other lateral door views and matched original captures remain open.

## CSB F31J side inscriptions (2026-12-20)

DUNVIEW.C F0107 does not apply the F31E unreadable-text height clip to
F31J side plaques. The CSB callback now preserves the full side plaque
while retaining front-text dispatch. Focused tests cover direct and
sensor-selected inscriptions.

## CSB FM Towns English editor load selection (2026-12-20)

F7004 delegates GAME to F7051, which asks which saved game to load.
The English editor now opens the shared native source chooser and returns
to the editor on cancellation. The handoff test includes the nested
cancel route when matching original media and a save are available.

## CSB Amiga D2R doors and Atari messages (2026-12-20)

D2R uses the right-anchored native top frame and clips the panel at the
viewport edge. Focused tests cover three opening states. Atari F0045
starts scrolling without setting the separate F0046 direct-output flag.
The message regression checks the seven source shifts and no extra copy.

## CSB F31J inscription background (2026-12-20)

F0107 restores the M712 wall crop in F31E only. F31J draws its text over
the existing viewport. The synthetic raster test checks both editions.
Matched original captures remain necessary for full presentation parity.

## CSB Amiga D1L door (2026-12-20)

F0122 uses C732/M659 and C137 for the left-side frame and panel.
The focused test covers dispatch, clipping and opening states. The eye
mask remains restricted to the center view. D1R and D3 side boundaries
still require separate verification.

## CSB Amiga message glyph spacing (2026-12-20)

F0644 replaces five ink pixels and preserves the sixth spacing column.
The focused test covers direct and staged output across a word boundary.

## CSB Amiga D1R and ENDA audio (2026-12-20)

F0123 uses C734/M659 and C139 for the right-side door frame and panel.
The focused test covers clipping and opening states. ENDA playback now
replaces the preceding queued cue on the same Paula pair. The SDL dummy
transport test checks that unplayed samples are removed. Physical audio
and matched original frame comparisons remain open.

## CSB Amiga D3 door frames (2026-12-20)

F0116–F0118 now use the native D3 side and center frame geometry and
allow the corresponding side-panel transactions. The focused test covers
dispatch, clipping, mirroring and the unchanged PC frame path. Original
interactive capture comparisons remain open.

## CSB Amiga D2C and D1C frames (2026-12-20)

F0121 and F0124 use native top and side frame dimensions and anchors.
Focused raster checks cover mirrored side strips and layer order. The
original interactive captures remain unverified.

## CSB Amiga D0C layer order (2026-12-20)

F0128 presents the D0C door-side frame after the D0L and D0R side squares.
The native Amiga path now uses that order. A focused dispatch test records
graphic requests and checks the frame is requested after both sides.

## CSB FM Towns file-picker held arrows (2026-12-20)

F7084 repeats the held up/down command after F7323 waits for a video blank.
The utility picker now repeats while the pointer remains in its arrow zone
and stops on release or at the list boundary. The standalone picker test
covers timing, both directions, release and the last page. Live SDL hold
behavior with matching original media remains to be verified.

## CSB Amiga original door-frame dimensions (2026-12-20)

The in-memory ZIP/ADF test checks M655–M660 against their native decoded
dimensions. The local original passes this check. The C696 clipped-edge test expectations
were subsequently corrected against the original layout and bitmap sizes.

## CSB native picker cancellation and Amiga clipping tests (2026-12-20)

Held FM Towns picker arrows now cancel on focus pause, window leave,
unmappable pointer motion and release. The source-level handoff test covers
doubled Japanese coordinates and pause. Live SDL input still needs testing.

The original Amiga C696 test now includes the partially visible edge pixels
from F0635. Its floor, footprint and object counts match both supplied media
layouts. The full in-memory ZIP/ADF test passes locally with the original;
missing media now reports a skip on the build host.

The media-free FM Towns picker test also exercises the live M11 pointer
boundary and focus-pause cancellation. The picker, Amiga/Atari message and
dummy-audio tests passed on trv2. The picker and message tests also passed
focused AddressSanitizer and UndefinedBehaviorSanitizer builds.

## CSB FM Towns portrait load undo (2026-12-20)

F7050 snapshots the selected portrait before opening F7004. A successful
CMP selection retains the snapshot and resets the name cursor, so F6 can
exchange the loaded and previous portraits. A media-free M11 input test
covers the snapshot and both undo exchanges using a simulated CMP transfer.
Actual CMP I/O and rendered output remain separate verification paths.

## CSB Amiga front-door anchors (2026-12-20)

The original ZIP/ADF graphics test now checks the eight D3C/D2C/D1C
C696 origins used by F0635. The local original passes. This verifies
source-table placement and bitmap dimensions, while interactive raster
composition still needs a matched capture.

## CSB Atari HUD glyph spacing (2026-12-20)

The statistics, scroll and inventory text paths now preserve the sixth
spacer column used by ReDMCSB TEXT.C F0040. A focused test checks the
five glyph pixels and untouched spacer with opaque text. The full
Firestaff target and HUD test build and pass on trv2. Matched original
HUD captures remain necessary for complete visual verification.

## CSB Amiga inventory controls and door raster (2026-12-20)

Native Amiga inventory misses no longer fall through to the PC34 music,
save, rest or close controls. COMMAND.C G0449 omits the music control
and C696 places the other controls differently. The original-media
handoff test includes a native-miss regression. A separate synthetic
viewport test checks D3C/D2C/D1C frame placement and reflection through
the live dispatcher. These checks do not establish matched-frame pixel
parity.

## CSB Amiga credits initial mouse release (2026-12-20)

ENTRANCE.C F0442 drains the keyboard and waits for F0712 to report no
pressed mouse button before starting the 1800-VBL credits timeout. The
Amiga host path now delays the first timeout tick while the initiating
button remains held. A focused helper test and the full host build pass
on trv2. Physical SDL input and original-machine timing remain unverified.

## CSB FM Towns missing-resume dialog and Amiga text raster (2026-12-20)

F31E/J Resume now presents the source-owned missing-save dialog with
mouse retry/cancel. The Japanese path first displays its separate
acknowledgment. Original CHTWE/J strings pass the resource tests locally.
The Amiga statistics and status text paths preserve the sixth spacing
column as specified by TEXT2.C F0644. The focused raster, dialog and
dispatch tests and the host build pass on trv2. Original Japanese ROM
glyphs and matched-screen presentation remain unverified.

## CSB Amiga escaped inscription glyphs (2026-12-20)

The Amiga front-wall inscription path retains the M648 glyph stream when
host text conversion cannot represent it. ReDMCSB DUNGEON.C F0168/G0257
defines the four-cell THE/YOU replacements; DUNVIEW.C F0107 draws them
on D1C. A focused test covers all four Amiga variants and the full host
build passes on trv2. Original A33 dungeon data contains four such
escapes. Matched interactive raster comparison remains open.

## CSB FM Towns alcove input and Amiga PCM timing (2026-12-20)

F31 F0115 C04 and F0107 C05 now follow the completed viewport page,
with position and direction checked before input is admitted. A synthetic
store/hit contract probe, the viewport regression and the host build pass
on trv2. The probe does not establish full interactive pickup/drop parity.

CSB Amiga stereo playback now uses the PAL Paula clock already used by
the entrance VBlank scheduler. Exact sample-index and duration tests and
the host audio transport test pass. This follows Firestaff's current PAL
timing policy; NTSC hardware selection and matched audio captures remain
unverified.

## CSB Amiga ending scheduler (2026-12-20)

The ENDA transition now uses a 20 ms PAL scheduler interval before and
during playback, independent of the gameplay speed setting. ReDMCSB
ANIM.C F1204/F1205 and VBLANK.C F0577 own the source waits. The focused
M11 test and host build pass on trv2. Physical presentation timing
remains unverified.

The ENDA cue also uses the PAL Paula clock. ANIM.C F1223 and ANIMSND.C
F1231 pass a direct device period of 650. Exact duration, sample positions
and frame-limit tests pass on trv2. Original hardware audio remains
unmeasured.

## CSB light ordering and FM Towns door input (2026-12-20)

PANEL.C F0337 scans the action hand before the ready hand and sorts only
four entries. The M11 palette query now preserves that order for the
unsorted fifth contribution. A synthetic public-query test covers the
threshold difference.

F31 door-button input now requires a viewport page for the current
level, position and direction. The host build and synthetic palette query pass on trv2. A local search
finds candidate doors in original CDATA and CJDATA. Interactive
original-media input remains unverified.

## CSB Amiga title input ownership (2026-12-20)

A31M/A35M TITL and APPB no longer mark gameplay movement arrows on
keyboard input. SWITCH.C F1288 accepts language selection through mouse
zones. The public input regression covers both variants and screens on
trv2. F31E/J stale/current door-button receipts also pass a media-free
public pointer test on trv2. Visual capture remains open.

## CSB Amiga entrance fade and Atari door ornaments (2026-12-20)

ENTRANCE.C F0439 fades the blank palette to G0020 after drawing C004.
The Amiga direct and language-selected handoffs now start the 15-VBL
fade using the existing source palette progression. The focused fade
and launcher tests pass on trv2. Original video comparison remains open.

The native Atari door ornament plan now uses the G0196 coordinate-set
indices from DUNVIEW.C:917-929. A focused test covers all 12 ornaments
at three depths. Native frame comparison remains open.

## CSB FM Towns D1 side-wall ornaments (2026-12-20)

F31 F0107 retains the side bitmap for D1L/D1R and flips D1R. Only D1C
uses the next front bitmap. The shared renderer applies this selection
only for the F31 sampling path. A focused live-dispatch test passes on
trv2 after failing for both F31 editions before the correction. Original
EN/JA GRAPHICS.DAT dimensions confirm the side/front distinction.
Matched interactive frames remain unverified.

## CSB FM Towns entrance keyboard ownership (2026-12-20)

COMMAND.C G2195 has only a terminator for F31E/J. The entrance now
ignores keyboard commands while retaining native mouse commands and the
separate F0442 credits input. A public M11 input test covers both editions
and credits. The original host Quit binding reproduced before the fix;
the minimal fixture did not reproduce Return before the fix.

## CSB FM Towns swoosh cadence (2026-12-20)

SWSH.C F0022 pre-decrements its delay on F31. F2255 therefore starts
PCM and the first five palette changes after 19 VBlanks, then completes
its ten palette changes at VBlank 23. The host now uses these boundaries
and retains the source-length PCM wait before the 120-VBlank title delay.
A focused source-timing test fails before and passes after the correction.
Physical display and audio timing remain unverified.

## CSBWin door timer retirement (2026-12-20)

CSBWin ProcessTT_1 can finish a door without calling SetTimer again.
The runtime now retires that source timer handle at the terminal step.
The corrected test reflects immediate processing of a due time-zero timer
and checks both the completed door and the empty timer pool. The focused
A/B test passes on trv2 after reproducing the retained handle before the fix.

## CSB keyboard fixture ownership (2026-12-20)

The keyboard and wall-click regression fixture now supplies a living
champion, a leader and the source-facing sensor cell. These are required
by F0355/F0276. The original fixture failed seven assertions, and the
corrected fixture passes against the same runtime on trv2.

The C005 stairs test now sets RevertEffect for the source removal from
the entered stair. The corrected fixture passes all ten checks on trv2.

## CSB Amiga credits held-button input (2026-12-20)

F0442 drains keyboard input while the initiating mouse button is held.
The host keyboard ingress now consumes keys during that initial wait.
Focused tests cover both buttons across all four Amiga variants and
reproduce the early dismissal before the correction. Physical input
presentation remains unverified.

## CSB Atari title palette (2026-12-20)

The three title palettes now expand the ReDMCSB ST RGB3 words from
DEFS.H and TITLE.C rather than using brighter approximations. The
focused test checks all 48 entries. Interactive title raster and timing
comparison remains separate.

## CSB native pointer and F31J text baseline (2026-12-20)

Amiga hides the pointer during entrance fades, door opening and credits,
while retaining it during the entrance switch delay. A focused test covers
the four Amiga variants. F31J direct ASCII output now uses the F0046
source baseline; the scrolling bitmap retains its distinct F0696 offset.
The raster test covers direct spaces and mixed Japanese text. Physical
pointer timing and the original F31J font raster remain unverified.

## CSB Atari game-disk title (2026-12-20)

ST20/ST21 game launches now bind C001 from the selected game disk rather
than the separate utility ANIMATE.SCR. The title uses its three source
palettes and hands off to the native closed entrance. Synthetic M11 tests
cover the title clock, palette phases and entrance transition on trv2.
The full launcher test passed with original-media cases skipped.

## CSB Atari title timeline (2026-12-20)

ST20/ST21 now use the TITLE.C fade and zoom sequence, including the
BLTSHRNK.C fixed-point sampling rules. The focused M11 test checks
source boundaries and the entrance handoff on trv2. Native intermediate
frames and physical presentation timing still require matched captures.

## CSB Atari far-pit visibility (2026-12-20)

DUNVIEW.C F0116–F0118 omits the far-pit bitmap when M554 is set.
The Atari map now uses M754/M755 for the visible D3 views and skips
the invisible ones. A focused regression failed before and passed after
the correction on trv2. Matched original pixels remain unverified.

## CSB Atari wall portraits (2026-12-20)

F0107 now draws the C026 portrait after the D1C wall ornament, using
the C558 G0109 box and the source C01 transparency. F0172 excludes
back-face sensors on ST20/ST21 while preserving F31 behavior. Tests cover
all directions, atlas clipping and transparency. The ST21 original contains
the expected C026 atlas and C127 sensors. Matched in-game pixels remain
unverified.

## CSB Amiga scroll spacing and Atari pointer (2026-12-20)

The Amiga scroll uses the five-column source glyph blit and preserves the
sixth column of the panel. Atari ST20/ST21 arrow and hand pixels are decoded
from the verified original GRAPHICS.DAT item 562, with F0073 pointer zones.
Pointer movement requests a redraw while the source clock waits for input.
Synthetic planar and public pointer-render tests pass. Held champion cursors
retain the host fallback pending a source-backed implementation. Matched
interactive cursor timing remains unverified.

## CSB F31J direct message baselines (2026-12-20)

ReDMCSB TEXT.C F0046 calls F0053 with the Japanese baseline for both
fonts. TEXT2.C F0644 places the six-row ASCII font four pixels above it
and the sixteen-row Japanese font fifteen pixels above it. The direct
ASCII path now uses that eleven-pixel offset, including before a scroll.
Focused C015 tests cover direct, mixed, scrolled and expired rows.
An original font-ROM capture remains necessary for glyph pixel parity.

## CSB Amiga dialog version spacing (2026-12-20)

DIALOG.C F0427 and TEXT2.C F0644 draw five pixels and advance six on Amiga. The version label now preserves the spacing column. A focused synthetic pixel test covers the four supported Amiga variants. Original-frame comparison remains open.

## CSB native dialog text and F31J picker alignment (2026-12-20)

Amiga F0427 uses the C469/C471 centered text zone and F0644 five-pixel glyphs with a six-pixel advance. The live dialog now uses this path for bounded single-line ASCII messages. Longer and non-ASCII messages retain the existing renderer. Synthetic raster checks cover both zone heights.

F31J F7034 measures G7066 as 88 logical pixels, placing NEW DISK at x=158 before doubling. The picker now uses that origin. The original-media test checks the label against the bound font ROM when available. Full dialog and original-frame parity remain open.

## CSB native dialog choices and Atari save shortcut (2026-12-20)

Amiga dialog choices now use the five-pixel F0649 glyph path within the source choice zones. The existing keyboard focus color remains a host affordance. F31J button centers are rounded in logical coordinates before doubling, preserving the native pixel phase. A synthetic ANK device tests the public file-dialog raster.

Atari Ctrl+S now reaches the existing disk menu only when COMMAND.C C140 admits a party without a candidate. Focused public input tests cover ST20/ST21 and rejected states. The disk menu remains host-rendered and full save-game parity remains open.

## CSB Atari inventory input and F31 utility keys (2026-12-20)

Atari COMMAND.C G0447/G0448/G0449 route right-clicks to the status inventory or leader inventory according to the active panel. Public pointer tests cover opening, switching and closing on ST20/ST21.

F31 CEDT006.C G2305 binds F10 to Quit and Ctrl+F4 to Undo. The SDL route now preserves modifiers and keeps host quicksave, speed and quickload shortcuts from firing while the utility owns input. Focused mapping tests cover modified and unmodified keys. Interactive keyboard timing remains unverified.

## CSB F31J empty champion name (2026-12-20)

CEDTDATA.C G2263 and F7001 require a selected champion name before saving.
The Japanese editor now presents the bound G7081/G7060 error and returns to
its editor through OK or Return. Pointer and keyboard share the same route.
The original-media integration test covers the empty-name guard, but still
requires the private Japanese utility media to run.

## CSB Atari message expiry during scrolling (2026-12-20)

TEXT.C F0044 waits for scrolling only in A20ED. The S20/S21 message
area now clears expired rows immediately while VBlank continues the scroll.
The focused regression exercises expiry during an active scroll.

## CSB Amiga eye and mouth holds (2026-12-20)

PANEL.C F0352/F0353 displays C203 after eight VBlanks and C202 on
release. The Amiga inventory now preserves those states. F0349/F0350
also owns the empty-hand mouth hold and restores the normal panel on
release. Public input tests cover four Amiga variants. Original-frame
comparison remains open.

## CSB F31J name validation and acknowledgement (2026-12-20)

CEDTINC7.C F7076 checks every loaded first name for emptiness and exact
byte duplicates before F7052 opens M746. The Japanese editor now presents
G7081 on failure. F7074 keeps the inverted OK button for five VBlanks
before restoring the editor. The F7001 selected-name check also calls
F7074 on F31J. Source-independent name checks pass, while the
original-media editor integration still needs a matching Japanese ROM.

## CSB F31E name validation and acknowledgement (2026-12-20)

The English editor now uses the same F7001/F7076 validation and F7074
five-VBlank acknowledgement as F31J, with G7081/G7060 read from UTILE.EXP.
The original-media integration test covers the English error path. A short
local production-function check verified G7081/G7060 against both original
UTILE.EXP and UTILJ.EXP. Full editor interaction remains unverified.

## CSB F31 utility choice acknowledgement (2026-12-20)

CEDT001.C F7001 keeps the selected GAME, PORTRAIT or CANCEL button
inverted for five VBlanks, then restores the editor before continuing.
The English and Japanese routes now defer file operations until that
acknowledgement completes. Original-media interaction remains unverified.

## CSB Amiga front-door clock boundary (2026-12-20)

CLIKVIEW.C F0377 queues C10 for the next source pass after the input
wait. The Amiga bridge now accounts for the clock already advanced by
F0002 and resumes the source pass immediately. A synthetic boot-bridge
regression covers Atari, Amiga and FM Towns clock boundaries.

## CSB F31 load choice acknowledgement (2026-12-20)

CEDT001.C F7004 inverts the selected GAME, PORTRAIT or CANCEL box,
waits five VBlanks and restores the editor before continuing. Both F31
languages now share the choice clock and defer the next dialog. Full
original-media interaction remains unverified.

## CSB F31 portrait name normalization (2026-12-20)

CEDT001.C F7002 clears a name or title whose first byte is not an ASCII
letter and terminates the fixed-width fields at seven and nineteen bytes.
The F31 import now preserves the raw portrait separately from these fields.
The media-backed regression covers invalid initials and full-width names.
A short local production-loader check also passed with an in-memory copy
of an original CMP record. Full UI interaction remains unverified.

## CSB falling-group death smoke position (2026-12-20)

F0267 invokes F0191 on the original source map before dropping the
fallen group's possessions at the destination. The runtime now carries
that source position to the smoke effect separately from the drop and
unlink transaction. A lethal teleporter-to-pit fixture checks both maps.

## CSB Atari D0C ceiling pit (2026-12-20)

DUNVIEW.C F0127 calls F0112 after the floor/stairs pass and before F0115.
The Atari live viewport now draws the nearest ceiling pit at that boundary.
The application build and focused host test pass on trv2. Original-frame
comparison remains open.

## CSB simultaneous held movement keys (2026-12-20)

The CSB host sampler rotates among held movement keys once per source wait.
Holding forward no longer indefinitely suppresses a held turn or strafe.
A data-free test checks rotation and wraparound. Interactive feel remains
unverified.

## CSB native held turn keys (2026-12-20)

Held Home, Insert and Amiga Delete/Help now use the same native mapping as
keydown. This preserves CSB's Home-to-turn-right behavior across repeats.
The native keyboard mapping test and application build pass on trv2.

## CSB held keyboard movement (2026-12-20)

ReDMCSB GAMELOOP.C:150-219 owns CSB's input wait. Held movement now
samples on the CSB idle tick, and SDL autorepeat no longer independently
dispatches movement or turns. The focused cadence and default WASD/QE
mapping test passes on trv2. Interactive keyboard timing remains unverified.

## CSB Atari foreground door frame and pit (2026-12-20)

DUNVIEW.C F0127 now draws the side-facing door frame and open floor pit
before the ceiling pit and object pass. The frame uses the native wall-set
graphic and composites the Thieves Eye hole before the transparent blit.
The original-media test covers the normal frame and pit; interactive and
Thieves Eye comparisons remain unverified.

## CSB Atari foreground stairs (2026-12-20)

DUNVIEW.C F0127 C19 now draws the two native stair halves at D0C
before the ceiling and object layers. The original-media fixture checks
up and down projections. Interactive comparison remains open.

## CSB melee group reaction (2026-12-20)

PROJEXPL.C F0231 now requests the GROUP.C F0209 C31 reaction after
physical hits and misses when the group survives. The shared adjacent
reaction scheduler preserves the one-tick delay, source priority and
Freeze Life exception for archenemies. Focused tests cover hits, misses,
frozen groups, archenemies and the last creature's death. Interactive
combat timing remains unverified. A follow-up fixture also exercises the
real melee action through C31 dispatch, C6 attack entry and the first C38
event, including the intervening tick and party target.


## CSB zero-damage wake-up correction (2026-12-20)

ReDMCSB CHAMPION.C F0321:1895–1907 returns through T0321004 when
scaled damage is zero, before F0314 wakes the party at 1913–1914.
The CSB explosion and projectile paths now preserve rest on that return.
The live explosion regression checks zero damage and continued rest.


## CSB acting champion cleanup on death (2026-12-21)

CHAMPION.C F0319:1568–1571 calls MENU.C F0388 before dropping
possessions when the dying champion owns the action area on MEDIA485.
The CSB runtime now clears that owner and requests the action-hand redraw
for Amiga and FM Towns. A synthetic tick regression checks matching and
nonmatching owners and the Atari ST 2.1 source branch.

## Atari wall ornament source audit (2026-12-21)

ST21 original C558 data confirms the existing set 5 D2R coordinate of 147. The focused test also checks the G0199 D2 palette table. ST20 original media was unavailable for this check.

ReDMCSB `DEFS.H` 2306/2377 separates Atari ST20/ST21 M615 at graphic 121
from MEDIA720 M615 at graphic 259; `DUNVIEW.C` F0095:2688-2694 adds two
graphics per global ornament. The Atari F0107 path now uses 121. Before the
fix, the original-STX Champion Mirror side view at party (9,6,2) loaded
unrelated graphic 345 (32x11) and differed from Hatari by 83 pixels; at
(9,7,2) it differed by 217 pixels. After the fix, original graphic 207
(16x35) yields full-frame 64,000/64,000 RGB matches at both poses, SHA-256
`6a8fd20a27f6b1388ba88db78195bb363b9e8d3b3b86e7add420b1bb2ad61f63`
and `ed861135ddd33d24e964daa82079a29ee86b1f4994b52cd2b014e63cac300805`.
The original-media regression passes with a per-process 960x600 window
config and fails at step six against the previous executable. These two
mirror views do not prove other ornaments or interactions.

ReDMCSB `DUNVIEW.C` F0107:3610-3615 and 3747-3763 selects the native
side bitmap for D1R and flips it with F0099. The previous native route
shrunk the front bitmap through the D2 palette, leaving 487 differing RGB
pixels in Hatari's party (9,8,2) frame. Routing D1L/D1R to their native
side bitmap makes the D1R frame match the original STX capture at all
64,000 pixels (SHA-256
`c2177960d5325f0e1de164d7cd3849bcae6f9baefe1a9d3bdfe7940ba3c16074`).
The focused route test and the original-media regression for Entrance,
first move, D3, D2 and D1 pass. Other wall ornaments remain unverified
against original emulator frames.

Hatari's Atari cursor-left sidestep from the D1R mirror pose at (9,8,2)
matches the native `strafe-left` input at all 64,000 RGB pixels, SHA-256
`0c36ef0a26e1ba9c1f94c441a24f3ecb19baeb76b5248f8bf15a5d587b63cd3b`.
The original-media regression now covers that next movement frame. The
native replay token `left` means turn-left, so it is not equivalent to
the original cursor-left key. The sidestep check alone does not exercise D1L.

ReDMCSB `COMMAND.C` G0459 maps ST numeric pad 4 (scancode 0x52) to
turn-left. A Hatari capture after that turn from the D1 mirror pose shows
the mirror on the left wall. Native `turn-left` matches all 64,000 pixels,
SHA-256 `27436915acd0f019bdb57afb789aaea425c9f49a31ec8230cd62b5888eab7051`.
This verifies the left-side near mirror frame, but does not establish
parity for all D1L wall ornaments or interactions.

One forward step after that left turn also matches the original Atari
frame at all 64,000 pixels, SHA-256
`9bd9793eb3ce1d66d13f1ed57a2f040c8714591f4339f4b5cfd1fa6db264fe89`.
The next forward input is blocked by the wall and its unchanged frame
also matched in a read-only comparison. These captures cover this short
route, not later dungeon movement or all wall sets.

At the next forward square and a right turn, Hatari's original-STX
Champion Mirror is centered on the front wall. ReDMCSB `DUNVIEW.C`
F0107:3608,3722-3724,3755-3756,3906-3919 loads the native D1C front
bitmap and blits it without G0199 palette changes before the separate
C026 portrait. The previous native route shrank that bitmap through the
D2 palette, darkening 419 border pixels and 42 highlights. The source
route now uses the native bitmap for all D1 views. Its focused route test
and original-media regression pass; the full front frame matches Hatari
at 64,000/64,000 RGB pixels, SHA-256
`648cd1136e4a8d2b3c79f595db0926531c812b384a01f9241b5c74c8ff46bd8a`.
This verifies the visible D1C ornament and portrait at this pose; a
front-wall click and other ornaments remain open.

## Atari footprint coordinate set (2026-12-21)

The Atari footprint projection now uses G0206 set 1, as selected by STARTUP2.C. ST21 original graphic dimensions support the mapping. A focused regression covers all nine views and mirroring.

## Front inscription presentation (2026-12-21)

F0107 dispatch now bypasses the plaque for a valid D1C inscription, as in DUNVIEW.C. A focused source-plan regression fails on the previous path and passes after the change. Full image comparison remains open.

## Cross-face inscription selection (2026-12-21)

F0107 now honors a face sensor selecting the square-wide inscription slot. A synthetic source-path regression covers the cross-face case and ordinary sensors. The local FM Towns media checked did not contain this combination.
## Open fake-wall footprints

F0172 now allows existing scent footprints on open fake walls even when
the random ornament bit is clear. The focused layout regression fails
before the fix and passes on trv2 afterward. Original-frame comparison
remains open.

## Atari ST inscription selection

F0172 now skips relative rear cell zero before updating the text selection
on ST20/ST21. A focused regression fails on the previous implementation
and passes with the fix. Original-frame comparison remains open.

## F31 pressure-plate coordinate evidence (2026-12-21)

The original F31E/J executables contain the nine-zero C1500–1508 prefix
immediately before the unique G0196 signature. This matches the ReDMCSB
F31 table and the runtime's existing set 0. The byte match establishes table
identity only. Executed selection, clipping and raster parity remain open.

## FM Towns wall portrait raster coverage

The original-media graphics test now compares all 24 C026 portraits at
the C737 origin, with full and clipped destinations, for English and
Japanese F31 media. The focused run passed 493 checks. Interactive frame
comparison remains open.

## Atari status-bar right-click coverage

CSB Atari status strips now use the full C007–C010 command rectangles.
The focused M11 test passed 184 checks with eight media skips on trv2.
The previous 42-pixel boundary failed 14 checks. The test used an
incremental link with existing support archives.

## Amiga inventory spell-area input

The primary C100 command remains available with C017 open on Amiga and
FM Towns. A focused trv2 test passed 196 checks with eight media skips.
The prior Amiga guard failed four checks. Original C696 rectangles were
checked for A33 and F31E/J.

## Atari inventory spell-area input

The primary C100 command remains available with C017 open on Atari.
The input rectangle ends at y=73, one row above the painted bitmap.
A focused trv2 test passed 204 checks with eight media skips. The prior
implementation failed four checks.

## FM Towns pressure-pad clipping

The original-media test now checks the actual IMG2 dimensions for selectors
04 and 07 across all 11 views against the C696/F0635 placement oracle.
Both language editions passed the local focused media probe. The trv2
syntax check passed. Matched original final-frame comparison remains open.

## FM Towns delayed sound distance

The F31E/J C20 dispatch test now checks the party position at playback time
against SOUND.C F0064. All 24 new checks passed in an incremental trv2 link.
The incremental archive initially failed eight F31 G0407 scent checks.
Recompiling the current runtime object resolved them without source changes.
The full focused test then passed 4,065 checks on trv2.

## FM Towns English message scrolling

F0045 now flushes a pending row and clears staging before starting another
scroll. A focused trv2 test passed with multiple line feeds in one message.
The previous implementation lost an earlier row. A local probe checked 216
pixels per original CDATA/CJDATA font using the F31E routine. This does not
verify F31J rendering. Full original-media handoff and matched raster
comparison remain open.

## Inventory weight and allowed-slot source audit

Compared the live PC34 tables against ReDMCSB DUNGEON.C G0239, G0241 and
G0237. All 58 armour weights, 53 junk weights and 180 allowed-slot values
matched. F0140 water weight and content addition and the F0342/F0336
inspection and F31E consumption paths also followed the source in the
reviewed branches. The original F31E GRAPHICS.DAT item 694 contained 199
names, with a maximum length of 14 characters. This audit does not verify
all inventory types or complete interactive presentation.

## FM Towns English message wrapping

The F0047 continuation now checks the index returned by F0646 before choosing
a line break. A boundary space before LF or NUL previously created an extra
row or indentation. The new boundary tests fail on the previous code and
pass on trv2 with the correction. Original pixel raster parity remains open.

## F31 source-volume transport

The focused F31 EN/JA test now checks the non-local F0064/F0065 volume
through the M11 idle handoff into the PCM transport. The trv2 test passed
with existing libraries; the two relevant M11 functions matched the
current source. Physical audio output remains unverified.

## Amiga front-wall portraits

The A31/A35 viewport now binds the F0107 C026 portrait pass after the
front ornament, using native big-endian C696/C737 placement. Focused
placement tests and M11 syntax checks passed on trv2. The opt-in original
Amiga 3.3 test checked all 24 portraits against the decoded atlas, including
16,559 opaque and 5,713 transparent pixels. Matched interactive original-frame
comparison remains open.

## CSB Amiga message boundary spaces

ReDMCSB TEXT.C F0646 (325–363) and F0047 (1745–1775) use the byte
after a consumed wrap space to select the row. The focused Amiga message
test failed on the old trailing-space cursor and passed after the fix
both standalone and with original Amiga 3.3 Graphics.DAT. At x=306,
"AA " ends at x=318 on the same row. With LF appended, both glyphs
match the original font on the next row and the cursor resets to zero.

The A33 bottom-row LF path now has an original Graphics.DAT font regression.
At x=306, the two letters are staged in the new row, the source scroll
counter starts at six, and the cursor resets to zero. This proves the
staging state, not the displayed VBlank timing or emulator raster.

The row-one original-font assertion now indexes the A glyph as a bit address
(`ch * 8 + 3 + x`) in each 128-byte scanline, matching the other font
checks. The focused test passed with original Amiga 3.3 Graphics.DAT after
this correction. The earlier indexing checked a different font byte and
therefore did not prove the row-one glyph pixels as claimed.

A focused A33 leading-LF regression also passes with the original 3.3
Graphics.DAT font. ReDMCSB TEXT.C F0047 (1745–1756) creates the next row
before sending its empty prefix through F0046, which sets the direct-output
pending flag and row expiration. This checks message state, not a captured
emulator frame.

## CSB PC-9801 original executable pcrecomp spot check

The original PC-9801 3.1 HDM contains a FAT12 `CSB.EXE` MZ file. A
read-only analysis copy of its load module was made under `/dev/shm`.
The local pcrecomp `difftest16.py` compared six testable entry-region
instructions across 16 vectors each with Unicorn x86, and all 96 pairs
agreed. This required a temporary tool-copy correction from `unsigned long`
to `uint32_t` for the generated memory checksum, because the reference
checksum is 32-bit on this host. The unmodified tool reported spurious
memory differences. No game media or tool copy was committed. This proves
only isolated instruction lifting, not CSB runtime or visual parity.

A wider read-only check used the original (not working) PC-9801 3.1 HDM,
SHA-256 `df448f45fd6481c274091eb8a5a55d32f9da88bdc5779e4a6d0d97b10db7576a`.
Its FAT12 `CSB.EXE` is 14,680 bytes with a 512-byte MZ header and a
14,168-byte load module (SHA-256
`9c511b7fef32c4b66abad7c0647a1608379ac676d5a4498ce1999c4ab3ad5738`).
On the first 0x400 load-module bytes, a temporary pcrecomp `difftest16.py`
copy compared 170 distinct testable instructions across 16 vectors each:
2,720 Unicorn/C pairs agreed. The copy used a 32-bit memory checksum and
excluded `mov dx, cs`, whose apparent disagreement is caused by Unicorn's
required nonzero code segment versus the isolated C harness's zero segment.
The unmodified pcrecomp tool remains unfixed. No PC-9801 execution path,
video output or Firestaff frame was established by this check.

## CSB Atari Entrance C004 original-frame strips

The Atari F0797 Entrance micro dungeon now bypasses scheduled F0115 Thing
passes before the live dungeon handoff. ReDMCSB `ENTRANCE.C` F0797:63-86
constructs only empty square map data; `DUNVIEW.C` F0115:4547-4582 owns the
Thing scans. The prior presenter returned failure and cleared the whole frame
when those passes requested unavailable live Things metadata. A transient
native executable linked the current `m11_game_view.c` and `main_loop_m11.c`
objects against copies of the existing build archives, without changing that
build directory. With original Atari STX media, its closed Entrance frame
matched a Hatari capture on every one of 63,840 RGB pixels outside the
original pointer's 10x16 rectangle. The original-media regression passed on
the changed executable and failed on the older unfixed executable. The focused
Entrance viewport test, original STX C002-C004 decode check, and current
source compilation also passed. This verifies the closed frame and the fix's
regression boundary; complete current-build parity remains open in
`TODO-csb.md`.

A second original-STX boot probe applied `wait180,click:813:156,wait32` and
reported `csb-entrance-opening-13`. Its native 320x200 RGB image matched the
same step in Hatari at all 64,000 pixels, including the exposed F0797 viewport;
both images have SHA-256
`f65609de9312998fc629291e9a6ac9ad4cb0e4476fd4295a47cff061eacf4302`.
The focused original-media regression now checks this opening step alongside
the closed frame. The same transient native presenter was captured at each
opening step 1–31. Across the 50 normal-speed Hatari screenshots, 42 images
matched a native step at all 64,000 RGB pixels, including steps 1, 13 and 31.
Four captures during the moving doors differed from their nearest native
step by 39–289 pixels and had scanline seams; the first four screenshots
preceded a stable moving-door step. The regression now checks the first,
middle and final moving steps. Timing and the intermediate scanline writes
remain open.

ReDMCSB `ENTRANCE.C` F0441:830 resets the Atari pointer to (251,51) before
the Entrance wait and F0441:845-854 shows it after the F0439 fade. The native
presenter now uses the original GRAPHICS.DAT item 562 arrow at that position,
and the host cursor is hidden while the source cursor or fade owns the page.
The original-media cursor decode test passed. The closed native screenshot
now matches Hatari at all 64,000 RGB pixels, including the 10x16 pointer box;
its RGB SHA-256 is
`efbfd38e2b13a92750c5e76ce2c6d3b7c4edccba3f0a3030d4099262599b81ab`.
The regression checks the full closed image plus opening steps 1, 13 and 31.

After the source door step 31, the native game-disk path now admits its first
live F0128 frame when the opening reaches step 32. ReDMCSB `STARTUP2.C`
1444-1451 returns from F0441 and enters F0435 at this boundary. Previously
the boot probe reported `phase=inactive` but the runtime gate rejected the
viewport and the screenshot painted only 54 cursor pixels. With the handoff,
the same original-STX route paints 28,572 nonblack pixels. At the matched
pointer position, 62,103 of 64,000 RGB pixels match the stable first dungeon
frame captured in Hatari. The remaining 1,897 differences are within two
wall regions at x=60..163, y=53..123. The original-media regression now
requires the first live frame to paint at least 28,000 pixels; it does not
assert complete runtime visual parity.

ReDMCSB `DUNVIEW.C` F0128:2389-2403 fills the flipped Atari D3/D2 wall
surfaces with flesh, then copies 116 pixels from source x=11 for D3 and
136 pixels from source x=8 for D2. The native source crops now follow those
positions. The focused CSBWin layout unit test passes with boundary pixels
for both surfaces. A transient executable linked only the changed CSB
graphics object with the already verified current presenter objects; its
original-STX first live frame matches the stable Hatari capture at all
64,000 RGB pixels, SHA-256
`0ab944da87fea900de5cc43185ae8a9616f88b6fe7d9b0964f1d8bacdc7e3b5a`.
The original-media regression now checks this full frame as well as four
Entrance frames and passes locally. This proves one matched stable pose,
palette, pointer and wall set; later poses and interactions remain open.

A later original-STX Hatari capture after one forward key press matches the
native first move at all 64,000 RGB pixels, SHA-256
`155cfc575db6a4aa81e441da1da24adeb637253aba9792ccc625751046f58a55`.
The original-media regression checks this frame too. After a second forward
press, the authentic C02 utility message appears in both paths. A fast-forward
Hatari capture taken one second later had already lost the message; normal
speed captures at 0.2 and 0.8 seconds showed successive scroll stages.
The native probe shows two of the message's three lines at its terminal
frame. These captures prove the first move and message source, while the
second move's source VBlank timing remains open.

A read-only C015 timing probe used the original Atari font retained by the
native original-STX runtime and the exact C02 utility text decoded from that
disk. ReDMCSB `TEXT.C` F0045/F0046 and Atari VBLANK.C scroll the staged row
one scanline per VBlank. After 21 modeled VBlanks, the probe's complete
320x28 message-area pixel occupancy matches the normal-speed Hatari capture
at all 8,960 pixels. The native fast boot probe's two-line area matches the
same model at VBlanks 7–14, also at all 8,960 pixels. The initial text
difference was capture timing, not a missing C02 event. Later message
expiration and gameplay poses remain unverified.

A subsequent RGB check of the normal-speed original-STX Hatari frame
after the second forward step matched the source model at VBlank 18 on
all 8,960 message-area pixels, including black and RGB 238 white. The
current native original-STX boot frame matched that model's initial
message bitmap shifted down three scanlines on all 8,960 pixels. This
confirms the rendered glyph colors and vertical phase of these two
captures; it does not synchronize their presentation clocks or verify
later expiration.

A focused current-source decoder check read C002, C003 and C004 directly
from the original STX's GRAPHICS.DAT. Their decoded dimensions were
128x161, 128x161 and 320x200. Mapping C004 through the source Atari
Entrance RGB3 palette matched the stable Hatari game image at every pixel
of rows 0–29 and 191–199, a total of 12,480 RGB pixels. The Hatari strip
RGB SHA-256 is `c68c4ae8aefd9af9574258228ce2bcd5ae0505983520b21684a13dd8dceb7739`.
The focused decoder was compiled locally with only its required source
modules, and all media and generated pixels stayed in transient memory.
This verifies those uncovered background rows, not the doors, viewport,
menu labels, fade timing or full native presented frame.

The same original STX C004 background, overlaid with C002 at x=0..104
and C003 at x=105..231 on rows 30..190, follows the closed-door
`m11_csb_atari_st_entrance_doors(0)` geometry. With the source RGB3
palette, it matched the stable Hatari Entrance frame at all 63,840 pixels
outside rectangle x=251..260, y=51..66. That rectangle contained all
83 differences and coincides with the emulated mouse pointer. The raw
RGB SHA-256 outside it is
`ebf5781f7bd589f189b4931813fee31230961db7ded6f4e7428fe4845a9a7d6d`.
This verifies source asset decoding, closed-door placement and palette
against one original emulator frame. It does not prove Firestaff's live
presenter, opening animation, pointer raster or input behavior.

A normal-speed Hatari click sequence also accepted the Prison control and
captured 50 frames during the original Atari door opening. The source
`ENTRANCE.C` F0438 closed/opening door geometry, applied to authentic
C002/C003, matched every door-covered RGB pixel in 45 captured frames.
Those exact captures include steps 0–17, 20–24, 27–28 and 31. Five
intermediate captures had 19–556 door-pixel differences from their nearest
single step and are not counted as exact step matches. Row-wise comparison
showed the newer step above a scanline seam and the prior step below it.
The seams were at y=181, 182, 188, 185 and 178, with 11, 3, 6, 2 and 3
residual pixels respectively on the transition rows. This supports a
partially updated emulator screen during the copy. It verifies the visible
door layer in the exact captures, while the revealed F0797 viewport and
frame timing remain open.
## Atari Champion Mirror candidate panel

Clicking the front Champion Mirror now opens the original C040 candidate
panel over C017. ReDMCSB `REVIVE.C` F0280, `PANEL.C` F0346/F0355 and
`STARTUP2.C` F0456 determine the overlay, inventory clear box and disabled
menus. The checkerboard uses the parity seen in the original ST frame.
The focused local hatch test passes. An original-STX boot regression checks
the C040 center, disabled spell area and movement arrows against stable
Hatari captures at every RGB pixel. The complete candidate frame still has
314 differing pixels at this stage. A follow-up draws original C201 from
the action icon atlas before the action hatch; its 20x35 region now matches
Hatari exactly and the full-frame difference falls to 269 pixels. Status,
inventory and pointer details remained open at that stage. ReDMCSB
`CHAMDRAW.C` F0292 and `DATA.C` G0048/G0049 place the eye and mouth
frames at x=11/55 and append ` KG` to the load value; both now match the
original frame. F0292 also clears the 67x29 candidate status box before
the portrait is drawn. Restoring that order and the F0456 candidate pointer
hotspot gives a 64,000/64,000 RGB pixel match for the first stable Hatari
candidate frame after the front mirror click. The original-STX regression
checks its full RGB SHA-256; subsequent panel actions and pointer motion
remain unverified.
## Atari Champion Mirror Resurrect choice

ReDMCSB `COMMAND.C` C160 accepts the front mirror's Resurrect choice.
`CHAMDRAW.C` F0291 places the status hand frames one pixel above and left
of G0030 slot coordinates, and their icons start one pixel inside those
frames. The Atari F0073 pointer uses the corresponding post-admission
hotspot. A stable Hatari frame after releasing the C040 click and choosing
Resurrect matches the native original-STX frame at all 64,000 RGB pixels,
including both hands and the pointer. The original-media regression checks
the full frame hash. A forward command at the front mirror keeps that same
frame, and the next right turn matches a stable original Hatari dungeon
frame at all 64,000 RGB pixels. One forward step into the newly faced
corridor also matches Hatari at all 64,000 RGB pixels. A single longer
Hatari session captured four further forward steps, each matching the native
original-STX frame at all 64,000 RGB pixels. Their raw RGB SHA-256 values,
in order, were `087d50a3f1ca354467e6d8ae3d0ea4d4a041008894cf4a6ef15123d1ed82ea6b`,
`04357d24f67079a732ef5ac3da7e5fa2d8440578e76c88f87ba7cb1ec5ac4bf5`,
`347b4a81f92d8720a52354d34734ecb3140b542caad3533b55fc6074346cc755`,
and `5988e0716f6945e2a53ed86a4230c82d2a2d0f401237de0c9aaf6660b509a593`.
The original-media regression retains the farthest step and passes with the
current native renderer. Reincarnate, Cancel and later dungeon routes remain open.
## Atari Champion Mirror Reincarnate form

ReDMCSB `REVIVE.C` F0281 clears the inventory name strip, overlays
original C027 with C04 transparency, prints its guides and starts the
gold cursor. The Atari renderer now presents this form after C161. A
stable original-STX Hatari capture and the native Reincarnate capture
match at all 63,391 RGB pixels outside the pointer rectangle
x=184..204, y=107..135. The original-media regression checks that
masked hash. The 99 differing pixels are within that pointer area;
its synthetic placement, longer typing, confirmation and later frames remain open.
An original Hatari `A` keypress and a native C027 on-screen `A` click now
match at every RGB pixel outside their two distinct mouse-pointer regions.
This verifies the first name glyph, following cursor cell and unchanged
form surface. Hatari `AT` and then Backspace also match the native C027
on-screen controls outside their synthetic pointer regions. These checks
cover a second glyph, cursor advance and erasure. Selecting OK after `A`
returns to the dungeon in both versions, matching every RGB pixel outside
the 23x24 hand-pointer rectangle. Hatari Enter followed by title `T`
also matches the native C027 title-control and `T` clicks outside the
synthetic pointer region. The boot-probe `key:return` route had mapped to
generic ACCEPT, incorrectly selecting C027 OK. It now uses the live SDL
keydown route, following `REVIVE.C` F0281:535-545. An original-STX probe
using `key:return` then clicking `T` matches the Hatari title frame outside
the pointer area, with the same masked RGB SHA-256 as the on-screen control:
`5bebb87b5f1f2285d415858ae90dfed2c1060d7098ad61743f05b54b40bba06f`.
Exact pointer placement, a physical keyboard trial and later edits remain open.
The boot-probe grammar now accepts `key:backspace` and routes it through the
same SDL rename keydown handler. The former grammar rejected the token.
With original STX media, `AT` followed by scripted Backspace matches the
on-screen C027 Backspace and the original Hatari image outside pointer
positions; the masked RGB SHA-256 is
`b9526cd82a448439ad68106dd91936e6fefcd13a1a75287bd4810771859ebcff`.
ReDMCSB `REVIVE.C` F0281:535-545 ignores Return while already editing the
title. The host keydown gate had instead treated that key as C027 OK and
closed the form. It now sends carriage return through the same F0281 field
rule in both name and title. The focused gate test passes 90 checks; with
original STX media the native title frame stays identical after Return and
continues to match the previously captured Hatari title frame outside the
pointer mask. The previous native build fails this frame check. A later
Hatari run reached C027 and captured the title `T` frame immediately before
and after a second Return. Both full 320x200 RGB frames were identical,
SHA-256 `59009a28b3ce5057470a370d4ce3620a1ac6ace2b4ecba3e7b9fd314173f6a51`.
The native post-Return frame matches both outside the synthetic pointer mask.
In a separate Hatari run, F0281 title Backspace erased `T` and a second
Backspace returned to the name and erased `A`. The native original-STX
captures match both emulator frames at all 62,656 RGB pixels outside the
pointer mask x=184..215, y=107..148. Their masked SHA-256 values are
`c9dc29eb10914a2df4c99ee6a21991c980200e065c610c732d692636ec6c4e79`
and `67d05f39cdc38687f27df3969d2ecdb1a88019e14e1bbeff178e6a7f097a0d8d`.
The 190 differing pixels in each comparison are confined to the two
synthetic pointer positions. The original-media regression checks both states.
Moving the native probe pointer to the original hotspot at source (190,111)
removes those differences without changing the renderer. The title `T`,
title Return, first Backspace and second Backspace frames now each match
their stable Hatari captures at all 64,000 RGB pixels, with raw SHA-256
values `59009a28b3ce5057470a370d4ce3620a1ac6ace2b4ecba3e7b9fd314173f6a51`,
`59009a28b3ce5057470a370d4ce3620a1ac6ace2b4ecba3e7b9fd314173f6a51`,
`10eba7d6cbb29b7c454691ed6c8a4c5194b94baa890d49d6511700beb9bd96d0`
and `0415a4956cc01ffb305665a142c88f83c2ea3bb6b6142151ecf7ab07008adee4`.
The original-media regression now checks the full frames.
The same matched hotspot also removes the pointer difference from the
initial empty C027 form, first `A` glyph and name-to-title Return frame.
Each native original-STX frame matches its stable Hatari capture at all
64,000 RGB pixels, with raw SHA-256 values
`0415a4956cc01ffb305665a142c88f83c2ea3bb6b6142151ecf7ab07008adee4`,
`7683c5983328e901cddab588dac0b713a7b1de4007e6b096506773faccdeed23`
and `10eba7d6cbb29b7c454691ed6c8a4c5194b94baa890d49d6511700beb9bd96d0`.
The original-media regression now checks all three full frames.
ReDMCSB `REVIVE.C` F0281:529-530 advances to the title field after the
seventh name character. A stable Hatari run entered seven `A` characters;
the native original-STX C027 frames matched every emulator frame at all
64,000 RGB pixels, including the seventh frame's title cursor. The seven
raw RGB SHA-256 values were
`7683c5983328e901cddab588dac0b713a7b1de4007e6b096506773faccdeed23`,
`70bb4cca8d878a28d0c09ec69798aa537167df95845f47cbd213e281c5b59b39`,
`b87a98aa148948ca9fec73535a16ca3dd3bd705cf39ffcfdf99a675d7087f1be`,
`b3151bcae9a3602889c444ef0e62592ae12e006b2b6ba886031e5dc8a079553f`,
`ce5d0629f3ddd45f1ab389e1ebdeca4d6301cbdf65c9af41482bd3ca813b726d`,
`a38dfad3e3fea096d52269661c6e0b6e8a254d16d7bffa28abc72a06374fdf7d`
and `539163e53abcd0c4aa0b197926b493f11aec993afaefc7920a1a7b4c678f6b14`.
The original-media regression retains the seventh boundary frame.
ReDMCSB `REVIVE.C` F0281:427,521 limits the title to 19 characters.
Starting from the seven-character name, a stable Hatari run entered 20
more `A` keys. The eighth through 27th overall frames each matched the
native original-STX image at all 64,000 RGB pixels. The eighth began
the title, the 26th filled its 19th cell, and the 27th left the image
unchanged. Their raw RGB SHA-256 values were
`be9a09945ab1a9f5b75dc8bdd9b661595cef4c72f26a064caba3cdeb1e5f0e11`,
`11bda0c89f67d7e04ea35e5c075132a2922753f09f41799e191a561f1fc03509`
and `11bda0c89f67d7e04ea35e5c075132a2922753f09f41799e191a561f1fc03509`.
The original-media regression checks those three boundary frames.
ReDMCSB `REVIVE.C` F0282:745-766 routes C162 Cancel to close the
temporary candidate panel and remove the candidate champion. A stable
Hatari Cancel capture and the native original-STX frame match at all
64,000 RGB pixels after aligning the pointer hotspot. Their raw RGB
SHA-256 is `2d18c161bb6b3d4f831ab078173b8516762153acd1b8d58283b671f9de20742c`.
The original-media regression checks the complete result frame. Later
movement after Cancel remains open.
ReDMCSB `REVIVE.C` F0282:745-766 clears the candidate ordinal on C162.
After the verified Cancel frame, clicking the same front mirror reopened
the C040 candidate panel in Hatari. The second panel frame was identical
to the first at all 64,000 RGB pixels, SHA-256
`d59472e49205e5c4aebe365a4971bc86fe8c853d0d8c99cab11701266beafa7f`.
The native original-STX path matched that second frame exactly. A local
Hatari capture script checked the candidate and Cancel frame hashes before
accepting the reopen capture, avoiding discarded clicks in earlier runs.
The regression now checks the full reopened frame. Later movement after
Cancel remains open.
F0282 C162 restores the empty-party dungeon controls. From the stable
Cancel result, an original Hatari forward command remains blocked by the
front mirror. A right turn and one forward step then enter the corridor.
The native original-STX frames match all three emulator captures at all
64,000 RGB pixels, including the pointer. Their raw RGB SHA-256 values
are `2d18c161bb6b3d4f831ab078173b8516762153acd1b8d58283b671f9de20742c`,
`be590d23d629b5e8b0f26f93e7a9d866faa2f0c57c5be41eae681f9fe02846a2`
and `bdb88b4f89ed30d27fabfe952087dfb14aedca150137fa803d56a1caff2ff137`.
The original-media regression checks all three. Later dungeon movement
without a champion remains open.
ReDMCSB `CLIKMENU.C` F0366 permits the empty party to keep moving after
C162. In a stable Hatari session, four further forward steps after the
first Cancel corridor step and a right turn at the corridor end matched
native original-STX frames at all 64,000 RGB pixels each. The raw RGB
SHA-256 values were
`0cc253c675ccccc1d8c5083a81a2b1aca44271db6082d45db2408ae92bc8b2c6`,
`c46fdc051cee9ee816aadd5d5a19342a5af0ebc5dc87837e8efaea54405dfd12`,
`ae6b164c4286ce9132a36baf6dadbdbbf4eece054e1fd2ddd58588ee82c99d7c`,
`eef5c475def444c0b08edbdbfca4e6c3f85567c8c4ade032b3610d9bac903608`
and `37611bfbc254b4cb725a6a18be9ce7f1427bec66d6ba6b3c48d385e168717fe6`.
The original-media regression retains the final right-turn frame. Other
branches and interactions remain open.
## Atari rest pointer and full frame

ReDMCSB `COMMAND.C` F0380:2344-2352 closes the champion inventory, sets
resting mode and switches the mouse input to the C146 wake list. Hatari's
first stable rest frame after Resurrect and the inventory C145 click shows
the arrow pointer. The native Atari renderer had kept the dungeon hand,
leaving 143 differing RGB pixels while the HUD and rest text matched.
Forcing the original arrow during rest and aligning the pointer hotspot
at source (195,40) gives a complete 64,000/64,000 RGB pixel match with
original STX media, SHA-256
`669ecaa37d64efbbb36d39f35f4bd17dfde5e95b18830108fa61e57bd57acb66`.
The original-media regression checks this complete rest frame. Rest timing
and other pointer positions remain open.
ReDMCSB `COMMAND.C` G0450 C146 wakes on a viewport click. A stable Hatari
frame after that click restores the dungeon and hand pointer. The native
original-STX frame matches it at all 64,000 RGB pixels after aligning the
pointer hotspot at source (195,40), raw SHA-256
`b1ba24271beb9b293baf24590e55e2d6548ed93bebfc2dd66e7dba08170283e6`.
The original-media regression checks the first wake frame. Longer rest
timing and other pointer positions remain open.

## Atari mirror recruit food and water

ReDMCSB `REVIVE.C` F0280:184-185 initializes a recruited champion's Food
and Water with two consecutive `1500 + RANDOM(256)` draws. The native CSB
runtime had assigned 1500 to both. It now consumes the live dungeon RNG
stream when available. A seeded boot-handoff test verifies both values and
the resulting seed. The test binary passed, and the original-STX Entrance,
Mirror, Resurrect, Cancel, rest and wake frame regression still passed.
In the first Hatari inventory comparison, the native water bar's differing
pixels fell from 82 to 14 after the fix; this capture does not establish an
identical initial RNG seed between Hatari and the boot probe.

## Atari inventory status box reset

ReDMCSB `CHAMDRAW.C` F0292:779-815 clears the selected champion's C151
status box to C12 before `PANEL.C` F0354 paints its portrait when inventory
opens. The native Atari inventory path restored the portrait without this
clear and left 77 RGB pixels of the old gold name at the top edge. Clearing
the C151 box for the selected inventory owner removes those pixels. The
first original-STX Hatari inventory and native frames now differ at only
69 RGB pixels, all in the Food and Water bar tips at source x192-201.
The original-media regression compares the full frame outside a bounded
10x32 mask around those tips; other Mirror and dungeon frames remain
covered by their exact full-frame hashes.
In the original Hatari session, pressing F1 again closes the inventory and
restores the first Resurrect frame at all 64,000 RGB pixels, SHA-256
`e4d7a453bcf8c8ba2861cb3ba79199e1f2a4ca7322c07be50bf0d5acdda930a4`.
The native original-STX boot probe matches that complete closed frame. The
regression now checks the open and closed states in sequence. This does not
resolve the independent sessions' Food and Water RNG seed mismatch while
inventory is open.
ReDMCSB `COMMAND.C` F0380:2180-2184 accepts an F-key inventory index only
when it is below the party champion count. With just the first Mirror recruit,
F2 leaves the closed dungeon frame unchanged in Hatari and in the native
original-STX probe at all 64,000 RGB pixels. F2 while that recruit's inventory
is open leaves the panel selected in both; outside the bounded bar-tip area,
the native and Hatari frames match. The emulator's bar tip itself changed by
14 pixels between its F1 and F2 captures, so that comparison does not prove
bar timing or RNG state parity.

## Atari frozen viewport pointer

ReDMCSB `COMMAND.C` F0380:2383-2438 switches to the C148 frozen-game input
list after Escape and restores the normal list on the next Escape. The first
original-STX Hatari frozen frame uses the arrow pointer over the viewport;
the native Atari path had retained the dungeon hand. Selecting the arrow
while frozen removes the 123 differing pointer pixels. The complete frozen
frame now matches Hatari at all 64,000 RGB pixels, SHA-256
`3d7d8d66b24e5e02789d245b968749d40b44bfec21ca75564e2b8171da2b7494`.
The second Escape restores the original Resurrect frame at all 64,000 pixels.
The original-media regression checks both frames. Other freeze entry points
remain open. With the first recruit's inventory already open, Escape produces
a frozen frame that matches Hatari at all 64,000 RGB pixels, SHA-256
`56123e526ea68b679f8e44b1864a892c5b19d3e7f28fdbf0af7abaa5b053a587`.
The next Escape restores the same selected inventory panel outside the known
10x32 Food/Water bar-tip zone. The original-media regression checks both
states. The bar-tip RNG and timing mismatch remains open.

## Atari candidate unfreeze pointer

ReDMCSB `STARTUP2.C` F0456:383 sets the arrow when disabling menus.
`COMMAND.C` F0380 C147/C148 freezes and unfreezes the candidate screen;
`STARTUP2.C` F0457:425 calls F0069 to choose the pointer again. Original
STX Hatari uses the arrow in the candidate's first and frozen frames, then
the hand over Resurrect after unfreeze. The native view had kept the arrow.
The candidate pointer now follows that menu transition, and a new candidate
starts with the arrow again. Native original-media frames match Hatari at all
64,000 RGB pixels while frozen (SHA-256
`019ead4900a22063c62af63b60c6c17e7a7adca679a90c5bda4e10488b89e89d`)
and after unfreeze (SHA-256
`0b7901b5b00824ec091fdd0a3fb7a5d256480f99f21c6228c37200d7acf5be6f`).
Other pointer locations and repeated freeze cycles remain open.

## Atari post-recruit left corridor

ReDMCSB `COMMAND.C` G0459 maps Atari numeric pad 4 to C001 turn left.
From the first Mirror Resurrect result, original-STX Hatari and the native
runtime match the complete 320x200 left-turn frame at all 64,000 RGB pixels,
SHA-256 `a73e482bc5f061adf1bf9d86b9cfeee77f7d7827f54d2a39aa9ab749d0b9e709`.
The first forward command reaches the adjacent wall view; four more forward
commands are blocked there. All five Hatari frames and the matching native
frames share full-frame SHA-256
`acb41bc6442ca3a1302539de1c330ccf5869df90b11c14c7bb7fcbb92a4bd9cc`.
The original-media regression checks the turn and final blocked result.
Other movement routes after recruitment remain open.

## Atari fresh-game RNG seed

ReDMCSB `BASE.C`:180 initializes Atari S20/S21 `G0349` from TOS `Random()`;
its PC/I34 branch starts at zero and the F31 branch starts at 31459. Native
CSB had applied the PC zero seed to Atari too. Fresh Atari runtime boot now
uses a changing host clock value before the first source F0027 draw. Saved
games still restore their persisted RNG state. Two independent original-STX
native boots produced different first-recruit Food/Water bar-tip hashes
(`7d1b89bcfcaf61aa930c20028a9b2d2c300356216a14f4de28543cb5c46b59a3`
and `a6a1b081ba43dde337f4619e7c9799e0b37b84f45c902d4d3e75defc41465437`),
while both full frames outside the established 10x32 tip mask matched the
Hatari capture. The complete original-STX Entrance/Mirror regression passed.
This verifies a changing seed reaches the recruit bars, but does not prove
the host clock produces the same TOS `Random()` value or call history.

## Atari live SDL Mirror admission

The normal SDL game loop now has a separate original-STX regression for the
first Mirror Resurrect. It waits for the real title-to-Entrance and
Entrance-to-runtime transitions, moves to the front mirror, and confirms
the candidate through normal click dispatch. The debug state reaches one
champion with the first recruit as leader. Its complete 320x200 frame matches
the original Hatari Resurrect capture at all 64,000 RGB pixels, SHA-256
`e4d7a453bcf8c8ba2861cb3ba79199e1f2a4ca7322c07be50bf0d5acdda930a4`.
This verifies the live frontend route in addition to the deterministic boot
probe. The same normal SDL loop now opens F1 inventory. Its full original-STX
frame outside the previously bounded 10x32 Food/Water bar-tip zone matches
Hatari, SHA-256
`b4ca2604edee2bba054b591210517edb32001f64a80cd601b490b26d9ad598cb`.
This verifies the live F1 key and panel route; exact bar lengths, later
champions and physical display input remain open.

## Atari C027 Escape input list

ReDMCSB `REVIVE.C` F0281:599-604 installs the C027 keyboard list from
`COMMAND.C` G2046:723-783. It has no C147 Escape binding. The local C027
host route also ignores Escape; the original-STX Hatari and native frames
remain identical at all 64,000 RGB pixels after that key, SHA-256
`7dced01090e86c8d3e663cdf4d1d2853b68889beec0b82491e915deefdeaabc7`.
The original-media regression checks this modal input boundary. Other keys
outside G2046 remain unverified.

## Atari empty Reincarnate name gate

ReDMCSB `REVIVE.C` F0281:622-624 accepts C166 OK only after at least one
name character, or while editing the title after a nonempty name. In the
original-STX Hatari C027 form, clicking OK with an empty name leaves the form
open. The native original-media frame matches all 64,000 RGB pixels with
the pointer over OK, SHA-256
`4d7eadecb0b8aa720382905a33a184c51c1c9ccf728a08dac7e97929e973ac8c`.
The original-media regression checks this rejection; acceptance with a
nonempty name remains covered outside the previously documented pointer
region. Other name-edit combinations remain open.

## Atari C027 physical text-input session

ReDMCSB `REVIVE.C` F0281:515-529 accepts keyboard characters while the
Reincarnate form is open. The live SDL host now keeps text input enabled for
that form, alongside the launcher and CSB Utility editors. A boot-probe
`text:A` token uses the same C027 host character consumer; paired with
`key:a`, its first-name frame matches the recorded Hatari scancode-30 frame
at all 64,000 RGB pixels after aligning the pointer hotspot. The full
original-STX Entrance and Mirror regression passed with this path included.
The separate normal SDL-loop original-STX regression waits for the real
Entrance and runtime handoffs, replays a keydown plus text-input event, and
matches Hatari's full C027 typed-A frame. It verifies the event route in
the running frontend; a hardware keyboard and display-focus trial remains
open.

## Atari live Escape frame after Mirror Resurrect

The normal SDL title, Entrance, Mirror Resurrect and C147 Escape route now
has a Hatari frame regression. ReDMCSB MOVESENS.C F0276 prints the
entrance DB2 on the first step; TEXT.C F0044 expires it. After matching
the settled message state, the complete frozen frame matches the original
STX Hatari capture at all 64,000 RGB pixels. The focused original-media
live test also checks the first Resurrect frame and F1 inventory. This
does not establish intermediate C015 timing parity.

## Atari entrance DB2 text frame

ReDMCSB MOVESENS.C F0276 prints the original utility DB2 when the empty
party enters (9,2). The normal SDL runtime at tick 1 matches the original
STX Hatari capture at all 64,000 RGB pixels, including all three C015
message rows. The focused original-media live test proves that frame;
later scrolling and expiration timing are still open.

## Atari entrance DB2 expiration frame

ReDMCSB `TEXT.C` F0044 expires the C015 instruction rows after their source
tick lifetime. A stable original STX Hatari capture after the second forward
step has a cleared C015 area. The normal SDL runtime with the same empty-party
pose and settled clock matches its entire 320x200 frame, SHA-256
`fc45dee4a7eac94e7434ba4308e7c8298f15a5a13e28a39b6730ba7326cc9d15`.
The focused original-media live regression covers the initial complete text
and this expired state. It does not prove intermediate scrolling cadence.

## Atari entrance DB2 intermediate scroll raster

ReDMCSB `TEXT.C` F0045 scrolls C015 after the second entrance step. A
normal-speed original STX Hatari capture and the native original-media boot
probe match one intermediate 320x28 message surface at all 8,960 RGB pixels,
SHA-256 `11c9706126436a89c9963b1345f019411fa9d4b0efe8971e970174ac81fb8e91`.
The focused Entrance regression checks this raster stage. The two captures
were not synchronized to the same VBlank, so cadence remains open.
The boot-probe original-media regression also brackets the C015 expiry:
`wait69` retains that original intermediate surface and `wait70` matches
Hatari's cleared 8,960-pixel surface. This verifies the scripted boundary,
not the visible timing of every intermediate scroll frame.

## Atari post-Cancel side corridor

After C162 Cancel, the empty party can turn toward the east passage after
three northbound steps. ReDMCSB CLIKMENU.C F0366 admits the turn and
movement. The original STX Hatari and native original-media frames at
(10,6) match at all 64,000 RGB pixels. This verifies that route and
presentation, not later rooms or other dungeon branches.

## Atari post-Cancel east passage checkpoint

ReDMCSB `CLIKMENU.C` F0366 admits the empty party's continued movement from
the post-Cancel side corridor through (13,7). An original STX Hatari capture
and the native original-media regression match the entire 320x200 frame at
(13,7), SHA-256
`039797376b0d668becf219501010a980d73be8ba65a2c49afe2ab10ba5bfd0a6`.
The focused Entrance and Mirror original-media test passed with this checkpoint.
The next step at (14,7) is verified in the wall-ornament correction below.

## Atari Champion Mirror D2 coordinate

The D2 Champion Mirror G0205 set 5/view 6 coordinate is X1=147 in the
native Atari table. ReDMCSB `DUNVIEW.C`:1061's visible C initializer belongs
to MEDIA353, which excludes S20/S21, and has X1=148 at that slot. A
temporary X1=148 build differed from the original-STX Hatari D2 capture at
39 RGB pixels; X1=147 matches all 64,000. The existing original-media
Mirror regression locks this Atari-specific coordinate. Other G0205
coordinates remain subject to matched-edition verification.

The focused original-media C558 test compares the entire 8x13x6 G0205
table against the authentic English Atari STX GRAPHICS.DAT item 558. All
624 bytes match uniquely at item offset 2410. This verifies the table bytes,
including the Champion Mirror D2R coordinate and the three Atari-specific
wide D3 entries. It does not prove that every coordinate is exercised or
drawn correctly in gameplay.

The same original C558 check now matches all 60 G0194 selector bytes at
offset 3146 and both 16-entry G0198/G0199 palette tables at offsets 3106
and 3090 after reversing the native `/10` normalization. This proves these
Atari ornament data tables against the selected original STX item, while
other on-screen placements still need matched emulator frames.

The authenticated C558 item also matches the shared G0206 floor coordinate
table (162 bytes at offset 2248) and G0207 door ornament coordinate table
(72 bytes at offset 2176). The focused original-media test checks all six
ornament tables. These byte matches do not establish complete rendered
floor or door parity.

## Atari F3R1 wall ornament palette

ReDMCSB `DUNVIEW.C` G0198 (MEDIA379, line 1042) maps original D3 ornament
colors 13 and 15 to indices 1 and 2. The native table had mapped them to 2
and 13. At the empty-party east passage (14,7), graphic 208's color 15
therefore left 18 light-gray pixels instead of the original dark gray.
Hatari's resident graphic 88 matched the native decoded bytes, isolating the
difference to the overlaid ornament. With the source table restored, the
original STX Hatari and native frames at (14,7) match all 64,000 RGB pixels,
SHA-256 `5399eb7bfe5be8b249fbf7437c3b85aff151930961d1b8beaf4795452b4e6a6d`.
The focused table test and full Entrance/Mirror original-media route pass.
Other wall ornaments and later dungeon cells remain open.

## Atari post-Cancel south passage

After the corrected east-wall frame at (14,7), the empty party can turn
right and walk three cells south under ReDMCSB `CLIKMENU.C` F0366. Hatari
and the native original-STX boot probe match at the turn and each step.
The focused regression retains the final (14,10) full-frame checkpoint,
SHA-256 `512deeea4da75536a8457402d7ffcd80c99fa043be632110642ff672f3d3fec7`.
This verifies the selected route and 64,000 RGB pixels, not the next cells
or other interactions.

## Atari post-Cancel southwest passage

ReDMCSB `CLIKMENU.C` F0366:180 processes the empty party's further south
step to (14,11), west turn and step to (13,11), then south turn and step to
(13,12). Original STX Hatari and the native boot probe match all 64,000 RGB
pixels at each stable step. The focused original-media regression retains
the final (13,12) full-frame checkpoint, SHA-256
`82ecb7aa575380fce01cf484b19141c6b8c3e847f578966247548fcc6bab21e9`.
Later cells and other interactions remain open.

## Atari post-Cancel south end

ReDMCSB `CLIKMENU.C` F0366:180 moves the empty party twice south from
(13,12) to (13,14), then blocks two further forward commands at the wall.
The original STX Hatari and native boot-probe frames match all 64,000 RGB
pixels at (13,13), (13,14), and after both blocked commands. The focused
original-media regression retains the final (13,14) frame, SHA-256
`0bec69affbe4180a693b930e5510bdbee5f8fb9d55237b354436f89f58047e43`.
Other turns and interactions remain open.

## Atari post-Cancel west end

ReDMCSB `CLIKMENU.C` F0366:180 admits two west steps from the south end
at (13,14), then blocks the third at (11,14). The original STX Hatari and
native boot-probe frames match all 64,000 RGB pixels after the turn, each
open step, and the blocked command. The focused original-media regression
retains the final full-frame SHA-256
`4333120cba0ef4821a896b4d82feb2e31e859a3107d5db1c6152811c3d1ddfdf`.
The northbound route and other interactions remain open.

## Atari post-Cancel north return

ReDMCSB `CLIKMENU.C` F0366:180 admits a north turn and two steps from
(11,14) to (11,12). The native boot probe reports `party=11,12,0` after
those commands. Its complete original-STX frame matches the corresponding
Hatari capture at all 64,000 RGB pixels, SHA-256
`0bec69affbe4180a693b930e5510bdbee5f8fb9d55237b354436f89f58047e43`.
This stone raster also occurs on the earlier south passage, so the state
assertion verifies the native destination. Hatari coordinates were not
read independently. Later routes and interactions remain open.

## Atari ST CHAOS title zoom sampling

ReDMCSB `BLTSHRNK.C` F0129's Atari assembly (lines 252-276) starts both
16.16 sampling accumulators at half a truncated source step plus 32767.
The native ST game title had started the horizontal accumulator at zero.
The corrected `TITLE.C` F0437 C425 zoom matches normal-speed Hatari captures
at three sizes (224x56, 256x64 and 288x72) for all 64,000 RGB pixels per
frame. The completed C426 title also matches. The focused VBlank cadence test
and the original-STX title zoom test pass. These checkpoints verify the
sampled title rasters; the intervening fade timing remains open.

A later normal-speed Hatari capture adds the smaller C425 zoom, the early
C426 STRIKES BACK overlay, two F0436 title fade levels, and two F0441
entrance fade levels. All six full 320x200 RGB rasters match the native
boot-probe's corresponding source stages. The expanded original-STX test
passes ten checkpoints. This compares source-stage pixels; matched wall-clock
cadence and every intermediate VBlank remain unverified.

Two earlier normal-speed Hatari `Presents`/dark-transition captures also
match the original-STX native boot probe at all 64,000 RGB pixels, at source
stages 17 and 1 respectively. The focused title test now checks twelve
full-frame checkpoints. These are raster matches at selected source stages;
the actual time between stages remains open.

## Atari ST entrance door presentation cadence

ReDMCSB `ENTRANCE.C:171-262` F0438 composites the 161-row door image and
copies it to the ST screen before a VBlank wait. Hatari's original ST 2.1
disk trace measured a median 161 ms between step starts (range 120–219 ms),
while the host's PAL-only 20 ms scheduler opened the doors about eight times
faster. ST20/ST21 door-opening steps after the first now use a rounded 160 ms
presentation interval. Title, credits, and the switch delay retain 20 ms.
The focused startup cadence test passes for both Atari profiles and speed
settings. The original-STX Entrance/Mirror frame test also passes, confirming
that the selected door and later dungeon rasters remain unchanged. Exact
wall-clock parity for a full new recording and other Atari configurations
remains open in `TODO-csb.md`.

A temporary diagnostic build logged `SDL_GetTicks()` only when the live
original-STX door step changed. The normal SDL script entered all 31 steps;
its 30 consecutive intervals were 160–161 ms, and step 1 to 30 took
4.641 s. This verifies the actual host scheduling with original media,
without asserting that Hatari's variable per-step timing is reproduced.
The diagnostic source, executable, and log stayed outside the repository.

The normal SDL original-STX regression's first entrance-text capture needed
13 s instead of 8 s after the longer F0438 animation. At 8 s the full-frame
Hatari hash failed; at 13 s the unchanged tick-1 C015 hash passed. The full
test then passed the settled message, Mirror Resurrect, F1 inventory, and
Escape frame checks against their original Hatari captures. The timing
adjustment changes only the test's capture deadline.

## Atari C558 floor and door selector bytes

The focused original-STX C558 ornament test now checks G0195's nine floor
coordinate selectors at offset 3136 and G0196's twelve door selectors at
offset 3124. Both arrays match the Atari values used by the production
F0108/F0109 ornament planners, which differ from the PC34 tables. The
test also continues to check complete G0205/G0206/G0207 coordinates,
G0194 selectors and G0198/G0199 palettes against the authenticated
GRAPHICS.DAT record. The local original-media run passed. A natural
Hatari floor or door ornament frame remains open for visual comparison.

The production Atari F0108/F0109 planners now read those selectors from
`csb_v1_atari_st_ornament_selectors.h`, the same arrays checked against the
original C558 bytes. The focused CSBWin layout unit and original-STX C558
CTest cases both pass. This binds the byte-level evidence to the live
selection logic without adopting the differing PC34 selector values.

A read-only local probe loaded `DUNGEON.DAT` directly from the original
English ST 2.1 STX through the production loader. Map 0 and map 1 both
reported zero ordinary and zero random floor ornaments. This bounds what
that particular campaign can show; the exceptional F0108 front-wall path
and natural door ornament pixels remain unverified.

An empty-party original-STX route from the previously matched (14,7)
passage reaches (17,6) facing the C05 button door at (18,6). Hatari and
the native boot probe match all 64,000 RGB pixels in the final frame;
the focused Entrance/Mirror test records the checkpoint and party pose.
The production loader reads that door's word as `0x0060`, with switch set
and ornament ordinal zero. The same read-only map scan found
ornament-ordinal-one doors at map-0 (19,2) and (1,14), which remain the
natural G0196 visual targets.

ReDMCSB `CLIKVIEW.C:F0377` checks for a leader before admitting the
front-door button action. At the same (17,6) pose, Hatari's empty-party
button click leaves the door shut, and a following forward input is
blocked. With the pointer aligned at source (167,82), the native
original-STX result matches the complete Hatari frame at all 64,000 RGB
pixels. The focused route regression includes this rejected-click state;
the admitted button action is checked with a recruited champion below.

After recruiting the first Mirror champion, the same original-STX route
reaches (17,6) with a leader. `CLIKVIEW.C:F0377` admits C05 and schedules
`F0268`'s door toggle. The stable open-door frame at (17,6) and first
forward frame at (18,6) match Hatari at all 64,000 RGB pixels, including
the aligned button pointer. The original-media Entrance/Mirror regression
checks both complete frames and party coordinates. This authentic button
door has ornament ordinal zero, so G0196 overlay parity remains open.

A focused original-STX dungeon test loads both initial G0196-ordinal-one
doors through the production loader. Map-0 (19,2) and (1,14) each have
door state zero and a valid C303/G0196 set-0 source plan. ReDMCSB
`DUNVIEW.C:F0109` and the native panel planner skip the panel in that open
state, so their initial images cannot validate the ornament raster. The
direct original-media run and focused CTest pass; absent media skips with
code 77. The same test now finds the original once-only remote CLEAR sensor
at map-0 (1,12) targeting the ornament door at (19,2). This is a wall-click
sensor, not a floor pressure plate: ReDMCSB `MOVESENS.C:F0275/F0272`
requires a leader, matches the wall face and queues CLEAR. The focused
native original-STX runtime test clicks the southeast face from (1,13),
checks the exact C01 target/effect and one-tick delay, and observes
`TIMELINE.C:F0241` take the real door from state zero to four. This proves
the source-driven gameplay transition in the native runtime; natural
Hatari activation and ornament pixels remain open.

Two later Hatari frames appeared to match native `(11,14)` north and
`(11,13)` north at all 64,000 RGB pixels, but a Hatari RAM dump placed the
party at `(13,13)` facing south at the second frame. The earlier hashes
therefore came from visually identical stone passages at different poses.
The two incorrectly attributed checkpoints were removed from the focused
regression. Existing west-corridor hashes remain useful raster comparisons,
but their Hatari party coordinates also need RAM confirmation before they
establish same-pose parity.
An additional original-STX Hatari RAM trace confirmed the diagnostic pose
fields: a left turn changed direction `2` to `1` at `(13,13)`, and one
forward step then changed X to `14` while Y stayed `13`. The observed
full-frame hashes and transient RAM offsets are recorded in
`parity-evidence/csb-atari-west-route-pose-20261222.md`.
The same RAM-checked original-STX route then reached map-0 (11,14) west,
(11,13) north and west, (8,13) west, and crossed the imaginary fake wall
at (8,14) to (8,15) south. The original source byte is `0xc1`, and ReDMCSB
`CLIKMENU.C:F0366:286-287` admits its imaginary bit despite a clear open
bit. At five new poses, the native boot probe matches the complete Hatari
320x200 RGB frame (64,000 pixels); the focused original-media regression
locks those hashes and native party coordinates. The button door at (7,15)
and the G0196 wall sensor remain beyond this empty-party visual route.
The original-STX recruited route now has RAM-checked Hatari poses at (8,15)
south and west after a right turn. With the pointer aligned at source
(152,151), both complete frames match the native original-media boot probe
at all 64,000 RGB pixels, including the closed C05 button door at (7,15).
The focused Entrance/Mirror test locks the two hashes and native party
coordinates. After aligning the pointer to source (167,82), Hatari's switch
hover, stable open door and first west step through to (7,15) each match
the complete native original-STX frame. ReDMCSB `CLIKVIEW.C:F0377:385`
queues the door toggle through F0268. The original-media regression locks
all three added hashes and native party poses; Hatari RAM confirms the
first step reached (7,15) west. The western stair and G0196 wall sensor
remain open.

The recruited west route also crossed the `(6,15)` stair in original-STX
Hatari. Its RAM pose became `(5,12)` west; the native original-media boot
probe reached `map=1 party=5,12,3` and the focused Entrance test checks that
map transition. Nearby moving groups make independent arrival images
non-deterministic; the observations and open visual comparison are recorded
in `parity-evidence/csb-atari-west-route-pose-20261222.md`.

The original Atari ST 2.1 C558 regression now also checks all 24 G0208
button coordinate bytes and both 16-entry G0200/G0201 door-ornament palette
reductions against GRAPHICS.DAT. ReDMCSB `DUNVIEW.C:1032-1045,1210-1216`
identifies these as the F0109/F0110 source tables. C558 stores G0201 before
G0200 and stores its palette indices multiplied by ten; after accounting
for that layout, the production PC34-backed tables match the original ST
bytes. The direct original-media test and focused CTest pass, and the
missing-media path returns 77. This verifies table data, while visible
G0196 ornament pixels after the remote CLEAR event remain open.

The same original-STX C558 test now checks all nine G0191 floor-ornament
bitmap increments at the production layout decoder's offset 3212. They
match ReDMCSB `DUNVIEW.C:793-802` exactly. The authentic ST 2.1 campaign
has no ordinary floor-ornament entries on either map, so this source-data
check cannot establish a visible ordinary-floor raster match in that game.

## Atari C015 live intermediate presentation

ReDMCSB `TEXT.C:F0045` waits while `BASE.C` advances the seven-line C015
scroll on source VBlank interrupts. The logical Atari message receipt already
reached the correct final raster, but the normal SDL compositor displayed
only that final state. The receipt now retains intermediate four-bit raster
snapshots and the ordinary SDL loop presents one on each prepaid host VBlank.
Fast boot probes still display the source-logical raster because their
scripted waits do not drive C015's host VBlank handler. The bounded cache
holds 48 stages; unusually long bursts can skip late presentation frames
without changing the logical result.

The focused C015 source-model test passes replay and overflow checks. The
original-STX boot regression still passes all its full-frame and C015
checkpoints. Three normal SDL captures at 8.3 seconds independently matched
Hatari's `grab0011` on all 8,960 C015 RGB pixels; the focused live
original-media regression now locks that stage and passes the later settled
text, expiry, Mirror Resurrect, F1 inventory and Escape frames. Other C015
messages and complete wall-clock scroll cadence remain open in `TODO-csb.md`.
Additional timed original-media captures match four more Hatari C015 stages;
the live regression now locks the early `grab0008`, middle `grab0011` and
late `grab0013` surfaces. Their exact hashes and source-model VBlank indices
are recorded in `parity-evidence/csb-atari-c015-scroll-20261219.md`.

## Second Atari Champion Mirror approach

After the first Mirror Resurrect, original-STX Hatari RAM confirms the route
from (9,9) west to (10,8) north: turn north, step, turn east, step, turn
north. The wall at (10,7) displays another Champion Mirror. ReDMCSB
`CLIKMENU.C:F0366` handles these turns and steps. The native original-media
boot probe reaches the same party pose; its complete 320x200 RGB image,
including the second portrait and pointer, matches Hatari on all 64,000
pixels (SHA-256 `f070a8a4161978f80e9176e3232364d751336394e18cfbadb54d6d0f45eeb65d`).
This verifies the approach frame, not candidate selection or recruitment.

Opening that Mirror presents Dema. ReDMCSB `REVIVE.C:F0280` retains the
first champion's spell controls before `STARTUP2.C:F0456` hatches them. The
native candidate renderer previously cleared those controls as it does
for a party with no champion. It now clears only for that first candidate.
That reduced the original-STX comparison from 449 to 123 differing pixels.
The original-media entrance regression passes, including the first Mirror
checkpoints and the second candidate.

ReDMCSB `REVIVE.C:F0280:273-286` adds a later candidate to party storage
without refreshing the spell caster tabs. The native renderer had marked
the second candidate's tab as live, leaving 42 cyan pixels at x280-291,
y42-48. Excluding the active candidate from the tab mask makes the Dema
frame match Hatari everywhere outside the independent 10x21 pointer pose.
The focused original-media capture has 81 differing pointer pixels and a
matching masked full-frame SHA-256
`2ef7ab955e5e81ee1981cbe685840fc1c7868620aae553501426ded1406aaa75`.

Choosing Dema's Resurrect control in original-STX Hatari leaves the party
at (10,8) north with two champions. The native original-media boot probe
reaches the same pose and matches the complete Hatari game image outside
the independent pointer region x119-134, y116-137. Its masked full-frame
SHA-256 is `b7530ef28c639ab813cba3483ca7d99e55b9e455fc22f21c5b08019b4b7996cd`.
This verifies the immediate recruit frame; later movement and combat remain
open.

With both champions, Hatari RAM confirms all 38 turns and steps from the
second Mirror through the east passage and the imaginary-wall corridor to
the west button door. Clicking the button and taking two west steps enters
map 1 at (5,12) facing west. The native original-media boot probe follows
the same commands and reaches the same map and party pose. Dynamic monster
positions and combat timing prevent a fixed arrival-frame comparison; this
test establishes route admission and stair transition, not combat parity.

At that arrival, the first forward command toward map 1's west corridor
meets a creature group. Hatari RAM remains at (5,12) west after the command;
the native original-media boot probe also remains there. ReDMCSB
`CLIKMENU.C:F0366:312-317` blocks movement into a group and queues an
adjacent-party reaction. The original and native scenes show combat, but
the independent runs have different group timing. The position check does
not establish matched monster placement, damage or survival.

A later original-STX Hatari capture from the two-champion blocked-step run
shows the `Chaos Creators` credits after both champions die. The native
boot probe also reaches a terminal state: its `wait400`, `wait800` and
`wait1200` captures are the same black game image with a hand pointer.
The probe's runtime tick stops at 1566 by `wait400`, so those later script
waits do not establish that the normal SDL loop has advanced an endgame
timer. ReDMCSB `GAMELOOP.C:329` calls `ENDGAME.C:F0444` on party death;
`ENDGAME.C:652-680` expands C005 credits and fades to the credits palette
for Atari ST. Hatari fast-forward wall time is not a matched native VBlank
count. This is a diagnosed presentation gap, not a proven timing defect.

A normal SDL-loop attempt with the same long scripted route was captured at
50 and 75 seconds. Both runs ended at map 0 (9,13) west with two champions,
before the stair. The debug log records later forward inputs queued during
movement cooldown. These captures cannot answer what the normal SDL loop
draws after party death; the route needs feedback from the live party pose
instead of fixed scripted delays.
Increasing the scripted delay from 20 to 40 frames immediately before the
previously dropped west step produced a different stop at map 0 (10,13)
after 105 seconds. The extra delay did not yield a reliable live route.

## V2.2 source-palette material boundary

Added a bounded conversion of source palette indices and RGB6 entries to
linear albedo for the future 3D pipeline. The conversion supplies a flat
normal, fully rough, nonmetallic default and does not infer nonexistent
surface relief from the indexed image. An eight-check standalone C test covers
color conversion, defaults and rejected bounds. This is an isolated material
component, not an active V2.2 renderer or visual parity claim.
The original-STX Atari Entrance and Mirror choice regression passed against
Hatari using the existing native executable. That protects the existing
Original path at its tested checkpoints; it does not exercise this new,
currently disconnected material conversion with original-media pixels.

## V2.2 PC/I34 view-square coordinates

ReDMCSB `DEFS.H` MEDIA720 defines the 19 PC/I34 view-square identifiers from
D0C through D4R, including the double-lateral D2 and D3 squares. A bounded
lookup now returns their depth and lateral coordinates. The focused C test
passes for all 19 IDs and five boundary checks. This is a source
coordinate boundary, not a rendered mesh or original-media visual check.
The follow-up map-position function rotates those coordinates by source
direction 0=N, 1=E, 2=S, 3=W. Its local test covers four directions and
rejects invalid party coordinates. A focused original-media test loaded the
FM Towns English and Japanese `DUNGEON.DAT` files directly from
`.firestaff/data`. Both reported initial map 0 pose (9,0) south and resolved
all 19 source view squares to in-map dungeon cells. This checks map addressing
at the initial pose, not 3D geometry or visual parity.
The tested file SHA-256 values were
`b9dbada2954a343edba05f5c0c1a58682db49261d7fb5da79d80f720271748ad`
(English) and
`426d5696711ce8bb66bb1882340690b16eb522773bff764f44b2ddad1e9011b9`
(Japanese); the files themselves remain outside Git.

## V2.2 source dungeon snapshot

The V2.2 scene builder now records 19 source-owned square bytes, map
coordinates, square types and door states in one read-only snapshot. An
invalid or missing square rejects the entire frame without changing the prior
output. The local C test covers a door and atomic rejection. With both
original FM Towns dungeon files, the initial view reports 19 in-map cells,
11 walls and no doors. A second original-media check positions the view in
front of the closed D1C door at map 0 (7,15); both editions report door
state 4. The 76 source F0150 coordinate comparisons also pass in each. This
proves scene data selection at these poses, not geometry or visual parity.

## V2.2 wall and corridor mesh

The source snapshot now produces unit-scale wall faces and corridor floor and
ceiling quads with consistent outward normals and source-square references.
The local test checks all quad normals against vertex winding, spatial
placement and rejection without changing the prior mesh. Both original
FM Towns dungeon files produce 60 quads for the initial 11-wall,
eight-corridor view. The closed-door source view is now covered by the
front-stair model below. No GPU frame, texture or
interactive 3D rendering is proven.

## V2.2 closed-door panel

Source door state 4 now emits a two-sided panel across the cell's front or
side axis, using the original square orientation bit and party direction.
The focused test checks both orientations and vertex winding; partial/open
and destroyed door states remain unavailable. In both original FM Towns
dungeons, the closed D1C door at (7,15) builds when its authentic square is
isolated from the surrounding scene. Its full source view is now covered by
the front-stair model below. This is geometry admission only, not a
rendered or animated door parity check.

## V2.2 fake-wall topology

Following ReDMCSB `DUNGEON.C` F0172:2651-2670, a type-6 fake wall now uses
wall geometry until its source open bit is set, then corridor floor and
ceiling geometry. Local checks cover both states. The original FM Towns
door view includes one fake wall; its authentic square byte builds with the
expected topology when isolated from other cells. All source ornaments
remain to be represented before visual parity can be judged.

## V2.2 front stair geometry

ReDMCSB `DUNGEON.C` F0172 supplies the front/side classification and up bit
for a stair. Front stairs now emit four treads and risers, ascending or
descending one unit across the cell. The focused C test checks both height
directions, outward normals and side-stair rejection. In both original FM
Towns dungeons, the closed-door view's D2C stair has raw square 96 and
F0155 exit direction 1. The complete source view now builds 78 quads in
each edition. Step count and shape are V2.2 geometry choices; this proves
source state selection and bounded mesh generation, not rendered stair
appearance, motion, or level-transition parity.

## V2.2 offscreen GPU geometry diagnostic

A separate OpenGL 3.3 probe now draws the source-derived mesh to a GPU
framebuffer with depth testing and culling. Mesa 4.6 readback passed for both
original FM Towns English and Japanese dungeons: the entrance drew 60 quads
and 360 vertices, while the closed west-door view drew 78 quads and 468
vertices with 40,000 diagnostic door pixels at 640x400. Its initial version
used semantic colors; the source-mean albedo follow-up below supersedes those
colors. This does not establish playable 3D, PBR, performance or visual parity.

## V2.2 original FM Towns source albedo

The bounded material path now finds the source G8151..G8156 LIGHT corpus in
the original F31 executable and decodes `GRAPHICS.DAT` items 78 (floor), 79
(ceiling), 97 (D1C wall) and 248 (door-set-0 D1C panel) to linear albedo.
Focused original-media tests passed for English and Japanese files with
respective dimensions 224x97, 224x39, 160x111 and 96x88. The source images
all have nontrivial color variation; the flat normal, fully rough and
nonmetallic defaults remain intact. This is a material decoding check, not
an active textured GPU scene or a live F0093 palette check.

## V2.2 source color GPU readback

The offscreen OpenGL probe now colors every emitted surface with the mean
linear albedo of the corresponding original F31 floor, ceiling, wall or
door bitmap. Both English and Japanese original-media runs pass for entrance
and closed-door poses. The door-center readback matches the gamma-converted
source material mean within three 8-bit values per channel. This confirms
source color reaches the GPU for these probes. The atlas follow-up below
supersedes flat means; live palette changes, lighting and gameplay
integration are still open.

## V2.2 original texture GPU diagnostic

Four original FM Towns images now pack into a 512x256 sRGB atlas in memory,
with 56,672 opaque source pixels in both English and Japanese editions. The
OpenGL probe samples this atlas on every emitted wall, floor, ceiling, door
and stair surface. GPU readback found 36,610 horizontal color transitions in
the entrance scene and 30,057 at the closed west door on this Mesa host;
the prior flat-material diagnostic had only broad color regions. Hatari's
closed west-door capture was used to inspect perspective and major forms.
Repeated preprojected bitmap details and the absence of live F0093 palette
changes prevent a visual-parity claim. This remains a separate probe, not
the game's active V2.2 renderer.

## V2.2 source-image detail estimate

The bounded F31 atlas now also estimates tangent-space normals and roughness
from linear-light differences inside each of its four original bitmap
rectangles. Both English and Japanese original-media tests cover 56,672
pixels and find 29,379 non-flat estimates. These are deterministic artistic
estimates, not source-authored or physically measured maps. The GPU probe
now samples them with a direct-light dielectric GGX model and a bounded filmic
curve. Both language editions draw the 468-vertex closed-door scene and the
360-vertex entrance scene offscreen. The English door capture changes 252,568
of 256,000 pixels from the prior unlit texture probe. This proves the GPU
image changed, not that the estimates are physically accurate or visually
equivalent to the emulator. Live V2.2 rendering, UV review and remaining
render effects remain open.

## V2.2 offscreen HDR scene diagnostic

The CSB-only OpenGL probe now renders the estimated material scene into an
RGBA16F linear-light framebuffer with depth attachment. A second full-screen
pass applies the filmic display curve. English and Japanese original-media
entrance and closed-door runs all pass and read a 1.577 peak linear channel
before tone mapping; the door capture was inspected locally. This verifies
HDR headroom and pass order in the diagnostic only. Camera-positioned direct
light is not HDRI image-based lighting, and the playable V2.2 renderer remains
open.

## V2.2 open-door topology

ReDMCSB `DUNVIEW.C` F0111:4247-4249 omits the door image for state 0. The
CSB mesh now emits traversable floor and ceiling without a panel for that
state, while state 4 retains its two-sided closed panel. A local mesh test
checks winding and rejection of moving state 3. Focused English and Japanese
F31 original-media tests apply state 0 to the authentic map-0 (7,15) door
byte and verify that the isolated mesh drops from 40 to 38 quads. This
validates state-dependent topology on original data; it does not exercise a
live door event or the still-open moving/destroyed states.

## V2.2 visible-pit mesh geometry

ReDMCSB `DUNGEON.C` F0172:2628-2646 treats closed pits as corridor and open
visible pits as a separate square appearance. The CSB 3D mesh now gives a
closed pit floor and ceiling; an open visible pit has a four-piece rim and
four inward shaft walls under a ceiling. Rim width and shaft depth are V2.2
modelling choices. The focused local test verifies 38/45 quad counts, winding
and rejection of invisible pits. Both F31 original-media baseline scenes
still pass, but their two dungeon maps contain no pit square, so the new pit
appearance has no original-media parity evidence yet.

## V2.2 invisible-pit material identity

An open pit with the source invisible bit now retains a separate floor
surface in the 3D mesh, matching ReDMCSB `DUNGEON.C` F0172:2628-2634 and
the distinct bitmap selection in `DUNVIEW.C`:7005-7013. The local test
checks its 38-quads topology and winding; English and Japanese F31 startup
scenes still pass their existing original-media tests. Their dungeon files
contain no pit square, and the invisible-pit source bitmap is not decoded
yet in that batch. The source-bitmap follow-up below supersedes that gap;
original pit appearance remains unverified.

## V2.2 original D1C pit images

ReDMCSB `DEFS.H` MEDIA720:2335-2344 selects original F31 item 55 for the
visible D1C pit and 61 for the invisible D1C pit. Both English and Japanese
`GRAPHICS.DAT` files decode these as 139x24 and 144x24. The in-memory
512x256 atlas now holds six source images and 63,464 opaque pixels; its
estimated detail map covers those pixels. Offscreen source-media probes
using synthetic pit flags draw 498 and 456 vertices respectively. Their
English captures differ in 32,445 pixels and were inspected locally. This
proves the distinct original images reach the GPU. The perspective-baked
graphics distort on the 3D surfaces, and no available original F31 dungeon
contains a pit scene for emulator comparison.

## V2.2 reusable draw packet

`csb_v22_draw_packet_build` now converts the admitted source mesh and atlas
rectangles into position/UV/normal triangles for every one of the nine mesh
surface classes. The local test checks all class mappings and atomic failure
on invalid material or geometry input. The separate GPU probe consumes this
packet; English and Japanese original-media entrance, door and synthetic pit
runs still pass with 360, 468, 498 and 456 vertices respectively. No live
M11 context or playable V2.2 view uses the packet yet.

## V2.2 source-vertical moving door

The scene snapshot can now read DOOR.Vertical from the original dungeon's
door thing (ReDMCSB `DEFS.H`:1123-1135). Both English and Japanese F31
original-media tests find the closed D1C door at map 0 (7,15) with its
vertical bit set. Source states 1-3 now emit a lifted, clipped panel with
quarter-height V2.2 model steps and trimmed texture UVs; local tests cover
all three states, both orientations, winding and missing-metadata rejection.
Setting state 3 on that authentic source door byte yields the expected mesh
in both editions, and a synthetic offscreen GPU pose renders the opening.
The capture was inspected locally. This is not a live door event or bitmap
animation parity. The split-panel follow-up below addresses moving geometry;
destroyed doors remain open.

## V2.2 split moving-door geometry

ReDMCSB `DUNVIEW.C` F0111:4307-4336 selects two lateral zones for a
non-vertical door. The V2.2 mesh now represents states 1-3 as two sliding,
double-sided panels with separate source-image half UVs. Local tests verify
the center gap, six-quads door cell, normals and winding in front and side
orientation. Both English and Japanese original-media closed/vertical door
regressions pass, and a synthetic split-door GPU pose draws 480 vertices;
its capture was inspected. The available F31 startup dungeons contain four
vertical doors and no split door, so split-door visual parity is still open.

## V2.2 original teleporter field diagnostic

ReDMCSB `DUNGEON.C` F0172:2683-2692 distinguishes closed, invisible and
visible teleporter squares. The V2.2 scene mesh now emits a two-sided field
for the visible case and retains corridor geometry for the others. Original
F31 `GRAPHICS.DAT` item 76 supplies the 32x32 field image; its palette-index
10 transparency is preserved in the bounded atlas and GPU diagnostic. Local
mesh/draw-packet tests pass, and English/Japanese original-media material
tests find 930 transparent and 94 opaque pixels in the field. The original
startup dungeon tests pass in both languages. Synthetic visible and hidden
GPU poses draw 468 and 456 vertices and differ in 5,373 pixels in the English
captures. The available F31 startup maps contain no teleporter square, so
live animation, interaction and emulator appearance parity remain open.

## V2.2 side-stair mesh admission

ReDMCSB `DUNGEON.C` F0172:2693-2696 classifies stairs as front or side from
their orientation and the party direction. The CSB 3D mesh now models side
stairs with four lateral treads and risers, using the source up/down bit.
Their slope direction and dimensions are V2.2 modelling choices. The local
test checks both up/down side views and winding. English and Japanese F31
tests use the authentic map-0 (6,15) stair byte in a rotated source view and
pass the 44-quad isolated mesh check; existing entrance and closed-door
views still pass. The English and Japanese offscreen GPU diagnostics draw
82 quads and 492 vertices, and the English capture was inspected. This does
not establish a live side-stair frame, landing continuity or emulator
appearance parity; source bitmap projection remains distorted.

## V2.2 active-runtime scene adapter

The CSB-specific `csb_v22_live_scene_build_pc34` reads the already loaded
runtime dungeon and current party pose through ReDMCSB `DUNGEON.C` F0151
square semantics. It builds a snapshot and mesh without advancing gameplay
or reloading media, and leaves both outputs untouched on rejection. Focused
English and Japanese F31 original-media tests exercise the entrance and
closed-door poses through a runtime profile, obtaining 60 and 78 quads, and
check atomic rejection of an invalid direction. This prepares the live scene
boundary; M11 has not yet connected it to the playable viewport.

## V2.2 original destroyed-door mask

ReDMCSB `DUNVIEW.C` F0111:4301-4302 applies the C15 destroyed mask before
the final color-10-transparent door blit. The 3D atlas now decodes original
F31 item 439 and combines its color-10 cutout with door image 248; ordinary
door color-10 transparency is preserved too. The mesh admits source state 5
with a separately tagged two-sided panel. Local mesh and draw-packet tests
pass. English and Japanese F31 original-media tests match all 8,448 mask
pixels, with 4,474 ordinary-door and 2,050 destroyed-door opaque pixels.
Setting state 5 on the authentic F31 D1C door byte preserves a 40-quad
isolated scene in both editions. Synthetic GPU destroyed-door poses draw
468 vertices in both languages; the English closed/destroyed captures differ
in 11,869 pixels and the hole was inspected. A live destruction event,
source animation and emulator appearance parity remain open.

## V2.2 F31 live-palette material builder

`csb_v22_live_material_build_f31` consumes the F31 graphics bytes already
retained by the CSB boot profile and the active 16 RGB6 registers. ReDMCSB
`DUNVIEW.C` F0093 replaces colors 9/10, and the dungeon light selects the
G8151 palette row; the caller supplies the resulting live registers. The
builder publishes a complete color/detail atlas allocation only on success.
English and Japanese original-media tests match the base atlases byte for
byte, exercise packed and generic in-memory graphics buffers, reject an
invalid RGB6 value without replacing the result, and find 72,936 changed
atlas RGB texels with unchanged alpha under a valid palette change. This
includes transparent texels and does
not verify live M11 GPU upload, palette timing or frame-time cost.

## V2.2 source-image environment lighting diagnostic

`csb_v22_source_environment_build` derives a bounded 64x32 linear-light
equirectangular image from original F31 ceiling, wall and floor atlas
columns. ReDMCSB `DUNVIEW.C` F0128 owns floor/ceiling presentation and
`DEFS.H` MEDIA720 binds D1C wall item 97. The offscreen GPU diagnostic
uploads the image as RGB16F and samples it for diffuse and reflected light
on every admitted mesh surface. English and Japanese original-media tests
verify the three source bands, bounded linear output, palette response and
atomic rejection. Original-media door GPU probes pass in both languages.
English IBL/no-IBL captures differ in 253,283 of 256,000 pixels; measured
HDR peak changes from 1.515 to 1.855, and the IBL capture was inspected.
This verifies diagnostic image-based lighting. The environment is an artistic
source-image interpretation; physical radiance, roughness prefiltering,
live M11 integration and frame-time performance remain open.

## V2.2 reusable offscreen GL renderer and corrected material binding

The legacy GPU probe accidentally bound its HDR color target on detail-atlas
texture unit 1. It now selects unit 0 for that target and explicitly rebinds
all three scene textures before drawing. Earlier HDR peak and lighting/detail
comparison figures above were therefore invalid; the corrected English
original-media door probe reports peak linear channel 2.127 with source-image
IBL and 1.826 without it. The corrected display captures differ in 253,283
of 256,000 pixels. The isolated `csb_v22_gl_renderer` provides persistent
OpenGL 3.3 textures and HDR/filmic targets with a draw-packet input. A
separate original-media probe builds materials and scene from retained F31
bytes, renders two byte-identical door frames and a changed entrance pose in
both English and Japanese editions, and reports 78/60 quads and 29,062
changed pixels. Its door capture matches the corrected legacy probe pixel
for pixel in both editions. This verifies a reusable offscreen renderer and
the repaired diagnostic binding, not live M11 integration, visual parity or
real-time performance.

## V2.2 reusable GL palette texture refresh

The isolated renderer now refreshes source albedo, estimated detail and
source-image environment textures in its existing GL context. ReDMCSB
`DUNVIEW.C` F0093:1996-2020 and F0128:2805-2814 change the dungeon palette;
the CPU material builder remains responsible for interpreting those values.
English and Japanese original-media GPU runs reject a shortened environment
buffer without changing the frame, change 252,763 of 256,000 door pixels
under a synthetic valid inversion of all RGB6 registers, and restore the
original frame exactly after uploading the base materials again. This proves
the refresh path, not live palette timing, source-accurate transitions or
frame-time performance.

## V2.2 source-environment atmospheric depth diagnostic

The isolated GL renderer can apply Beer-Lambert distance attenuation to each
admitted surface in scene-linear light, mixing toward a directional sample of
the source-image environment before filmic display. English and Japanese F31
original-media door probes each change 224,763 of 256,000 pixels at synthetic
density 0.2. A negative density is rejected with no frame change; zero
restores the original frame exactly. The source images supply the color, but
the density and single-sample scattering approximation are V2.2 choices.
Physical calibration, moving camera verification, missing object/creature
meshes and live M11 integration remain open.

## V2.2 filmic exposure control

The isolated renderer applies a bounded linear exposure before the existing
filmic curve and defaults to 0.45. Its original-media probe uses 1.0 for the
legacy pixel-identical reference, then tests 0.45 and restores 1.0. English
and Japanese door frames each change all 256,000 pixels at 0.45 and return
exactly to the reference at 1.0. English mean RGB falls from 195.0 to 151.0;
pixels with mean RGB at least 240 fall from 5,423 to zero. The lower-exposure
capture was inspected. Other maps, live light changes, perceptual review and
frame-time cost remain open.

## V2.2 source-scene GL viewport session

The CSB-only `csb_v22_gl_viewport` owns a persistent renderer and derived
materials while reading the caller's active runtime pose and retained F31
graphics. ReDMCSB `DUNVIEW.C` F0093 and F0128 supply the palette and scene
ownership boundary. English and Japanese original-media GPU runs match the
lower-exposure standalone door image byte for byte, update from 78 door
quads to 60 entrance quads on movement, refresh and restore a synthetic
valid palette change, and reject an invalid palette without changing the
output or quad count. This is a ready CSB-only GPU session API, not an M11
presentation connection or a playable 3D mode.

## V2.2 original-media viewport timing probe

The viewport probe now has an optional `--bench` mode. After twenty warmup
frames, it times 120 source-scene build, GL draw and synchronous 640x400
readback frames on the authentic F31 closed-door view. Local Mesa radeonsi
Raphael/Mendocino runs measured English p50/p95 0.882/1.057 ms and Japanese
0.873/0.898 ms. This establishes only the steady diagnostic cost of that
scene on this renderer, not complete-game frame time, M11 composition or a
performance budget for missing geometry and effects.

## V2.2 source Thing-chain scene candidates

A bounded, read-only collector now follows ReDMCSB `DUNVIEW.C` F0115's
square Thing traversal through the original F0162/F0159 accessors, retaining
handle, cell, type, location and GROUP.Type for the nineteen sampled scene
squares. English and Japanese F31 original-media tests find zero candidates
in the entrance view and the same mummy group handle 0x1003 at map 1 (1,10)
from pose (0,9) facing east. An in-memory cycle injected into the authentic
group record is rejected atomically. This proves source-chain admission, not
F0115 draw order, occlusion, creature graphics or visible 3D actors.

## V2.2 unresolved-actor viewport gate

The offscreen viewport now refuses to render a source scene containing
unresolved Thing candidates, so its 3D image cannot silently omit a creature
or object. English and Japanese original F31 map 1 mummy poses reject without
changing output or quad count; the empty entrance and door scenes still
render. This is an admission guard, not creature rendering. Short timing
reruns after the guard varied from 0.752 to 1.338 ms p50 on the same local
renderer, so the diagnostic timing does not establish a stable budget.

## V2.2 original F31 mummy front material

ReDMCSB `DEFS.H` MEDIA720 M618 and `DUNVIEW.C` G0219 identify original F31
item 613 as the mummy front, with palette index 4 transparent. A bounded
builder decodes its indexed image to active-palette sRGB8/alpha entirely in
memory. English and Japanese source-media tests find the same 49x81 raster,
1,880 opaque pixels, at least three opaque shades and byte-identical RGBA.
An invalid RGB6 palette value is rejected without changing output. The
original image was inspected locally. This verifies material identity and
silhouette, not group placement, 3D geometry or live GPU delivery.

## V2.2 original mummy group count and cells

The source Thing collector now reads GROUP Count, packed Cells and Direction
from ReDMCSB `DEFS.H` GROUP:1310-1336. English and Japanese F31 original
map 1 tests agree that mummy handle 0x1003 contains three creatures, raw
Cells 0x2c and direction 0. This verifies the inactive source record only;
the active-map Cells field becomes an active-group index, so live movement
placement and animation remain open.

## V2.2 active-group scene ownership join

A read-only resolver now joins a collected C04 Thing to the exact current-map
active-group owner and copies live Cells, Directions and Aspects. ReDMCSB
`DUNVIEW.C` F0115 reads that active owner before drawing creatures. English
and Japanese original F31 mummy records paired with a synthetic live owner
pass; a missing owner leaves output unchanged. This verifies the ownership
boundary, not an actual moving mummy event or GPU actor rendering.

## V2.2 original mummy aspect variants

The source-palette mummy builder now decodes G0219 front, side, back and
attack images from F31 GRAPHICS.DAT items 613-616 with color 4 transparent.
Original English/Japanese tests find byte-identical front 49x81, side 44x79
and back 36x80 materials. The attack image differs by edition: English 53x83
with 2,072 opaque pixels, Japanese 54x82 with 2,076 opaque pixels. Both
variants are admitted by their own decoded dimensions. This verifies source
art identity and the edition split, not actor animation or GPU rendering.

## V2.2 source mummy aspect selection

The CSB-only selector now maps a resolved active mummy group to the original
front, side, back or attack image using ReDMCSB `DUNGEON.C` G0243 GraphicInfo
0x11B8, `DEFS.H` M050 direction packing and F0115 aspect selection. English
and Japanese original mummy records paired with synthetic active Directions
and Aspects pass front/side/back/attack, mirror and missing-owner tests. This
proves source rule translation, not a live attack frame or rendered 3D actor.

## V2.2 source-silhouette mummy volume

The original F31 mummy alpha image now generates a thin 3D volume with
textured front/back faces and side quads along each silhouette boundary.
The 0.9 world-unit height and 0.12 thickness are V2.2 modelling choices.
English front/side/back/attack images produce 434/460/310/502 quads;
Japanese produces 434/460/310/504 because its attack raster differs.
Original-media tests verify positive face-normal winding for every quad and
atomic rejection of short input. This proves bounded source-derived geometry,
not actual GPU actor rendering, live placement or full anatomical modelling.

## V2.2 original mummy GPU actor preview

The source-silhouette mesh now translates to the shared scene vertex format.
The isolated GL renderer composites one original-media actor through the
same depth, HDR, source-environment, dielectric lighting and filmic passes as
the dungeon. English and Japanese F31 GPU probes draw the original front
mummy at a synthetic position in front of the authentic D1C closed-door
scene, changing 19,624 of 256,000 pixels in each edition. A short actor
texture buffer is rejected without changing output, and the English frame
was visually inspected. This proves diagnostic GPU delivery and shared pass
use, not live map 1 placement, animation, emulator parity or actor upload
performance.

## V2.2 live creature cell placement

The CSB source Thing candidate now maps each resolved ActiveGroup.Cells
two-bit value to a view-local 3D position. ReDMCSB `DEFS.H` cells 0..3 mean
NW, NE, SE and SW, and `GROUP.C` F0176 reads those values from the live
active group. The original English and Japanese F31 map 1 mummy record has
three creatures; paired with a synthetic active owner retaining its original
packed cells, the focused test places them in distinct right-hand view cells.
It also verifies the centered single-creature sentinel and unchanged output
on unresolved or invalid requests. This proves coordinate translation for
the original record, with runtime activation checked separately below.

## V2.2 original active mummy group

A focused local integration test loads each original F31 dungeon and invokes
the CSB runtime's ReDMCSB F0195 map-1 activation. Both editions activate 12
groups; the authentic mummy group `0x1003` owns live Cells `0x2c` and
Directions `0`. The V2.2 resolver then produces three distinct positions
from this live owner and selects the source side aspect for an east-facing
party. The check links the existing local M10 runtime library and current
V2.2 sources. It proves activation-to-placement data flow for this static
original scene; it does not prove movement, animation or GPU occlusion.

## V2.2 three-actor GPU pass

The isolated V2.2 GL renderer now accepts up to eight source actor packets in
one shared depth, HDR lighting and display pass. English and Japanese F31
original-media GPU probes render three mummy volumes at diagnostic positions;
the result differs from the one-actor frame at 48,488 of 256,000 pixels in
both editions. The pre-existing one-actor, door, entrance, palette,
atmosphere and exposure checks remain unchanged. A short texture for the
third actor or an actor count above the configured limit is rejected before
output changes.
This verifies multiple GPU draw calls and bounded input, not actual map-1
placement, F0115 ordering or frame-time performance.

## V2.2 active mummy GPU diagnostic and map-edge Thing collection

The initial F31 GPU probe activated map 1 through CSB runtime F0195, resolved
both original mummy groups in the west-facing view from (2,10), and builds
five source-cell-positioned candidate packets with individually selected and
mirrored aspect images. The scene contains 68 mesh quads, and the five
actors change 46,818 of 256,000 pixels versus the actor-free scene in both
English and Japanese editions. The English GPU capture was visually
inspected: mummy volumes from both groups appear in the corridor. This is
diagnostic rendering and does not establish F0115 draw ordering, movement
or coverage of other Thing types. A later source cell-order fix culls the
two D1L candidates; see below.

The same pose exposed a source parity bug: one of the 19 sampled squares is
outside the map. The Thing collector now treats negative coordinates as an
empty F0162 list, matching ReDMCSB `DUNGEON.C` F0162 and the existing CSB
loader. Focused original-media tests confirm the near-edge view retains two
real map-1 Thing candidates in both F31 editions: group `0x1003` has three
mummies and group `0x1006` has two.

## V2.2 bounded actor texture cache

The isolated GL renderer now keeps eight source actor aspect textures in
bounded GPU storage with exact-byte CPU copies for lookup. Repeated images
reuse the existing texture; a changed palette or aspect byte gets a new
upload. The initial English and Japanese F31 GPU probes rendered five candidate
mummies with only two actor texture uploads (front and side across the probe)
and verify that an identical second frame adds no uploads and has identical
pixels. A one-byte change triggers exactly one upload; restoring the byte
restores the original frame. This verifies cache identity and invalidation,
not an end-to-end frame-time budget or moving-actor throughput.

## V2.2 active mummy viewport path

The reusable CSB-only GL viewport now resolves live F31 mummy groups, builds
their source aspect images and thin volumes, and draws them with the same
depth/HDR pipeline as the dungeon. English and Japanese F31 GPU probes
activate the two map-1 groups and confirm the viewport's initial candidate
frame is pixel-identical to the independently assembled GPU diagnostic. Changing the
active RGB6 palette changes the frame, and restoring it restores exact
pixels. An unresolved owner or an unsupported creature type still rejects
the frame without changing output.
This verifies the read-only viewport path, not M11 gameplay integration,
source F0115 occlusion or moving-group parity.

## V2.2 source-tick mummy turn

The focused F31 GPU probe now advances the authentic CSB runtime twice after
F0195 map-1 activation. ReDMCSB `GROUP1.C` F0195 schedules C37 at game time
plus one, and F0002 processes the event heap before incrementing time. Both
English and Japanese original-media runs change group `0x1003` packed
Directions from `0x0000` to `0x0005`; the reusable V2.2 viewport reacts
without any test-written actor transform. The initial frame changed 8,981
of 256,000 pixels, and the English turned frame was visually inspected.
This verifies a source-driven turn and aspect refresh, not square-to-square
movement, attack animation or emulator image parity.

## V2.2 shared HDR highlight bloom

The CSB-only GL renderer now adds a bounded nine-sample, small-radius HDR
highlight glow before its filmic display curve. The default strength is
0.04, with a 0..0.25 control; zero disables bloom. Because the pass samples
the composited HDR scene, it covers dungeon surfaces and supported actors
consistently. English and Japanese F31 door probes change 20,129 of 256,000
pixels when bloom is disabled, then restore exact output at the default;
out-of-range strengths are rejected. The English capture was visually
inspected. One local Mesa radeonsi run of 120 static original door frames,
including synchronous readback, measured 0.905 ms p50 and 0.920 ms p95.
This verifies the focused pass and one static performance sample, not a
multi-scale cinematic bloom, moving-scene budget or M11 integration.

## V2.2 cached source mummy aspects

The reusable CSB GL viewport now caches the eight possible F31 mummy
aspect/mirror images and their source-silhouette meshes in bounded CPU
memory. A palette or original-graphics owner change invalidates the cache;
individual actor packets still receive live source-cell transforms each
frame. English and Japanese original-media GPU probes remain pixel-identical
to the independent original-media diagnostic, including palette inversion,
restore and a C37-driven group turn. The optional 120-frame static actor
benchmark includes source-scene assembly, actor packets, bloom and
synchronous readback. Sequential local Mesa radeonsi samples measured
1.009 ms p50 / 1.113 ms p95 (English) and 1.001 ms p50 / 1.021 ms p95
(Japanese), versus prior local samples around 1.53 ms p50 before the CPU
aspect cache. These are limited local samples, not a moving-scene or M11
frame-time guarantee.

## V2.2 roughness-filtered environment reflections

The CSB-only GL renderer now builds mip levels for its source-derived linear
environment image and samples a roughness-scaled level for dielectric
reflections. Palette updates regenerate the levels. A bounded diagnostic
control can select the sharp level; English and Japanese F31 door probes
change 119,283 of 256,000 pixels between sharp and filtered reflection
sampling and restore exact output at the default. The English GPU capture
was visually inspected. A local static five-actor sample with the filtered
path measured 1.012 ms p50 / 1.135 ms p95 including synchronous readback.
This verifies roughness-dependent filtering and palette refresh, not a
calibrated HDRI, split-sum BRDF integration or physically accurate materials.

## V2.2 F0115 D1 side-cell visibility

ReDMCSB `DUNVIEW.C` F0115:4830 converts view cells to absolute cells;
F0122:7536 admits only back-right/front-right cells in D1L, while
F0123:7704 admits back-left/front-left in D1R. The F31 mummy is a
quarter-square creature, so each active packed cell is tested directly.
At the original map-1 pose (2,10) facing west, group `0x1003` remains in
D1C with three drawable mummies; both members of group `0x1006` occupy
the excluded D1L cells and are now culled. English and Japanese original
Thing tests confirm the two exclusions and the corresponding D1R mapping.
The reusable viewport and independent GPU diagnostic remain pixel-identical
with three actor packets; both F31 GPU runs pass, and the English frame was
visually inspected. This fixes one source-backed occlusion case, not all
F0115 cell orders, doors or line-of-sight decisions.

## V2.2 F0115 D0 back-cell visibility

ReDMCSB `DUNVIEW.C` F0125:8005, F0126:8115 and F0127:8294 call F0115
with only back-right in D0L, only back-left in D0R, and both back cells in
D0C. The V2.2 mummy gate now applies those three PC/I34 view-square orders
using the live packed cells and party direction. English and Japanese
original-media Thing tests reuse group `0x1003` and check every member in
synthetic D0 view slots; the unchanged F31 GPU pose is a regression test.
This verifies cell selection, not the complete F0115 pass, wall occlusion
or gameplay composition.

## V2.2 cosine-convolved source environment diffuse lighting

The CSB-only GL renderer now cosine-convolves its original floor, wall and
ceiling-derived linear environment image into an irradiance texture. The
shared wall/actor shader uses irradiance divided by pi for Lambertian
diffuse light, while the existing roughness-filtered image handles specular
reflection. A source palette update regenerates both images. A bounded
diagnostic switch disables the diffuse term and restores the default
exactly. A focused numerical test checks a constant environment, upper
hemisphere lighting and invalid-input preservation. English and Japanese
F31 GPU probes change 249,899 of 256,000 pixels when diffuse IBL is
disabled and restore identical output; the English door frame was visually
inspected. One local 120-frame static three-actor sample measured 0.909 ms
p50 / 0.920 ms p95 including synchronous readback. This is a linear-light
cosine integral over original LDR art, not measured HDRI illumination or
a complete physically calibrated BRDF; live M11 use remains open.

## V2.2 F0115 D4 cell selection

ReDMCSB `DUNVIEW.C` F0128:8469-8477 passes only the back-left view cell
to F0115 for D4L, D4R and D4C. The V2.2 quarter-square mummy gate now
uses that cell order. English and Japanese original-media tests confirm
group `0x1003` occupies D4C from the map-1 pose (5,10) facing west, then
check each original packed member cell in all three D4 slots. The F31 GPU
door/group probe passes unchanged in both editions. This verifies D4
candidate selection, not full distant-sprite ordering, occlusion or
an authenticated emulator image at that pose.

## V2.2 integrated GGX reflection response

The CSB-only renderer now builds a bounded 64x64 numerical GGX BRDF table
over view angle and roughness. The shared wall/actor shader uses its two
coefficients with the original-image environment reflection; the table
does not depend on game art, and the environment still comes only from
original floor, wall and ceiling pixels. A focused numerical test checks
finite energy, mirror and rough limits, and short-buffer preservation.
English and Japanese F31 GPU probes change 105,600 of 256,000 pixels
against the earlier direct-Fresnel response and restore identical output.
The English door frame was visually inspected. One local static 120-frame
three-actor sample measured 0.944 ms p50 / 1.020 ms p95 with synchronous
readback. This adds the view/roughness BRDF factor, but the environment
uses ordinary mip filtering instead of GGX importance-prefiltering, and
the source LDR image is not a measured HDRI. M11 integration and moving
scene performance remain open.

## V2.2 GGX-weighted source environment prefilter

The CSB-only renderer now builds five GGX-weighted specular mip levels
from its original floor/wall/ceiling-derived linear environment image.
Level zero remains byte-for-byte identical to the input, and palette
updates rebuild all levels. A focused numerical test checks constant
light, exact level zero, a directional highlight, bounded rough levels
and invalid-input preservation. English and Japanese F31 GPU probes pass
the palette, reflection and actor regressions; the English door frame was
visually inspected. A local comparison with the preceding ordinary-mip
capture changed 31,358 of 256,000 RGB pixels. One static three-actor
sample measured 0.927 ms p50 / 1.102 ms p95 with synchronous readback.
The CPU prefilter alone averaged 2.965 ms over 50 local rebuilds. These
samples do not establish moving-scene frame pacing or palette-cycle cost
in M11. The source environment is still synthetic LDR lighting, and the
split-sum approximation is not a measured HDRI reference.

## V2.2 optional temporal HDR resolve

The CSB-only GL renderer now has an optional, bounded eight-position
subpixel jitter sequence and an HDR temporal resolve. Geometry writes a
previous-frame projection and depth; the resolve reprojects prior color,
rejects mismatched depth, clamps history to the current cross-neighborhood,
and blends before bloom and filmic display. The source scene and supported
actors share the path. Palette/material changes, geometry or actor-image
changes, mode switches and rejected viewport frames reset the history;
the option stays disabled by default until M11 owns camera and mode life.
English and Japanese F31 GPU probes verify changed jitter frames,
history-on versus zero-weight output, a changed view-projection matrix,
exact reset, and the active mummy viewport's rejection/restore sequence.
The original-media actor capture with TAA was visually inspected. One local
static three-actor sample measured 1.545 ms p50 / 1.661 ms p95 with TAA,
versus 1.017 ms p50 / 1.033 ms p95 without, each including synchronous
readback. This does not prove moving-actor vector accuracy, disocclusion
quality across gameplay, emulator image parity, or a live M11 frame budget.

## V2.2 optional camera-velocity motion blur

The CSB-only display pass can now sample the HDR image along a bounded
previous-to-current screen velocity. It subtracts temporal jitter from the
velocity, caps the radius at eight pixels, and rejects taps across a depth
discontinuity. The option defaults off and requires valid temporal history.
It applies to the shared source scene and supported mummy draw path for
camera motion. English and Japanese F31 GPU probes verify a shifted
projection with blur on/off, exact restoration, bounded setter input, and
the active three-mummy viewport. The English actor and corridor captures
were visually inspected. One local 120-frame static-actor, moving-camera
sample measured 1.774 ms p50 / 3.197 ms p95 with TAA and blur, including
synchronous readback. The projection motion is synthetic; actor translation
vectors, real gameplay frame pacing and emulator parity remain unverified.

## V2.2 bounded screen-space contact occlusion

The CSB-only display pass now samples the shared scene depth at one- and
two-pixel cardinal offsets and applies a bounded local darkening near
nearby depth intersections. The default strength is 0.3; a diagnostic
control can disable it. The derivative used to scale the depth comparison
is evaluated before the per-pixel branch, so repeated frames are stable.
English and Japanese F31 GPU probes change 104,874 RGB pixels in the door
view and 93,927 in the active three-mummy viewport when the effect is
disabled; restoring strength restores exact pixels in both paths. The
English actor frame was visually inspected. One local static three-actor
sample measured 1.134 ms p50 / 1.167 ms p95 with synchronous readback.
This verifies near-depth screen-space occlusion, not a light-space contact
shadow or physically accurate cast shadow. Live M11 integration and
moving-scene validation remain open.

## V2.2 wall Thing admission guard

The offscreen GL viewport now rejects a frame when a collected Thing belongs
to a wall square. ReDMCSB `DUNVIEW.C` `F0116` returns for an ordinary wall,
but can call `F0115` for an alcove after `F0107` checks the front ornament;
the current scene snapshot has only the square byte and cannot make that
distinction. English and Japanese original `DUNGEON.DAT` tests admit the
real map-1 mummy square and reject that same original Thing when its sampled
square is changed to a wall. The English and Japanese F31 GPU probes still
draw the door, entrance, and active three-mummy views and pass the existing
palette, effect, temporal, actor, and rejection checks. This proves safe
admission for these tested views; no original wall alcove actor image or live
M11 fallback was verified.
The same guard also handles a closed fake wall as a wall under `F0172` while
allowing its open form. English and Japanese original-data tests exercise
both source square encodings with the original mummy Thing.

## V2.2 remote fake-wall Thing suppression

The source Thing collector now applies `DUNGEON.C` `F0172`'s fake-wall
`FIRST_THING = ENDOFLIST` rule when both party coordinates differ from a
closed fake wall's coordinates. The original map-1 mummy Thing in English
and Japanese `DUNGEON.DAT` is hidden by a synthetic closed fake-wall byte
in the diagonal pose, retained when one party axis aligns, and retained
when the fake wall is open. The ordinary original map pose and offscreen
GPU views remain unchanged. Actual fake-wall alcove art and M11 presentation
are still unverified.

## V2.2 wall creature draw filtering

The offscreen viewport now removes C04 creature candidates from wall and
closed fake-wall squares before its Thing admission check. ReDMCSB
`DUNVIEW.C` `F0115` ends the wall-alcove object pass before creature
drawing, so no wall ornament decision is needed for C04 groups. English
and Japanese original map-1 mummy Things are retained on their actual
corridor, removed when that sampled square is changed to either wall type,
and retained on an open fake wall. Other Thing classes on walls still
reject the frame. The test exercises original Things with synthetic wall
bytes; it does not prove a specific original wall-actor scene or live M11
composition.

## V2.2 original Rockpile creatures

The offscreen V2.2 viewport now draws resolved F31 Rockpile (C07) groups
with the same lighting, depth, contact occlusion and post processing as
the source scene and Mummies. ReDMCSB `DUNGEON.C` `G0243` gives Rockpile
GraphicInfo `0x0220` (front and attack), and `DUNVIEW.C` `G0219` gives
native image offset 21, transparent color 4, and front/attack heights
43/64. The retained original FM Towns graphics decode as items 605/606,
64x43 and 64x64, with 1,790 and 1,998 opaque pixels in both English and
Japanese editions. V2.2 scales the shallow silhouette volume by each
source image height relative to Mummy's 82 pixels. Both Rockpile images
build bounded, front-facing meshes of 282 and 460 quads in each edition.
Original map-1 group
`0x100a` at (15,5) has two Rockpiles and appears in a D1C east-facing
GPU probe from (14,5): drawing it changes 22,456 RGB pixels over the
scene-only view in both editions. The English offscreen capture was
visually inspected. A local static 120-frame sample measured 1.174 ms
p50 and 1.325 ms p95 with synchronous readback. The original source test
checks the group and front/attack image selection; an actual source-driven
Rockpile attack transition, same-state emulator capture and live M11
composition remain open.

The offscreen English and Japanese probes also set the attack bit on the
original `0x100a` active-group member, observe 4,109 changed RGB pixels,
clear the bit, and recover the exact front image. This checks the complete
front/attack GPU path and cache restoration using original pixels. It does
not exercise a source combat event.

## V2.2 owned GL session adapter

A CSB-only session now owns a hidden SDL3 GL 3.3 context and wraps the
source-driven V2.2 viewport. It saves and restores the caller's current
context, returns top-left RGBA only after a successful draw, and leaves
the destination unchanged on a rejected frame. English and Japanese F31
GPU probes compare its door frame byte-for-byte with the existing isolated
viewport, both with a different context current and with no context
current. The probes also check context restoration after open/draw/close
and buffer preservation on an invalid palette. This establishes a bounded
RGBA handoff suitable for a later SDL texture upload; it does not yet
verify composition, input, mode switching, or frame pacing in M11.

## V2.2 F31 viewport composition

A CSB-only RGBA compositor now places an offscreen V2.2 image in the
original 320x200 game's 224x136 dungeon viewport. It uses the retained
F31E/F31J layout owner for the source origin: (0,33) in English and
(0,31) in Japanese, matching ReDMCSB `COORD.C` `F0635`/`C696`/`C007`.
It copies only that rectangle into an already scaled frame, preserving
the surrounding source chrome and input areas. It validates dimensions,
strides, buffer bounds and variant before writing.

The focused local test checks the exact rectangle and unchanged exterior
at 2x and 4x in both languages, plus unchanged output on invalid input.
The English and Japanese original-media GPU probes render an F31 map-1
view at 448x272 from each edition's original DUNGEON.DAT, GRAPHICS.DAT
and executable, then verify every pixel of its placement in a 640x400
frame and preservation of every exterior pixel. These checks do not yet
establish live M11 presentation, input mapping, or emulator same-state
visual parity.

## V2.2 owned frame bridge

A CSB-only frame bridge now owns the hidden GL session and its bounded
224x136 viewport buffer at 1x to 4x scale. Its draw call accepts a scaled
source RGBA page, renders the current source pose, and publishes only the
source-coordinate dungeon rectangle. Rejected rendering or invalid frame
bounds leave the caller's page unchanged. Both original F31 editions pass
an offscreen GPU test comparing its complete 640x400 output byte-for-byte
with the separately tested session plus compositor, then checking that an
undersized destination cannot change any pixel. This verifies the frame
handoff contract, not live M11 presentation or gameplay parity.
The focused 120-frame original map-1 sample includes GL drawing, synchronous
readback and composition at 448x272 into 640x400. On the local Mesa AMD
renderer it measured English p50/p95 0.658/0.684 ms and Japanese
0.656/0.769 ms. These are isolated steady-state measurements with one
source pose, not a live game frame budget.

## V2.2 original palette switch cache

The offscreen V2.2 viewport retains the two most recent decoded F31
material atlases, keyed by the exact 16 RGB6 registers and the retained
graphics owner. Its GL renderer likewise retains two exact source-derived
environment, irradiance and GGX prefilter sets. A palette return reuploads
the corresponding pixels without redecoding the source archive or
reconvolving an unchanged environment. The cache uses bounded memory and
never writes original media to disk.

The original English and Japanese F31 GPU probes alternate executable
light rows 0 and 1 for 120 measured frames at the map-1 actor pose.
Before caching, the isolated p95 was 17.591/17.755 ms; after caching,
the local Mesa AMD p95 was 1.089/1.045 ms. The two rows produce different
frames, and returning to row 0 restores the complete 640x400 composited
frame byte-for-byte. Existing source palette, actor and GL probe checks
also pass. This verifies repeated switching between these two original
rows, not first use of every light row or full M11 frame pacing.

## V2.2 source 3D mode admission contract

The CSB presentation resolver now has a separate, default-off admission
signal for the source-bound FM Towns 3D renderer. With that signal set,
a V2.2 request remains V2.2 without the older bitmap art pack; removing
the signal restores the V2.1 fallback. The bitmap pack field remains
distinct. The focused headless mode probe passes 32/32 checks, including
reset, pack removal, fallback and DM1 independence. No product caller sets
the new signal yet, so this commit alone does not enable live CSB 3D.

## F31 light-row 3 register order

The original-media palette helper now applies each F31 executable color
entry by its register index. ReDMCSB `VIDEODRV.C` `G8154_LIGHT3` has two
successive entries for `0x18` and no entry for `0x17`; the later red
entry wins. The standalone helper leaves the unwritten register at zero,
while the live F0097 path retains the prior register value. Focused
material tests pass with original English and Japanese executables and
graphics, checking row 3 register 7 is unwritten and register 8 resolves
to RGB6 (36,0,0), alongside the existing atlas, detail and environment
checks. This fixes the helper's source-row representation; it does not
claim an emulator same-state frame match.

## V2.2 F0115 D0 and D4 ordinal correction

ReDMCSB `DUNVIEW.C` F0125:8005, F0126:8115, F0127:8294 and
F0128:8469-8477 pass cell-order nibbles to F0115. `COMPILE.H`
`M001_ORDINAL_TO_INDEX` at line 1039 subtracts one: D0C's `0x0021`
selects view cells 0 and 1, D0L's `0x0002` selects 1, D0R's `0x0001`
selects 0, and all D4 calls select 0. V2.2 had interpreted the named
back cells as indices 2/3 and thus chose the wrong group members.

The original English and Japanese map-1 mummy group `0x1003` has packed
cells `0x2c`. Facing west, the corrected D0C order chooses members 0/1,
D0L chooses 0, D0R chooses 1, and its actual D4C pose from (5,10)
chooses member 1. The original-media Thing test checks each selection;
both complete F31 GPU probes still pass. This establishes source cell
admission, not same-state emulator parity or all door occlusion.
The offscreen English and Japanese F31 GPU probes also render the original
map-1 pose (5,10) facing west after active-group binding. Both complete
without an unsupported-Thing fallback and differ from the scene-only
render by 21,108 RGB pixels. Both original-media captures were visually
inspected. This is a V2.2 rendering check, not an emulator comparison;
the scene delta includes all source actors visible in that pose.

## V2.2 source actor normal and roughness estimates

The offscreen V2.2 GL renderer now builds one bounded tangent-space detail
texture per cached F31 creature aspect, using the same linear-luminance
gradient estimate as its scene atlas. ReDMCSB `DUNVIEW.C` F0115:5319-5394
selects the creature image; the original art has no authored normal or
roughness maps. The cache keeps each detail texture with its exact RGBA
source image and uploads the pair only when those bytes change.

A focused C test passes gradient, transparent-pixel and output-bound checks.
The complete offscreen GPU probe passes with both original F31 English and
Japanese dungeon, graphics and executable files; its actor-upload receipt
remains two unique aspects for the three-actor view. The English D4 capture
was visually reviewed. Compared with the preceding flat-detail capture,
12,591 RGB pixels change inside the actor region (x=116..324, y=99..348).
The original Rockpile 120-frame offscreen run measured about 2.1 ms p95 on
the local integrated GPU. These estimates are not authored PBR maps, a live
M11 gameplay test, or a same-state emulator comparison.

## V2.2 owned GPU build target

The Linux CMake configuration now provides an opt-in
`firestaff_csb_v22_gpu` static target containing the owned OpenGL renderer,
viewport, SDL session and frame bridge. Its four translation units compile
through the generated CMake build with the installed OpenGL and SDL3 headers.
The focused actor-detail test is also registered in CTest and passes.
The GPU target is excluded from the default build and is not linked into
M11; the production 3D route and final link remain unverified.

## V2.2 bounded actor translation motion

The isolated GPU renderer now retains temporal history when a source actor
packet translates without changing its shape or source aspect. ReDMCSB
`DUNVIEW.C` F0115:5220-5257 reads the live group cells and F0115:5319-5394
selects the aspect. The previous actor origin feeds the shared depth-aware
motion buffer; altered meshes, source pixels and jumps beyond 1.1 world
units still reset history. A subpixel velocity threshold suppresses
blur from rasterization noise in static scene pixels.

The original English and Japanese F31 GPU probes pass. A controlled 0.1-unit
translation of an original mummy aspect changes 6,189 RGB pixels only in
its screen region (x=337..420, y=133..283) when blur is enabled, after
an exact reset-repeat comparison with blur disabled. The resulting capture
was visually inspected. An original-media static temporal run measured
1.865 ms p95, and a moving-camera blur run 1.848 ms p95, each over 120
offscreen frames on the local integrated GPU. This tests a synthetic move
of an authentic actor aspect, not live creature movement or same-state
emulator parity.

## V2.2 source actor identity in motion history

ReDMCSB `DEFS.H`:396-405 keeps a Thing's type/index in its low 14 bits
when its cell changes. The isolated viewport now pairs those bits with the
group member index as a stable actor key. The GPU history hashes keyed
actors in identity order and retrieves prior positions by key, so swapping
the draw order of two source actors does not exchange their motion vectors.
Anonymous diagnostic draws retain ordered matching. Duplicate keyed actors
reject the frame before modifying output.

The English and Japanese original-media F31 GPU probes both pass an exact
reset-repeat test after exchanging two active mummy draw entries, plus an
unchanged-output duplicate-key rejection. The GPU target translation units
compile through the local CMake configuration. This does not yet verify a
live group reorder, source AI movement or same-state emulator capture.

## V2.2 original F31 scroll in the isolated 3D viewport

ReDMCSB `DUNGEON.C` F0141 identifies Thing type 7 as a scroll, and
`DUNVIEW.C` F0115 draws its native object bitmap with color 10 transparent.
The V2.2 viewport now decodes F31 graphic 500 and places scroll Things in
the source quarter-square cell order. English and Japanese original media
both decode to 39 by 8 pixels, with 239 opaque and 73 transparent pixels.
The original-media scene Things check passes for source cell position and
visibility. The English and Japanese offscreen GL probes pass a synthetic
scroll linked into an original dungeon Thing chain: adding it changes 148
RGB pixels, and removing it restores the prior frame byte for byte. A
separate original-art draw changes 961 RGB pixels and was visually inspected.
The shipped F31 startup dungeons contain no scroll Thing, so the placement
test establishes the viewport path but not live gameplay or emulator parity.

## V2.2 original F31 potion floor objects in the isolated 3D viewport

ReDMCSB `DEFS.H`:1454-1466 and `DUNGEON.C` F0141 bind the F31 potion
subtype to an object aspect; `DUNVIEW.C` F0115 selects its native bitmap.
The V2.2 viewport now decodes the four native potion bitmap families for
all 21 source subtypes and places C08 floor Things by source cell. English
and Japanese F31 original-media aspect tests decode every subtype with
binary alpha. The local scene Things test passes source-cell placement and
rejects an invalid subtype. The English and Japanese offscreen GL probes
pass a subtype-0 potion inserted into an original Thing chain: 150 RGB
pixels change and removing it restores the prior frame byte for byte.
The English capture was visually inspected; the potion is partly occluded
by an authentic mummy. This is a synthetic placement of authentic F31 art,
not a live gameplay or same-state emulator comparison.

## F31 potion floor-object visibility gate

ReDMCSB `DUNVIEW.C` G2027/G2028 and F0115:4806-4812,4923 gate F31
floor objects by source zone row, with rear cells only at D3 and front
cells only at D0. The isolated V2.2 potion path now applies those gates
before constructing an actor. A focused original-media scene Things check
covers a missing zone, D3 near/far cells and D0 near/far cells in both F31
editions. English and Japanese offscreen GL probes still pass the visible
potion and exact removal/restore comparison. This verifies visibility
selection, not the remaining per-pile shift or emulator image parity.

## V2.2 original F31 floor chest in the isolated 3D viewport

ReDMCSB `DUNGEON.C` F0141 selects the C09 container's subtype;
`DUNVIEW.C` G0209/F0115 selects native floor bitmap 498 and mirrors it
on the right lane or the center lane's right cells. The V2.2 viewport
now decodes that F31 bitmap (47 by 27 pixels, 1,142 opaque and 127
transparent in both editions), places subtype-0 floor chests, and applies
the source F31 mirror predicate. The English and Japanese original-media
scene Things and GL probes pass. A synthetic chest linked into an original
Thing chain changes 2,336 RGB pixels; removing it restores the prior
frame byte for byte. The English capture was visually inspected. Wall
alcove chests still reject the complete 3D frame, and this result does
not establish live gameplay or same-state emulator parity.

## V2.2 original F31 C05-C10 floor objects in the isolated 3D viewport

ReDMCSB `DUNGEON.C` F0141 and `DUNVIEW.C` F0115 map the packed C05-C10
Thing subtype through G0237/G0209 to a native floor bitmap. The V2.2
viewport now accepts the six floor object families, extracts F31 subtypes
from their original record layouts, applies G2028 D0/D3 visibility and
the G0209 right-side flip for native images 498, 562 and 578, and caches
each source bitmap and mesh by graphic identity. The source scroll also
uses the F31 floor-object visibility gate. The original F31 item range
needs widths up to 80 pixels; bounded decode and silhouette geometry now
accept that width.

English and Japanese original-media tests decode and build 3D meshes for
all 180 C05-C10 subtype mappings. Both offscreen GPU probes pass original
art from synthetic weapon, armour and junk Things in an original dungeon
chain: respectively 1,069, 790 and 260 RGB pixels change, and each
removal restores the prior frame byte for byte. Existing scroll, potion,
chest, mummy and rockpile checks also pass. A 120-frame static source-actor
sample measured 1.224 ms p95 on the local integrated GPU. These tests do
not prove an actual gameplay object sequence, pile shifts, wall alcoves,
projectiles or same-state emulator parity.
## V2.2 crowded original actors and floor piles

The isolated V2.2 GPU path now accepts 16 actor draws per frame, up from
eight. ReDMCSB `DUNVIEW.C` F0115 traverses the visible Thing chain without
an eight-actor limit. Floor objects use F0115's G0217/G0223 sixteen-step
pile shifts per absolute cell; the shift table values are source exact,
while their 3D world-space projection is an estimate.

The focused scene test passed with both original F31 English and Japanese
dungeons, including shift sequence and wrap samples. The GPU probe passed
with both original dungeon, graphics and executable sets: adding a sixteenth
original mummy actor changed 24,756 RGB pixels; a synthetic nine-potion
Thing chain in an original dungeon scene changed 964 pixels from the base
view and 963 from a single potion, then restored exactly when removed.
The English nine-potion runtime capture was inspected. On this local AMD
renderer the 16-actor 120-frame static probe measured p50 1.507 ms and p95
1.615 ms. These are isolated pass costs, not whole-frame timings.
## V2.2 full-width F31 floor objects

ReDMCSB `DUNVIEW.C` F0115 draws floor objects at their native bitmap
dimensions. Both F31 original graphics sets have an 80-pixel-wide weapon
at C05 subtype 16. The V2.2 actor material buffer, normal/roughness
builder and GL validation now admit that width, matching the existing
silhouette mesh limit. The focused detail test passes at width 80 and
rejects 81. The English/Japanese original-media test decodes all 180
floor mappings and identifies the same widest subtype. Both complete
offscreen GPU probes draw that weapon (799 changed RGB pixels) and restore
the previous frame byte for byte after removal. Live M11 presentation
and same-state emulator comparison remain open.

## V2.2 complete F31 floor-object GPU sweep

The optional `--all-floor` original-media GPU probe inserts each of the
180 C05-C10 subtypes into an original dungeon Thing chain and draws it
through the full V2.2 viewport. English and Japanese F31 runs passed:
every subtype changed at least 25 RGB pixels in the chosen visible cell,
and each family restored the base frame byte for byte after removal.
This verifies the entire mapped image range in one pose. It does not
verify pickup/drop, other cells, wall alcoves or emulator image parity.
## CSB Modern Screamer bark, collar and root fan

The English and Japanese F31 G603 and G604 images decode to 61×60 and
60×60 (indexed FNV-1a `a0f8eaa3` and `87699054`). ReDMCSB
`DUNVIEW.C` G0219:1633 and `DUNGEON.C` G0243:685 select two poses,
key 13 and GraphicInfo `0x0020`. F0115:5321–5346,5466 selects the
same poses at every heading. Only the attack can be mirrored.

Both shared Screamer poses passed strict Bob validation, each with
86 watertight parts. The CSB adapter retains the shared Tripo offsets
and Bob root motion. It opens the collar, broadens the root bends and
fits the fan to each original width. Packed copies stay inside 0.48
units per axis. The centered model retains its full footprint.

The former green trunk and brown foliage used four indices. The new
bark, green dome with cyan highlights and yellow stalks use all eight
opaque F31 indices. Thirteen dark spots widen and another opens on
the left in G604. At native pixel centers the unlit projection matches
392/350 brown and 340/292 green samples in G603/G604. The silhouette
intersection over union improved from 71.4% in both poses to 74.7%
and 72.5%. The projected roots and the painted shadow still differ.

GCC and Clang shared creature checks and the F31E/J scene tests passed.
The focused Modern GL probe passed both editions with the default
driver and software rendering. A substituted prison group showed no
change on turns or a front flip. Mirroring the attack changed the
frame and the original Rockpile image returned byte for byte.

Separate MINI map 7 checks used the actual two, four, three and one
Screamers in groups `0x100A` through `0x100D`. The cameras looked
east from (20,20), south from (21,21) and north from (23,24) and
(24,22). All twelve English and Japanese frame pairs matched byte for
byte. The rest checks used the placed groups at activation. Attack
and mirrored attack used diagnostic aspect bits on member zero.

## V2.2 original F31 Screamer in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219 and `DUNGEON.C` G0243 select Screamer
front/attack native images 603/604, transparent color 13, and GraphicInfo
`0x0020`. The V2.2 scene now uses that source aspect rule, bounded
original image decode, silhouette mesh and the shared PBR/postprocess
path for C06 groups. Unsupported creature types still reject the frame.

English and Japanese original-media tests passed for the 61x60 front
and 60x60 attack images, source aspect choice, and mesh construction.
The offscreen GPU probe changed a Rockpile group in an original dungeon
pose to C06: front changed 27,415 RGB pixels from the Rockpile frame,
attack changed 920 from front, and restoring C07 restored the frame
byte for byte. The English Screamer GPU capture was visually inspected.
This verifies source art rendering in a constructed pose, not a live
Screamer encounter or matched emulator frame.
## V2.2 original F31 Ghost and bounded silhouette sides

ReDMCSB `DUNVIEW.C` G0219 and `DUNGEON.C` G0243 select Ghost C08
front/attack native images 607/608, transparent color 4, and
GraphicInfo `0x5225`. V2.2 now follows the front, attack and mirror
choice and renders the original art through its existing PBR path.
F31's decoded front is only 64x13 pixels (72 opaque); attack is 64x93
(2,240 opaque). The English and Japanese files agree. The near-floor
front appearance in the inspected GPU capture follows those decoded
dimensions; matched emulator framing remains unverified.

The attack image's transparency would require 2,854 per-pixel side
segments, exceeding the fixed 1,024-quad mesh budget. The mesh builder
keeps the original source alpha on front/back and selects the smallest
bounded side-cell stride. The original Ghost attack uses 752 quads with
this fallback; the earlier Mummy, Rockpile and Screamer mesh counts
remain unchanged. English/Japanese original-media material, source
aspect, mesh and full GPU probes pass. The GPU probe changed a Rockpile
group in an original dungeon pose to Ghost: front/attack/mirror deltas
were 20,068/13,922/1,779 RGB pixels, and restoring C07 restored the
frame exactly. A 120-frame static Ghost attack sample measured p50
1.203 ms and p95 1.220 ms locally. This is an isolated viewport cost,
not live whole-frame timing or emulator parity.
## V2.2 original F31 Skeleton in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219 and `DUNGEON.C` G0243 select Skeleton
creature type 12's front, side, back and attack at native images 619-622,
transparent color 4, with GraphicInfo `0x6038`. V2.2 now follows that
source aspect and side-mirror rule using the live group direction and
aspect. The four images decode to 61x80, 60x80, 56x80 and 38x76 in both
F31 editions. All four original-art meshes fit the fixed budget at
972/780/310/650 quads; prior creature mesh counts remain unchanged.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. The GPU probe changes an original Rockpile
group pose to Skeleton: front/side/back/attack differ by
33,618/6,253/5,856/5,240 RGB pixels, and restoring the original type
restores the frame byte for byte. The English front image was visually
inspected. A 120-frame static Skeleton front pass measured p50 1.244 ms
and p95 1.266 ms locally. This is an isolated viewport cost. The probe
tests a constructed group pose, not a live Skeleton
encounter or same-state emulator parity.
## V2.2 frame bridge destination preflight

The CSB-owned bridge now validates the scaled F31E/F31J destination
extent, stride and source viewport origin before starting its GPU draw.
ReDMCSB `COORD.C` F0635 C696 C007 owns the 224x136 view on the
320x200 page. Both English and Japanese original-media GPU probes pass:
valid bridge output still matches separate source-page composition,
short buffers and short row strides are rejected with the output
unchanged, and the caller's GL context remains current. This proves
the tested output and rejection contract; live M11 frame pacing and
temporal history over mode switches remain open.
## V2.2 original F31 Stone Golem in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219 gives creature type 9 front, side, back and
attack images at native items 609-612. The packed `0x14` aspect color
uses low-nibble palette index 4 as transparency; `DUNGEON.C` G0243
specifies GraphicInfo `0x71B8`. V2.2 now follows that source aspect,
direction and mirror rule. The original images measure 61x101, 51x101,
63x101 and 57x100; the bounded actor material, detail, mesh and GPU
paths accept the 101-pixel height. EN and JP images decode identically.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. The four meshes use 442/418/382/382 quads.
In a constructed type-9 group on an original Rockpile dungeon pose,
front/side/back/attack differ by 42,075/2,025/1,999/1,907 RGB pixels;
restoring the type restores the original frame exactly. The English
GPU capture was visually inspected. This verifies the isolated viewport
path, not live encounter behavior or matched emulator parity.
## CSB Modern Black Flame scale, forks and embers

F31E/J G617 (53×80, indexed FNV-1a `eea21cc4`) and G618
(64×99, `25dbc333`) both leave seven clear rows under the coals.
ReDMCSB `DUNGEON.C` G0243:699 gives C11 one square, movement ticks
255 and GraphicInfo `0x0225`. `DUNVIEW.C` G0219:1638 and
F0115:5321–5346,5465–5468 select only front, attack and reflection.
This supersedes the earlier direction changes for this model.

The CSB adapter fits the existing Tripo shell and Bob branches to
73 and 92 visible rows. The raised tips now stop at 0.99 of the
ceiling height instead of reaching 1.087. Two left branches open
during the attack. The shared coals, soot, smoke and tongues use
the source palette, with a low glow on the hot bands. The exact
positions of individual sparks and the two dark brown attack pixels
remain approximate. No shared DM1 model or shader changed.

Strict Bob checks on each fitted pose found 51 watertight parts and
5,456 triangles. Unlit silhouette overlap at native pixel centers rose
from 68.6% to 78.5% for G617 and from 72.4% to 75.6% for G618.
GCC and Clang geometry checks, all 16 F31E/J direction and aspect
combinations and both editions of the default and software Modern GL
probe passed. The centered substitution restored the scene exactly.

On MINI map 2, original groups `0x107d`, `0x107e` and `0x1082` gave
identical adjacent views between editions. From (4,16) facing north
the four controlled aspect combinations of `0x107e` also matched.
The earlier narrow fallback rejected wall item `0xa004` at (4,17).
After routing native F31 through the layout-backed scene path, the
`csb_v22_mini_wall_gl_original` regression drew `0x107f` from (6,16) west.
Both editions produced identical frames with visible red coals. The test
reads a bounded prefix of the original archive and checks the member hashes
before binding C696. The legacy viewport failed the same check. The camera
was placed directly. Natural attacks and matched emulator comparisons remain
open.

## V2.2 original F31 Black Flame in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1638 maps type 11 front/attack art to native
items 617-618. Packed color `0x14` uses palette index 4 for transparency.
`DUNGEON.C` G0243 MEDIA720:699 gives GraphicInfo `0x0225`, including
source mirror selection. Both original editions decode the aspects as
53x80 and 64x99; their bounded meshes use 700 and 836 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. The GPU probe constructs type 11 on an
original Rockpile group pose: front/attack/mirror differ by
31,434/3,505/1,115 RGB pixels, and restoring type 7 restores the frame
exactly. The English GPU capture was visually inspected. This verifies
isolated rendering, not a live encounter or matched emulator parity.
## CSB Modern Couatl poses and square bounds

ReDMCSB `DUNVIEW.C` G0219:1640 and F0115:5321-5360,5465-5468
select G623-626 and their reflections using `DUNGEON.C` G0243:706
(`0xB23D`). F31E and F31J decoded index hashes (FNV-1a) agree at
`389456d4`, `6a5226ce`, `833dc674` and `76f7619b`. Strict Bob
evaluation of the shared Couatl gave 34 watertight parts in each
pose. The CSB adapter now selects the profile and rear joints, reflects
the profile at delta 1, honors the front and bite flips, and colors
the feathers, scales, belly, palate and fangs from the active palette.
The shared Bob model stays unchanged.

The four 18,876-vertex packets fit below the ceiling. The 111-pixel
profile spans 0.98 square. The body clears 9/5/0/5 bottom rows where
only the source shadow remains. The original-media probe maps each
packet back to its native frame and measures unlit silhouette
intersection over union, including painted shadow pixels in the source.
Front, side, rear and bite gave 1835/3102, 2431/4133, 2239/3425 and
2044/3025. Both wing colors appear in every view. The default and
software GL probes passed in both languages and restored the original
Rockpile frame after controlled C13 substitution.

A separate local check of the placed groups on MINI map 5 examined
37 Couatl packets at 15 fixed camera positions per edition. All stayed
inside their source squares. Previously 84 submitted vertices of group
`103c` entered the wall beside (27,6) in three views. The four captures
around `108c` at (26,22) matched across editions. Setting only its attack
bit changed the front and preserved both profiles and the rear exactly.
GCC, Clang and an address and undefined behavior sanitizer run passed
the shared creature checks. Live combat and emulator comparison remain
open.

## V2.2 original F31 Couatl and wide actor image support

ReDMCSB `DUNVIEW.C` G0219:1640 maps type 13 front/side/back/attack
art to native items 623-626, with packed color `0x1d` using index 13
as transparency. `DUNGEON.C` G0243 MEDIA720:706 gives GraphicInfo
`0xB23D`. Both original editions decode these images as 64x96,
111x93, 64x96 and 64x90. The bounded material, actor detail, mesh and
GPU paths now accept the 111-pixel side width while retaining the
101-pixel height cap. The four meshes use 800/518/768/702 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-13 group in an original
dungeon pose gives front/side/back/attack deltas of
51,105/8,308/6,584/6,151 RGB pixels; restoring the source Rockpile
type restores the frame exactly. The English GPU capture was visually
inspected. A 120-frame static front sample measured p50 1.277 ms and
p95 1.331 ms locally. This is isolated viewport cost, not live
whole-frame timing or same-state emulator parity.
## V2.2 original F31 Vexirk in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1641 maps type 14 front/side/back/attack
art to native items 627-630, with palette index 4 transparent.
`DUNGEON.C` G0243:708 gives GraphicInfo `0x1638`. English and
Japanese original media decode these images as 30x49, 29x49, 30x49
and 64x56; their bounded meshes use 182/178/182/798 quads.

Original-media material, source-aspect, mesh and complete GPU probes
pass in both editions. A constructed type-14 group in an original
dungeon pose gives front/side/back/attack deltas of
21,913/2,014/1,526/4,403 RGB pixels; restoring the source Rockpile
type restores the frame exactly. The English GPU capture was visually
inspected. This verifies isolated presentation, not live encounter
behavior or matched emulator parity.

## V2.2 original F31 Magenta Worm in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1642 maps type 15 front/side/back/attack
art to native items 631-634. Packed color `0x14` uses palette index
4 as transparency; `DUNGEON.C` G0243:709 gives GraphicInfo `0x523D`.
The original images measure 62x59, 112x43, 57x58 and 64x67 in both
editions. The bounded material, detail, mesh and GPU paths now admit
the 112-pixel side width; their meshes use 360/494/336/480 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-15 group in an original
dungeon pose gives front/side/back/attack deltas of
32,948/5,223/4,823/4,753 RGB pixels, and restoring type 7 restores
the frame exactly. The English GPU capture was visually inspected.
This verifies isolated rendering, not authentic encounter framing or
matched emulator parity.

## CSB C16 Ant Man poses and materials

G0219:1643 identifies the CSB Ant Man. Both F31 editions agree on
G635-638 with pixel FNV-1a hashes d105236b, 1a7926a4, f789d27e and
4b43b397. The CSB Bob model adapts the Trolin study's club grip and
splayed toes to the insect's bent legs, plated torso, red eyes,
mandibles and two long antennae. Each of four poses uses 2,916 vertices
and 5,548 triangles. DM1 retains its existing Trolin.

The projected palette index set matches each original. Front, profile,
rear and strike silhouette intersection over union including the painted
floor shadow rose from 57.5%, 49.4%, 59.2% and 50.0% to 65.8%, 62.5%,
69.4% and 69.1%. Excluding indices 0 and C from the lower two fifths of
the source as a shadow estimate gives 74.5%, 65.9%, 75.7% and 74.6%.
The active CSB palette supplies color. The shell normals, polished eyes,
wood roughness and club depth are estimates.

Strict Bob checks reported watertight parts and repeat export matched
byte for byte. GCC and Clang checked geometry, normals, UVs and material
channels. The F31E/J X11 and software GL probes verified G0243:710 and
F0115 reflection. Front remained unchanged, the side and attack flipped
and the substituted C07 frame was restored exactly. All four F31E
captures were reviewed. A natural encounter remains unverified.

## V2.2 original F31 Trolin in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1643 maps type 16 front/side/back/attack
art to native items 635-638 with palette index 4 transparent;
`DUNGEON.C` G0243:710 gives GraphicInfo `0xA038`. Both F31 editions
decode the images as 63x80, 56x74, 62x80 and 49x74. Their bounded
meshes use 866/702/728/536 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-16 group in an original
dungeon pose gives front/side/back/attack deltas of
35,672/4,392/4,732/4,576 RGB pixels; restoring the source Rockpile
type restores the frame exactly. The English GPU capture was visually
inspected. This verifies isolated presentation, not live encounter
behavior or matched emulator parity.
## CSB C17 Muncher jaws and hooked tail

ReDMCSB DUNVIEW.C G0219:1644 and DEFS.H M618:2392 give G639-642.
Both original editions have matching pixel FNV-1a hashes 618896c7,
23e3aded, ba50ee07 and 2d464164. The CSB Muncher has three sets of
teeth, two small horns and a hooked tail. DM1 retains its Giant Wasp.

The local Bob source gives each mouth a recessed throat and staggered
teeth. The front and profile each use 4,406 triangles. The rear turns
the resting pose and fits it to the occupied area in G641. The strike uses
4,886 triangles to raise both outer jaws and extend the tail. The
viewport now applies the G0243:711 and F0115:5465-5468 mirror rules.

Before lighting, front, profile, rear and attack silhouette intersection
over union rose from 19.4%, 17.7%, 18.2% and 20.2% to 84.2%, 80.0%,
71.7% and 81.5%. Each projection uses the same visible palette indices
as its source. Strict Bob checks passed with watertight parts. Repeated
exports matched byte for byte, including both existing Rive poses.
GCC and Clang passed the geometry checks. F31E/J X11 and software GL
probes verified four poses, front and attack flips, both side directions
and exact restoration of the C07 group frame. The four F31E captures
were reviewed. Depth, surface finish and flight height remain estimates.

## V2.2 original F31 Giant Wasp in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1644 maps type 17 front/side/back/attack
art to native items 639-642, with packed color `0x24` using palette
index 4 as transparency. `DUNGEON.C` G0243:711 gives GraphicInfo
`0xF23D`. The original images measure 46x34, 42x35, 41x35 and 48x48
in both editions; their bounded meshes use 252/270/232/320 quads.
G0219 selects creature coordinate set 2, whose D1C Y coordinates in
`DUNVIEW.C` G0224:1866 are 24 pixels above set 0's first cell. The
isolated 3D mesh uses a 0.26-world-unit lift derived from that source
separation and its existing 0.9/82 world-to-image height scale.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-17 group in an original
dungeon pose gives front/side/back/attack deltas of
25,065/602/526/1,671 RGB pixels, and restoring type 7 restores the
frame exactly. The English GPU capture was visually inspected and
shows the creature above the floor. This verifies isolated presentation,
not calibrated 3D height, live behavior or matched emulator parity.
## V2.2 original F31 Animated Armour in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1645 maps type 18 front/side/back/attack
art to native items 643-646 with palette index 4 transparent;
`DUNGEON.C` G0243:712 gives GraphicInfo `0xA3BD`. Both original
F31 editions decode the images as 60x89, 63x88, 55x89 and 60x89.
Their bounded meshes use 636/658/572/544 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-18 group in an original
dungeon pose gives front/side/back/attack deltas of
37,539/1,118/538/906 RGB pixels; restoring the source Rockpile type
restores the frame exactly. The English GPU capture was visually
inspected. This verifies isolated presentation, not live encounter
behavior, exact wall occlusion or matched emulator parity.
## CSB Modern Water Elemental scale, direction and spray

The shared Bob builder normalizes each pose by height. The CSB adapter
previously lowered the resting pool but left it 2.85 squares wide. It
now centers the wash in 0.98 of a square, scales its depth with its
width and curls both edges up. The attack spans 85 native pixels at
0.9/82 world units per pixel. Two low drops form the dark splashes at
the foot of the wave. The shared mesh and DM1 renderer are unchanged.

ReDMCSB `DUNGEON.C` G0243:719 specifies one full square and GraphicInfo
`0x0225`. `DUNVIEW.C` G0219:1647 and F0115:5321–5346,5465–5468
use only G651 and G652, with a separate mirror bit. This supersedes
the earlier direction changes for water. Both F31 editions decode
G651 at 95×26 (indexed FNV-1a `785e1c5f`) and G652 at 85×80
(`69599ab1`). The fitted poses use all the source inks. The currents
follow the shared UVs and sample map colors 9 and 10, blue and white.

At native pixel centers the unlit silhouette intersection over union
rose from 63.4% to 82.8% for G651 and from 77.7% to 79.1% for G652.
Strict Bob checks on each fitted export found 36 watertight parts
and 5,370 triangles. The GCC and Clang geometry tests passed.
F31E/J scene tests covered all 16 direction and aspect combinations.
The Modern GL probe passed on the default driver and in software
with exact scene restoration after the centered C20 substitution.

A separate check activated the original groups on MINI map 6 using
F0195 and F0093 sets 4 and 5. All six adjacent views matched byte
for byte across editions. From (5,24) looking south, group `0x102e`
at (5,25) started mirrored. Its four controlled aspect combinations
also matched. The wave shape and highlights remain approximations.
A naturally triggered attack and matched emulator frames remain open.

The pool and surge now use a dedicated linear normal and roughness
map. The two slopes from `dm1_modern_scene.c` water_detail follow the
same currents as the palette bands. A lower roughness at the white
crests concentrates the reflected light. Droplets keep their curved
mesh normals. The material stays opaque. F31 supplies the reference
colors. The shape and wet response of the highlights are approximations.

The albedo atlas with a distinct marker per ink and all eight C20
vertex streams were byte-identical before and after the material
change. GCC and Clang checked normal lengths, matching wave bands,
white crest roughness and the separate droplet slot. The default
and software F31E/J GL probes retained the same unlit overlaps and
restored the original scene. All six MINI map 6 comparisons and four
controlled aspects again matched across editions.

In the 640×400 view of `0x102e` described above, the default driver
showed broader highlights on blue surfaces. Within x=120..519 and
y=60..349, select pixels where blue exceeded red by more than 45 in
the preceding render. Of those, 31 pixels in the resting pose reached
160 in both red and green before the change and 312 afterward.
For the controlled unmirrored attack the count rose from 66 to 498.
This measures the lighting change only. The actor material has no
scene transmission or refraction.

## V2.2 original F31 Water Elemental in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1647 maps type 20 front/attack art to native
items 651-652 with palette index 4 transparent;
`DUNGEON.C` G0243 MEDIA720:719 gives GraphicInfo `0x0225`. Both F31
editions decode the images as 95x26 and 85x80, with bounded meshes
of 340 and 678 quads. The short original front image produces a low
silhouette in the isolated GPU capture.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-20 group in an original
dungeon pose gives front/attack/mirror deltas of
23,556/14,182/4,202 RGB pixels; restoring the source Rockpile type
restores the frame exactly. The English GPU capture was visually
inspected. This verifies isolated presentation, not live encounter
behavior or matched emulator parity.

## V2.2 original F31 Oitu in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1648 maps creature type 21 to front,
side, back and attack at native items 653-656, with palette index 4
transparent. `DUNGEON.C` G0243 MEDIA720:721 gives GraphicInfo
`0xA3BD`. English and Japanese F31 media decode these images as
103x77, 94x81, 105x77 and 106x77 pixels. Their bounded meshes use
518, 426, 502 and 606 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-21 group in an original
dungeon pose gives front/side/back/attack deltas of 44,318/42,774/
44,323/45,685 RGB pixels from the original Rockpile frame; restoring
type 7 restores the frame byte for byte. The English GPU capture was
visually inspected. This verifies isolated rendering, not a live Oitu
encounter, exact wall occlusion or matched emulator parity.

## CSB C22 Viper Demon in Modern 3D

ReDMCSB DUNVIEW.C G0219:1649 and DEFS.H M618+73 select G657–660.
F31E/J both decode the front at 64×87 (pixel FNV-1a c310dd8f),
side at 62×90 (5286f6ae), back at 64×87 (b5982ebf) and strike at
64×88 (27060032). G658 leaves four clear rows under the coil.
DUNGEON.C G0243:722 gives 0x53BD. F0115:5321–5337 and 5465–5468
select the pose and reflect the front, side or attack.

The editable CSB Bob model has a spiked serpent tail, curved belly
plates, a broad mantle, a pendant and a horned head with two fangs.
Both sets of claws rise during the strike. Twelve slots use the active
palette, including indices 9 and A for the lower scales. Depth, surface
normals and roughness are inferred. DM1 keeps its two-legged Demon.

Native silhouette intersection over union inside the four image bounds
rose from 51.4/37.1/51.5/54.3% to 83.6/81.6/84.5/82.1%. Each projected
palette index set matches the source before lighting. The rear has
2,808 vertices and 5,216 triangles. The other poses each have 2,720
vertices and 5,052 triangles. Bob reported watertight parts without
warnings. C22, C01, C04, C08 and C16 exports repeated byte for byte.
GCC and Clang checked geometry and materials. The wide placement and
X11 default and software GL checks passed on both editions, including
the three reflection checks and exact restoration of the C07 frame.

Fixed F31E/J MINI map 0 views checked centered group 0x1027 from
(17,4) and (19,4) and pack 0x1078 from (15,26) facing south. All
vertices stayed inside their source square and clear of walls. The
four members occupied separate 0.48-square footprints with a 0.02 gap.
The same check passed with a controlled strike by member 0. These
views do not establish live attack timing or emulator parity.

## V2.2 original F31 Demon in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1649 maps creature type 22 to native
front/side/back/attack items 657-660, with palette index 4 transparent.
`DUNGEON.C` G0243 MEDIA720:722 gives GraphicInfo `0x53BD`. Both F31
editions decode the images as 64x87, 62x90, 64x87 and 64x88 pixels;
their bounded meshes use 660, 572, 720 and 634 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-22 group on an original
dungeon Rockpile pose changes 43,781/42,458/43,871/44,336 RGB pixels
for front/side/back/attack; restoring type 7 restores the frame byte
for byte. The English GPU capture was visually inspected. This verifies
isolated rendering, not a live Demon encounter, exact wall occlusion
or matched emulator parity.

## CSB Modern Lord Chaos crown, cloak and attacking hand

F31E/J G661–664 have identical decoded FNV-1a hashes on both editions
(`73764546`, `8b33d544`, `aadef259`, `bdbe836a`). ReDMCSB
`DUNVIEW.C` G0219:1650 and F0115:5321–5360,5465–5468 use the side
and rear before the attack. Delta 1 mirrors G662. The explicit flip
affects G664 and leaves G661 unchanged (`DUNGEON.C` G0243:730).

Strict Bob evaluation of both shared Lord Chaos poses gave 42 watertight
parts each. The CSB adapter fits the existing mesh to the four native
frames at 0.99/97 units per pixel. The crown now clears the ceiling.
The rear uses black throughout, matching all 5,031 opaque G663 pixels
in color. G664 adds red to the torn mantle and shows yellow eyes and
silver claws. Palette indices 9 and 10 follow the active map.

At native pixel centers, unlit silhouette intersection over union
increased from 84.0/77.2/87.7/84.8% to 88.0/79.8/87.8/89.2% for
front, side, rear and attack. These measurements include the original
painted floor shadows. The projected mesh covers all four red front
eye samples, the one red profile sample and all six yellow attack eye
samples, plus nearby pixels. It covers three of eight silver claw
samples and omits the single brown G662 pixel at (45,21).

GCC and Clang shared creature checks passed. The focused Modern GL
probe passed on both F31 editions with the default driver and software
rendering. Replacing the two Rockpiles in group `0x100A` with a
single centered C23 produced four distinct views. Restoring the group
restored the frame byte for byte. A separate MINI map 0 check used
group `0x1027` at (18,4) and F0093 sets 10 and 11. All four poses
and the two reflections matched between editions. Both checks used
controlled substitutions. Live encounter comparison remains open.

## V2.2 original F31 Lord Chaos in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1650 maps creature type 23 to native
front/side/back/attack items 661-664, with palette index 4 transparent.
`DUNGEON.C` G0243 MEDIA720:730 gives GraphicInfo `0x0038`. English
and Japanese F31 media decode the images as 54x97, 64x94, 64x96
and 59x95 pixels; their bounded meshes use 556, 540, 334 and 606
quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-23 group on an original
dungeon Rockpile pose changes 45,033/45,033/45,106/45,035 RGB pixels
for front/side/back/attack; restoring type 7 restores the frame byte
for byte. The English GPU capture was visually inspected. This verifies
isolated rendering, not a live Lord Chaos encounter, exact wall
occlusion or matched emulator parity.

## V2.2 original F31 Red Dragon and wide actor support

ReDMCSB `DUNVIEW.C` G0219:1651 maps creature type 24 to native
front/side/back/attack items 665-668, with palette index 4 transparent.
`DUNGEON.C` G0243 MEDIA720:731 gives GraphicInfo `0x97BD`. English
and Japanese F31 media decode the images as 118x94, 144x94, 115x93
and 120x94 pixels. The actor material, detail, silhouette mesh and GPU
buffers now accept the 144-pixel source side width while retaining the
101-pixel height cap. The four meshes use 766, 722, 872 and 716 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. The local actor-detail check admits width 144
and rejects 145. A constructed type-24 group on an original Rockpile
pose changes 87,178/87,179/87,179/87,179 RGB pixels for front/side/
back/attack; restoring type 7 restores the frame byte for byte. The
English GPU capture was visually inspected. This verifies the isolated
render path, not a live Red Dragon encounter, exact size and occlusion
or matched emulator parity.

## CSB Modern Grey Lord stance and robe

F31E/J G670 decodes to 64×90 with indexed FNV-1a `ee1ed259`.
ReDMCSB `DUNGEON.C` G0243:733 gives C26 a full square and
GraphicInfo zero. `DUNVIEW.C` G0219:1653 and F0115:5321–5346
select the front for every direction. The CSB adapter now holds
the shared Bob model in its open-handed pose, including when
the flip or attack bits are set.

The fitted model raises the face and widens the sleeves, cuffs and
hands. The active palette supplies blue pupils, white beard and
hood, brown skin, grey folds, gold binding and a tied belt. Strict
Bob checks of the fitted export found 23 watertight parts with
7,758 triangles. The unlit silhouette intersection over union at
native pixel centers increased from 84.8% to 88.5%. All source
palette indices appear, with both blue pixels at (28,10) and (34,10).
The cloth folds and small stitches remain approximations.

GCC and Clang shared creature tests passed. The F31E/J scene test
checks all 16 combinations of direction and high aspect bits.
The Modern GL probe passed in both editions on the default driver
and with software rendering. A centered C26 substituted for two
Rockpiles gave identical frames across four directions and restored
the original scene byte for byte.

In both MINI dungeons the centered C26 group `0x1025` sits at
(0,26) on map 0 with walls to the north, south and east. A separate
corridor check used a controlled C26 substitution on centered group
`0x1027` with the camera at (17,4) looking east. All directions and
both editions matched with F0093 sets 10 and 11. A natural encounter
and matched emulator comparison remain open.

## V2.2 original F31 Grey Lord front in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1653 maps creature type 26 to native
front item 670 with palette index 4 transparent. `DUNGEON.C` G0243
MEDIA720:733 gives GraphicInfo `0`, so F0115 selects only the front.
Both English and Japanese F31 media decode a 64x90 image, producing
a bounded 418-quad mesh.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-26 group on an original
Rockpile pose changes 39,832 RGB pixels; restoring type 7 restores
the frame byte for byte. The English GPU capture was visually
inspected. This verifies isolated presentation, not a live Grey Lord
encounter or matched emulator parity.

## CSB Modern Giant Scorpion poses and shell

F31E/J G584..587 decode to 100×84, 105×84, 104×70 and 110×83
with indexed FNV-1a hashes `5ac2619b`, `2d6b4c94`, `36151158` and
`98394db9`. ReDMCSB `DUNVIEW.C` G0219:1627 and F0115:5321–5346,
5465–5468 use a reflected profile at delta 1, allow front and strike
flips and prefer side and rear views to a strike. `DUNGEON.C`
G0243:673 assigns C00 a full square.

The CSB adapter poses the shared Bob mesh locally. The legs, pincers
and tail occupy 0.98 units in each horizontal axis. G586 lowers the
rear silhouette by 14 rows. The shell uses the active gold, brown and
yellow shades with cool highlights, white fangs and a grey strike tip.
The short ridges and roughness are inferred from the art. Strict Bob
checks of all four adapted exports found 27 watertight parts and
5,444 triangles per view.

At native pixel centers over a 0.98-unit width and 0.9/82 units per
row, unlit silhouette intersection over union rose from
58.3/55.2/53.4/58.7% to 63.0/61.3/65.9/68.8%. These comparisons
include the original painted shadows. The visible palette index sets
match all four frames. Five of fifteen frontal white samples and seven
of twenty-one attack samples land on the model's white fangs.

GCC and Clang shared creature tests, the F31E/J scene check and both
editions of the Modern GL probe passed with the default driver and
software rendering. The centered probe substitutes C00 for two
Rockpiles and verifies byte-exact restoration.

Separate MINI checks loaded both complete map 4 startup states with
eight active groups each and F0093 sets 0 and 2. At (1,19) facing
south, group `0x1072` has aspect `0x00` in English and `0x40` in
Japanese. The views differed by 43,596 RGB pixels. Toggling that bit
alone reproduced the other edition's frame byte for byte in both
directions. The saved views of groups `0x104D`, `0x104E` and
`0x1051` matched across editions looking west from (18,4), east
from (17,3) and east from (18,4). The attack and its reflection used
diagnostic aspect bits on `0x1072`.

## V2.2 original F31 Giant Scorpion in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1627 maps creature type 0 to native
front/side/back/attack items 584-587. Packed color `0x1D` uses
palette index 13 as transparent; `DUNGEON.C` G0243 MEDIA720:673
gives GraphicInfo `0x623D`. English and Japanese F31 media decode
the images as 100x84, 105x84, 104x70 and 110x83 pixels; their
bounded meshes use 372, 472, 764 and 826 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-0 group on an original
Rockpile pose changes 52,989/53,186/51,399/53,582 RGB pixels for
front/side/back/attack; restoring type 7 restores the frame byte for
byte. The English GPU capture was visually inspected. This verifies
isolated rendering, not live encounter behavior, exact coordinate-set
height or matched emulator parity.

## CSB C01 Slime Devil at rest and attacking

F31E/J both decode G588 as 53×64 (pixel FNV-1a a40f78b5) and G589 as
64×67 (ffe68b25). DUNVIEW.C G0219:1628 identifies C01 as the Slime
Devil with transparent index B. The CSB Bob model has a horned crown,
slanted eyes, a folded lip and two split hands. It raises the hands
and opens its mouth in G589. DM1 keeps its own Swamp Slime model.
The CSB renderer blends active palette indices 6, 7 and A across the
body. Depth, mottling, surface normals and roughness are estimates.

Within each original frame, silhouette intersection over union rose
from 81.3% to 89.6% at rest and from 77.0% to 86.5% in attack. Both
projected palette index sets match the originals before blending and
lighting. G588 uses 3,310 vertices and 6,252 triangles. G589 uses
3,126 vertices and 5,932 triangles. Bob reported watertight parts
without warnings and a second export matched byte for byte.

GCC and Clang checked extents, normals, texture coordinates, palette
and material channels. F31E/J X11 and software GL probes verified
G0243:675 and F0115:5321-5346,5466-5468. Direction changes left the
image unchanged, both explicit flips changed the frame, and the C07
frame was restored exactly. All four F31E captures were reviewed.
A natural encounter remains open.

## V2.2 original F31 Swamp Slime in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1628 maps creature type 1 to native
front/attack items 588-589. Packed color `0x0B` uses palette index
11 as transparent; `DUNGEON.C` G0243:675 gives GraphicInfo `0xA625`.
English and Japanese F31 media decode the images as 53x64 and 64x67
pixels; their bounded meshes use 316 and 404 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-1 group on an original
Rockpile pose changes 30,145/31,192/30,530 RGB pixels for front/
attack/mirror; restoring type 7 restores the frame byte for byte.
The English GPU capture was visually inspected. This verifies the
isolated viewport path, not a live Swamp Slime encounter or matched
emulator parity.

## CSB Modern Giggler palette and stride

ReDMCSB `DUNVIEW.C` G0219:1629, F0115:5321–5346,5465–5468 and
`DUNGEON.C` G0243:680 select G590..592 and reflect G591 at delta 1.
The F31E/J indexed FNV-1a hashes are `2d2e1f14`, `9ce84f56` and
`e71a71fd`. The attack bit leaves all three views unchanged.

The shared import has a single material. CSB now reads the corner
colors and contrast atlas to separate the cyan and blue arms, brown
hide and green legs. The eyes, mouth and tongue use a local projection
to keep them together across UV seams. The two Bob stride endpoints
place the raised foot on opposite sides in G590 and G592. Both rear
and front keep the high elbow on the viewer's right. Noncentered
groups use the quarter-square fit. Strict Bob checks passed for the
shared study and stride guides at −1, 0 and 1 and for all three fitted
exports. Each watertight export had 2,667 vertices and 5,346 triangles.

Unlit silhouette intersection over union at native pixel centers rose
from 43.5/34.0/43.9% to 48.0/42.4/47.9% including painted shadows.
The visible palette sets match G590 and G591. G592 omits black
from the shadow. The checks cover both arm shades, brown hide, green
legs and facial details. Arm angles and the floor shadow still differ.

GCC and Clang shared creature tests and the F31E/J scene test passed.
The original-media GL probe passed on the default driver and with
software rendering in both editions. It substitutes C02 on a Rockpile
group, checks both profile directions and restores the original frame
byte for byte. A separate MINI dungeon check placed the camera at
(18,26) facing east on map 6 with F0093 sets 4 and 5. Centered group
`0x1096` at (19,26) faced north. Its reflected profile matched across
editions, as did the three other directions selected in memory.

## V2.2 original F31 Giggler in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1629 maps creature type 2 to native
front/side/back items 590-592. Packed color `0x0B` uses palette
index 11 as transparent. `DUNGEON.C` G0243 MEDIA720:680 gives
GraphicInfo `0x6198`, whose F0115 aspect selection has no attack
bitmap. English and Japanese F31 media decode the three selected
images as 47x48, 48x48 and 48x48 pixels; their bounded meshes use
490, 628 and 482 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-2 group on an original
Rockpile pose changes 21,758/21,550/21,645 RGB pixels for front/
side/back; restoring type 7 restores the frame byte for byte. The
English GPU capture was visually inspected. This verifies isolated
rendering, not a live Giggler encounter or matched emulator parity.

## CSB C03 Flying Eye and packed wing clearance

ReDMCSB DUNVIEW.C G0219:1630 and G0224:1866 select coordinate set 2.
F31E/J both decode G594 at 64×61 (pixel FNV-1a 96c2f90a) and G595
at 63×61 (2f58db72). The CSB Bob model has a single green iris,
a red near wing, a brown far wing and a tapering tail. In G595 both
wings turn red, the eye drops below the loop and the lowest row stays
clear. DM1 retains its Wizard Eye. The active palette supplies color.
Depth, surface normals and roughness are estimates.

Silhouette intersection over union inside the native frames rose from
35.9% to 84.6% at rest and from 35.7% to 82.0% in attack. Both projected
palette index sets match before lighting. The poses have 3,109 and
2,980 vertices, with 5,918 and 5,688 triangles. Bob reported watertight
parts without warnings. Repeat exports of C01, C03, C04, C08 and C16
matched byte for byte. GCC and Clang checked geometry and materials.

DUNGEON.C G0243:682 gives C03 quarter-square size and 0xB225. The
noncentered copy now fits within 0.48 square, preserving depth and
height. The centered model retains its original width. F31E/J X11
and software GL probes checked F0115 reflection in both poses, unchanged
pixels for direction alone and exact restoration of the C07 frame.
Both editions passed the wide placement checks. Four F31E captures
of the substituted pair showed the wings clearing the wall after
fitting. A natural encounter and exact flying height remain open.

## V2.2 original F31 Wizard Eye and flying height

ReDMCSB `DUNVIEW.C` G0219:1630 maps creature type 3 to native
front/attack items 594-595. Packed color `0x24` uses palette index
4 as transparent and coordinate set 2; `DUNGEON.C` G0243:682 gives
GraphicInfo `0xB225`. English and Japanese F31 media decode the images
as 64x61 and 63x61 pixels; their bounded meshes use 642 and 692
quads. The isolated 3D viewport now applies the same source-derived
coordinate-set-2 lift as Giant Wasp.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-3 group on an original
Rockpile pose changes 38,031/37,507/38,061 RGB pixels for front/
attack/mirror after the lift; restoring type 7 restores the frame byte
for byte. The English GPU capture was visually inspected and shows the
creature above the floor. This verifies the isolated viewport path,
not exact flying height, a live encounter or matched emulator parity.

## CSB C04 Hellhound poses and fire

DUNVIEW.C G0219:1631 identifies C04 as the CSB Hellhound. Both F31
editions decode G596-599 at widths 62, 109, 64 and 64, all 64 rows
high. Pixel FNV-1a hashes are 45ff508c, 4c0ce1ab, bcbd1263 and
3fdc60fc. DM1 keeps its own Pain Rat. The CSB Bob model gives the
Hellhound a dark coat, a raised ruff, red eyes with yellow glints,
ivory fangs and a three-color flame. Depth, fur normals, roughness and
emission are estimates. Color follows the active CSB palette.

Before lighting, front, side, rear and attack silhouette intersection
over union rose from 62.7%, 60.1%, 59.1% and 64.0% to 80.7%, 79.8%,
71.2% and 75.7%. All four projected palette index sets match the
originals. The first three poses have 2,844 vertices and 5,308
triangles each. Breathing fire uses 3,612 vertices and 6,756 triangles.

Strict Bob checks reported watertight parts without warnings and repeat
export matched byte for byte, including the Ant Man after sharing the
export helper. GCC and Clang checked bounds, normals, texture coordinates
and materials. The F31E/J X11 and software GL probes checked F0115 and
G0243:683 reflection. The front stayed fixed, side and attack flipped
and the substituted C07 frame was restored exactly. All four F31E
captures were reviewed. Wall clearance in a natural encounter is open.

## V2.2 original F31 Pain Rat in the isolated 3D viewport

ReDMCSB `DUNVIEW.C` G0219:1631 maps creature type 4 to native
front/side/back/attack items 596-599. Packed color `0x14` uses
palette index 4 as transparent; `DUNGEON.C` G0243:683 gives
GraphicInfo `0xA3B8`. English and Japanese F31 media decode the
images as 62x64, 109x64, 64x64 and 64x64 pixels. Their bounded
meshes use 566, 812, 736 and 766 quads.

English and Japanese original-media material, source-aspect, mesh and
complete GPU probes pass. A constructed type-4 group on an original
Rockpile pose changes 48,437/48,281/48,411/48,389 RGB pixels for
front/side/back/attack; restoring type 7 restores the frame byte for
byte. The English GPU capture was visually inspected. This verifies
isolated rendering, not live encounter behavior, exact wall occlusion
or matched emulator parity.

## V2.2 on-demand source-aspect cache

The isolated V2.2 viewport now allocates a source creature or floor
object silhouette cache entry on first use. Opening a session reserves
only the slot pointer table; previously it reserved all 240 full RGBA
and mesh entries. Palette and graphics changes invalidate entries
already used, and closing the viewport releases each allocated entry.

English and Japanese original-media complete GPU probes pass after the
change, including every currently supported creature, floor object,
palette rebuild, frame rejection and exact restore checks. This tests
rendering and cache invalidation for the probe scenes; live session
memory use and frame time under natural gameplay remain unmeasured.

## V2.2 owned bridge temporal and motion controls

The CSB-owned GL session and frame bridge now expose temporal AA enable,
history reset and motion-blur strength to a future M11 V2.2 caller. These
controls change only renderer history and postprocess state; ReDMCSB
`DUNVIEW.C` F0128:2750-2814 remains the owner of the source dungeon frame.

The complete original-media GPU probe passes with both F31 English and
Japanese editions. It rejects invalid control values, enables and resets
history, preserves the caller's GL context, and returns exactly to the
source-composed frame after disabling the effects. Lower-level renderer
probe deltas verify the effects themselves. This does not establish a
live M11 enable/reset policy, moving-gameplay quality or emulator parity.

## V2.2 two-radius HDR bloom

The isolated CSB 3D display pass now spreads bright source-image highlights
at near and wider pixel radii while keeping the summed bloom weights and
low 0.04 gain. The HDR scene, source atlas and palette remain unchanged.

Complete GPU probes pass with original F31 English and Japanese media,
including the bloom on/off delta and exact restoration checks. An English
original-media capture was visually inspected: the changed bloom remains
subtle, with 47,937 RGB channel bytes changed and at most four 8-bit levels
per channel versus the previous single-radius pass. On this local GPU, the
120-frame static source-actor probe measured 1.368 ms p95 after the change
and 1.342 ms before. This isolated sample does not establish M11 frame
pacing, authentic highlight calibration or matched emulator parity.

## V2.2 four-row source palette and environment cache

ReDMCSB `VIDEODRV.C` G8151..G8156 provides four F31 executable
light rows. The isolated 3D viewport now keeps four exact source
palette, graphics-owner and decoded-atlas entries, while the GL
renderer keeps four matching irradiance and reflection-prefilter
entries. Cache replacement occurs only after a successful material
upload; source game state is never changed.

Complete GPU probes pass for original F31 English and Japanese media.
A 120-frame bridge cycle through all four original executable rows
measured 1.260/1.330 ms p95 on the local GPU, including readback and
composition; returning to row zero restored the frame byte for byte.
This verifies isolated cache reuse and image correctness for those
rows. A fifth register palette also evicts one slot; rebuilding light
row 1 and returning to row 0 restore complete frames byte for byte in
both media editions. Cold first use, authentic source F0093 replacements,
live M11 upload and
moving gameplay frame times remain open.

## V2.2 original F31 light-row prewarm

ReDMCSB `VIDEODRV.C` G8151..G8156 provides four F31 dungeon-light
rows. When an isolated 3D session begins on exact row zero and retains
the authenticated original executable bytes, viewport opening builds
rows 1-3 and their IBL prefilters before gameplay frames. A dynamic
palette not matching row zero keeps the ordinary on-demand path.

Complete original-media GPU probes pass for English and Japanese F31.
In the 120-frame four-row bridge sample, first draws of rows 1-3 fell
from roughly 16-18 ms to 1.3-1.6 ms on the local GPU; warm p95 remained
around 1.1-1.5 ms. Opening the bridge took 69-72 ms with prewarming.
The fifth-register eviction test still restores row 1 and row 0 byte
for byte. A fresh viewport opened on a changed RGB6 register palette
also matches the existing dynamic-palette frame byte for byte in both
editions; prewarming is skipped for this case. These isolated timings
do not establish live M11 frame pacing,
mode-switch latency on other hardware or emulator parity.

## V2.2 original-actor floor contact shadows

ReDMCSB `DUNVIEW.C` F0115:5319-5394 places each source Thing in a view
cell. The isolated 3D renderer now derives a bounded, soft floor
contact shadow from each decoded actor mesh footprint. It applies the
shadow only to upward floor surfaces and omits actors whose mesh is
lifted above the floor, including the source coordinate-set-2 flying
creatures. The shadow uses no additional game art or runtime media.

The focused GPU probe passes with original English and Japanese F31
Dungeon, Graphics and executable media. In an English original-map
Mummy capture, comparison against the previous renderer changed 7,804
floor pixels in a bounded region below the actor, with a maximum
20/255 channel difference; the scene outside that region was unchanged.
The 120-frame English source-actor sample measured 1.333 ms p95 on the
local GPU, versus 1.390 ms in one previous-renderer sample. The
16-actor crowded sample measured 2.970 ms p95 versus 2.772 ms in a
previous-renderer sample. These short measurements vary with concurrent
GPU work and establish no performance guarantee. Live placement,
flying-creature isolation and matched emulator lighting remain open.

## V2.2 display sRGB transfer

The isolated 3D display pass now encodes its tone-mapped linear light
with the piecewise sRGB transfer curve, matching the sRGB material
decode used for the original F31 RGB6 palette. This replaces the
single 1/2.2 power approximation; it does not change Original mode.

Complete English and Japanese original-media GPU probes pass. The
English reference frame changed 233,765 pixels, with a maximum
7/255 channel difference and roughly 1.15/255 mean absolute channel
difference. The capture was visually inspected. A 120-frame English
source-actor sample measured 1.474-1.614 ms p95 on the local GPU in
two runs, compared with 1.343 ms for the previous shader in one run.
Live M11 display format, monitor calibration and emulator visual
comparison remain open.

The display pass also preserves the host's `GL_FRAMEBUFFER_SRGB` state
while preventing a second automatic sRGB encode of its already encoded
RGBA8 target. English and Japanese original-media GPU probes render
the same frame byte for byte with framebuffer sRGB disabled and enabled,
and verify the caller's state after each draw. M11 context integration
remains untested.

## V2.2 host scissor and blend isolation

The offscreen 3D renderer now disables host scissor and blend state
while drawing its HDR and display targets, then restores both enable
flags on completion or an actor-texture failure. The original-media
English and Japanese GPU probes render an exact frame when the host
starts with a one-pixel scissor and additive blending enabled, and
verify both enable flags remain set after the draw. This protects the
isolated viewport from two common SDL/GL host states. The full M11 GL
state contract and real gameplay integration remain open.

The renderer also restores the caller's depth-test and face-culling
enable flags after its scene and post passes. English and Japanese
original-media GPU probes compare exact frames under both initial flag
states and verify those states after each draw. Other M11 GL bindings
and real gameplay remain open.

## V2.2 host viewport and framebuffer restoration

The offscreen draw now restores the host viewport, separate draw/read
framebuffer bindings and clear color after readback and on an
actor-texture failure. English and Japanese original-media GPU probes
use two temporary host framebuffers, a small nondefault viewport and
a distinct clear color; the output stays byte-for-byte identical and
the host values are restored. An English 120-frame source-actor sample
measured 1.527 ms p95 on the local GPU. Other GL bindings and live M11
composition remain open.

## V2.2 host draw-binding restoration

The offscreen draw now restores the host program, vertex array,
array-buffer binding, active texture unit and 2D bindings on texture
units zero through four. English and Japanese original-media GPU probes
bind temporary host objects and use texture unit seven before drawing;
the scene remains byte-for-byte identical and all tested bindings are
restored. An English 120-frame source-actor sample measured 1.359 ms
p95 on the local GPU. Live M11 integration and other GL state remain
open.

## V2.2 palette-upload binding restoration

ReDMCSB `DUNVIEW.C` F0093:1996-2020 can replace active dungeon color
registers during a frame. The 3D material upload now restores the host
program, vertex array, array buffer, active texture and 2D texture
bindings after the palette-dependent albedo, detail and IBL updates.
This closes the gap where a palette upload changed host bindings before
the draw pass took its own state snapshot.

English and Japanese original-media GPU probes switch palettes,
perform an upload with temporary host textures on units zero through
three and an active seventh unit, then confirm those bindings are
restored. The complete palette and frame-restoration probes still pass.
Live M11 palette cycling and host composition remain open.

## V2.2 tightly packed GPU pixel transfers

The 3D draw now uses one-byte row alignment for its RGBA readback and
actor texture uploads, restoring the host pack/unpack settings after
the frame. Palette-dependent material uploads likewise restore unpack
alignment. This prevents a host alignment of eight from padding rows
at an odd viewport width or shifting rows in an odd-width actor image.

English and Japanese original-media GPU probes render a 641 by 401
viewport with pack/unpack alignment one and eight, compare the complete
RGBA outputs byte for byte and verify the host settings are restored.
The palette-upload probe also verifies unpack alignment eight survives
an F31 palette transition. A fresh-renderer test decodes the original
111-pixel-wide Couatl side image and produces an identical actor frame
with unpack alignment one or eight in both editions. Live M11 odd-size
resizing and first-use actor uploads remain open.

The dense transfer contract now also resets pack/unpack row length and
skip rows/pixels to zero during readback and texture uploads, restoring
all host values afterward. English and Japanese original-media probes
set nonzero row lengths and skip offsets before the odd-size draw and
palette upload; complete output remains byte-for-byte identical and
the host settings are preserved. An English 120-frame source-actor
sample measured 1.484 ms p95 on the local GPU. M11 frame pacing and
other pixel-store modes remain open.

## V2.2 host pixel-buffer isolation

The offscreen draw and palette upload now unbind host pixel pack/unpack
buffers while transferring CPU-owned image rows, then restore both
buffer bindings. This prevents a host buffer binding from making
`glReadPixels` treat the renderer's CPU pointer as a buffer offset.
English and Japanese original-media probes bind temporary pack and
unpack buffers, retain nondefault row/skip settings, and still obtain
the exact odd-viewport frame and palette-upload state. The English
120-frame source-actor sample measured 1.441 ms p95 in a quiet run;
another concurrent-load run measured 7.134 ms p95. Live M11 GL state
and frame pacing remain open.

## V2.2 original F31 startup creature inventory

ReDMCSB `DEFS.H`:394-402 encodes group type/index in Thing handles;
`DUNGEON.C` F0156 indexes their records. A read-only count through the
local CSB dungeon loader found 12 group records in each original F31
English and Japanese `DUNGEON.DAT`: five type-7 Rockpiles and seven
type-10 Mummies. Neither startup dungeon contains Ruster (5),
Materializer (19) or Lord Order (25). This confirms the isolated
startup-media probes cannot demonstrate those three species in natural
gameplay. It does not inventory saves or later loaded dungeons.

## V2.2 bounded actor-shadow culling

The grounded-actor contact-shadow shader now skips its smooth falloff
calculation outside each actor's bounded floor footprint. English
original-media Mummy and scene captures are byte-for-byte identical to
the previous shader; the complete English and Japanese GPU probes pass.
In two sequential English 120-frame crowded-actor samples, local p95
fell from 1.954/1.939 ms to 1.818/1.825 ms. These isolated samples
include readback and are sensitive to host load; live M11 frame pacing
and shadow placement still need review.

## V2.2 host color and depth write masks

The offscreen 3D draw now enables all color channels and depth writes
for its own targets, then restores the caller's write masks on both
success and actor-upload failure. English and Japanese original-media
GPU probes compare exact frames under default and deliberately restricted
host masks, and confirm the restricted masks are restored. This covers
the isolated renderer only; M11 mode switching and UI composition still
need a live GL-state check.

## V2.2 host depth and culling functions

The offscreen 3D draw now uses `GL_LESS` depth testing, back-face
culling and counterclockwise front faces regardless of the caller's
settings, then restores all three settings on success and actor-upload
failure. English and Japanese original-media GPU probes obtain the
exact same frame with opposite host settings and confirm restoration.
Live M11 mode switching and UI composition remain untested.

## V2.2 host depth range

The offscreen 3D draw now uses the standard zero-to-one depth range and
restores the host range afterward, including actor-upload failure.
English and Japanese original-media GPU probes produce identical frames
with the host depth range reversed and confirm that the reversed range
is restored. Live M11 compositing remains open.

## V2.2 host polygon offset

The offscreen draw now disables a caller's polygon offset during its
depth-tested scene and restores the enable flag afterward, including
actor-upload failure. It leaves the host offset factor and units
untouched. English and Japanese original-media GPU probes obtain exact
frames under a large enabled offset and confirm the flag and parameters
are preserved. Live M11 compositing remains open.

## V2.2 constructor GL state isolation

The offscreen renderer constructor now clears host unpack row/skip state
and unbinds a host unpack buffer while uploading its source-derived
textures. It restores the caller's framebuffer, program, vertex-array,
buffer, texture-unit and unpack state on success or creation failure.
English and Japanese original-media GPU probes create a fresh renderer
with host framebuffers, a bound unpack buffer, alignment eight and an
active texture on unit seven; the host state is restored and the new
renderer produces the exact baseline frame. A live M11 context switch
and failure injection remain open.

## V2.2 transparent-edge material gradients

ReDMCSB `DUNVIEW.C` F0115 and F0128 select source bitmaps whose masked
pixels supply no visible surface color. The V2.2 normal and roughness
estimators for both scene atlas and actors now substitute the visible
center pixel when a gradient neighbor is transparent. A focused actor
test uses a colored transparent neighbor and verifies a flat normal
and roughness. Complete English and Japanese original-media GPU probes
pass. In the English source Mummy capture, 7,595 of 256,000 pixels
change, with a maximum channel difference of 36; the empty scene
changes 4,630 pixels. Both captures were inspected. These are bounded
material changes, not same-state emulator parity or calibrated PBR.

## V2.2 material-gradient sRGB lookup

Both source-atlas and actor detail builders now decode each possible
8-bit sRGB channel once per build and reuse the exact linear value for
all gradient samples. The focused actor test and complete English and
Japanese original-media GPU probes pass. English source scene and Mummy
captures are byte-for-byte identical to the pre-lookup implementation.
A local 80-build, source-sized atlas benchmark with deterministic input
ran in 308-315 ms before and 41 ms after, with the same output hash.
That measures CPU detail generation only; live F0093 palette changes,
GPU upload and whole-frame pacing remain to be measured in M11.

## V2.2 host rasterizer discard

The offscreen draw now disables a caller's rasterizer-discard flag and
restores it on success or actor-upload failure. English and Japanese
original-media GPU probes produce the exact baseline frame with host
rasterizer discard enabled and confirm the flag is restored. Check the
same transition in a live M11 session after integration.

## V2.2 GGX environment sampling reuse

The source-image environment prefilter now computes its 128 GGX sample
angles and half-vector terms once per mip level instead of once per
output texel. The focused prefilter test and complete English and
Japanese original-media GPU probes pass. English source scene and
Mummy captures are byte-for-byte identical. A local 30-build
deterministic environment benchmark fell from 91.9-92.0 ms to
66.4-66.5 ms with the same float-output hash. This measures CPU
prefiltering only; live palette-change latency and full frame pacing
remain open.

## V2.2 source-light sRGB lookup

The source-ceiling, wall and floor environment builder now decodes each
8-bit sRGB channel once per build and reuses the linear value for all
lighting columns. A local 80-build, source-sized deterministic input
ran in 14.8-15.4 ms before and 2.6-2.8 ms after with the same float
output hash. Complete English and Japanese original-media GPU probes
pass; English source-scene and Mummy captures remain byte-for-byte
identical. This measures only CPU environment construction, not a live
palette switch or frame budget.

## V2.2 Modern mode ownership decision

The CSB 3D design and integration handoff now record the selected
product behavior: `V2.2 Modern` is the 3D mode, and `Original` keeps the
source graphics. The existing bitmap-pack admission still appears in
the resolver and M12 menu, so the document explicitly requires both
gates and the live frame hook to change together. No playable 3D
launch is claimed by this documentation change.

## V2.2 BRDF lookup sampling reuse

The dielectric GGX BRDF lookup builder now computes the 128 sample
angles and half-vector terms once per roughness row instead of once
per view-angle texel. The focused BRDF test and complete English and
Japanese original-media GPU probes pass. English source-scene and Mummy
captures are byte-for-byte identical. A local 20-build lookup benchmark
fell from 138.5-139.3 ms to 59.9-60.2 ms with the same float-output hash.
This reduces isolated session setup cost; live mode-switch latency and
frame pacing remain open.

## V2.2 BRDF view geometry reuse

The GGX geometry factor for a fixed view cosine is now computed once
per lookup texel instead of once per sample. The focused BRDF test and
complete English and Japanese original-media GPU probes pass; English
source-scene and Mummy captures remain byte-for-byte identical. The
local 20-build lookup sample fell from 61.8-63.8 ms to 56.1-56.6 ms
with the same float-output hash. This is a small additional setup
optimization, not a measured live frame-time change.

## V2.2 focused sanitizer pass

The actor-detail, GGX prefilter and BRDF lookup unit tests pass under
AddressSanitizer and UndefinedBehaviorSanitizer after the material and
sampling changes. This checks those bounded CPU cases for detected
memory and undefined-behavior faults; it does not exercise the GL driver,
M11 gameplay or every original-media state.
The focused F31 material test also passes with AddressSanitizer and
UndefinedBehaviorSanitizer against both English and Japanese original
`GRAPHICS.DAT` and executables. It checks the eight source material
classes, the 61,634-pixel opaque atlas, derived detail and source-light
environment, plus a palette change; it is still an isolated CPU test.

## V2.2 forced software-renderer diagnostic

With `LIBGL_ALWAYS_SOFTWARE=1`, the English original-media scene capture
is nearly black and the full GPU probe stops at its entrance-image
variation threshold. Rebuilding the renderer source from the earlier
`b7508b9a1d` revision produces a byte-for-byte identical software
capture, so the recent GL-state and material changes did not introduce
this result. The AMD hardware GL path passes English and Japanese
original-media probes. The software GL cause and supported-device policy
remain open; no software visual parity is claimed.

## V2.2 Fresnel domain clamp

The source-lit GGX shader now clamps `dot(view, half)` to the Schlick Fresnel
domain [0, 1]. An isolated build using byte-identical committed renderer
source passes the full English F31 original-media GPU probe under forced Mesa
software GL; its previous scene-variation failure is gone. The same binary
passes English and Japanese original-media probes on AMD hardware GL. The
640x400 English scene captures average 201.7 RGB on both paths, with 30,397
pixels differing and a 0.13 mean absolute channel difference. The committed
source also passed a warning-clean C compilation. This verifies the isolated
GPU path, not playable M11 integration, emulator parity, or a supported
software backend.

## V2.2 F31 projectile and explosion record intake

The V2.2 Thing collector now retains the raw C14 projectile Slot, kinetic
energy, attack and event index, plus the F31 C15 explosion type, centered bit
and attack. These fields follow ReDMCSB `DEFS.H` PROJECTILE:1529-1535 and
EXPLOSION:1537-1543; pseudo-explosion Slot handles remain intact. A focused
test loaded both English and Japanese original `DUNGEON.DAT`, confirmed their
authentic map-1 Mummy chain and the absence of stored C14/C15 records, then
attached controlled source-format records to that chain. Both editions
returned the exact fields and rejected truncated C14/C15 records without
changing the caller's prior output. This establishes bounded record intake,
not an authentic live projectile encounter or a 3D image for those types.

## V2.2 F31 explosion source materials

The V2.2 material decoder now exposes F31 C15 fire, spell and poison
explosion images from source M614 items 348-350 with transparent index 10.
ReDMCSB `DEFS.H`:2318 and `DUNVIEW.C` F0115:5955-5964,6020,6193 own
that selection and mask. A focused English/Japanese original `GRAPHICS.DAT`
test checks the three decoded item hashes and dimensions (14x28, 16x19,
14x28), then every output alpha byte against the decoded source index.
The smoke aspect now applies F31 G0212's palette remap to item 350. Neither
original edition uses source indices 6 or 7 in this item, so smoke and poison
decode to identical RGBA pixels in the tested media. This proves reusable
source pixels, not C15 positioning,
timing or a live 3D explosion frame.

## V2.2 isolated F31 C15 GPU effects

The isolated V2.2 viewport now draws source F31 C15 fire, spell, poison and smoke
sprites as shallow 3D silhouettes at the Thing's quarter cell or centered
position. ReDMCSB `DUNVIEW.C` G2028:373 limits source-visible squares;
F0115:5955-5964,6020 selects the material and F0115:6099-6117 uses the
Centered flag. The world-space height is a V2.2 modelling choice, not a
reproduction of F31's pixel-coordinate table. The full English and Japanese
original-media GPU probes each pass with controlled C15 records appended to
the authentic map-1 Mummy chain: fire/spell/poison/smoke change
951/265/966/966 pixels on AMD respectively;
fluxcage is rejected, and removing the effect restores the exact baseline
image. Forced Mesa software GL also passes (959/277/965/965 changed pixels).
The English fire capture was inspected and shows a small
sprite behind the group. These are isolated constructed states; natural
runtime timing, other effect families, M11 admission and emulator parity
remain unverified.

ReDMCSB `DUNVIEW.C` F0115:6025-6054 uses M636's pattern bitmap when C15 is
at D0C. The M614 sprite path rejects this square until its source route is
implemented. Smoke uses F0114:4525-4542 and G0212:1533; the focused
English/Japanese source-media test checks the remap and the identical
poison/smoke pixels in these editions.

## V2.2 F31 fireball projectile source material

ReDMCSB `DUNGEON.C` F0142:1165-1190 maps C14 pseudo-Thing `0xff80` to
projectile aspect 10; `DUNVIEW.C` G0210:1511-1527 gives relative native
graphic 28 with no rotated variant, and `DEFS.H`:2317 sets M613 to 316.
The V2.2 material decoder now exposes item 344 with source transparent
index 10. A focused test using original English and Japanese `GRAPHICS.DAT`
confirms a 90x12 decoded image, hash `6992168c`, and every alpha byte
against the source index. This is a material receipt only: C14 GPU placement,
direction, scale, live event timing and emulator parity remain open.

## V2.2 F31 projectile source cell admission

ReDMCSB `DUNVIEW.C` G2028:373 and F0115:5668-5686 determine which F31
view squares and front/back cells can show C14 projectiles. The scene helper
now reports that admission and the V2.2 quarter-square position. The
English/Japanese original `DUNGEON.DAT` test attaches a source-format C14
record to an authentic map-1 chain and checks its visible position and
depth-zero, depth-three and off-table exclusions. This establishes bounded
source cell admission, not GPU pixels or natural projectile timing.

For a separate original-program boundary check, pcrecomp's use32 decoder
read the first Phar Lap `fs:[0x20]` TBIOS call from each original F31
program at edition-specific load-image offsets `0x248b0` (English) and
`0x24a5c` (Japanese), after the P3 `0x200` load header. Both decode as a
single far call. This confirms a usable x86 reference decoder for these
specific bytes; it does not locate C14 rendering code or establish emulator
visual parity.

## V2.2 isolated F31 C14 fireball GPU silhouette

The isolated V2.2 viewport now draws pseudo-Thing `0xff80` from the
verified F31 item 344 image, at a source-admitted quarter cell. ReDMCSB
`DUNGEON.C` F0142:1165-1190 and `DUNVIEW.C` G0210:1511-1527 select its
single nonrotating image; F0115:5691-5719 supplies the kinetic-energy
factor. A controlled C14 attached to the original map-1 Mummy chain changes
335 full-energy pixels and 58 low-energy pixels on AMD for both English and
Japanese media; forced Mesa software GL changes 333 and 62. An unsupported
C14 Slot is rejected, and removing the projectile restores the exact
baseline. V2.2's eye-height shallow mesh and perspective scale are modelling
choices. Natural projectile events, matched emulator framing, other C14
aspects and M11 presentation remain unverified.

## V2.2 F31 nonrotating pseudo-projectiles

ReDMCSB `DUNGEON.C` F0142:1165-1218 maps fireball, slime, default
harm/open-door and poison pseudo-Things to projectile aspects 10-13;
`DUNVIEW.C` G0210:1511-1527 makes each image nonrotating at M613+28..31.
The material decoder now exposes source items 344-347 for these exact
Slots. English/Japanese original `GRAPHICS.DAT` checks match all four
dimensions, indexed hashes and index-10 alpha masks. A controlled C14 in
the original map-1 chain at a free quarter cell changes 896/19036/5264/845
pixels for fireball/slime/default/poison on AMD in both editions, and
891/19026/5274/864 on Mesa software GL. Lower fireball energy changes 250
AMD pixels and 246 Mesa pixels; rotating lightning remains rejected, and
the default and poison aliases produce matching frame deltas. Removal
restores the baseline exactly. These are isolated constructed
scenes. Natural C14 events and matched emulator frames remain open.

## V2.2 F31 C14 event direction receipt

ReDMCSB `DEFS.H` EVENT:880-920 overlays B.Slot and packs
C.Projectile MapX, MapY, Direction and StepEnergy; `DUNVIEW.C`
F0115:5741 reads Direction through C14.EventIndex. A read-only scene
helper now exposes the two direction bits only when the referenced event
is active in the runtime heap, is C48/C49, and names the exact C14 Thing,
map and square. A focused English/Japanese original-dungeon test attaches
the controlled C14 to the authentic map-1 chain, verifies direction 2
for both event types, and rejects owner, queue, location and type drift
without changing the output. This is a prerequisite for rotating source
projectile images, not proof of lightning art or live timing.

## V2.2 F31 rotating lightning projectile

ReDMCSB `DUNGEON.C` F0142:1181-1188 selects lightning aspect 3.
`DUNVIEW.C` G0210:1511-1518 gives native M613+9/+10 images, and
F0115:5741-5809 selects the image and horizontal flip from the
projectile event direction, party direction, view lane and view cell.
The V2.2 material decoder now exposes source items 325/326; original
English/Japanese `GRAPHICS.DAT` checks confirm dimensions 16x10 and
22x16, hashes `f370bd35` and `2178cfeb`, and index-10 alpha masks.
The isolated GPU viewport admits the source image only with a matching
active C48/C49 owner. A controlled event on the original map-1 chain
produces distinct along/across/mirrored image deltas of 346/1014/1082
pixels on AMD in both F31 editions and 336/1029/1057 on Mesa software
GL. An unmatched event is rejected and source-frame removal restores
the exact baseline. The English controlled capture was inspected and shows
the small green lightning silhouette beside the Mummy group. The shallow
V2.2 mesh is a modelling choice;
natural event timing, matched emulator framing and M11 presentation
remain unverified.

## CSB F31 explosion source image correction (2026-12-23)

ReDMCSB `DEFS.H` F31 `M614_GRAPHIC_FIRST_EXPLOSION` is 486, while
348 belongs to the earlier media family. `DUNVIEW.C` F0115 selects the
three M614 fire, spell and poison images, and remaps poison's palette for
smoke. V2.2 now decodes F31 `GRAPHICS.DAT` items 486–488 and admits their
larger 147×111 maximum through the material, silhouette mesh, actor detail
and GPU packet limits. Original EN/JP item hashes and dimensions, transparent
index 10, and smoke's 6/7 palette remap pass the focused material test.
The reusable GPU original-media probe passes for both editions, exercises all
four explosion families, rejects fluxcage, and restores the baseline pixels.
D0C remains gated: F0115 uses M636 pattern-fill graphics there, which this
M614 image correction does not reproduce. Emulator visual parity is open.

## CSB F31 projectile graphic family correction (2026-12-23)

The earlier V2.2 projectile entries above used the older media family's
`M613=316` and its images 325/326 and 344–347. ReDMCSB `DEFS.H`:2388
sets F31 `M613=454`; `DUNVIEW.C` G0210 offsets 9/10 and 28–31 select
F31 lightning items 463/464 and pseudo-projectile items 482–485.
The material decoder now uses those F31 items. Focused original EN/JP tests
check all six decoded dimensions, pixel hashes and index-10 alpha masks.
The isolated GPU probe on EN/JP original DUNGEON/GRAPHICS/executable media
passes for fireball, slime, default, poison and three event-directed
lightning poses; missing-event rejection and baseline restoration pass.
Original emulator pose parity remains open.

## CSB F31 D0C explosion pattern source selection (2026-12-23)

ReDMCSB `DEFS.H`:2390 defines F31 `M636=489`. `DUNVIEW.C`
F0115:6025-6054 chooses three source pattern images for each fire,
spell and poison aspect, with the size bucket from `Attack>>5`; smoke
reuses poison's pattern with palette changes. The V2.2 material decoder
now exposes this bounded selection without admitting the image as a D0C
GPU effect. Original EN/JP `GRAPHICS.DAT` tests check all nine item
hashes and dimensions, source index-10 alpha, and smoke's 6/7 remap.
The F31 `F0133` repeated pattern fill, random phase, and matched
emulator composition are still open; D0C remains gated in the renderer.

## CSB F31 D0C pattern unit fill (2026-12-23)

ReDMCSB `BLITMASK.C` F0133:1114-1176 strips color 10 to zero,
starts at `FirstUnitIndex*8` packed bytes and repeats the first
`LastUnitIndex*8` bytes into the destination. `DUNVIEW.C` F0115:6065
passes random ranges 0–63 and 87–90. V2.2 now has a bounded CPU
constructor with those choices explicit, leaving zero/10 transparent.
The focused EN/JP original-media test reads layout item 696 and verifies
C004's parent is the 224×136 C003 viewport; it checks the full repeated
pixel stream and wrap at a fixed phase, plus invalid-choice rejection.
This verifies source data and deterministic reconstruction of the fill;
it does not admit D0C to the GPU, establish original RNG phase, or prove
matched emulator pixels.

## CSB F31 D0C pattern viewport overlay (2026-12-23)

The isolated V2.2 renderer now separates C15 D0C from the M614 world
sprites and composites the F31 M636/F0133 pattern over the viewport after
the scene draw. This preserves the source's full C004 layout zone and
opaque/transparent blit while keeping the Original mode untouched. A
bounded visual phase derived from the runtime tick avoids advancing the
source gameplay RNG; it does not claim the original render's random phase.
A controlled C15 on the original map-1 chain at D0C changes the EN frame
by 123288/38437/89702/89614 RGB pixels for fire/spell/poison/smoke on AMD;
JP matches. Mesa software GL gives the same first three counts and 89640
for smoke. Fluxcage is rejected and removing the Thing restores the exact
baseline. A local 120-frame AMD D0C mean was 2.544 ms after warmup; this
is an isolated probe, not a live M11 performance claim. The generated GPU
capture was reviewed locally. Matched FM Towns emulator pixels, natural
event timing and multi-effect ordering remain open.

## CSB original FM Towns emulator startup capture (2026-12-23)

Tsugaru CUI booted the original CSB FM Towns CD with the local FM Towns
machine ROMs and saved emulated framebuffer samples through its `SS`
command. The private capture receipt records the CD, ROM, emulator, and
three distinct frame hashes at 5, 15, and 30 host seconds. Visual review
confirms the animated startup, CSB title, and Japanese start menu. These
are original emulator frames, not a paired Firestaff comparison. The
ROMs, disc image, and captures remain outside version control.

One private capture showed the English menu after a flag click. Its later
samples were identical, so the script rejected the sequence as temporal
evidence. Subsequent attempts moved the guest pointer without reliably
changing the menu. Menu input calibration, a gameplay pose, and a matched
D0C visual comparison remain open.

## CSB F31 ordinary spell explosion types in isolated 3D (2026-12-23)

ReDMCSB `DEFS.H`:1552-1562 names C003 harm-non-material and C004
open-door explosions. `DUNVIEW.C` F0115:5955-6020 sends both through the
ordinary spell aspect. The isolated V2.2 renderer now admits these two
types for visible world sprites and D0C patterns through one shared
source-aspect selector. Rebirth and fluxcage remain separate gated paths.
The focused original EN/JP CD GPU probes assert that both new types
produce the exact same pixels as C001 slime's spell aspect in both views;
the Mesa EN probe also passes. The previous fire, poison, smoke,
fluxcage-rejection, and baseline-restoration checks still pass. This is
controlled rendering with original media, not a natural event or matched
emulator frame.

## CSB F31 overlapping D0C patterns (2026-12-23)

ReDMCSB `DUNVIEW.C` F0115:5970-6065 restarts the square Thing list
and draws each explosion in order. The isolated renderer now combines
multiple D0C patterns in that order, preserving transparent pixels and
rejecting unsupported effects before rendering. Each pattern receives a
deterministic visual phase derived from the runtime tick and list position.
EN/JP original-media GPU probes and the Mesa EN probe compare the complete
scaled output against independently filled fire and poison patterns over
the baseline, including pixels where their opaque areas overlap. A later
fluxcage is rejected. Natural overlapping events and original RNG phase
remain unverified in a matched emulator frame.

## CSB V2.2 party camera projection (2026-12-23)

The GL frame bridge now supplies the projection used by the isolated
viewport. It uses the party-relative mesh's negative Z direction, a half
square eye height and the existing V2.2 90 degree field of view. The GPU
probe uses this helper and checks its aspect ratio, horizon, clipping signs
and invalid dimensions. EN/JP original-media GPU probes and the Mesa EN
probe pass. The field of view remains a V2.2 modelling choice pending a
matched original frame.

## CSB F31 indexed page handoff to the 3D bridge (2026-12-23)

The frame bridge can now expand a 320x200 source page with the full RGB6
palette, retain its HUD and both F31 color banks, and composite the
party-relative 3D aperture.
It stages the page internally and publishes output only after a successful
draw. The RGB6 expansion matches M11's DAC conversion. The EN/JP original
GPU probes and Mesa EN compare every output byte with an independently
expanded page and direct bridge draw, and verify that an invalid palette
leaves the destination unchanged. M11 presentation and launch admission
still need to call this handoff in a live session.
The bridge rejects other CSB editions before allocating resources or
changing the current GL context, as checked by the same probes.

## CSB FM Towns title palette against Tsugaru (2026-12-23)

ReDMCSB `ANIM.C:F8292` and the Towns palette driver send the source
components in the high EGB bits. The host ANM conversion now expands each
four-bit component across the RGB8 range. A synthetic test covers all
component values and palette indices. The original-media ANM test passes
for TITLE, STORY and ENDING.

The final decoded TITLE frame was compared with the private Tsugaru
15-second capture. Cropping the 640x480 capture to its 640x400 active
area and nearest-neighbor reducing it to 320x200 gave zero differing
RGB pixels out of 64,000. The capture SHA-256 is
`1402f1b0a4d1077d5e85ff8c5874c9d76b07dfa1db94a2a154bc730e5a5b4947`.
The original media and capture remain outside Git. This verifies one
title frame, not animation timing or dungeon presentation.

## CSB V2.2 aperture projection (2026-12-23)

The indexed frame bridge now derives its camera aspect ratio from the
224x136 dungeon aperture. The 320x200 page includes the HUD and gives a
different aspect ratio. The original-media GPU probe compares the indexed
handoff against a direct draw using the aperture projection. EN, JP and
forced Mesa EN pass. This establishes consistent bridge geometry and
composition. The V2.2 field of view still requires matched emulator calibration.

## CSB V2.2 render-thread presenter ownership (2026-12-23)

The CSB-only presenter now owns the indexed frame bridge across frames.
It closes on Original mode, unsupported editions, media or runtime identity
changes and scale changes. A discontinuity or rejected frame resets temporal
history. Rejected frames leave the caller's output intact so the source page
can still be presented. Buffer row validation also avoids size overflow on
32-bit hosts.

The EN/JP original-media GPU probes and forced Mesa EN verify reuse, source
fallback, resize, discontinuity and output equality with the direct bridge.
The presenter remains an integration interface. M11 launch admission and the
live render-thread hook are still pending.

The indexed presenter benchmark now measures the complete warm handoff
over 120 frames at 640x400. On this host the AMD driver measured
1.043 ms p50 and 2.122 ms p95. Forced llvmpipe measured 1.893 ms p50
and 4.125 ms p95. These are isolated door-scene probe results, including
the indexed expansion and readback. Live M11 presentation, crowded scenes
and frame pacing are still unmeasured.

## CSB FM Towns switch palette against Tsugaru (2026-12-23)

ReDMCSB `SWITCH.C:F2261` writes C26's six-bit components to EGB.
The F31 switch display in Tsugaru matches the high four component bits
expanded to RGB8. The switch-only host conversion now follows that mapping.
A synthetic test covers all high-bit levels and the original SWITCHTW
resource test passes 402 assertions.

The decoded Japanese switch page was doubled to 640x400 and compared
with the active area of the private 30-second Tsugaru capture. 255,996
of 256,000 RGB pixels match. The remaining 2x2 corner pixel differs and
its origin is unresolved. The capture SHA-256 is
`6821d869f99314e1ceb74c98e4da3439dad064b8ff5f6d6c1a54239402ed6cfc`.
This comparison does not verify interactive button transitions.

The separate private 40-second English capture
(`5fa243bceca058748f7cfb9e05d22ab6742d4db502488e600f29c64fd7159e01`)
matches 255,756 of 256,000 active pixels. Its differences occupy an
18x22 region at the lower edge, consistent with a pointer overlay.
The screenshot does not establish a repeatable language-toggle sequence.

## CSB F31 world explosion attack scale (2026-12-23)

ReDMCSB `DUNVIEW.C` G0216, F0115 and F0114 derive the C15 source
bitmap scale from attack and view depth, then clamp it to an even value.
The isolated 3D world-effect mesh now applies the corresponding source
size ratio around its center. D0C retains its separate pattern route.
A data-free check covers the depth scales and bounds. EN/JP original GPU
probes and forced Mesa show a larger fire footprint at attack 255 than at
attack 0. The world mesh and projection remain V2.2 approximations.

The indexed page expansion now copies each expanded row for vertical
scaling. Original EN/JP and Mesa probes verify all four scales with padded
input and output strides, including untouched output padding and HUD colors.
An AMD warm door-scene sample measured 0.852 ms p50 and 1.331 ms p95 over
120 indexed frames. Driver timing varies between runs.

## CSB Modern presenter temporal defaults (2026-12-23)

The isolated Modern presenter enables temporal antialiasing and velocity
blur at strength 0.15 when opening its renderer. Original presentation
does not use this presenter. The original EN/JP and forced Mesa GPU probes
compare the presenter with the directly configured bridge across repeated
frames. The warm AMD indexed presenter sample measured 1.233 ms p50 and
1.349 ms p95 over 120 frames. Timing depends on the driver and scene.

Live M11 integration and visual evaluation during gameplay remain open.

## CSB F31 D0C fluxcage field (2026-12-23)

ReDMCSB DUNVIEW.C F0115:6199-6219 draws the fluxcage as a field
after the square's other Things. G2035 and G0188 select the D0C field
aspect, which uses graphic 77 without a mask. F0113 and BLITMASK.C
F0133 repeat the packed source stream and preserve black transparency.
The isolated viewport now composites this field over ordinary D0C
explosion patterns regardless of Thing-list order.

The original EN/JP material test checks every output pixel for all 64
source phase combinations, including transparency and invalid buffers.
The EN/JP and forced Mesa GPU probes verify the field, mixed ordering
and rejection of an unsupported later effect. The tick-derived phase
does not reproduce the original render RNG. Other view squares,
endgame suppression and live M11 presentation remain open.

## CSB F31 D0C teleporter field (2026-12-23)

DUNVIEW.C F0127:8294-8308 draws the visible D0C teleporter after
F0115. The isolated viewport now selects graphic 76 for an open,
visible teleporter and composites its source field above the other
effects. DUNGEON.C F0172 treats closed or invisible teleporters as
corridors. Original EN/JP material checks cover both field graphics
over all 64 phases. EN/JP and Mesa GPU probes compare all four flag
combinations and the field's transparent pixels against the base view.

Other field squares, natural timing and live M11 presentation remain
unverified.

The viewport also rejects unimplemented non-D0C fluxcage fields before
ordinary explosion visibility filtering. An original-dungeon GPU probe
places a fluxcage at D0L, where the ordinary explosion zone is absent.
EN/JP and Mesa confirm rejection so the caller can retain its fallback.

Field overlay palette conversion now expands RGB6 directly to RGB8.
The original EN/JP field tests require exact rounded channel values for
all phases. Hardware and Mesa GPU probes still pass.

## CSB F31 D1C teleporter field (2026-12-26)

DUNVIEW.C F0124 draws the D1C field in C712 before the nearer
F0125-F0127 squares. The isolated viewport now composites graphic 76
in the source 32,9,160,111 zone, removing its provisional 3D plane
so transparent pixels reveal the scene. The late overlay is admitted
only with empty corridor squares at D0L, D0R and D0C. Other foreground
layouts retain the fallback.

Original EN/JP material checks cover all 64 source phases and the
transparent area outside C712. EN/JP and Mesa GPU probes compare the
complete composed frame and verify rejection when a foreground wall
blocks the field. Natural timing, original render RNG and other
field zones remain open.

## CSB F31 D1C fluxcage field (2026-12-26)

F0115:6199-6219 selects the adjacent fluxcage graphic for the D1C
field aspect. The isolated compositor now draws it in C712 before
the D1C teleporter field. It uses the same empty-foreground guard as
the D1C teleporter. Original EN/JP material checks cover all phases,
and hardware and Mesa GPU probes verify the field and overlapping
teleporter order. Endgame suppression and other field zones remain open.

## CSB F31 D1 side teleporter masks (2026-12-26)

DUNVIEW.C F0122/F0123 select the D1L/D1R field aspects and C713/C714
zones. G0188 selects mask graphic 74, mirrored on the right. The isolated
viewport now applies that mask to graphic 76 and removes the provisional
3D field plane. Admission requires a single side field and clear
foreground corridors without other Things.

Original EN/JP material checks verify both sides and all 64 phases against
the decoded field and mask. Hardware and Mesa GPU probes compare the
composited frames. Complex foreground occlusion and side fluxcages
remain open.

## CSB F31 D1 side fluxcages (2026-12-26)

The D1 side compositor now uses graphic 77 with the same source mask
as the teleporter. F0115 draws the fluxcage before F0122/F0123 draw
the teleporter. The guarded path supports a single side and clear
foreground corridors. EN/JP original material tests cover both masks
and all phases. Hardware and Mesa GPU probes verify overlapping
fluxcage and teleporter order on D1L. Endgame suppression and more
complex foreground occlusion remain open.

## CSB F31 D0 side fields and bitmap stride (2026-12-26)

F0125/F0126 select C716/C717 for D0L/D0R. The isolated compositor
uses mask graphic 75 and its horizontal reflection for the teleporter
and fluxcage fields. The guarded path admits one side with clear
foreground corridors. Cross-depth field overlaps retain the fallback.

F31 DEFS.H M103 pads temporary bitmap rows to 32 pixels. The field
sampler now uses that stride for D1 side zones and the 33-pixel D0
side zones. Earlier D1 side samples used the unpadded width. Original
EN/JP checks cover both graphics, both masks and all source phases.
Hardware and Mesa GPU probes verify the corrected composition and
overlapping fluxcage/teleporter order on the left.

## CSB FM Towns title animation capture comparison (2026-12-26)

A private Tsugaru framebuffer timeline sampled the original CD at
approximately 10 through 17 host seconds after RUN. Comparing the
640x400 active area, cropped from the 640x480 captures, against nearest
2x expansions of the 32 decoded TITLE.ANM frames gave these results.

| Host sample | Zero-based source frame | Different RGB pixels |
| --- | --- | --- |
| 10 s | 6 | 0 / 256000 |
| 11 s | 14 | 0 / 256000 |
| 12 s | 24 | 0 / 256000 |
| 13–17 s | 31 | 0 / 256000 |

The first four private capture SHA-256 values are
`00d842c31feee7430a778042b3ed222823500b62f4b29a7bdd9dccd680b42c02`,
`f8b2e04c492fbfc91d58673fd7fb0540a6d26bbab5f9355951ceafec44045016`,
`e1747f8f318552d6a93c4cb83300b853f513485c0edc741bc8b42a91e2354bea`,
and `1402f1b0a4d1077d5e85ff8c5874c9d76b07dfa1db94a2a154bc730e5a5b4947`.
The captures and original media remain outside Git. Host sampling
establishes matching raster frames, including intermediate frames.
It does not establish guest frame timing or interactive gameplay parity.

## CSB F31 D2C fields (2026-12-26)

F0121 selects C709 for D2C and G0188 aspect 7 selects source
unit 60. The Modern compositor now draws the unmasked teleporter
and fluxcage fields in this zone. It removes the provisional
teleporter plane and composites the fluxcage before the teleporter.
The guarded path requires clear D1 and D0 corridors.

Original EN/JP graphics tests check both fields over all 32 starting
units and both length variants, including the 32-pixel padded stride.
Hardware and Mesa GPU probes compare the full viewport with the source
field composition and verify rejection when a foreground wall intervenes.
Natural animation timing, endgame suppression and complex overlapping
fields still need matched emulator evidence.

## CSB F31 D2 side fields (2026-12-26)

F0122/F0123 select C710/C711 for D2L/D2R. G0188 aspects
8 and 9 use mask graphic 73 and a 63-unit source period.
The isolated compositor now supports both sides, with the right
mask reflected horizontally. It requires clear nearer corridors
and rejects overlapping fields from other squares.

Original EN/JP tests check both graphics, both masks, all 32 phases
and both period variants. Hardware and Mesa probes verify D2 left
teleporter and fluxcage composition and foreground-wall rejection.
The probes also exposed a right-side phase increment error in D0.
The increment now uses field presence rather than the square index,
with an additional D0 right-side GPU comparison. Natural RNG timing
and complex overlapping fields remain unverified.

## CSB F31 D3 fields (2026-12-26)

F0116-F0118 select C705/C706/C704 for D3L/R/C. The F31 field
aspects use a 70x49 center zone and 83x49 side zones inset by
seven pixels. The sides use mask graphic 71, flipped on the left.
The isolated compositor supports one D3 field with clear nearer
corridors and rejects conflicting fields.

Original EN/JP tests check both graphics, all three zones, mask
orientation, all starting units and both period variants. Hardware
and Mesa GPU probes compare center and right teleporters and the
left fluxcage/teleporter order, including rejection of a foreground
wall. Natural timing and complex overlaps remain unverified.

## CSB F31 outer D2/D3 fields

F0676/F0677 select C702/C703 for outer D3 and F0678/F0679
select C707/C708 for outer D2. The isolated compositor now draws
their source-sized masked fields, including simultaneous outer D2
teleporters in disjoint zones. Outer D2 does not draw F0115
objects or fluxcages. Outer D3 supports a fluxcage followed by
a teleporter in the same square.

Original EN/JP tests check both sides, all 32 starting units and both
period variants against the decoded masks and field graphics. Hardware
and Mesa GPU probes compare the composed viewport and reject an
intervening foreground wall. Complex overlapping fields, original RNG
timing and live M11 presentation remain unverified.

## CSB V2.2 F31 endgame fluxcage suppression

The isolated GL presenter accepts the source G0077 flag through
`csb_v22_gl_presenter_draw_with_endgame_flag`. ReDMCSB ENDGAME.C
F0446 sets it before a frame update, and DUNVIEW.C F0115:6199-6213
skips the fluxcage field while it is set. Changing the flag resets
temporal history. The ordinary presenter entry point keeps it clear.

The EN/JP original-media GPU probe and Mesa compare a combined outer
D3 teleporter and fluxcage with the flag set and cleared. The
teleporter remains visible with the source phase used for a single
field. The live M11 caller still needs to supply its endgame flag.

## CSB M11 V2.2 GL presentation hook

On Linux with OpenGL available, M11 now links the CSB GL presenter and
offers it the source page before ordinary indexed presentation. The
hook limits drawing to F31 English/Japanese runtime pages, preserves
startup and Original presentation, forwards the endgame fluxcage flag,
and closes the GL session before SDL shutdown. Pose and output-scale
changes reset or recreate the presenter.

The focused M11 boundary probe links the real hook and uses original
F31 boot profiles with a controlled pose. EN, JP and Mesa passed
presentation, resize and source-mode fallback checks. The SDL page
presentation is captured by the probe. Full application linkage and
interactive gameplay remain unverified. Launcher admission still
depends on the existing finished-art gate.
## CSB V2.2 field overlay output scaling

The GL viewport now visits each source field pixel once and writes only
its covered output rectangle. Integer ceiling division inverts the
previous nearest-neighbour mapping, including noninteger and downscaled
output sizes. Transparent pixels leave the rendered scene untouched.

The focused original-media GL probe passed with F31 English and Japanese
data and with Mesa. Its field comparisons exercise the scaled output.
This changes overlay traversal only. Matched emulator timing and full
interactive parity remain open.

## CSB shared dungeon PBR preview

The Linux GL viewport can opt into the shared dungeon study for floor,
ceiling, wall and door surfaces. The source cutout alpha remains in use.
The loader uses 1024px mipmapped layers from the 2048px exports. A failed
load retains the previous materials. See
`docs/csb/SHARED_DUNGEON_PBR_PREVIEW.md` for the opt-in and test controls.

The original-media GL probe passed for F31 English and Japanese and on
Mesa. It verifies a changed frame, failed-load retention and byte-exact
source restoration. A private rendered capture was inspected. Full
interactive visual review and material scale calibration remain open.

## CSB generated HDR lighting preview

The optional shared dungeon PFM study supplies linear radiance to the
existing CSB diffuse and GGX environment filters. The bounded loader
averages the 256 × 128 study into the 64 × 32 renderer environment.
Invalid input retains source-derived lighting.

F31 English/Japanese original-media GL probes and Mesa verified radiance
above one, invalid input rejection, changed lighting and restoration.
The bright torch radiance is an artistic estimate. Interactive lighting
calibration and DM1 runtime admission remain open.

## CSB HDR lighting orientation

The generated HDR panorama now follows the party's cardinal direction
when sampling diffuse and specular lighting. Source-derived lighting
retains its previous view-relative orientation. The GL probe checks
rotation, invalid direction rejection and exact restoration with F31
English/Japanese media and Mesa. Spatial lighting calibration remains open.

## CSB HDR preview lantern attenuation

HDR environments now apply inverse-square attenuation to the camera-mounted
preview lantern, with a near-distance clamp. Source environments retain
their previous direct lighting. This is an artistic lighting model with
uncalibrated scene units and intensity.

Strict C syntax checks and the F31 English/Japanese and Mesa original-media
GL probes passed. The probes check HDR loading, changed output, rotation,
invalid input and source restoration. They do not measure physical light
intensity or establish interactive visual parity.

## CSB D2 side field combinations

The F0119/F0120 field compositor now admits both D2 side squares and
draws left before right. Each square draws its F0115 fluxcage before
its teleporter. The existing foreground and mixed-depth guards remain.

The F31 English/Japanese original-media GL probes and Mesa passed.
Full viewport comparisons cover paired teleporters and a left fluxcage
with both teleporters. The phase is still derived from runtime ticks.
Matched emulator timing and complex foreground occlusion remain open.

The D2 side and center field combination now follows F0119, F0120,
then F0121. The original-media EN/JP and Mesa probes compare the
combined viewport with the three source field masks. Foreground
objects and walls remain guarded.

## CSB D1 side and center fields

F0122/F0123 side fields now compose before F0124 center fields.
Paired side fields are drawn left to right, with each fluxcage before
its teleporter. Field masks are merged without clearing earlier fields.

F31 English/Japanese original-media GL probes and Mesa passed.
Full viewport comparisons cover both side teleporters and the center,
including a left fluxcage. The phase uses runtime ticks. Nearer walls
and complex foreground occlusion remain guarded.

## CSB D0 side and center fields

F0125/F0126 now compose paired side fields before F0127 center
fields. Each side preserves the F0115 fluxcage-before-teleporter order.
The F31 English/Japanese original-media GL probes and Mesa passed,
including full viewport comparisons of both sides and the center.
Foreground objects and exact original RNG timing remain open.

## CSB bundled modern materials

The Linux V2.2 viewport now resolves the shared PBR maps and generated
HDR environment from the installed resource directory or the developer
source tree. Explicit overrides and empty values support diagnostics.
Original mode remains independent and missing resources use source data.

The F31 English/Japanese and Mesa GL probes verified automatic loading
of each resource and their combined output. An executable staged under
an isolated install prefix also loaded the resources with the source
path unavailable. CMake configuration generated the expected install
rules. Full application builds and interactive visual review remain open.

## CSB modern palette calibration

The shared floor, ceiling and wall albedos now use the active source
palette's chromaticity while retaining the generated surface detail.
Door materials retain more of their original shared color.

EN/JP original-media and Mesa GL probes passed. Private before/after
captures show the reduced warm cast in the tested corridor. This is
an artistic calibration, and matched emulator parity and other dungeon
palettes still require review.

## CSB modern actor texture filtering

Actor color and derived normal/roughness textures now use linear sampling.
The upload extends visible color and detail one pixel into transparent
neighbors to avoid dark filtering fringes. Source alpha and cached source
bytes remain unchanged.

The local actor detail test covers border extension, unchanged alpha,
bounded writes and invalid sizes. F31 English/Japanese and Mesa GL probes
passed across the source actor poses and restoration checks. Close-up
interactive silhouette review remains open.

The shared material arrays now use up to 8× anisotropic filtering when
the GL extension is available. The EN/JP and Mesa bundled GL probes
passed with the change. Oblique texture quality and GPU cost still
require review across supported devices.

The bundled GL probe now has an optional 60-frame timing loop. A static
640 × 400 F31 pose including readback measured 1.728 ms/frame on the
local AMD GL driver and 2.409 ms/frame with forced Mesa software GL.
These are warmed isolated viewport measurements, excluding loading,
input and the application presentation loop.

## CSB Tsugaru capture preparation

Added a lossless viewport crop and integer-scale removal step for the
shared paired capture workflow. Two local tests cover exact reconstruction
and rejection of invalid geometry and nonuniform blocks. A private Tsugaru
prison screenshot produced a 224 × 136 viewport from the 2× capture and
a source/normalized hash receipt. This establishes capture preparation
only. A state-matched Firestaff comparison remains open.

## CSB Modern normal-map orientation

The GL scene shader now inverts the UV Jacobian and determines tangent
handedness from the world-space derivatives. This applies to the source
scene quads and actor surfaces used by the shared shader. Degenerate UVs
retain the geometric normal.

A focused GL probe renders a planar surface with a tangent-space normal
and its equivalent mirrored-U version. The corrected shader produced
zero maximum channel error on AMD GL and Mesa. The previous shader
produced a maximum channel error of 19 on AMD GL. F31E and F31J
original-media probes passed on both drivers. This checks orientation and
runtime compatibility, with matched emulator visual review still open.

## CSB Modern stair ceiling

Stair cells now retain a downward-facing ceiling above the interpreted
steps. ReDMCSB DUNVIEW.C F0098:2962-3017 draws the ceiling before the
stair bitmap overlays. The V2.2 mesh is an interpretation of that
background and does not establish original stair raster parity.

The scene-mesh test checks ceiling position, normal, winding and source
cell ownership alongside both stair orientations. F31E/J bundled GL
probes passed with AMD and Mesa. The tested door pose now has 79 quads
instead of 78 because it contains one stair cell. Interactive stair
appearance and matched emulator captures remain open.

## CSB Modern creature edge texture sampling

Coarse V2.2 silhouette extrusion now chooses the nearest opaque source
texel within an occupied tile for side-face color. Previously a tile
with a transparent center could lose its entire side to the alpha test.
The front and back source masks remain unchanged.

The registered CTest checkerboard regression fails with the previous
code and passes with the correction. The original F31E/J test checks opaque side samples
and winding across 78 aspects per edition. This verifies texture
ownership for bounded meshes. Interactive close-up inspection remains
open, and coarse extrusion is still an interpretation of the source art.

## CSB Modern map-selected door materials

The live 3D scene now reads the door type from the source DOOR record
and selects DoorSet0 or DoorSet1 from the active map. D1 panels and
destroyed panels use the corresponding F31 source item instead of
always using set 0. ReDMCSB DUNVIEW.C F0096 loads each set from M633
with a stride of C003, and F0111 selects the set by DOOR.Type.

The local draw-packet test covers all four sets and rejects invalid
selectors. F31E/J original-media tests compare each panel and destroyed
mask alpha against decoded source pixels. The original dungeon test
exercises both map selectors with all four values on an authentic door
record. AMD and Mesa GL probes passed for both editions. In the same
door pose, switching to sets 1, 2 and 3 changed over 32,000 RGB pixels
per frame and restoring the map selectors reproduced the baseline.

The shared finished iron-door material still applies only to set 0.
Other sets retain their source-derived albedo and estimated detail.
Interactive matched emulator review and distinct authored materials for
the other sets remain open.

## CSB Modern palette benchmark comparison

The optional GL palette benchmark now preserves identical HUD bytes in
both frames when comparing an evicted material cache entry. Non-indexed
draws replace only the aperture. Previously the comparison included
uninitialized-for-this-test HUD content from different capture paths.

The F31E/J benchmark now passes on AMD GL and Mesa, including exact
row-1 and row-0 restoration after eviction. This verifies the bounded
palette cycle and cache restoration. It does not measure arbitrary
palette churn or guarantee frame times on other hardware.

## Modern creature volumes

The V2.2 GPU creature path uses rounded front/back surfaces with source
silhouette sides. The shared mesh test passes and the GPU library builds.
Full per-type visual verification remains open.

## CSB C19 Zytaz and the transparent G649 rear

ReDMCSB DUNVIEW.C G0219:1646 gives M618+63 and transparency D.
Both F31 editions decode G647 at 64×83 (pixel FNV-1a 8fbb13fd),
G648 at 61×83 (8aafb29a), G649 at 3×3 (9a9fb9b0) and G650 at
64×83 (eed15fdb). Only G649 is empty. DUNGEON.C G0243:718 gives
0xE23D. F0115:5321–5360,5388,5465–5468 takes the side or rear
before attack, reflects the side at delta 1 and uses bit 6 on the
two frontal poses. When the rear is selected, Modern verifies all
nine pixels are clear before omitting the draw and its shadow.

The CSB Bob model has a folded shroud, a projecting eye and twelve
tapering lobes. The eye and folds advance in attack. Each pose has
923 vertices and 951 face records. Depth and surface properties
are estimates. All surfaces use the active-palette source mask,
including the sparse openings in G647 and G648. DUNVIEW.C:1748
documents why colors 9 and A depend on the map. The DM1 Materializer
remains unchanged.

The projected mesh covers 1,370/1,379 opaque G647 pixel centers,
608/624 for G648 and 3,261/3,314 for G650. The full atlas preserves
the source alpha and opaque colors before lighting. Repeated Bob
exports matched byte for byte and strict mode reported watertight
parts without warnings. GCC and Clang checked normals, reflection
and texture bounds. F31E/J X11 default and software GL checks
substituted C19 on group 0x100a. Each visible pose submitted 3,932
primitives including the room, compared with 127 for the rear.
The C07 frame returned byte for byte.

Separate fixed MINI map 0 checks substituted C19 for centered C22
group 0x1027 and pack 0x1078. Each edition produced identical images
for the eight paired views. Noncentered members fit within 0.48
square. A natural encounter and live timing remain open.

## Initial Bob-authored Modern models for missing creature graphics

Modern now draws Ruster, Zytaz and Lord Order as authored
volumetric meshes. The Bob scripts and deterministic exporter live in
`tools/csb_models`. The runtime uses generated geometry and does not
require Bob. The Ruster design references the shared DM1 F31 views. The
initial Zytaz used the DM1 silhouette and a blue orb. The C19 work
above supersedes that interpretation. Lord Order has an
interpreted robe and face, with the F31 Grey Lord image projected onto
front-facing surfaces as a visual reference. The F31 archive contains
placeholders for the Ruster, Lord Order and the rear of the Zytaz.

The local geometry test checks four orientations, unit normals, texture
bounds, attack spread and invalid inputs. Bob reports watertight parts
without warnings, and regeneration reproduces the checked-in table.
The F31E/J GL probe substitutes each type into an original dungeon group
and checks visible rotation and exact restoration on hardware and Mesa.
This proves the Modern draw path, not natural encounters for those types.
Lord Order is absent from the original dungeons according to ReDMCSB
GROUP.C:1763. Its appearance and the Ruster model remain
interpretations. Original mode is unchanged.

## Bob-authored Modern Mummy

Modern now uses a volumetric Mummy with separate walking and attack
poses. The F31 Mummy aspects supply the front-facing color projection.
The mesh includes raised wraps and excludes dark trailing source pixels
from the body projection. Original mode retains the source images.

The local geometry test checks bounds, normals, orientations and
invalid inputs. Regenerating the Bob table produces identical bytes.
The F31E/J GL probe substitutes the Mummy into an original dungeon group
and checks rotation, attack and restoration on AMD GL and Mesa. This
verifies the draw path with original graphics. Matched interactive
emulator review and close-up assessment of the interpreted wraps
remain open.

## Tripo-derived Modern Skeleton

The Modern Skeleton now uses a volumetric Tripo-derived mesh with 7,939
triangles, a source-palette material atlas, and a procedural attack pose.
ReDMCSB DUNVIEW.C F0115 selects the applicable attack aspect. The source
F31 graphics remain in Original mode. The model was generated from a text
description without uploading game media. The converter raises the
connected sword blade around the grip to match the source front view.
The converter also assigns dark material to the front eye sockets.

The conversion script takes a local Tripo GLB and uses Blender and
fast-simplification. Its generated table records the input SHA-256.
The local test checks all four directions and both poses, finite
vertices, UV bounds, palette output and placement. F31E/J GL probes pass
on hardware and Mesa using a synthetic Skeleton substitution in an
original dungeon scene. The probes check directional and attack changes
and restoration. They do not prove matched emulator parity or natural
encounter animation. The attack deformation and material boundaries
remain interpreted approximations.

## Tripo-derived Modern Stone Golem

Modern renders creature type 9 as a volumetric 7,999-triangle mesh. The
local Tripo export was generated from the F31 front aspect. ReDMCSB
DUNGEON.C G0243 identifies graphic info 0x71B8, and DUNVIEW.C F0115
selects the attack aspect from the active group state. The runtime keeps
the source direction and attack selection and leans the torso and club
forward during the attack. Original mode retains the source graphics.

The Blender converter checks the geometry export SHA-256 and simplifies the
whole surface to preserve continuous normals. It is reproducible with
fast-simplification. Tripo 2K albedo is projected from six directions
onto a bounded 576 by 384 atlas. The encoder selects the glTF material's
base color texture and converts it to a grayscale table. Runtime colors
follow the active F31 palette. Albedo, tangent normals and roughness now
come from the same PBR export, using its corresponding UV projection.
The renderer uses mipmaps for the larger texture. The original game
graphics do not contain PBR maps.
Modern linearly filters scene color and detail, while source coverage is
sampled at the original texel boundaries. Bundled high-resolution shared
materials and HDR lighting load automatically when available. This also
smooths the remaining source-textured surfaces, whose detail is still
limited by the original atlas. Original mode is unchanged.

The focused geometry test checks four directions, both poses, finite unit
normals, UV bounds, palette validation, placement and deterministic output. F31E/J GL probes
substitute the Golem into an original dungeon group and verify directional
and attack changes and exact restoration on hardware and Mesa. This
establishes the Modern draw path with original scene data. It does not
establish a natural encounter or matched emulator parity. The generated
shape, material masks and attack deformation remain interpretations of the
source artwork.

The bundled-material probe also verifies automatic HDR and material loading
and exercises the Golem on FM Towns English and Japanese data. The Japanese
probe passed on hardware and Mesa. Source coverage remains nearest sampled
to preserve masked geometry. These checks do not establish full 3D coverage
or eliminate the source resolution limit for objects without authored assets.

The texture projection can be reproduced with
`bake_tripo_golem_texture.py` in Blender and
`encode_tripo_golem_texture.py` with NumPy, Pillow and SciPy. Both check
the texture export hash. The encoder reproduced both the earlier albedo
and the PBR albedo byte for byte with their respective UV projections.
The geometry test, CMake build and F31E/J GPU probes passed on hardware
and Mesa. The probes check direction and attack changes and restoration
in controlled original scenes. Projection can introduce seams or occlusion
artifacts around the club and overlapping limbs.

The M11 Modern presenter now renders the dungeon at a minimum of three
times the logical source resolution, including when a 320 by 200 or
640 by 400 presentation is selected. A 1280 by 800 selection uses four
times the source resolution. The HUD remains source-owned. Original mode
does not use this presenter. The local retry test checks the scale
selection and fallback. F31E/J presentation probes check the 960 by 600
and 1280 by 800 handoff on hardware and Mesa. This does not measure
interactive frame rates or guarantee native resolution at every window size.

## Bob Modern Animated Armour

The F31 M643-646 views show a skull helm, layered plate and two swords.
ReDMCSB DUNVIEW.C G0219:1645 selects these images and F0115 selects the
attack aspect. The Modern renderer now uses a Bob-authored volumetric
model for creature type 18, with raised blades in the attack pose.
The material uses a metalness value in the shared scene shader. Original
mode continues to use the original graphics.

The local Bob test checks all four directions and both poses. The F31E/J
GPU probes substitute the creature into an original dungeon group and
check direction and attack changes and restoration on hardware and Mesa.
The geometry is an interpretation of the source views. Natural encounter
review and matched emulator captures remain open.

## Shared Red Dragon geometry in CSB Modern

CSB now reuses the existing Bob Dragon geometry through a CSB adapter.
ReDMCSB DUNVIEW.C G0219:1651 selects M618+81 through M618+84, and
DUNGEON.C G0243 identifies creature 24. The adapter follows the active
direction and attack aspect and uses the F31 front's gold, tan, black and
red colors. The red markings and scales are procedurally interpreted.
The source front is 94 pixels tall, which sets the scene scale relative
to the 82-pixel Mummy reference. Original mode is unchanged.

The local test checks all directions and poses, normal lengths, UV bounds,
texture capacity and the red markings. F31E/J GPU probes on hardware and
Mesa substitute the Dragon into an original dungeon group and verify
direction, attack and restoration. Natural encounter placement, the
shared geometry's silhouette against a matched emulator frame and
interactive performance remain open.

The same adapter now reuses the Bob Giant Scorpion. Its F31 M618+0
front is 84 pixels tall and supplies the gold, brown, black and yellow
palette. ReDMCSB G0219:1627 selects the source aspects. The local test
and F31E/J hardware and Mesa probes cover both shared creatures.

The shared adapter also admits Pain Rat, Trolin, Giant Wasp, Oitu,
Demon and Lord Chaos. Each uses its F31 front height and active DAC
colors. The Wasp retains the elevated D1C placement. The local geometry
test covers all eight types and the F31E/J GPU probes exercise their
direction and attack selections. These are controlled substitutions.
Natural encounter scale, material selection and animation still require
visual review against matched original frames.

The shared adapter additionally covers Giggler, Screamer, Rockpile,
Couatl, Vexirk, Magenta Worm and Grey Lord. Giggler and Grey Lord have no
source attack aspect. The local test covers all fifteen shared types.
The F31E/J GPU probes on hardware and Mesa check front, side, rear and
attack changes, including the absence of an attack change for those two
types. The Giggler uses the shared imported geometry with CSB palette
materials. Fine texture and natural encounter comparisons remain open.

## CSB carried-object projectile rendering

The V2.2 viewport now resolves C14 slots through the live
C05..C0A object records. ReDMCSB DUNGEON.C F0142 and DUNVIEW.C F0115
select the positive object-aspect route. Potions reuse the same volumetric
geometry and palette materials as floor potions. Other admitted objects use
their native F31 bitmap as a shallow extruded mesh, centered on the source
projectile cell. C05 weapons with a nonzero M066 ordinal select M613 and use their
source direction and flip flags to select a native image. The weapon
geometry remains a shallow extrusion of that image.

The focused shared-item and original F31 object tests passed. The GL runtime
probe injects a C14 carrying a C08 potion into an original dungeon scene
and checks its rendered pixels and exact scene restoration. It also checks
a zero-ordinal weapon. A queued C48 direction selects graphic 479 and
its horizontal flip for a directional weapon. F31E and F31J
passed on hardware and Mesa. It also checks missing and pseudo-Thing slots.
The controlled substitution does not establish natural throwing timing,
orientation, matched emulator placement or live M11 presentation.

## CSB grounded contact shadows

Separated feet can now use two contact ellipses. The renderer tests the
wider horizontal axis of the lowest 0.035 tile of creature geometry.
A bridging triangle, small gap or ambiguous support keeps one ellipse.
Invalid or airborne geometry still receives none. Each remaining actor
retains a slot in the 32-contact budget, so a full grounded crowd falls
back to one ellipse per actor.

F31E/J G644 row 83 has eleven clear pixels between the boots. The Modern
side poses for Animated Armour and Mummy leave gaps of 0.187 and 0.172
tile in the contact band. An isolated 160×160 transparent armour probe
measured 211 shaded pixels between the feet with the single ellipse and
zero with two. The feet retained 59 and 242 shaded pixels on the default
GPU. Software GL also cleared the gap and kept both contacts.

A local optimized CPU probe on the 5,904-vertex G644 pose measured
6.16 µs for the previous ellipse and 5.71 µs for the pair. Median GL
draw and readback time for 16 batches of ten frames went from 0.239
to 0.244 ms for one actor and 0.484 to 0.515 ms for eight overlapping
actors with the same renderer. Run times overlapped substantially.
This small fixed view does not establish full-resolution frame cost.

The underlying single ellipse uses the lowest
vertices of each actor. Extended arms and weapons no longer enlarge the
footprint, and small objects use a smaller penumbra. Airborne projectiles
above the contact threshold do not receive a floor contact ellipse.

The local contact test checks small footprints, extended limbs, airborne
geometry and non-finite input. F31E/J GPU probes passed on hardware and
Mesa, including the screen-space contact toggle. The Pain Rat side-view
pixel threshold was reduced because its tested pose changes little once
the old oversized contact shadow is removed. Natural encounter review
and physically traced shadows remain open.

The shared-creature scale regression now measures the underlying model's
neutral and attack heights before checking CSB's source height factors.
This keeps the check valid when a shared model's attack pose deforms it.

## CSB Swamp Slime surface

The shared Slime geometry now uses a smooth, deterministic multiscale
surface field in its active F31 palette. This removes the masonry-like
seams previously used on every shared creature. The local test checks
color variation and the F31E/J hardware and Mesa probes check the
directional and attack draws. The surface pattern is an interpretation
of the source silhouette and colors. Natural encounter review remains open.

## CSB Modern floor sword

The C10 sword now uses a volumetric blade, guard, grip and pommel in
Modern. ReDMCSB's C05 object mapping selects F31 bitmap 511, whose
horizontal silhouette and palette inform the model. The blade lies along
the source silhouette and has a raised central ridge.

The local shared-item test checks geometry bounds, finite unit normals,
material palette validation and buffer limits. The F31E/J GL probe checks
all 180 floor objects on hardware and Mesa. It also compares the sword
with the falchion, which shares bitmap 511 and uses the same volume.
These controlled draws check identical rendering for shared source artwork
and visible output against the empty floor. The sword's
cross section is an artistic reconstruction. Natural placement, close-up
review, other weapon types and projectile geometry remain open.

## CSB liquid flask independence

The liquid flask builder now revolves the local F31 501 bottle profile.
This avoids a dependency on a DM1 catalog entry that is absent on main.
The profile preserves the native 16 by 18 pixel bounds and separates the
detached source shadow from the bottle. The shared-item test and F31E/J
all-floor GL probes passed on hardware and Mesa after integration. The
profile is an interpretation of the flat source image, and its appearance
in a natural encounter remains open.

## CSB Modern floor dagger

The C08 dagger reuses the sword construction with a shorter diagonal
profile based on F31 bitmap 516 (26 by 9 pixels). Its normals use the
inverse transpose of the scale. The local test checks bounds and unit
normals. Geometry is cached per shape. Natural placement and a close-up
comparison remain open.

## F31 native wall geometry

The FM Towns viewport now selects native wall frame dimensions instead of
the PC34 rectangles. F31 C696 C702..C717 supplies wall alignment through
F0635. The shared viewport keeps its default frames for other callers.

The focused original-media command
`test_csb_v1_fmtowns_packed_m11_real --wall-geometry` passed for F31E
and F31J. It checks all 15 wall bitmap dimensions and frame origins against
independently decoded C696 records. Hardware and Mesa floor-object probes
also passed for both editions.

A controlled Tsugaru comparison at map 0, (9,0), direction 2 left
376 of 30,464 viewport pixels different before correcting F31 wall draw
order. F0128 interleaves the extra lateral walls with each depth. Drawing
those walls in that order removed the difference. Five matched Tsugaru
poses now have zero differing viewport pixels, including turns and a
sideways step. An RGB comparison derived the mapping from
UTILE.EXP's LIGHT0 palette by shifting each
six-bit component right by two and multiplying by 17. All five poses
matched in RGB using that conversion. The poses use only indices
0, 1, 2, 12, 13 and 15. This controlled comparison does not establish
other light levels, colored scenes or live gameplay parity. Non-wall
extra squares retain their existing handoff.
The broader packed startup test also fails at GAME/Enter on the unchanged
baseline in this environment.

The local comparison tool `tools/compare_csb_fmtowns_viewport.py` reads
the palette from a supplied F31 executable and compares a 224x136 raw
index buffer with a Tsugaru screenshot. Its default crop is (0,106) at
2x scale. It reports the mismatch bounds and exits with status 1 on a
difference. The comparison uses the upper four bits of each RGB6
component for the screenshot conversion. All five captured poses passed,
and changing one index produced one reported mismatch.

## CSB Modern double-bit axe

F31 bitmap 512 is 64 by 17 pixels and is shared by weapon subtypes 18
and 19. Modern now builds a beveled double-bit head and turned haft from
its outline. Both identities reuse one cached mesh and the source-palette
metal and wood material bands.

The local geometry test checks bounds, finite unit normals and capacity.
The original-media CTest checks the bitmap dimensions and both mappings.
F31E/J hardware and Mesa probes drew all 180 floor objects and confirmed
identical axe and Hardcleave output. The modeled cross sections and
materials remain interpretations. Natural encounter placement and
close-up review remain open.

## CSB Modern stone club

F31 bitmap 543 is the 63 by 19 stone club. Modern uses an irregular
faceted head and a tapered handle aligned with its diagonal silhouette.
The material uses the active source palette and a rough surface response.

The local geometry test checks bounds, normals and texture capacity.
The original-media CTest checks the bitmap and subtype mapping. F31E/J
hardware and Mesa probes drew all 180 floor objects and confirmed visible
stone-club output. The cross section and surface are interpreted from the
flat image. Natural placement and close-up review remain open.

## CSB Modern wooden club

F31 bitmap 542 is a 64 by 10 wooden club with a narrow grip and a
rounded head. Modern now uses a turned, tapered mesh with a source-palette
wood material and subtle grain normals. The mesh is cached separately from
the stone club.

The local geometry test checks bounds, normals and texture capacity.
The original-media CTest checks the bitmap and subtype mapping. F31E/J
hardware and Mesa probes drew all 180 floor objects and confirmed visible
wooden-club output. The grain and cross section are interpreted. Natural
encounter placement remains open.

## CSB Modern bow

F31 bitmap 513 is an 80 by 17 bow with a curved stave and straight
string. Modern builds a cached tapered stave and a separate string in the
floor plane. The wood, wrapping and string use source-palette material bands.

The local geometry test checks bounds, finite unit normals and texture
capacity. The original-media CTest checks the bitmap dimensions and
subtype mapping. F31E/J hardware and Mesa probes drew all 180 floor objects
and confirmed visible bow output. The cross sections and materials are
interpretations. Natural placement and close-up review remain open.

## CSB Modern crossbow

F31 bitmap 544 is a 73 by 25 crossbow shared by weapon subtypes 26
and 44. Modern builds a transverse prod, a tapered stock and a raised
bolt. Both identities share one cached mesh and palette-based materials.

The local geometry test checks bounds, finite unit normals and texture
capacity. The original-media CTest checks the bitmap dimensions and
both mappings. F31E/J hardware and Mesa probes drew all 180 floor
objects and confirmed visible crossbow output for both identities.
The cross sections and materials are interpretations. Natural placement
and close-up review remain open.

## CSB Modern floor Slayers

F31 bitmap 545 is a 47 by 7 Slayer arrow with a left-facing head and right
fletching. Modern builds a turned shaft, faceted head and four vanes.
The material bands use the active palette.

The local geometry test checks bounds, finite unit normals and texture
capacity. The original-media CTest checks the bitmap and subtype mapping.
F31E/J hardware and Mesa probes drew all 180 floor objects and confirmed
visible Slayer output. The cross sections and materials are interpretations.
Natural encounter placement remains open.

## CSB Modern flying Slayers

The F31 Slayer uses a projectile aspect in flight. Modern now reuses the
floor Slayer mesh and rotates it along the queued C48/C49 event direction.
The source aspect and event validation still run before drawing. The
existing image-based path remains available for other weapon projectiles.

Local tests check all four rotations and unit normals. F31E/J hardware
and Mesa probes selected the source Slayer aspect and reversed the event
direction. The resulting images differed by 93 and 89 pixels respectively.
Natural flight, interpolation between cells and matched emulator frames
remain open.

## CSB Modern arrows

F31 bitmap 515 is a 46 by 5 arrow with its head facing right. Modern
uses a narrower, rotated version of the Slayer construction. The floor
and flight paths share the mesh and source-palette material bands.

Local tests check bounds, four directions and unit normals. The
original-media CTest checks the bitmap dimensions and subtype mapping.
F31E/J hardware and Mesa probes drew all 180 floor objects and reversed
the arrow and Slayer event directions. Arrow images differed by 119 and
151 pixels, respectively. Natural flight and interpolation remain open.

## CSB Modern shared staff aspect

F31 bitmap 510 is a 64 by 4 shaft with a bright cap at the left.
Modern now builds a turned shaft with capped ends and source-palette
wood and metal bands. Six weapon subtypes share the cached geometry.

Local tests check bounds and unit normals. The original-media CTest
checks the dimensions and all six mappings. F31E/J hardware and Mesa
probes drew all 180 floor objects and confirmed visible output.
The shared shape follows the native bitmap. Held and airborne views
and natural placement remain open.

## CSB Modern weapon surface coordinates

Weapon triangles now project UVs onto their dominant face plane within
the selected material band. The wood normal and roughness maps can vary
across a surface instead of sampling one fixed texel per triangle.

The local sword test checks nondegenerate UVs on over 95 percent of
triangles and verifies that each triangle stays in one material band.
F31E/J hardware and Mesa probes drew all 180 floor objects and checked
arrow and Slayer direction changes. Close-up material review remains open.

## CSB Modern Morningstar

F31 bitmap 532 is a 77 by 16 Morningstar with a diagonal haft, a
curved chain and a spiked head. Modern now builds a turned haft,
alternating chain links and a faceted iron head with individual spikes.
The authored Bob scene in tools/csb_models/morningstar.pipe exports the
runtime triangles through export_morningstar.py. Wood and iron use
separate source-palette material bands.

Local tests check bounds, unit normals and material capacity. The Bob
export was regenerated and compared byte for byte with the checked-in mesh.
The original-media CTest checks the bitmap and subtype mapping.
F31E/J hardware and Mesa probes drew all 180 floor objects and confirmed
visible Morningstar output. Link spacing and the head shape are
interpretations. Natural placement and close-up review remain open.

## CSB Modern weapon metalness

Weapon material bands now distinguish metal from wood and feathers in
the scene BRDF. Sword and dagger grips use the wood band. The Morningstar
chain and head use metal bands independently of the haft.

The GPU probe checks that different band masks change the rendered image
and rejects masks outside the four supported bands. F31E/J hardware and
Mesa runs passed this check and the 180-object floor sweep. The material
assignments remain interpretations pending close-up review.

## CSB Modern bloom at high resolution

Bloom now extracts highlights into a quarter-resolution HDR target and
samples its mip levels during display mapping. Extraction occurs before
downsampling so isolated bright samples contribute to the glow. The
full-resolution display pass uses seven bloom samples instead of seventeen.

The F31E/J hardware and Mesa probes passed the bloom toggle, renderer state
restoration and 180-object floor sweep. A local source-pose benchmark at
2464x1496, with three warmup and twelve measured frames per run, reported
old p50 30.485/30.481 ms and new p50 23.109/24.720 ms on the AMD
radeonsi renderer. The runs included viewport readback and were alternated.
This is a short controlled measurement, not a sustained 4K game benchmark.
Bloom appearance and very small highlights still need visual review.

## CSB Modern Mummy surface and shading

The Bob Mummy now interpolates projected F31 colors, with masked pixels and
detached dark ribbons excluded. The cloth uses separate normal and roughness
data aligned with its bandage creases. Shared Bob vertices provide
area-weighted shading normals while separate objects retain the wrap edges.
The authored eyes use their own dark material instead of the projected
front image. The eye geometry was regenerated from mummy.pipe.

Local tests cover interpolation, masked samples, unit corner normals and
the cloth detail range. The focused build and mesh tests passed. F31E and
F31J GPU probes passed on hardware GL and Mesa, including visible front
and rotated Mummy geometry and restoration of the original scene.
The bundled-material capture was inspected in a controlled scene.
Close-up natural encounters and full 4K visual quality remain open.

## CSB Modern flying blades

C14 projectiles carrying a sword, dagger or axe now reuse the corresponding
floor mesh when the selected F31 projectile graphic belongs to that weapon
family. The authenticated movement event sets the direction. The mesh turns
upright in the projectile zone. Other projectile families retain their
existing path.

Local tests check all four directions, unit normals and invalid inputs.
F31E/J hardware and Mesa probes checked the source graphic ranges and
visible changes after reversing the event direction for all three weapons.
The probe substitutes projectiles in an original scene. Natural flight
placement and the interpretation of the end-on views remain open.

## CSB Modern fixed flying weapons

The F0115 zero-ordinal object-as-projectile path now reuses the 3D staff
and Bob Morningstar instead of extruding their native bitmaps. These
objects retain the fixed source aspect and are centered in the projectile
zone. Other zero-ordinal objects keep their existing rendering path.

The focused build and shared item tests passed. F31E/J hardware and Mesa
probes checked the native object mapping and visible output for both
substituted projectile records. Natural encounters and the apparent
thickness of the camera-facing models remain open.

## CSB Modern flying clubs

The wood and stone clubs reuse their floor meshes in C14 projectiles.
F31 projectile images 468–473 guide the diagonal head-to-grip axes.
The F0115 graphic and flip flags select the pose and its reflection.
Directional weapon shape IDs also change with the pose, so temporal
history cannot treat a rotation as a translation.

Local tests cover all six club graphics, four flip combinations, finite
vertices and unit normals. F31E/J hardware and Mesa probes checked
source-selected graphics and visible changes between movement directions.
The controlled substitutions do not establish natural encounter parity.

## CSB Modern fixed flying bows

The fixed object-as-projectile path also reuses the bow and crossbow
meshes, including the string, transverse prod and bolt. Their placement
uses the source projectile zone and fixed object aspect.

The focused item test passed. F31E/J hardware and Mesa probes verified
the source object mapping and visible output for both substituted weapons.
Natural flight placement remains open.

## CSB Modern model failure cleanup

Four viewport model-build failure paths freed unrelated cached templates
without clearing their pointers. A later viewport close could free those
templates again. Each failure path now releases only its own allocation.

The GNU linker wrappers in probes/csb_v22_template_failure_wrap.c inject
key, coin, waterskin and scroll build failures into the GL probe. With
AddressSanitizer enabled, the original key path reported a double-free.
The corrected paths all returned the expected failure without an
AddressSanitizer error on the local F31E media. The normal F31E floor
sweep and focused item test also passed.

The wrapper requires GNU ld's --wrap for each of the four build symbols.
Run tools/test_csb_v22_template_failures.sh with the instrumented probe,
the three original-media paths and a log directory. This fault-injection
check is currently Linux-specific.
## CSB Modern flying coins

F31 C10 subtypes 6–8 select G0209 graphics 503 and 582. The projectile
pass now reuses the gold and silver floor coin meshes with a tilted
orientation, retaining the shallow source aspect. The source record
continues to determine the material.

The local shared-item test passed. F31E/J original-media viewport probes
on hardware and Mesa found visible changes for all three subtypes.
The probe tries the four source cells because the first cell is occluded
in the test scene. The tilt is an interpretation of the bitmap.
Interactive close-up appearance remains unverified.
## CSB Modern flying keys and scrolls

F31 C10 key subtypes select graphics 517 and 561. C07 selects graphic
500. The projectile pass now places the existing key or scroll mesh
above the floor, rotating its geometry and normals together. The
active palette still selects the key material.

The local shared-item test and F31E/J hardware and Mesa viewport probes
passed. The probes check source record admission and visible changes in
at least one source cell. The flight tilt is interpreted from the
bitmap and needs review in a natural encounter.

## CSB F31J Tsugaru movement viewport

The Tsugaru F31J capture uses native C007 y=31, compared with y=33
for F31E. The comparison tool now accepts a capture layout and retains
the explicit origin override for other captures. This prevents a shifted
Japanese crop from being mistaken for a rendering mismatch.

Seven locally captured frames, including forward movement and turns,
matched the source-backed viewport at 0/30,464 differing pixels each.
The wrong-layout control differed at 11,543 pixels. The two capture-origin
unit tests passed. These frames cover a short corridor route only.
HUD, overlays, complex scenes and full interactive parity remain open.

## CSB Modern iron helmet

F31 G0209 maps C06 subtypes 25, 26, 27 and 36 to graphic 508,
a 32 by 20 pixel aspect. The Modern floor and projectile paths now
share a Bob-authored steel cap, raised trim and leather straps.
The active palette supplies the material colors. Steel and leather use
separate roughness and metallic bands.

The focused geometry test checks bounds, finite unit normals, material
bands and invalid capacity. A second Bob export was byte-identical.
The F31E/J original-media floor sweep passed on hardware and Mesa.
The controlled viewport test confirms all four subtypes map to 508
and render identically. The final steel material changed 994 hardware pixels and
998 Mesa pixels in the fixture. The aspect establishes the silhouette,
not the unseen surfaces. Natural encounters and flight appearance
remain open for visual review.

## CSB Modern round shields and model failure cleanup

F31 G0209 maps C06 subtypes 28, 29 and 31 to G553 (57 by 23).
The Modern floor and flight paths reuse the wooden shield mesh with
the source aspect ratio adjustment. Normals are transformed by the
inverse scale. G509 subtypes also share their existing shield geometry.

The F31E/J full floor sweeps passed on hardware and Mesa. The probe
checks identical draws for the three round shield subtypes and renders
controlled flights for the round shield and helmet. AddressSanitizer
failure injection rejected shield and helmet construction failures
cleanly, alongside the four earlier model paths. This corrected a
duplicate free in the helmet failure path and an unrelated free in the
shield failure path. Natural flight and close-up appearance remain open.

## CSB Modern boots

F31 G0209 C06 subtypes 4 and 18 select G507 and G528. Both native
aspects are 74 by 24 pixels and depict paired boots with different
leather colors. The Modern floor and flight paths share a Bob-authored
pair with soles, shafts, cuffs and laces. Separate palette-derived
textures distinguish the dark and brown variants.

The geometry and texture tests passed, including finite normals,
invalid arguments and distinct colors. The Bob export was byte-identical.
F31E/J hardware and Mesa floor sweeps passed. The controlled viewport
showed 1,307 and 1,312 changed hardware pixels for the two variants.
The expanded AddressSanitizer failure probe rejected the boot build
cleanly. The pcrecomp instruction comparisons also passed.
The native aspect does not establish unseen geometry or natural flight
appearance. Review both in an interactive encounter.

## CSB Modern mail garments

F31 G0209 maps C06 subtypes 32–35, 37 and 54 to G518.
The shared Bob garment provides a raised body and sleeves. Its
palette-derived material uses a staggered link normal and roughness
map. The floor and projectile paths share the same mesh.

The local geometry and normal-map checks passed. The Bob export
was byte-identical. F31E/J hardware and Mesa floor sweeps passed,
including identical renders for the six source subtypes. The
controlled viewport changed 1,743 hardware pixels and 1,734 Mesa
pixels. AddressSanitizer rejected injected mail construction failure
cleanly. The source establishes the shared aspect, while the link
geometry and garment thickness remain interpretations. Natural
encounters and flight still need visual review.

## CSB F31 object mapping correction

The local ReDMCSB G0237 and G0209 tables establish the F31 bitmap
selection for 178 weapon, armour, junk and potion subtypes. Corrected
the junk mapping from subtype 26 onward and aligned the Modern gem
and food dispatch and aspect heights with those selections. The
previous subtype assignments in the affected entries were incorrect.

The source verifier matched both complete tables byte for byte in
English and Japanese Tsugaru memory captures. Its negative control
reported the intentionally changed mapping. Focused geometry tests
and F31E/J hardware and Mesa floor sweeps passed. These checks establish
table selection and controlled rendering. Natural encounters and
individual object appearance still need visual review.

## CSB Modern plate cuirass

ReDMCSB G0237 and G0209 select F31 G519 for C06 subtypes 39, 44 and
49. Modern floor and projectile rendering now share a Bob-authored
cuirass with raised breastplate, shoulder plates, ridges and rivets.
The steel and edge materials use the active palette and PBR detail.

The local geometry test passed, including finite unit normals and
material bands. The Bob export was byte-identical on a second run.
English and Japanese original-media floor sweeps passed on hardware
and Mesa. All three subtypes rendered identically, with 1,688 changed
hardware pixels in the controlled viewport. Injected construction
failure was rejected cleanly under AddressSanitizer. The pcrecomp
instruction comparisons also passed.

The source establishes the shared bitmap selection. The modeled
depth and relief are interpretations. Natural encounters and the
projectile appearance still need visual review.

## CSB Modern articulated plate gauntlets

F31 G521 is shared by C06 subtypes 40, 45, 50 and 55 according to the
verified ReDMCSB tables. The authored Bob pair has cuffs, palms, fingers,
thumbs and raised knuckles. Floor and projectile rendering share the
geometry and palette-based steel and trim materials.

The geometry test and repeatable Bob export passed. English and Japanese
original-media sweeps passed on hardware and Mesa, with identical renders
for all four subtypes. The controlled viewport changed 1,078 hardware
pixels. AddressSanitizer rejected an injected construction failure
cleanly. The original bitmap establishes the shared aspect, while
finger articulation and thickness are modeled interpretations. Natural
encounters and projectile appearance remain to be reviewed.

## CSB Modern plate greaves

ReDMCSB selects F31 G555 for C06 subtypes 41, 46 and 51. Modern
renders the shared aspect with paired shin plates, knee caps, ankle
plates and raised steel trim in both floor and projectile paths.

The local geometry test and repeatable Bob export passed. English and
Japanese original-media floor sweeps passed on hardware and Mesa. All
three subtypes rendered identically, with 2,019 changed hardware pixels
in the controlled viewport. Injected construction failure was rejected
cleanly under AddressSanitizer. The original bitmap supports the shared
aspect, while the modeled depth remains an interpretation. Natural
encounters and projectile appearance still need visual review.

## CSB Modern leather jerkin

The verified F31 G522 aspect is shared by C06 subtypes 0, 1, 2, 16 and
17. Modern uses a Bob-authored leather garment with short sleeves,
seams and stitches. The material uses the active palette and a
procedural grain normal and roughness map.

The local geometry test and repeated Bob export passed. English and
Japanese original-media floor sweeps passed on hardware and Mesa, with
identical controlled renders for the five subtypes. Injected model
failure was rejected cleanly under AddressSanitizer. The original
aspect establishes the silhouette. Seams, grain and thickness remain
interpretations, and natural encounters and flight need visual review.

## CSB Modern closed helmets

F31 G551 is shared by C06 subtypes 38, 43, 48 and 53. Modern renders
a Bob-authored closed helmet with a hinged visor, neck rim and dark
vents. Floor and projectile paths share the geometry and PBR materials.

The geometry test and repeated Bob export passed. English and Japanese
original-media floor sweeps passed on hardware and Mesa, with identical
controlled renders for all four subtypes. The hardware viewport changed
1,534 pixels. AddressSanitizer rejected an injected construction
failure cleanly. The visor depth and hinges are interpretations of the
source aspect. Natural encounters and flight still need visual review.

## CSB Modern woven robes

ReDMCSB selects F31 G523 for C06 subtypes 5–8, 10–11 and 21–22.
Modern shares a Bob-authored folded robe with sleeves and a raised hem.
The material uses palette-derived cloth color, roughness and woven
normal detail in floor and projectile paths.

The local geometry test and repeated Bob export passed. English and
Japanese original-media sweeps passed on hardware and Mesa. All eight
subtypes produced identical controlled renders, with 1,442 changed
hardware pixels. AddressSanitizer rejected an injected model failure
cleanly. The folded depth and weave are interpretations of the source
aspect. Natural encounters and flight still need visual review.

## CSB Modern elven doublets

F31 G506 is used by C06 subtypes 13 and 14. Original-media decoding
confirmed that G506 and the leather jerkin G522 have identical alpha
masks at 64 by 16, with green pixels in G506. Modern now reuses the
jerkin mesh and selects a separate green palette texture and cache entry.

The local geometry and original-media decoding tests passed. English
and Japanese floor sweeps passed on hardware and Mesa, with identical
controlled renders for both elven subtypes. The hardware viewport
changed 1,291 pixels. The shared geometry construction failure path
was already checked under AddressSanitizer for the jerkin. Natural
encounters and projectile appearance remain open for visual review.

## CSB Modern blue woven robes

F31 G568 is shared by C06 subtypes 9, 12, 19 and 20. The original
aspect is 61 by 18 pixels and contains blue pixels. Modern reuses the
woven robe construction, scales it to the source aspect ratio and
transforms normals by the inverse scale. It uses a separate blue
palette texture and cache identity.

Local geometry and original-media checks passed. English and Japanese
hardware and Mesa floor sweeps passed, with identical controlled renders
for all four blue subtypes. The hardware viewport changed 1,367 pixels.
The scaled construction is an interpretation of the different source
silhouette. Natural encounters and flight still need visual review.

## CSB F31 aspect helper verification

The local source checker now also compares all 85 native aspect indices
with the alcove helper and verifies the right-flip and alcove flags from
G0209. The MEDIA720 source group includes A31 and F31 editions. Its
shared table supports the source-level relationship across those
editions, while the F31 memory captures verify the actual F31 data.

Both F31 memory checks passed. A changed native index in a temporary
mapper was rejected. Focused geometry and original-media tests passed.
This does not establish pixel identity across different platforms.

## CSB Modern jeweled crowns

F31 G552 is shared by C06 subtypes 23 and 24. Modern renders a Bob
circlet with an open center, gold rim, settings and faceted red jewels.
The floor and projectile paths share the geometry and palette materials.

The geometry test and repeated Bob export passed. English and Japanese
hardware and Mesa floor sweeps passed, with identical controlled renders
for the two subtypes. The hardware viewport changed 639 pixels.
AddressSanitizer rejected an injected construction failure cleanly.
The source establishes the shared aspect. The setting and jewel depth
remain interpretations, and natural encounters and flight need review.

## CSB Modern leather sandals

F31 G554 is the C06 subtype 3 sandal aspect. A Bob-authored pair adds
soles, straps, heel loops and metal buckles to the Modern floor and
projectile paths. The local geometry test and repeated export passed.
English and Japanese hardware and Mesa floor sweeps passed, with 655
changed hardware pixels in the controlled viewport. Injected model
failure was rejected cleanly under AddressSanitizer. Strap depth and
buckle construction are interpretations. Natural encounters and
flight still need visual review.

## CSB Modern upright boots

F31 G556 and G580 select the upright footwear at C06 subtypes 15 and
56. The source dimensions are 48 by 25 and 48 by 28. Modern shares a
Bob-authored paired boot mesh, with a taller white variant and separate
green and white palette materials. The taller variant transforms normals
with the geometry.

Geometry and original-media dimension tests passed, as did a repeatable
Bob export. English and Japanese hardware and Mesa floor sweeps passed.
The controlled hardware views changed 925 and 1,165 pixels. An injected
construction failure was rejected cleanly under AddressSanitizer. The
shared shape is an interpretation of the two source silhouettes.
Natural encounters and flight still need visual review.

## CSB Modern golden halter

F31 G583 is the C06 subtype 57 halter. Modern renders two raised
settings and a linked gold chain from a Bob-authored mesh. Floor and
projectile paths share its palette-based materials.

The geometry test and repeated export passed. English and Japanese
hardware and Mesa floor sweeps passed, with 829 changed hardware
pixels in the controlled viewport. Injected model failure was rejected
cleanly under AddressSanitizer. The chain and setting depth are
interpretations. Natural encounters and flight still need visual review.

## CSB Modern boulder

ReDMCSB defines the boulder as C25_JUNK_BOULDER. F31 G575 is its
23 by 14 pixel viewport aspect. Modern uses a Bob-authored fractured
stone mesh with palette-derived mineral color, normal detail and roughness.
The floor and projectile paths share the mesh and material.

The local geometry checks and repeatable Bob export passed. The original
English and Japanese media decoded the expected aspect dimensions.
Hardware and Mesa controlled viewport sweeps passed for all 180 objects.
The boulder changed 665 English and 664 Japanese viewport pixels.
An injected construction failure was rejected cleanly under AddressSanitizer.
The fracture geometry is an interpretation. Natural encounters and
projectile appearance still need visual review.

## CSB Modern compass

F31 G533 is the 16 by 7 pixel C10 subtype 0 compass aspect. Modern
uses a Bob-authored brass case, inset dial and raised needle. The floor and
projectile paths share the geometry and palette-derived material.

Geometry checks, repeatable export and original English and Japanese
dimension checks passed. Hardware and Mesa controlled viewport sweeps
passed for all 180 objects, with 287 English and 286 Japanese pixels
changed for the compass. Injected construction failure was rejected
cleanly under AddressSanitizer. Dial markings and depth are interpretations.
Natural encounters and projectile appearance remain open for visual review.

## CSB Modern Firestaff

ReDMCSB C07 THE FIRESTAFF selects F31 G538, a 71 by 9 pixel object
aspect. A Bob-authored shaft, metal setting and mineral core replace the
bitmap in Modern floor and projectile views. The source silhouette guides
the proportions and the palette controls the material colors.

Geometry and repeatable export tests passed. Original English and Japanese
media confirmed the aspect dimensions. Hardware and Mesa controlled sweeps
passed for all 180 objects, with 1,353 and 1,341 changed pixels respectively
for the Firestaff. Injected construction failure was rejected cleanly under
AddressSanitizer. The setting and core are interpretations. Natural encounters
and projectile appearance still need visual review.

## CSB Modern emissive material bands

The Modern HDR scene shader accepts an optional emissive mask over the four
existing material UV bands. The Firestaff core uses a bounded linear
radiance contribution before atmospheric attenuation and bloom. Other actors
and the environment retain zero emission by default. Material changes
participate in the frame history signature.

Original English and Japanese hardware and Mesa probes passed. A controlled
source-actor test changed 1,861 English and 1,842 Japanese pixels with
emission enabled and rejected an invalid mask and a nonfinite strength.
All 180 floor objects remained visible. The core intensity is an artistic
choice. Natural-scene glow and performance at 4K still need review.

## CSB Modern direct readback

The display pass now samples the HDR scene vertically inverted so GL's
bottom-up readback lands in the caller's top-down row order. Pixel-aligned
strides are packed directly into the destination. Other byte strides retain
a lazily allocated staging buffer. Padding and host GL pack state are
preserved.

The original-media hardware and Mesa sweeps passed for English and Japanese.
A focused test compared tight, pixel-padded and byte-padded rows exactly.
The pre-change and post-change controlled 640x400 captures differed in 898
of 256,000 pixels, with a maximum channel difference of 7. The flipped
sampling introduces small numerical differences in Modern.

The probe option `--bench-readback` measures twenty frames after warm-up
for each path and resolution, including synchronous readback. On local
radeonsi, 3840x2160 direct measured 53.889 ms p50 / 55.511 ms p95, and
3840x1080 direct measured 25.669 ms p50 / 33.094 ms p95. The corresponding
staged medians were 56.273 ms and 26.313 ms. This is a short static scene
measurement. Sustained gameplay, physical displays and GPU-only presentation
remain unverified.

## CSB Modern scene resolution scaling

The HDR scene, depth, motion, temporal and bloom targets can render at
0.5 to 1.0 of the output dimensions. The display pass retains the full
output size. The CSB viewport reads `FIRESTAFF_CSB_RENDER_SCALE` on open
and defaults to native resolution for missing or invalid values.

Native scale matched the previous constructor exactly. The scaled output
was stable, temporal rendering completed, and invalid scales were rejected.
English and Japanese hardware and Mesa live-scale checks and all 180
controlled floor objects passed. The live invalid setting reproduced native
output exactly.

In a short local radeonsi static-scene readback benchmark, 3840x2160 direct
p50 measured 53.555 ms at scale 1.0, 28.392 ms at 0.67 and 21.028 ms at 0.5.
At 3840x1080 the corresponding medians were 23.548, 17.443 and 11.507 ms.
These samples include synchronous readback. Sustained gameplay and image
quality on physical 4K and 32:9 displays remain open.

## CSB Modern torch state

F31 G534 is the 61 by 7 pixel C05 subtype 2 torch aspect. ReDMCSB
DEFS.H assigns WEAPON.Lit to bit 15 of the F31 record word. Modern
reads that bit for both floor and projectile objects. The unlit mesh
contains a shaft and wrapping. The lit mesh adds an emissive flame.

The geometry and repeatable Bob export passed. Original English and
Japanese hardware and Mesa sweeps passed all 180 floor objects. Setting
the source bit changed 491 and 495 controlled viewport pixels respectively,
and clearing it restored the frame exactly. Both injected construction
failures were rejected cleanly under AddressSanitizer. Flame shape and
intensity are interpretations. Natural flight and close-up lighting remain
open for visual review.

## CSB Modern local torch lighting

The source lit flag now also enables a world-space Modern point light
at the center of the authored flame bounds. The light follows the same
floor or projectile transform as the torch mesh. It uses bounded
inverse-square attenuation, a smooth 1.5-unit cutoff and the scene's
GGX material response. Its warm spectrum and intensity are artistic
calibration values. The original palette and gameplay lighting are unchanged.

The shared-item and original floor-object tests passed. English and
Japanese original-media GL sweeps passed on radeonsi and Mesa software
rendering. A controlled light test changed over 245,000 scene pixels
outside the actor's unlit footprint; invalid intensity was rejected.
Toggling the original torch flag changed the viewport and restoring the
flag restored the frame exactly. Close-up visual calibration remains open.

The scene packet now carries solid wall segments from the source mesh.
Modern tests each contributing torch ray against nearby wall segments.
The CPU removes duplicate and out-of-range segments before upload.
At this stage doors, cutouts, actors and walls outside the visible scene
did not cast torch shadows. The shadow is a hard point-light visibility test.

The draw-packet test passed. English and Japanese original-media sweeps
passed on hardware and Mesa. A controlled blocking wall changed 16,079
hardware pixels and 16,071 Mesa pixels; removing it restored the image
exactly. Nonfinite wall bounds were rejected. In a short 640x400 test,
hardware lit/unlit p50 was 1.869/1.326 ms and Mesa was 2.545/1.995 ms.
The test includes readback and does not establish 4K performance.

## CSB Modern Oitu shell

F31 G653–G656 identify the Oitu shell and its dominant source indices
9 and 10. Modern retains the shared geometry and active CSB palette.
The shell uses rest-space streaks and a linear tangent normal/roughness
map in place of the generic masonry pattern. The other material bands
retain distinct roughness values. Streak shape and relief are artistic
interpretations of the source.

The shared-creature test checked the normal and roughness ranges.
Original English and Japanese hardware and Mesa sweeps passed for
front, side, back and attack poses and restored the source state. The
controlled test establishes visibility and state restoration. Natural
encounter appearance and close-up shell scale remain open.

## CSB standalone FM Towns wall geometry

The standalone boot viewport now supplies F0107 with the F31 C696
geometry and G0198/G0199 palette mapping when no explicit binding is
provided. Explicit callbacks still take precedence. M11 retains its own
bindings and source interaction context.

The focused original F31E test compared the default frame with an
explicit source-geometry frame and exercised a rejecting override.
It failed with the previous boot implementation. A private Tsugaru
route compared 30 memory-confirmed poses against the standalone renderer.
All 913,920 logical viewport pixels matched, with no nonuniform 2x
capture blocks. This covers one route and lighting state. F31J route
parity and other maps remain unverified.

The broader packed M11 test stopped at GAME/Enter inventory world
loading on this host. The same failure occurred with the previous
boot implementation. The focused wall test does not establish that
the complete startup-to-inventory route works.

## CSB FM Towns startup test handoff

The packed M11 test now waits for SWITCHTW and its source VBlank delay
before clicking Game and Enter with the native left-button mask. The
previous fixed delay could click before the source menu was live.
The English and Japanese packed tests now pass through the original
MINI.DAT party and inventory world. This resolves the test-harness
failure recorded above. It does not establish a complete playthrough.

## CSB Modern masked door shadows

The source F0111 door panels now contribute their moving bounds and
source atlas coordinates to local torch visibility. The shader samples
the original door transparency and destroyed-door mask at the ray
intersection. Opposite faces reverse the horizontal coordinate.
The shadow atlas has a dedicated texture unit so actor textures cannot
replace the source mask during actor draws.

The draw-packet test checked split-face deduplication, clipped UVs and
destroyed panels. Original F31E and F31J GL sweeps passed on hardware
and Mesa. Controlled transparent and opaque source texels reproduced
the clear and solid shadow frames exactly, including actors. The host
texture binding was restored. These first checks used constant UVs.

## CSB Modern soft torch shadows through door openings

ReDMCSB DUNVIEW.C F0111 lines 4301–4336 applies the destroyed mask,
moves the door zones and blits with index 10 transparency. Modern
projects nine points of the flame onto each door for direct lighting
and volumetric scattering. Each sample uses the existing G248 contour
or nearest source coverage on other panels. A zero radius still tests
one ray. Each sample on a split belongs to one leaf.

The F31E and F31J Modern GL probes compared a controlled 640×400 view
with a clear path, a solid blocker and the original G248 and G439
cutouts. Body shadows were disabled for this comparison. With a radius
of 0.04, 1,075 intact and 285 damaged-panel pixels on the default driver
fell between the clear and solid references, more than two red levels
from either endpoint. Software rendering gave 1,079 and 295. The
previous shader produced zero intermediate pixels on the intact panel.
The original constant transparent and opaque checks stayed exact.

The F31 wide door GL test compared two adjoining halves with one
continuous G248 panel. Both drivers and editions gave 4,556 samples
with contributions from both halves and zero seams. Including the
join in both halves had double-counted 176 samples on the centerline.
The existing nine moving crops retained their point-source contour
across 608,256 samples. The shadow placements were controlled and
do not establish parity during a natural encounter.

In the same 640×400 fixture, one torch behind G248 with volumetric
scattering enabled took 4.50 ms before and 5.48 ms after on the
default driver. Software rendering measured 4.94 and 4.80 ms. These
are medians of three short 20-frame runs including readback after
three warm-ups. Individual timings varied and the cost of multiple
nearby torches at high resolutions remains unmeasured.

## CSB Japanese Tsugaru route

The F31J route used the Japanese SWITCHTW game selection and the
Japanese viewport origin. Thirty source-memory-confirmed poses
matched all 913,920 logical pixels, with no nonuniform 2× blocks.
The result extends the English route comparison to the same map in
Japanese. Later maps, different lighting and active encounters remain open.

## CSB Modern solid door sections

ReDMCSB DUNVIEW.C F0111:4307-4336 supplies the moving panel zones
and source masks. Modern now gives each zone two separated faces
and four edge faces. The 0.04-cell thickness is a visual design
choice. Only the front source mask casts a torch shadow. The edge
faces retain the panel's source material and boundary UVs.

The scene-mesh test now runs in CTest and checks thickness, winding,
split zones and source-face counts. The draw-packet test checks that
the back and edges do not duplicate the masked shadow. F31E and F31J
original-media GL sweeps passed on hardware and Mesa, including
door, entrance, palette and viewport restoration checks. An isolated
source panel rotated 60 degrees showed 507–508 changed pixels when its
Modern edges were enabled on the two drivers. These tests
do not establish the appearance of damaged edges at close range.

## CSB Modern adaptive scene resolution

Large Modern viewports measure completed scene draws, including GPU
readback, in 30-frame windows. The scene targets move among 100%, 85%,
70% and 55% resolution with a 120-frame cooldown. The output page,
HUD and input coordinates retain their dimensions. An explicit
FIRESTAFF_CSB_RENDER_SCALE overrides adaptation. Set
FIRESTAFF_CSB_DYNAMIC_SCALE=0 to disable it.

The controller test covers hysteresis, cooldown, transient stalls and
allocation failure. F31E/J hardware and Mesa GL probes verified
reduced-resolution output, exact native restoration and temporal
history reset after resizing. A three-frame 2464x1496 aperture sample
on this host measured 18.05/13.23 ms at 100%/70% on radeonsi and
18.62/13.77 ms on llvmpipe. These include synchronous readback and
exclude HUD composition and desktop presentation. They are short
samples, not sustained physical-display measurements.

## CSB Modern torch penumbrae

The source wall topology now casts an approximate finite-flame
penumbra at solid wall ends and heights. The projected radius widens
at grazing angles and is bounded. Adjacent partial occlusions add
to avoid light leaks at joined wall segments.

The F31E/J hardware and Mesa probes compared hard and soft shadows
on a controlled wall endpoint. They found 537–541 changed pixels.
A fully covered wall matched the hard-shadow result exactly, and
transparent and opaque source door masks retained their prior results.
The radius setter rejects invalid values.

## CSB Modern mixed D3 teleporter fields

The F31 compositor now draws outer D3 teleporter masks before inner
D3 masks, following ReDMCSB DUNVIEW.C F0128:8478-8499. Inner
fluxcages can also follow outer teleporter fields. The compositor accepts
empty foreground corridors and rejects intervening objects or geometry.
Outer fluxcages in mixed fields remain guarded.

The focused GL probe uses original F31E/J graphics with a controlled
dungeon fixture. It checks the composed pixels for both outer and all
three inner masks, and an outer teleporter with an inner fluxcage.
It verifies rejection of a nearer wall. The probe
passed on the native driver and Mesa; the previous renderer failed
the new case. This does not establish matched original-frame parity or
exact source RNG cadence.
## CSB F31J inscription wrapping

F0646 now consumes a leading space as a zero-width line and continues
with the following inscription lines. The focused test uses the original
F31J M653 font and a synthetic narrow plaque. Both new checks fail on
the previous raster. A matching shipped plaque and emulator framebuffer
comparison remain unverified. See [the evidence](docs/csb/f31j-inscription-wrap.md).

## CSB FM Towns switch-menu capture

The optional source-renderer comparison matched all 64,000 logical pixels
of the Japanese Tsugaru menu with the third button drawn. The original
SWITCHTW test passed 402/402 assertions. Comparing the unselected page
against the same capture produced 1,038 mismatches. The capture stays
local. See [the comparison procedure](docs/csb/TSUGARU_SWITCH_CAPTURE.md).
Other menu states and timing remain unverified.

## CSB F31 resume message placement

Corrected the one-choice and two-choice message zones using C696.
The Japanese one-choice resume capture matches all 121,856 physical
viewport pixels with the original graphics and font ROM. The previous
renderer placed the message 17 native pixels too high. Focused original
English and Japanese checks pass. See
[F31 resume capture evidence](docs/csb/F31_RESUME_DIALOG_CAPTURE.md).

## CSB Modern paired outer D3 fluxcages

The V2.2 compositor draws the two outer D3 fluxcages in F0676/F0677
order. It retains the fallback for mixed teleporter fields and intervening
geometry. A controlled original-dungeon probe compares both source masks
and rejects a nearer wall. F31E/J passed on native GL and F31E passed on
Mesa. The previous renderer rejected the paired case. Natural encounter
captures and exact original RNG timing remain open.

## CSB Modern mixed outer and inner D3 fluxcages

The guarded compositor now draws outer F0676/F0677 fluxcages before
inner F0116/F0117/F0118 fluxcages. A five-cage fixture in original F31
dungeon data matched the source masks on native F31E/J GL and Mesa F31E.
The previous renderer rejected the mixed fixture. A nearer wall still
forces fallback. Natural captures, interleaved objects and exact RNG
cadence remain unverified.

## CSB F31 resume retry

A failed Japanese resume retry now displays the missing-save notice again.
A focused phase test and original English/Japanese text checks passed.
The private Tsugaru notice, prompt and retry captures matched the
source-rendered viewport at 121,856 physical pixels each. The complete
live handoff remains unverified because the local prebuilt handoff
libraries were incompatible.

## CSB Modern mixed outer D3 fields

The compositor now draws an outer fluxcage before the teleporter on
the same square, following F0115 and F0113 inside F0676/F0677.
Controlled original-dungeon F31E/J GL probes and F31E Mesa matched the
source masks. The previous renderer rejected the mixed fixture.
A nearer wall and unsupported interleaving still trigger fallback.
The exact source RNG cadence and natural captures remain open.

## CSB Modern outer flux and inner teleporter fields

The compositor now supports outer D3 fluxcages followed by inner D3
teleporters in F0676/F0677 and F0116–F0118 order. Controlled original
F31E/J GL and F31E Mesa probes matched the source masks and rejected an
intervening wall. The previous renderer rejected the fixture. Combined
outer teleporter and inner fields, interleaved objects and exact source
RNG cadence remain open.

## CSB F31J utility save-disk prompt

The Japanese utility now shows the source G disk-needed OK/Cancel prompt
when the host save slot is absent. The original UTILJ/font raster test
passed and rejects a modified source span. The Tsugaru capture matched
255,992 of 256,000 RGB pixels, with the remaining eight belonging to the
cursor at the crop edge. Physical floppy insertion remains unmodeled.
See [the capture evidence](docs/csb/F31_JAPANESE_DISK_PROMPT.md).

## CSB F31J utility disk prompt retry

Retry now returns to the disk prompt, and the Cancel label is centered
using its bounded source text length. Tsugaru confirmed the OK, Retry
and Cancel transitions. Both original-media raster checks passed.
The missing-file capture matches 255,992/256,000 RGB pixels, with only
the cursor differing. The integrated M11 handoff test sources compiled,
but the complete handoff test was not run against a clean build.

## CSB Modern outer teleporter behind a D1C wall

For wall set zero with no random wall ornaments, one outer D3 teleporter
can now be masked by the nearer undecorated D1C wall. The compositor
uses original graphic 97 and C712 placement, preserving the GL wall
under opaque source pixels. Controlled F31E/J native GL and F31E Mesa
probes verified hidden and visible pixels on both outer sides. Another
wall or random ornaments still force fallback. This tests the source mask
against the GL wall baseline, not original wall RGB parity. Other wall
sets and fluxcages remain open.

## CSB Modern outer fluxcage behind a D1C wall

The same bounded wall mask now handles one outer D3 fluxcage. F31E/J
native GL and F31E Mesa probes passed for the source mask over the GL
wall baseline. Other wall sets and mixed fields remain guarded.

## CSB F31J disk-choice acknowledgement

The utility now holds the inverted OK/Cancel selection for five VBlanks
before continuing. Both highlighted Tsugaru captures matched all
256,000 RGB surface pixels, and the original-media raster tests passed.
The focused M11 sources compiled. An isolated C harness exercised the
actual pointer, clock and idle-continuation blocks with stubbed file
existence and redraw, including the 83+1 ms boundary and input while
waiting. The full integrated handoff test was not run against a clean build.

## CSB Modern disjoint D2C wall and outer D3 fields

An undecorated wall-set-zero D2C wall occupies x=59..164 in the source
raster. The outer D3 field masks occupy x=0..35 or x=188..223, so the
source footprints are disjoint. The bounded compositor accepts this
single wall with one outer teleporter or fluxcage. F31E/J native GL and
F31E Mesa probes pass, including rejection of a second wall and random
ornaments. The previous renderer rejected the fixture. Other geometries
and mixed fields remain guarded.

The same bounded path also accepts D1C and D2C walls together. The
D1C mask remains active while D2C is disjoint. Both outer sides and both
field types passed original-media F31E/J and Mesa GL probes.

## CSB F31J missing-file acknowledgement

RETRY and CANCEL now hold their inverted selection for five VBlanks.
The RETRY highlight matched all 256,000 Tsugaru surface pixels.
CANCEL is source-derived and passed the original-media raster check.
Isolated timing checks covered input suppression and continuations.
The full integrated handoff test remains unrun.

## CSB Modern animated armour plate material

The authored animated-armour mesh now supplies a linear normal/roughness
atlas to the existing PBR actor path. It follows the four box-projected
face-color tiles and the albedo's brushed scratch coordinates. ReDMCSB
DUNVIEW.C G0219:1645 identifies the source creature and its F31 aspects.
The original images have no physical channels, so the plate finish is an
estimated Modern material. The existing uniform metallic value is retained.

The focused Bob test checks deterministic output, unit normals, roughness
bounds and variation. The original-media GL test decodes all four armour
aspects and uses each edition's original palette to build the authored
volume. On an offscreen GL context, both F31E and F31J changed 1,158 pixels
when the supplied detail map replaced the generic actor detail. The test
renders a controlled scene, not a live dungeon capture. The viewport source
also compiles independently.

ReDMCSB identifies Fountain as wall ornament 35 (DUNVIEW.C G0193:840,
DUNGEON.C F0601:1350). Water Elemental is a creature (DUNVIEW.C G0219:1647),
not a planar terrain surface. The current CSB scene has no independent water
plane to reflect. A planar reflection pass needs an actual supported surface
and camera/clip-plane ownership before it can be verified.

## CSB Modern ultrawide output bounds

The Modern GL session and renderer now admit up to 8192 pixels in width
within the previous 4096-square pixel budget. The renderer checks the
current context's maximum texture dimension before allocation. Original
mode and the source framing remain unchanged.

The extent unit test covers 4K, 7680x2160 and invalid sizes. The optional
`--check-wide-extent` original-media GL probe rendered the F31E source
scene into a 7680x2160 output at 0.5 scene scale and checked bounded
readback and nonuniform pixels. This does not establish sustained frame
times, 1.0-scale performance, or physical 32:9 display behavior.

## CSB Modern light scattering and cinematic focus

The Modern dungeon renderer integrates a bounded six-sample scattering
estimate through each nearby torch volume, using the existing wall and
door visibility tests. Distance attenuation now reduces contrast and
chroma toward a cool haze. The display pass supports depth-aware blur
around the nearest projected upper-body creature depth. The focus is a
geometry approximation, with no explicit eye marker. With no projected
subject, blur is disabled. Original mode and the separately composed HUD
are unchanged.

The F31E and F31J original-media GL probes passed on the desktop GPU.
F31E also passed with Mesa software rendering. The probes check the
scattering toggle, increased scattering with an unobstructed light path,
and depth-of-field output with exact disabled and no-subject comparisons.
The desktop F31E wall-shadow test measured incremental channel sums of
962821 blocked and 965030 clear. These controlled renders do not establish
sunlight through vegetation, exact eye tracking or sustained frame time.

A short accelerated AMD radeonsi source-scene benchmark included
synchronous readback, one warmup and two timed frames per run, with
three runs. Median native 3840x2160 time was 46.43 ms without the effects
and 57.51 ms with haze and depth of field. Native 3840x1080 measured
24.49 ms and 36.56 ms respectively. At 0.7 scene scale the corresponding
32:9 times were 17.60 ms and 30.37 ms. Results varied between runs and
do not establish sustained game performance.

## CSB Modern host depth clear state

The GL scene pass sets its far-depth clear value and restores the host value, including on actor-upload failure. F31E/J original-media GL tests compare normal draws with a host clear depth of zero and verify restoration. The baseline failed F31E and both editions passed after the fix. Other host states remain outside this check.

## CSB Modern wall shadow uniform block

Wall segments, heights and masks now use a 3,648-byte std140 uniform
block. This removes the large wall arrays from the fragment shader's
default uniform component budget. The renderer restores both the indexed
binding and generic uniform-buffer binding after drawing.

F31E/J offscreen GL tests verify a hostile indexed range and distinct
generic buffer remain bound, and that a wall changes torch illumination.
The controlled F31E wall image matched the previous uniform-array
implementation byte for byte. Minimum-spec hardware has not been tested.

### Optional Modern planar reflections

The GL renderer now exposes `csb_v22_gl_renderer_set_planar_reflection`.
A positive strength enables a mirrored scene pass for one horizontal plane.
Existing upward-facing surfaces at that height receive a Fresnel-weighted
reflection. Zero strength disables the pass. The reflected pass clips geometry
at or below the plane, including the reflecting surface itself. No water
geometry or gameplay changes are introduced.

The pass uses a half-output-resolution HDR color and depth target allocated
on first enable. It redraws scene geometry and actors while enabled and
retains the target until renderer destruction. The default reflection is flat
and screen-aligned. The optional `csb_v22_gl_renderer_set_planar_ripples`
accepts a screen-space amplitude from 0 to 0.01 and caller-supplied phase in
radians. World-space waves distort the reflection lookup, fading at screen
edges. Ripple pixels reject temporal history because the reflection can move
independently of the surface. Multiple planes, roughness filtering and
off-screen geometry are not supported. Dynamic scene scaling does not resize
the half-output target.

The original FM Towns English and Japanese GL probes passed on AMD and Mesa
software rendering. The probe uses source-scene floor and wall quads to
compare reflection off and on, checks restoration of the original output and
host texture binding, and rejects invalid settings. It also checks zero
amplitude against the flat result, changed and repeated phases, and disabled
reflection with ripples configured. The test establishes visible reflected geometry on a controlled floor, without establishing water
presentation in live CSB.

## CSB Modern flying blade winding

The flight coordinate transform reverses handedness. Flying swords,
axes, daggers and throwing stars now reverse triangle winding after
the transform, preserving outward normals under backface culling.

The focused winding test failed on the previous sword transform and
passed for all four directions and blade types after the fix. The
original F31E/J GL probes also passed their directional weapon and turn
checks. This verifies geometry orientation and visibility in the
controlled scenes, with no emulator image comparison of flight.

## CSB Modern host sampler isolation

The scene and display passes temporarily unbind host sampler objects on
texture units 0–9, preserving the texture-owned filter and wrap settings.
The saved sampler bindings are restored with the other host bindings,
including on actor-upload failure.

The F31E/J original-media offscreen GL test binds hostile nearest-filter
samplers on all ten units. The previous renderer failed the F31E image
comparison. Both editions passed after the change, with all bindings
restored. This test does not exercise every possible host GL state.

## CSB Modern depth-of-field bounds collection

The renderer collects each marked creature's vertical bounds during the
existing vertex validation pass. Focus selection reuses those bounds and
projects the same upper-body vertices as before, avoiding one complete
vertex traversal per focus subject. No public API or focus rule changes.

The original FM Towns English and Japanese GL probes passed on AMD and
Mesa. Captured depth-of-field frames matched the preceding renderer
byte-for-byte on each driver. This verifies the tested scenes, and does
not measure a sustained gameplay speedup.

## CSB Modern shader library assessment

The [LYGIA assessment](docs/csb/LYGIA_SHADER_ASSESSMENT.md) records the
license constraints and a private GLSL 330 compilation smoke check.
The independent CSB shader remains unchanged.

## CSB Modern authoring tools

The optional [meshoptimizer](tools/csb_models/README-meshoptimizer.md)
import step uses a pinned, CSB-local authoring dependency. The test
preserves the oriented Golem triangles and reduces simulated 16-entry
FIFO misses per triangle from 1.521 to 0.651. The subprocess interface
also checks valid and invalid input. The shipped mesh is unchanged.
The Modern Golem now has an indexed draw path, but the offline FIFO
measurement does not establish a GPU speedup. A full Blender import of
the Tripo GLB was not run.

The [Infinigen study](docs/csb/modern-infinigen.md) documents a possible
offline workflow and its unverified environment requirements. The
[LYGIA assessment](docs/csb/LYGIA_SHADER_ASSESSMENT.md) records GLSL 330
compilation checks and licensing constraints. No restricted shader code
or Infinigen runtime dependency was added.

The [CSB Modern skill](.agents/skills/csb-modern-rendering/SKILL.md) was
created using the local Codex skill-creator guidance and passed its
structural validator. The upstream [skills catalog](https://github.com/openai/skills)
is marked deprecated and points to the [Codex plugin catalog](https://github.com/openai/plugins).
The catalog's
[Game Studio 3D asset pipeline](https://github.com/openai/plugins/blob/e9ae26d8afef9899c8e7cf6b3d50b1755d337cf3/plugins/game-studio/skills/web-3d-asset-pipeline/SKILL.md)
was reviewed at the linked revision. Its guidance on pivots, orientation,
material reuse and size budgets informed the project skill. CSB uses bounded
C mesh tables and native OpenGL, so the browser runtime workflow was not
adopted. No plugin installation or runtime dependency was added.

## CSB Modern amulet chain normals

The elliptical chain links now use surface normals perpendicular to both
parametric tangents. The focused test covers 4,608 chain vertices and
failed on the previous circular-torus approximation. Original-media
floor-object checks passed for the amulet subtypes. This establishes
normal orientation and source aspect selection, with no original 3D
reference or dedicated visual comparison of the amulet.

## CSB Modern registered original-media GL checks

The Linux OpenGL test build now registers the full Modern and focused
planar probes for F31E and F31J. Missing media or an unavailable GL
context returns skip 77. Four tests passed on the desktop GPU and Mesa
software rendering. An explicit missing-file invocation returned 77.
These tests use controlled scenes and do not establish live parity.

## CSB Modern indexed Tripo Golem submission

The Modern Golem uses a source-vertex and projected-UV-tile index map.
Normals and UV seams remain distinct. The renderer verifies every expanded
corner against its representative before using indexed submission and falls
back to the expanded draw if the map or allocation is invalid. Other actors
keep their existing path.

The Golem submits 7,666 unique vertices and 23,997 indices instead of
23,997 expanded vertices. This reduces vertex upload size, while actual
vertex shader invocations depend on GPU cache behavior. Optional offline
meshoptimizer ordering can improve the index order further. No sustained
frame-rate improvement has been established.

All eight Golem poses passed exact attribute comparisons. Original FM Towns
English and Japanese GL captures matched the preceding renderer byte-for-byte
on AMD and Mesa. The focused `--check-golem-index` probe also compared
expanded and indexed draws and verified invalid-map fallback on both drivers.

## CSB Modern indexed Golem timing

A fixed F31E source scene with one neutral Golem was measured on the
Ryzen 9 9950X3D integrated radeonsi driver. Four executions alternated
expanded and indexed draws after warmup. Timing included CPU validation,
upload, rendering and blocking RGBA readback. At 640×400 the median ranged
from 1.632–1.686 ms expanded and 1.691–1.752 ms indexed. At 3840×2160
with scene scale 0.7 the ranges were 31.397–37.997 ms and
31.234–39.249 ms respectively. The 4K results were noisy and showed no
reliable gain. The per-corner CPU validation and compaction alone took
0.039–0.048 ms per warm frame in a separate microbenchmark.

Indexed geometry uploads total 293,306 bytes versus 767,904 bytes for
expanded geometry, a 61.8% reduction including indices. This measurement
does not isolate GPU time or establish a sustained frame-rate improvement.
Expanded submission is therefore the default. Set
`CSB_MODERN_INDEXED_GOLEM=1` before viewport creation to opt into indexed
submission for further measurement. The original-media viewport probe
compares default, enabled and invalid-setting output. The direct renderer
probe separately exercises indexed submission and invalid-map fallback.

## CSB Modern creature coverage audit

The Modern viewport has volumetric dispatch for all 27 creature types
defined by ReDMCSB DUNVIEW.C G0219:1627–1653. Twenty use the
shared actor adapter, Stone Golem and Skeleton use Tripo geometry,
and Ruster, Mummy, Animated Armour, Zytaz and Lord Order use Bob
geometry. The legacy fallback is not the selected path for these types.

This is a dispatch and source audit. It does not establish visual parity
for all natural encounters. Lord Order has no natural dungeon encounter
in the inspected source, and some aspects are absent in the original.
The Ruster and Lord Order shapes remain interpretations
of the available source references.


## CSB Modern Rockpile attack material

The naturally reached F31J encounter in
[the capture notes](docs/csb/TSUGARU_CAPTURE.md) exposed red attack arcs
in G606. The Modern shared mesh previously used the same material for
front and attack. Attack instances now use a separate cached texture with
white eye and red spark slots drawn from the active F31 palette. The
spark slot has a modest emissive contribution. Front instances and the
stone and wood slots retain their previous material.

The shared-creature unit test checks swatches, unchanged slots and
capacity rejection. F31E/J original-media GL tests decode G606 and
compare identical attack geometry with the two materials. Both passed
on the desktop GPU and Mesa software GL. The slot mapping and emission
are Modern interpretations. The live attack captures remain unsynchronized
and no post-change full-application visual comparison was performed.

Rockpile now supplies separate normal and roughness data for stone, bark,
eye and spark slots. The slot identities follow the authored Rockpile
styles in tools/import_dm1_tripo_glb.py. Periodic procedural stone and
bark detail is generated once per viewport. Unit checks cover UV seams,
roughness ranges and material slots. The F31E/J GL probe compares the
same attack geometry with and without the supplied detail. The surface
patterns are authored approximations and need live visual review.

## CSB Modern shared OpenGL presentation experiment

An opt-in Linux path shares the Modern viewport texture with an already
selected SDL OpenGL renderer. Set `FIRESTAFF_CSB_SHARED_GL=1` to enable it.
SDL renderer selection is unchanged. The path requires nearest filtering,
unit brightness and a desktop GL 3.3 context.
Use SDL's `SDL_RENDER_DRIVER=opengl` hint only if selecting that backend
for the whole application is acceptable. Original mode and unsupported
frames keep the existing CPU presentation path.

The source HUD is uploaded at native resolution and composed with the
viewport into a persistent SDL target at the CPU bridge resolution.
The complete page is then scaled once, preserving nearest sampling at
fractional display sizes. Source teleporter and
fluxcage post overlays fall back to the CPU path. Adaptive scene scaling
also retains the CPU path because its current timing includes synchronous
readback. To test shared presentation at larger sizes, set
`FIRESTAFF_CSB_DYNAMIC_SCALE=0` or select a fixed
`FIRESTAFF_CSB_RENDER_SCALE`. CPU capture is resolved on demand and before
closing the shared session. Shared GL fences order producer and SDL consumer work.

Focused F31E/J tests compare the real source viewport and SDL texture against
the CPU readback, verify host context/bindings and force an original D0C
teleporter to check fallback. The M11 compositor test checks letterboxing,
lazy capture, CPU fallback, and software/brightness/filter guards. Additional
synthetic pixel comparisons cover 1080p, 4K, 32:9 and overlay ordering.
The retry test covers mode changes and capture before close. A target
restore failure is retried once. The CPU fallback also checks for a stranded
shared target before presenting. Fault-injection tests cover transient and
persistent restore failures. These checks do not establish sustained
performance or live gameplay parity on other drivers.

A focused benchmark of the persistent target used an accelerated
Ryzen 9 9950X3D radeonsi Mesa 26.2.4 context, a hidden SDL OpenGL window,
vsync off and glFinish after presentation. Three alternating runs used two
warmup and five timed frames each. With fixed scale, TAA and motion blur,
F31E at 1920×1080 measured 15.19–17.46 ms for CPU presentation and
7.75–8.57 ms shared. At 3840×2160 the ranges were 65.18–92.94 ms and
30.82–36.33 ms. F31J measured 16.50–18.00 ms versus 7.89–8.40 ms at
1080p and 64.54–74.22 ms versus 32.32–37.79 ms at 4K. The CPU path
included readback, page expansion and upload. The shared path included
target composition and SDL scaling. These short offscreen measurements
do not establish live frame pacing or performance on discrete GPUs.

An isolated GL_TIME_ELAPSED prototype used four producer-context
queries, polling availability without waiting. In a 90-frame F31
burst it collected about 20–21 samples and skipped 65–66 when the
ring was full. Forced synchronization collected 89 samples. The
queries measure the producer timeline and exclude SDL composition.
The prototype was not integrated into the adaptive policy.


## CSB Modern uncovered dungeon pixels

The natural F31J route exposed blue strips in the native scene where the
original capture was black. ReDMCSB DUNVIEW.C F0098:2992 clears the
viewport before drawing. CSB Modern now clears uncovered pixels to black.
The general GL renderer retains its previous default for other callers.

F31E/J GL tests check the clear color, invalid input rejection and
restoration. The full viewport comparison uses the same clear color.
This changes uncovered pixels and does not establish that all distant
geometry is present. A matched live capture remains open.


## CSB F0221 fluxcage square exclusion

ReDMCSB PROJEXPL.C F0221:891–895 rejects wall and stair squares before
walking their thing lists. The runtime now applies that exclusion when
checking a square for a fluxcage. A cage retained on a changed square
can no longer contribute to the F0224 Chaos danger count.

The tick regression and F31E/J original-dungeon tests passed. The
original-media test creates cages beside a source group, then changes
one square to wall, corridor or stairs in memory. The corridor remains
a positive control. The prior implementation failed the wall case.
No naturally triggered Chaos encounter was captured.


## CSB F31 action-hand backdrop

The F31 action icon conversion now maps decoded index 12 to cyan.
The original C048 atlas contains index 12 in 30 of 32 tiles, while
index 11 occurs only as sparse detail in three tiles. The two editions
have matching tile histograms. A natural F31J Tsugaru capture of C201
matched the new mapping on all 1,024 compared 2× raster pixels.
The old mapping differed on 736 pixels.

The graphics test passed 495 checks with both original editions and
decoded 673 images per edition. The M11 handoff expectation was updated
to the same source mapping. A rebuilt native application capture remains
unverified. The Amiga action compositor keeps its separate mapping.

## CSB F0225 closed teleporter destinations

PROJEXPL.C F0223 admits teleporter squares and MOVESENS.C F0267
475–477 stops the teleport chain when the open bit is clear. F0225
now admits a closed teleporter square with no things or an isolated
C01 teleporter, provided the moving group has no source projectile.
Open creature-scoped teleporters and mixed lists remain guarded.

The tick regression covers an isolated C01. The original F31E/J dungeon
checks move an original C04 to a corridor whose destination square
is changed to a closed teleporter in memory. Both editions pass, and
the previous implementation rejects the move. The original-media
case has an empty destination list and does not establish a natural
closed-teleporter encounter.

## CSB Modern wide-cell candidates

A standalone enumerator now derives bounded map coordinates for the
90-degree vertical Modern projection through depth four. It uses
F0151 square reads for map boundaries and leaves the original
19-square renderer unchanged. At 16:9 it returns 49 conservative
candidates and at 32:9 it returns 93.

The focused test covers four directions, ordering, invalid inputs and
unchanged output on failure. F31E/J original-dungeon tests each checked
13,578 square bytes and coordinates, including 12,896 boundary cases
and 107 directional wall cases. Candidates include occluded cells.
Visibility, Thing admission, rendering and HUD composition remain open.

## CSB F0225 inert open teleporters

MOVESENS.C F0267:475–486 also stops when an open C01 excludes
creatures. The isolated destination now admits scopes 0 and 2.
Creature-scoped variants and mixed lists retain the existing guard.

The tick regression covers all four scopes and rejects mutation for
the guarded cases. The previous implementation failed the two inert
open cases. Original F31E/J closed-square checks still pass. The loaded
original corpus contained no C01 records, so open-scope coverage is
controlled rather than a naturally captured encounter.

## CSB Modern shared normal filtering

The shared PBR shader now retains the sampled tangent normal length
and adds bounded variance to GGX alpha squared. Source and actor
materials retain their existing roughness. The production GLSL passed
a one-pixel OpenGL arithmetic test for unit and shortened normals.
F31E/J viewport probes passed with the bundled PBR maps and original
media. Interactive highlight stability has not been measured.

## CSB Modern pit rims

The solid horizontal rim now samples a continuous floor tile.
Previously each strip repeated F31 graphic 55, which already contains
the complete projected pit. The vertical shaft keeps its wall
material. Original presentation remains unchanged.

Mesh and draw-packet tests verify the rim UVs and material selection.
Original F31E/J atlas inspection identified the floor and wall source
regions, and both viewport probes passed. A matched live pit capture
remains open.

## CSB self-target teleporter rotation

MOVESENS.C F0267:486–540 applies F0262 rotation before stopping
on a self-target. The group now retains its square link and rotates
its packed cells and facing once before the chain stops.

The tick test exercises a two-teleporter chain ending on itself and
checks the link, facing, cells and requeued C37. The previous code
failed the rotation check. F31E/J closed-square regressions pass.
A naturally occurring self-target encounter remains unverified.

## CSB Modern wide geometry foundation

The standalone wide mesh now shares the existing cell geometry rules.
It emits bounded wall, floor, ceiling, pit, stair and door geometry
from wide candidates. Door metadata comes from source callbacks.
Transparent teleporter fields and Things are excluded.

The existing mesh, draw-packet and F31E/J viewport tests pass.
Each original wide-mesh test compares 360 central quads across five
poses and checks 1,329 additional quads, including six door quads.
The tests establish geometry generation only. Visibility, Thing
admission, renderer capacity and HUD integration remain open.

## CSB Modern stair tread UVs

Horizontal stair treads now sample continuous floor coordinates across
the tile. Riser materials retain their previous mapping. The mesh
test covers all four directions and stair bit combinations and fails
on the previous repeated-tile mapping. Both original F31 atlas checks
confirmed the floor source region. Wide-mesh and viewport tests pass.
Original F31 stairs use projected artwork, so a matched live 3D stair
review remains open.

## CSB Modern conservative wide visibility

A standalone visibility proof identifies cell-bounded opaque geometry
strictly behind one full-height wall. Closed fake walls follow F0172.
Grazing intervals, doors, stairs, pits, fields and unknown types are
retained. The flags do not apply to Things or shadow casters.

Unit tests cover the retained cases and invalid input. Each original
F31E/J test checks 336 poses and independently verifies four corner rays
for each of 17,629 wall proofs. This does not establish full visibility
or integrate culling into the renderer.

## CSB teleport destinations behind closed doors

MOVESENS.C F0267:825–840 checks party and group occupancy after
teleportation. The bounded runtime now admits an isolated C00 closed
door at the destination, while retaining mixed-list and occupancy guards.

A controlled two-teleporter tick test checks the group link and requeued
C37 at the door. The previous code failed both assertions. F31E/J
closed-square regression tests pass. A natural closed-door teleport
capture remains open.

## CSB Modern stair riser UVs

Each riser now samples its quarter-height portion of a wall tile,
with vertical coordinates following the atlas row orientation.
The mesh test covers four directions and four stair states and
fails on the previous full-height mapping. Original F31E/J atlas
checks covered 64 risers per edition. Wide-mesh and viewport
regressions pass. A matched live stair capture remains open.

## CSB Modern wide draw packets

The standalone wide packet translates geometry through the existing
atlas and masked-shadow builder in bounded batches. It retains shadow
segments across batches and deduplicates matching masked panels.
The existing GL renderer still accepts the source-framed packet only.

The local test checks a 93-cell wall scene, equivalence with the
first source-sized batch, cross-batch door deduplication and failure
atomicity. Original F31E/J graphics tests build the real atlas and verify
that floor and downward-facing ceiling quads select distinct regions.
The diagnostic palette is used only for the coordinate check.

## CSB Modern split-door rear UVs

The opposing faces of each split door panel now use the corresponding
mirrored half-image interval. Front faces retain their previous mapping.
The mesh regression covers both orientations and three open states.
F31E/J atlas checks covered 96 face intervals per edition against the
source door image. This is a Modern two-sided interpretation of the
source zones and still needs a matched live door review.

## CSB Modern pit shaft scale

The geometric shaft now samples the central 60 percent of the wall
texture across its inset width. The mesh regression and original F31E/J
atlas checks pass. The original pit image is projected artwork and does
not specify shaft UVs. This crop is a Modern scale interpretation.

## CSB Modern packed wall uniform block

A standalone std140 packer stores up to 372 wall segments and 186
masked-panel UVs in 14,880 bytes, below the GL 3.3 minimum block limit.
Each segment stores its height bounds and optional mask index.
Invalid input and mask overflow leave the output unchanged.

The unit test covers capacity and validation. Each original F31E/J
test packed 517 wall entries across poses and checked exact masked UV
preservation. The active renderer still uses its source-framed layout.

## CSB Lord Chaos adjacent move retry

TIMELINE.C F0252:1537–1565 gives Lord Chaos a one-in-four chance
to try a cardinal neighbor when the requested destination is occupied.
The bounded runtime uses the seeded source random sequence and retains
the original event coordinates when the retry is scheduled. Unsupported
terrain retains the existing retry behavior.

The tick suite covers successful and rejected controlled attempts.
F31E/J closed-square smoke checks pass, with no natural Chaos encounter
verified by these tests.

## CSB Modern destroyed-door cutouts

Destroyed-door rear faces now mirror U so the source mask holes align
through the panel. Intact doors and front faces retain their mapping.
The F31E/J source masks each contain 684 pixels differing from their
horizontal mirror. Mesh tests pass across eight orientations.
This is a Modern two-sided interpretation of the original mask.

## CSB Modern visible wide packets

A standalone packet builder now removes camera-occluded opaque
cell geometry using the conservative wall proof. It retains all
shadow segments from the full mesh and leaves special geometry intact.
Things and effects remain outside this builder.

The synthetic test removed 16 quads. Each original F31E/J test
removed 818 quads across four starting directions and verified
the retained vertex order and unchanged shadow segments. Invalid
input leaves output unchanged. Runtime and GPU integration remain open.

## CSB Modern packed GPU wall block

The active source-framed shader now reads the packed std140 wall block.
The source draw API still admits at most 76 walls. GL checks the reported
block size and the device limit before creating the buffer.

F31E/J reference and low-exposure captures matched the previous shader
byte for byte in the focused comparison. Original armour shadow tests
cover opaque and transparent door masks, including reversed UVs.
Shared output, planar reflection and indexed-golem viewport probes pass.
Wide draw submission remains unimplemented.

## CSB poison timer ownership

CHAMPION.C F0323:1970–1986 and F0319:1651–1653 remove poison timers
on antivenin or death. The runtime now also releases restored CSBWin C75
timer handles for the affected champion and restores heap order.

The focused tick test covers restored handles and other champions.
The previous code failed two timer-ownership assertions. F31E/J
closed-square smoke checks pass. The poison fixture is controlled.

## CSB Modern shared creature heading

Shared creature meshes now turn toward the correct side for the
source party-minus-creature direction delta. The previous sine signs
reversed east and west in view space.

The focused geometry test checks transformed vertices for all 19 shared
types. F31E/J source aspect checks used the Giant Scorpion side image
(item 585) and checked 16,332 transformed vertices. The old transform
failed the orientation assertion. Tripo and Bob creature transforms
remain a separate review.

## CSB Modern wide HUD layout foundation

The proposed full-display compositor preserves the F31 C007 source
aperture at (0,31) or (0,33), scales the top and bottom strips by display
height and anchors the source right panel to the right edge. HUD hit
testing uses the same sampling as the RGBA compositor.

The focused test checks both origins at source size and 2:1, padded
strides, untouched world pixels, invalid inputs and 4K/32:9 layout bounds.
This is a standalone foundation. The active presenter and world picking
still use their existing source-framed coordinates.

## CSB Modern wide Things and GPU submission

The standalone wide Thing collector reuses F0161/F0162/F0159 decoding
and retains original view-square IDs for central candidates. Additional
cells use the explicit no-source-view-square marker. Invalid chains,
duplicate cells and capacity overflow reject the result.

The GL renderer accepts wide packets through a separate bounded API,
including the actor submission variant. Existing source-framed calls
retain their original limits. The packed block permits 372 wall segments
and 186 distinct masks, with explicit rejection on overflow.

F31E/J tests sampled 1,330 party positions per edition, matched 32
central candidates byte for byte and found 74 extra candidates. GPU
tests matched the source submission on 498 vertices and rendered a
2,022-vertex panoramic packet with 277 walls. The armour probe also
checks solid, opaque-masked and transparent 77th-wall shadow cases.
The wide path is not yet enabled in the game presenter.

## CSB Modern direct GGX masking

The active surface and torch shaders now use separable Smith GGX
masking, matching the geometry term used by the BRDF lookup integration.
The previous direct-light approximation differed at grazing angles.

A GPU float-framebuffer test compares the production GLSL against the
Smith equation in double precision for eight roughness and angle pairs.
F31E/J wide and armour GL probes also pass. This verifies the masking
term and shader execution, with no measured photographic lighting reference.

## CSB Modern world picking foundation

The standalone picker inverts the supplied camera projection and maps
display pixel centers to clip-bounded world rays. Horizontal-plane
intersections can be translated to cardinal source map cells. Invalid
projections and out-of-bounds inputs are rejected.

The unit test checks 32:9 edges, clipping and invalid inputs. Original
F31E/J dungeon tests each compare 64 projected floor centers over four
directions with source coordinate mapping and square reads. Click
admission and live input routing remain unconnected.

## CSB Modern mipmapped actor normal filtering

Actor detail textures that use mipmaps now preserve the sampled normal
length for roughness filtering. Unmipped actor textures and the source
atlas retain their existing response.

The GPU test generates a mip from opposing tangent normals and checks
the shortened normal and resulting roughness. The F31E/J Modern and
wide GL probes pass. This does not measure motion stability in play.

## CSB Modern wide potion placement

A standalone adapter selects the existing four potion templates and
translates them to wide-cell quarter-square positions. Central placement
retains the source F0115 helper, including its template scaling.

The local test covers all source view IDs, directions and potion subtypes.
F31E/J tests decode original graphics 501, 567, 579 and 566 and inject
potion candidates at original group locations. The initial dungeons
contain no floor potion records, so natural encounters remain unverified.
The adapter is not yet connected to the active presenter.

## CSB Modern perspective depth of field

The display pass reconstructs camera-axis distance from the supplied
perspective projection and uses a bounded thin-lens circle of confusion.
The focus proxy remains the nearest visible creature's upper body.
A smooth onset and subpixel radius quantization stabilize depth gathers.

The GPU equation test covers two near/far ranges and foreground, focused
and distant samples. F31E/J full GL probes pass, including disabled and
no-subject comparisons. Cross-context exact comparison initially exposed
a one-pixel difference before the depth-tap tie handling was added.
Eye anchors and interactive motion review remain open.

## CSB wide creature placement

The standalone creature adapter delegates central F0115 placement and
admission to the existing source helper. Extra cells use live group
quarter-square positions and retain their heading delta and raw aspect.
The adapter translates bounded model vertices without inventing source IDs.

Local tests cover source and extra cells, headings, members and invalid
capacity. F31E/J tests decode original mummy aspects 613–616 and exercise
controlled active groups at central and extra positions. This does not
verify natural off-center encounters or activate wide rendering.

## CSB F0283 rebirth inventory

REVIVE.C F0283:921–925 clears Load and Slots under MEDIA720. Rebirth now
preserves those fields for Atari S20/S21/F20 and clears them for the
Amiga and F31 variants.

The runtime tick test covers seven variants. The former implementation
failed four variant assertions. F31E/J dungeon tests use a real source
Thing as a controlled inventory marker. A natural altar rebirth remains
unverified.

## CSB Modern wide door geometry

The standalone door adapter extracts the panel and edge geometry for a
wide cell using the existing source-state door rules and door callbacks.
It retains the cell identity and rejects invalid input without publishing
partial output.

The local test covers orientations and split states. F31E/J each compare
48 controlled states across eight actual off-center door poses with the
wide mesh and central geometry. Ornaments, buttons and live animation
interpolation remain outside this adapter.

## CSB Modern wide scene preparation

A reusable caller-owned workspace now prepares the source snapshot, wide
cells, door-aware mesh, camera-visible packet and Thing candidates from
the current F31 runtime. It retains all shadow segments. Live groups
are resolved from the runtime owner where possible. Unresolved groups
are counted and remain marked for the caller to handle.

F31E/J tests compare the assembled packet with the individual builders
at 16:9 and 32:9 in four directions. They verify unchanged runtime
state, controlled live-group resolution and rejection of invalid
aspects. The workspace is not connected to the active presenter.

## CSB Modern wide floor-object placement

The standalone floor-object adapter selects the source native graphic
for model dispatch and preserves central position, mirror and pile shifts.
Extra cells use quarter-square positions and the nearest source depth's
pile cycle. The D3 cycle is reused at D4 as a Modern interpretation.

The local test covers object types, subtypes, directions and cells.
F31E/J decode six source graphics and test controlled object candidates
at original group locations. The initial dungeons contain no C05–C10
floor records. Model drawing and natural encounters remain unverified.

## CSB F0330 restored action timer ownership

CHAMPION.C F0330 deletes and recreates the C11 action timer.
Restored champions reference a CSBWin TIMER handle, which can differ
from the materialized EVENT slot. Rescheduling now stages both owners,
updates the successor slot and restores queue order before publication.

The tick regression verifies time, slot ordinal and TIMER ownership.
It passed with 4,120 assertions. The previous code failed three new
assertions. F31E/J dungeon smoke checks passed independently, but an
authentic restored C11 action timer has not been verified.

## CSB Modern wide door decoration anchors

The standalone F31 adapter resolves map-local door ornament ordinals
through the F31 G0196 mapping and original bitmap dimensions. C696/F0635
anchors produce panel-relative ornament rectangles and frame-relative
button rectangles. The F31 mapping differs from the PC34 helper.

Original F31E/J tests cover four natural doors and two buttons each,
plus 72 controlled graphic/state placements. The starting dungeons
contain no natural door ornaments. Geometry clipping, moving-panel
interpolation and renderer submission remain unconnected.

## CSB flight-transform regression checks

The shared-item tests now compare source vertices in the reversed triangle
order used by the reflected blade and throwing-star flight transforms.
The dedicated winding test and shared-item test pass for all four directions.
This checks mesh geometry and normals, with no claim about in-game flight timing.

## CSB projectile impacts on doors

F0217 now applies F0232's immediate destruction only to fully closed
melee-destructible doors when the projectile attack meets the map door
defense. Open Door impacts use the door button flag and enqueue C10 TOGGLE.
The focused runtime suite passed 4,161 checks. Controlled impacts using
original CDATA and CJDATA dungeon records passed in both editions.
The tests do not establish a natural encounter or the separate explosion
door-damage path, which remains open.

## CSB Modern floor and ceiling source tint

F31 F0098/F0674 copy the 224×97 floor and 224×39 ceiling perspective
rasters into the viewport once. Modern now projects their tint in viewport
space while retaining world-space PBR coordinates for surface detail.
The reflected pass keeps its existing mapping. Wide views mirror the source
horizontally beyond the central view and clamp vertically at the horizon.

The original-media GPU sampling tests passed for CDATA and CJDATA at
224×136, 448×272 and 768×216. The production Modern GL smoke tests passed
for both editions. These tests establish raster sampling and shader execution.
A matched natural-scene visual comparison and wide-view artistic review remain
open.

## CSB explosion door damage

F0220 fireball and lightning impacts now use F0232's immediate
magic-destructible, closed-door and defense checks. The explosion attack
roll is independent of the projectile impact. The focused runtime suite
passed 4,180 checks and the controlled original CDATA/CJDATA door tests
passed. A naturally reached magic-door encounter remains unverified.

## CSB Modern structural contact shading

Solid unit-wall edges now supply a compact per-frame contact grid for
indirect lighting on the floor and ceiling. Masked doors, partial panels,
actors, stair treads and the reflected pass are excluded. The 0.16-unit
radius and attenuation are Modern lighting approximations.

The F31E/J GPU tests each checked 48 source views and 40,176 samples
against independent wall-segment distances. Controlled masked and partial
walls were excluded. Production GL tests passed for both editions, including
a controlled wall-uniform smoke check. Natural-scene visual review and
sustained performance measurements remain open.

## CSB Modern source-light specular response

PANEL.C F0337 selects a dungeon palette using the thresholds in DATA.C
G0040. The active RGB6 row already shades the source albedo. Modern now
uses the normalized threshold as an estimate for non-emissive camera
specular and environment reflections only. It leaves diffuse albedo,
local torch lighting and emission unchanged to avoid shading the source
colors twice. This estimate is a Modern interpretation of the palette.

F31E/J GPU checks isolate rows zero and five with identical RGB6 input.
Both changed 253,832 pixels and restored the first frame exactly.
The wide GPU tests also verify the default response and invalid bounds.
Natural-scene comparison across changing torch and magic light remains open.

## CSB F31E new-game entrance viewport

The new `--new-game` probe uses the source-backed boot pose without opening
a save. A Tsugaru F31E entrance capture and matching paused RAM pose
(9, 0, direction 2) compared with zero differences across 30,464 pixels
and zero nonuniform scaled blocks. The focused original-media test also
checks the raster digest and exclusive output creation. The capture and
RAM remain private. This establishes the native entrance viewport only.

## CSB Modern shared-stone luminance

Shared stone now retains source linear luminance after the source hue is
normalized. The gain is `min(1, source_luma / 0.344)`, calibrated against
the unweighted mean of the 16 F31E row-zero palette registers in linear
sRGB. This keeps bright registers at the authored stone brightness and
attenuates darker texels. It is an artistic calibration, not a physical
light measurement. Source-only materials and actor textures are unchanged.

F31E/J GPU tests use original white and dark-row gray wall texels at the
same UV. Both reduced the controlled frame's RGB sum from 71,013,761 to
34,567,578 and restored the source-only frame byte-for-byte. The frame
sum includes background and specular light. The matched F31E entrance
comparison showed a modest row-zero change. Natural torch transitions
and other palettes still need visual review.

## CSB F0220 Harm Non-Material attacking Zytaz slots

ReDMCSB PROJEXPL.C F0220 lines 833–844 applies individual damage rolls to
attacking Zytaz slots on the party map. The runtime now checks each active
slot's attack aspect and uses the F0830 damage calculation. Other groups
and explosion types retain their existing handling.

The focused runtime regression and controlled original F31E/J dungeon
group tests passed. The original-media tests substitute the creature type
and attack aspects in memory. A live Zytaz encounter and complete combat
timing parity remain unverified.

## CSB F31E entrance headings

The new-game viewport regression covers all four headings at map 0,
position (9, 0). The four original exports matched the corresponding
Tsugaru captures across 121,856 logical pixels with no nonuniform 2× blocks.
The test locks the native raster digests and verifies no-overwrite behavior.
It does not establish input timing or Modern rendering parity.

## CSB bounded F31E forward-command viewport

The viewport diagnostic can dispatch up to 32 source MOVE_FORWARD commands
through the runtime queue. It rejects a blocked step, level change or
unexpected direction. It does not simulate M11 input cooldown or advance
the game clock.

The original-media regression compares runtime positions and native raster
digests for steps zero through ten with the corresponding Tsugaru
captures at (9,0) through (9,10). Two further emulator clicks leave the
party at the wall; the diagnostic rejects those blocked routes. The private
captures and RAM dumps remain outside the repository. Timed input, dynamic
encounters and other maps remain open.

## CSB Modern source-calibrated projection

The Modern camera now fits the F31 C696 D1C, D2C and D3C wall rectangles
selected by ReDMCSB DUNVIEW.C. Horizontal and vertical focal scales are
independent to account for the native raster. The virtual projection eye
also drives view-dependent shading and wide visibility. Torch positions
remain attached to the avatar. DOF uses the generalized projection scale.

Original E/J geometry tests cover four headings and three extents. A
single pinhole fits the separately painted source distances within three
horizontal and 3.5 vertical source pixels. World-pick and independent wide
visibility tests cover both editions. GPU DOF and production GL smoke
tests exercise the calibrated matrix. The fit improves floor and ceiling
framing while leaving exact source bitmap geometry and full-scene visual
parity open.

## CSB projectile group-cell ownership

F0217/F0219 now resolve destination cells and damage ordinals through the
effective F0176 group owner. F0218 moving-group checks use the same owner.
This covers active-group cells and the facing of half-square creatures.

The focused runtime suite and controlled original F31E/J group-record
tests passed. The original tests substitute creature state in memory.
A live projectile encounter and its full timing remain unverified.

## CSB Modern stable source detail

F31 live albedo follows the active dungeon palette, while Modern normal
and roughness estimates now use the original G8151 row-zero palette.
Changing light no longer changes the estimated surface gradients.
Profiles without a readable original executable retain the previous
active-palette estimate. A nonzero palette row needs a temporary atlas
during material construction.

Original F31E/J material tests verify unchanged detail for the actual
darkest row and an inverted test palette, while albedo changes and source
transparency stays fixed. The previous builder fails this regression.
These normals remain artistic estimates from source pixels. Natural
lighting transitions still need visual review.

## CSB 32:9 GPU visibility regression

The original F31E/J wide GPU tests now compare the camera-culled packet
against the full geometry packet at four headings across two map poses.
The resulting RGBA frames are byte-identical at 768×216, and the test
requires actual vertex omission. Shadow segments remain in both packets.
An original-textured controlled mummy also changes pixels outside the
native aperture through the shared wide depth pass. This does not verify
live off-center Thing admission, HUD routing or the active presenter.

## CSB F0373 alcove pickup guard

The alcove pickup path now applies the source F0264/F0176 front-group
guard with the party direction as the requested absolute cell. The
subsequent object lookup still uses the alcove's opposite view cell.
A single-cell Screamer blocks pickup and a nonmaterial Wizard Eye permits it
in the controlled runtime regression.

The focused runtime suite and F31E/J dungeon-record tests passed. The
original-media test rearranges records in memory. An interactive alcove
pickup and its timing remain open.

## CSB wide effect and object placement

The standalone wide placement adapter covers C07 scrolls, C09 chests,
C14 projectiles and ordinary C15 explosions. Central cells retain F0115
admission. Extra cells use quarter-square positions and the nearest
source depth's explosion scale. D0C patterns and special explosions are
rejected.

Synthetic and original F31E/J tests passed, including controlled placements
at authentic Thing positions. These tests substitute Thing types in memory.
Projectile aspect selection, wall occlusion and live GPU integration remain open.

## CSB wide pointer routing

The standalone pointer adapter resolves HUD strips to source coordinates
or unprojects world pixels through the supplied projection. It also maps
integer window pixels to drawable pixels for an unletterboxed HiDPI surface.
Invalid and outside hits leave the output unchanged.

The focused geometry test covers both F31 HUD offsets, boundary pixels,
4K and 32:9 layouts, projection round trips and malformed inputs. The
adapter is not yet connected to M11 input or the active wide presenter.

## CSB mixed F31E command routes

The viewport diagnostic can dispatch bounded forward, backward, lateral
and quarter-turn commands through the runtime queue. A command that fails
to make the requested change is rejected. Seven mixed-route poses match
Tsugaru captures after reaching the entrance corridor wall and turning
toward the adjacent corridor.

The check covers source command effects and native viewport output. It
does not reproduce input cooldowns, game ticks or dynamic encounters.

## CSB wide creature GPU submission

An opt-in GPU path submits resolved live creature groups with the same
source-backed actor assets and depth buffer as the wide dungeon geometry.
It accepts plain wall and corridor scenes only and rejects unsupported
content, changed palettes and shared output. It does not activate the
gameplay presenter.

F31E/J GPU tests passed with controlled live group owners and off-aperture
attack changes. The existing wide geometry GPU tests also passed. Separate
original-atlas tests confirmed distinct floor and ceiling regions for all
93 quads of each kind. Horizontal tint GPU tests and the local scene mesh
test passed. These checks do not establish natural live panoramic parity.

## CSB wide SDL composition

The standalone compositor queues a full drawable world texture and three
source HUD strips. It supports lazy capture and validates renderer geometry
and source layout. SDL/OpenGL tests matched the CPU compositor pixel for
pixel at 803x401, 1920x540 and 3840x2160, including capture invalidation
and producer texture ownership. The game loop does not yet use this path.

## CSB wide floor ornaments

The standalone adapter resolves F0108/M558 floor ornament ordinals, F31
bitmap variants, mirroring and C696 origins. Extra lateral cells use the
nearest source slot at the same depth. Local and F31E/J tests passed for
20 central and 21 extra controlled placements per edition. The prison
dungeon has no floor ornament table, so the tests substitute corridor
selectors in memory. Native origin rejection is preserved. Wide projection
and drawing remain unverified.

## CSB wide floor object GPU submission

The bounded panoramic submission now also accepts non-potion floor objects.
It uses wide cell placement and per-cell pile ordinals with the existing
source-backed object models. F31E/J GPU tests placed an original object record
in an extra lateral corridor and compared against the same empty scene.
The E test changed 56 pixels. This is a controlled placement, not a natural
encounter. Potions, other effects and ornament composition remain excluded.

## CSB floor and ceiling source orientation

Modern now follows the F0128 pose parity that selects the flipped M650/M651
floor and ceiling images. Both source tints flip together while the
world-space PBR coordinates remain stable. A change resets temporal history.

Original F31E/J GPU sampling tests passed both orientations at three
resolutions, with 64 source parity poses. A private Tsugaru F31E new-game
capture also favored the flipped source images at pose (9,0,2). Walls
occlude parts of the raster, so this comparison does not establish full-frame
parity.

## CSB wide potion submission

The experimental GPU path now uses wide potion placement and the shared
per-cell pile cycle. Controlled F31E/J GPU tests show a potion on a source
cell and a non-potion object in an extra lateral cell. Standalone potion
placement tests cover extra lanes. An extra-lane potion was occluded in
the attempted GPU fixture, so visible extra-lane potion parity remains open.

## CSB wide shared GPU texture

The wide renderer can now return its borrowed display texture without
readback, restoring the previous output policy afterward. Synthetic and
original F31E/J GPU tests matched the CPU readback byte for byte at 640x180
and checked invalid input. Context sharing and synchronization remain caller
responsibilities. The gameplay presenter is still disconnected.

## CSB floor ornament world projection

A standalone helper inverse-projects F31 C696 floor ornament anchors onto
the Modern floor plane. It retains off-aperture anchors, translates extra
lanes and supplies homogeneous texture coordinates. Synthetic and F31E/J
tests passed 125 native-visible F0635 comparisons per edition, all eleven
slots and nine variants, plus bounded extra lanes. The GL decal pass,
clipping and occlusion remain unverified.

## CSB floor and ceiling integration smoke

The full Modern GL original-media probe now sets the reference renderer's
horizontal orientation to the same source pose as the viewport. Both F31E/J
smoke tests pass, including the viewport/reference equality checks. The
previous fixture compared different orientations after the parity fix.

## CSB Modern granular ceiling material

The F31 ceiling source is stippled, while the shared ceiling map depicts
masonry. CSB Modern now generates a seamless rock surface with fine relief,
roughness and cavity maps for its ceiling layer. The source-projected tint
is filtered within the ceiling atlas region to reduce magnified stippling.
Floor, wall and door maps remain unchanged. Missing allocation falls back
to the existing shared ceiling map.

The local generator test checks deterministic output, variation, valid
normals and material ranges. F31E/J full GL smoke tests passed. A bundled
Modern door scene was inspected visually. This is an artistic 3D
interpretation of the ceiling and has not been validated on physical 4K
hardware.

## CSB wide viewport shared texture

The viewport exposes the same bounded wide admission path as a borrowed
GPU texture. Controlled F31E/J scenes matched CPU readback byte for byte
and rejected a changed palette and missing output. This supplies the world
texture for the standalone SDL compositor. Live presentation and context
synchronization remain to be integrated.

## CSB wall ornament world projection

The standalone helper maps F31 C696/F0635 wall anchors onto front and side
wall planes with source UV orientation and homogeneous interpolation.
Extra lanes translate the nearest source slot. Synthetic and F31E/J tests
passed 8,100 native-visible origin comparisons per edition. Native clipping
is deliberately omitted. GPU wall clipping, occlusion and depth bias remain
open.

## CSB floor decal GPU pass

The standalone wide GPU pass accepts source-art floor decals with world
positions and homogeneous UVs. It uses scene depth, applies a bounded polygon
offset and restores host GL state. Decals are excluded from planar
reflections. Synthetic and original F31E/J GPU tests passed. The original
item 390 test changed 1,075 pixels; the occlusion check changed no blocked
pixels. Full Modern GL smoke also passed. The viewport does not yet submit
these decals.

## CSB shared floor decals

The wide renderer can submit floor decals to its borrowed display texture
without readback. Synthetic and F31E/J GPU tests matched CPU output byte for
byte and checked invalid weights and output policy restoration.

## CSB ceiling tint filter verification

Original F31E/J GPU tests now compare every filtered ceiling sample against
the nine-tap source raster calculation at native, scaled and wide extents.
The filter uses integral two-texel offsets. The full Modern smoke passed.

## CSB wide viewport to SDL integration test

A controlled F31 corridor now passes through the real wide GPU viewport,
shared texture and standalone SDL compositor at 768x216. F31E/J matched
165,888 pixels each against the CPU composition, including lazy capture
and texture ownership after reset. The test also decodes the original F31 C013 movement panel at the live
English and Japanese positions, clearing the remaining HUD lanes. The
partial HUD uses the original palette. The game loop remains unchanged.

## CSB wide HUD upload reuse

The standalone SDL compositor now retains the indexed HUD page and palette
and skips conversion and texture upload when both are unchanged. Index-only
and palette-only changes invalidate the cache. SDL tests at 803x401, 1920x540
and 3840x2160 verified the composed pixels, changed palette upload and
deferred capture. Original F31E/J wide viewport composition also passed.
This does not activate the wide presenter in the game loop or measure
frame-time gains on a physical display.

The cache compares only the three visible HUD source strips. Changes inside
the source viewport do not trigger uploads. Switching between the two HUD
layouts invalidates the cache. Tests cover both cases.

## CSB wide GPU viewport performance probe

The opt-in bench_csb_v22_wide_viewport_gl_original target measures the real
viewport with a controlled corridor and local original assets. Supply
DUNGEON.DAT, GRAPHICS.DAT, CHTWE.EXP or CHTWJ.EXP, E or J, width, height and
1–10 samples. Each path warms up once and waits for GL completion per sample.
It reports submission and completion times and the actual GL renderer.

On the local Mesa 26.2.4 Radeon 9950X3D integrated renderer, five-sample
shared-texture completion medians were 25.47/27.05 ms at 3840x1080 and
59.31/65.04 ms at 3840x2160 for E/J. Readback medians were 26.69/24.61 ms
and 81.14/81.78 ms respectively. The wide scene submitted 258 quads and
the 16:9 scene 120. Shared submission medians were 0.12–0.27 ms.
This small, fixed-order, synchronous probe excludes SDL composition and
gameplay. It does not establish a sustained frame rate or discrete GPU
performance. The 4K completion times leave further optimization open.

## CSB wide floor ornaments in the GPU viewport

The standalone wide viewport now resolves source floor ornaments and submits
their projected decals with world depth. The original boot ordinal and
footprint queries were moved intact into a separately linked source file.
Controlled F31E/J tests each observed 332 changed pixels and byte-identical
CPU and shared-texture output. Local floor selection, original layout,
wide SDL composition and boot inventory tests also passed.

The pass rejects unsupported decorations and separately supplied runtimes.
Footprints, wall ornaments and other unsupported cells still require their
own admission paths. The live game presenter remains unchanged.

## CSB projected floor tint filtering

The Modern scene shader now filters the original floor tint with a bounded
one-texel 3x3 tent kernel. The ceiling retains its wider two-texel kernel.
World-space material detail and the source geometry remain unchanged.
F31E/J GPU tests matched the clamped CPU filter within one byte at native,
scaled and wide sizes in both orientations. The complete Modern GL smoke
tests passed. This checks tint sampling, and visual fidelity still needs
review in natural scenes.

## CSB wall source tint interpolation

The Modern shared-material wall pass now interpolates source color in
linear space inside the wall atlas rectangle. Native alpha coverage remains
nearest-sampled. The GPU helper was checked against CPU bilinear sampling
on F31E/J source rasters at three extents and both orientations. The complete
Modern GL smoke also passed. This improves sampling continuity and does not
supply new source wall geometry or establish emulator visual parity.

## CSB standalone GPU upscale pass

The opt-in GL pass accepts a borrowed RGBA8 world texture and returns a
pass-owned display texture without readback. Equal extents copy texels exactly.
Larger extents use four samples with contrast-dependent interpolation and
clamped borders. The pass restores the tested host GL state.

Synthetic state and edge tests and original F31E/J viewport texture tests
passed. The latter verify 1:1 output and scaled corner samples. Render scale
selection and integration with the live presenter remain open.

## CSB wall decals in the scene shader

The wide renderer accepts projected wall decals alongside floor decals.
Both use the scene BRDF, lighting, atmosphere, depth test and motion output.
Native source-key coverage stays nearest-sampled. Synthetic occlusion and
invalid-input tests passed, and F31E/J wall artwork tests matched CPU and
shared-texture output. The original floor and Modern GL tests passed too.

Wall ordinal resolution and visibility admission are still separate from
the renderer. No live presenter uses this wall pass yet.

The timing probe also accepts an optional scene scale from 0.5 to 1.0.
At 3840x2160, a second five-sample run measured shared completion medians
of 25.91/28.45 ms at 0.5, 53.89/56.05 ms at 0.75 and 77.83/47.86 ms at 1.0
for E/J on the same integrated Radeon. Run-to-run variation is substantial,
and the fixed sample order limits comparison. The output remains 4K while
the scene targets change size. Image quality at these scales needs review.

## CSB Modern pose inspection

The optional FIRESTAFF_BUILD_CSB_MODERN_POSE_PROBE target renders a narrow
Modern world view from verified original F31 media or a validated save.
Use csb_modern_pose_viewport en|ja DATA_DIR --new-game|SAVE X Y DIR OUTPUT.ppm
[ SCALE ], where direction is 0 north, 1 east, 2 south or 3 west and scale is
1–8. The output must be a new local file. Keep derived game imagery outside Git.

F31E/J camera pose (9,10,south) rendered at 4x with 58 quads. Existing output
was rejected. The pose matches the observed Tsugaru position after ten forward
steps and two right turns. A side-by-side inspection shows the same wall and
floor arrangement, with Modern interpreting the source materials. The tool
changes the camera directly and does not advance gameplay or prove reachability.
Dynamic palette reconstruction, HUD and unsupported scene content remain open.

## CSB wall relief follows the source joints

The shared wall material previously overlaid generic masonry joints on
the F31 wall raster. The Modern wall now uses rotated seamless rock grain
and the interpolated source wall's luminance and derived normal relief
for its large-scale joints. Ceiling and wall grain use separate orientations.
The source alpha and geometry remain unchanged.

F31E/J Modern GL smoke and wall contact/decal tests passed. A 4x pose
inspection at (9,10,south) was visually compared with the matching Tsugaru
capture. The wall joints follow the source artwork more closely in this
view. The material and relief are interpretations, and this single pose does
not establish full scene parity or validate every wall surface.

## CSB wide wall ornament admission

The standalone wide viewport resolves exposed ordinary wall faces through
the source F0171/F0172 ordinal path and F31 G0194 coordinate sets. It submits
the projected artwork with floor decals in the shared scene shader.
Controlled F31E/J wall scenes changed 510 pixels each and matched CPU and
shared texture output. The floor and SDL composition regressions passed.
Tests reject inscription, alcove and fountain variants.

Special wall overlays, closed fake walls and physical face-edge clipping
remain open. The selected original prison maps contain no natural positive
wall-ornament pose for this controlled test. The live presenter is unchanged.

## CSB Modern Corbum

The CSB-specific Corbamite/Corbum junk subtype 46 now uses a beveled,
faceted solid in the Modern object path. ReDMCSB DUNGEON.C G0237 and
DUNVIEW.C G0209 select F31 G572. The original 16x7 image contains a yellow
face and bright highlights. The solid uses the active yellow palette
register and a metallic PBR material. Its depth and bevels are interpretations
of the source silhouette.

Local geometry and material checks, F31E/J source decode checks and the
Modern GL viewport probe passed. The probe substitutes the object into a
controlled original scene and checks visible pixel changes. A natural Corbum
encounter and a generated Tripo replacement remain unverified.

## CSB Modern surface projection adapters

The standalone adapters now clip projected wall ornaments to the physical
cell face, select visible scent footprints through F0172 and F0108, and
resolve front-facing inscription placement through the source anchors.
The clip preserves homogeneous texture coordinates for GPU interpolation.

Eight focused local and original-media tests passed. F31E/J graphics cover
16,200 wall clipping cases. Footprint tests cover source bitmap selection,
mirroring and anchor projection. Inscription tests use controlled text and
original graphics. These adapters do not yet establish natural scene
visibility. Japanese glyphs require an external glyph provider and the
separate inscription plaque remains open.

## CSB Modern scent footprints

The wide floor pass now submits F0108 C15 footprints after the ordinary
floor ornament when the live F0172 scent window admits them. Original
graphics supply coverage and palette colors, and C696 supplies placement.
The pass keeps the existing bounded decal capacity and fails closed on
unsupported input.

F31E/J offscreen GL tests each found 1,866 changed pixels in a controlled
scene. CPU and shared-texture composition matched byte for byte. The combined
pass differs from either decal alone. Natural scent progression and live
panoramic presentation remain unverified.

## CSB Modern horizontal relief and wall edges

Projected wall ornaments now clip to the physical wall face before GPU
submission. The clipped polygon retains homogeneous UVs and uses a triangle
fan. Floor and ceiling shading additionally derive a bounded world-space
normal gradient from the filtered source luminance, on top of the existing
PBR grain. This relief is a Modern interpretation of the source artwork.

Eight focused wall clipping and GPU tests passed, including original F31E/J
viewport scenes. The synthetic GPU test checks an eight-vertex polygon,
exterior exclusion and CPU/shared equality. Five horizontal tint and wall
decal tests passed, including analytic normal gradients, mirrored screen
coordinates, both horizontal faces and slope limiting. These tests do not
establish natural inscription visibility or full live scene parity.

## CSB Modern terrain ornament admission

The wide floor pass now permits source F0172 ornament selection on open
fake walls, pits and teleporters. Closed pits retain corridor behavior.
The existing source helpers decide whether footprints are visible over
an open pit. The renderer retains the raw square for terrain geometry.

F31E/J controlled offscreen tests passed for closed, visible, invisible and
imaginary open pits, three teleporter states and open fake walls. They
check CPU/shared equality and reject closed fake walls in the floor pass.
The previous admission rejected even a closed pit. Natural overlaps and
live panoramic presentation remain open.

## CSB Modern front-wall inscriptions

The experimental wide wall pass now renders source-selected D1C front text
from the F31 font and C696 placement. It clips the projected text to the
physical face. Unsupported Japanese glyphs and side plaques retain fallback.

Controlled original-media F31E/J GL tests passed with 323 and 282 changed
pixels respectively. CPU and shared output matched. The test injects a text
Thing into a source dungeon and checks separate-runtime rejection. Native
Japanese EGB glyph provision, unreadable plaques and natural encounters
remain open.

## CSB Modern closed fake-wall decoration

The wide scene now admits closed fake walls to the wall ornament pass.
F0172 applies explicit C02/C03 decoration before its closed-fake-wall
branch suppresses random decoration. Open fake walls remain floor cells.

F31E/J controlled GPU tests verify explicit sensor face selection, suppression
on other faces and open walls, and CPU/shared equality. The terrain tests
also verify the closed wall is accepted by the wall path. Natural mixed
wall encounters remain unverified.

## CSB Modern ceiling stipple filtering

The ceiling tint now uses a contiguous binomial filter evaluated with nine
bilinear samples. It suppresses alternating source stipple without increasing
the texture sample count. World-space PBR grain remains independent.

F31E/J GPU sampling tests passed against a CPU bilinear reference at native,
scaled and wide sizes in both orientations. The viewport regression passed.
The visual review used controlled source poses. Physical-display review
remains open.

## CSB Modern special wall artwork

The wide wall pass now admits the source alcove and fountain ornament
bitmaps. F0107 selects G0192 for alcoves and G0193 for fountains. Alcoves
with drawable contents remain rejected until their object placement is
supported.

Controlled F31E/J GPU tests selected all three alcove variants and the
fountain through explicit source sensors. CPU and shared output matched.
The source projection tests passed. Natural alcove contents and fountain
interaction remain open.

## CSB F31E upper-prison emulator comparison

Tsugaru was driven from the lower prison through actual mouse input to
level 0 positions (11,6) east, (11,3) north, (16,3) east and (16,1) north.
The RAM pose was read at each checkpoint. The authenticated source viewport
probe was then placed at the same pose without advancing the game clock.

The F31E comparison reported 0 of 30,464 different viewport pixels and
zero nonuniform scaled blocks at all four checkpoints. The comparison covers
the native indexed viewport against the emulator screenshot. It does not
verify HUD pixels, arbitrary timing, or the Modern 3D image. Captures and
memory dumps remain local and are excluded from Git.

## CSB Modern camera inside imaginary walls

CLIKMENU.C F0366 permits movement into a closed imaginary fake wall.
The wide mesh now omits the enclosing faces of the occupied square and
keeps its floor and ceiling. Other fake walls remain walls. The source
square stays unchanged for aspect selection.

Tsugaru F31E accepted a real mouse strafe from (14,6) to (15,6), whose
original square is C1. The native viewport matched its capture at all
30,464 pixels. Local and F31E/J original mesh tests checked the occupied
square in all directions. Wide wall GPU regressions passed. The test
establishes geometry admission, not full wide visual parity at this pose.

The additional F31E/J GPU check compares a controlled occupied imaginary
wall with the same corridor and obtains identical pixels. A nonimaginary
closed wall still changes the image.

## CSB Modern front-door frames

The D1C front view now draws the source wall-set lintel and mirrored
jambs behind the button. F31 F0124, F0095 and F1000 supply the graphic
selection and mirror behavior. The native layout anchors are projected
onto the front frame plane. The F31E/J GPU test checks the button at
(17,6) east, CPU/shared agreement, and visible changes in both jamb
and lintel when the wall set changes. These are source raster planes.
Side doors, other distances and complete solid-frame geometry remain
open for separate review.

## CSB Modern carried clubs

C14 wood and stone clubs now use the source F0115 directional selection
for their existing flight models. F31E/J GPU tests exercise the source
subtypes in all headings, compare CPU and shared output, and check a
controlled peripheral flight. Natural-play coverage remains open.

## CSB Modern metallic roughness

The scene shader now preserves authored perceptual roughness at every
metalness value. Metalness still controls the diffuse and specular
balance. The F31E/J armour GPU test holds geometry, color and normals
fixed while changing roughness on a fully metallic surface. The two
renders now differ, where the previous shader erased that difference.
This validates the material response, not the physical calibration of
every source-derived material or performance on dedicated GPUs.

## CSB Modern second-square door frames

The centered D2 front-door view now uses the F0121 frame top and
mirrored jambs, selected from the current wall set by F0095. Their
C730/C724/C725 native anchors are projected at the second-square
front plane. F31E/J GPU tests render the same original door from one
and two squares away and check wall-set changes in the D2 jamb region.
D2 button scaling and D3 or lateral door frames remain open.

## CSB Modern volumetric actor shadows

Torch scattering samples now use the same actor visibility proxy as
direct torch lighting. F31E/J GPU tests hold the original-derived armour
and controlled light fixed. The corrected scattering produces 5,850
dimmer pixels in the fixture, while disabling scattering removes the
difference. The former shader produced no difference. These shadows
remain bounded ellipsoid approximations.

## CSB wide creature GPU fixture

The off-source creature GPU fixture now uses the runtime owned by the
boot profile. Its former natural-pose search could not produce an
unobstructed off-source group. The replacement temporarily carves a
corridor around an original group, checks its projected contrast and
restores the original dungeon before floor-object checks. F31E/J passed.
This proves controlled off-source rendering and rejection of unresolved
owners. It does not establish a naturally reachable encounter.

## CSB Modern continuous horizontal materials

Floor and ceiling PBR detail now uses map-space coordinates spanning four
squares. The original F31 viewport tint remains unchanged. The pose
transform follows all four source directions and preserves the material
across adjacent squares. F31E/J horizontal tint and wide floor GPU tests
passed, including controlled translated and rotated poses. The creature GPU
fixture also passed with the updated renderer. The four-square detail scale
is a Modern art choice. The 1920x1080 pose was inspected locally and still
shows source tint and strong grazing-angle floor detail. Full visual parity
and hardware performance remain unverified.

## CSB Modern second-square door buttons

F0110 selects the C21 scaled button with G0199 palette changes for D2C.
The wide renderer derives its 5x6 image from original G453 and places it
at C1952 on the front plane. F31E/J GPU tests show 62 changed pixels at
the expected button bounds and identical CPU/shared output. Other button
distances and side views remain open.

## CSB Modern automatic panoramic selection

Modern now requests the wide presenter automatically on drawable
aspects from 16:10 through 32:9. Original mode retains its native
presentation. FIRESTAFF_CSB_WIDE_MODERN=0 disables the automatic
selection and 1 explicitly requests it. Unsupported scenes retain the
existing source-framed fallback.

The live F31E/J SDL tests exercised selection without an override,
explicit overrides, wide resize and capture, 4:3 fallback, and return
to the panoramic presenter. Physical 4K performance and a complete
natural playthrough remain unverified.

## CSB Modern high-resolution SDL coverage

With FIRESTAFF_CSB_WIDE_TEST_4K=1 the live F31E/J SDL test also resized
to 3840x2160 and 3840x1080. Both passed world variation, source HUD
pixel checks, input mapping and fallback checks. This is an offscreen
functional test and does not measure sustained frame rate or dedicated
GPU performance.

## CSB Modern smooth floor tint

F0098 copies a perspective-painted floor raster. Differentiating its
projected luminance as a height field introduced visible blocks at high
resolution. The floor tint now uses a cubic B-spline reconstruction and
both horizontal surfaces obtain relief from the map-space PBR normals.
F31E/J GPU tests compare the spline against a 16-tap CPU convolution and
exercise the wide floor renderer. A 1920x1080 source pose was inspected
locally. The source-painted perspective pattern remains in the tint.

## CSB Modern third-square door frames

The centered D3 source view draws mirrored jambs without a lintel,
and uses the F0110 C14/G0198 scaled button at C1951. The F31E/J GPU
test checks the natural (15,6) east pose, the button bounds, the
wall-set-dependent jamb, and CPU/shared agreement. D1 and D2 checks
also passed. Lateral front frames and side-facing doors remain open.

## CSB wide regression coverage

The complete focused wide suite passed 86 tests after rebuilding its
42 test targets. Two older unit expectations were updated to reflect
the D4 horizon cutoff, with an explicit D4 door check and D3 validation.
Repeated F31E/J teleporter GPU comparisons occasionally differed by one
8-bit level in one pixel across independent submissions. The comparison
now permits at most 16 such pixels and still rejects larger differences.
Both editions passed 15 repeated runs.

## CSB Modern lateral front-door frames

F31 lateral front views now select the source top slices and jambs
at D1/D2 and the source jambs at D3. The D3R button uses the C14/G0198
selection, while D3L has no button. F31E/J GPU tests checked both sides
at all three distances, button bounds and CPU/shared output. The tests
temporarily open approach squares to expose the original door and
restore the source data. Natural lateral encounters and side-facing
door presentation remain open.

## CSB Modern flagstone contrast

The floor material now retains bounded source luminance contrast above
the previous saturation threshold. The original F31 floor's flagstone
joints remain visible alongside the continuous PBR detail. A visual
comparison at (17,6) east and five focused GPU tests verified the change.
The contrast curve is a Modern interpretation of the original palette.

## CSB Modern native 4K and 32:9

The shared M11 window resize API now admits widths above 4096 within
the existing 16-megapixel allocation budget. Live F31E/J SDL tests
passed at 3840x2160, 3840x1080 and 5120x1440 with the scene scale set
to 100 percent. They also checked rejected oversized requests, HUD
capture and pointer mapping. These offscreen tests establish native
dimensions and presentation behavior. Sustained performance on physical
displays remains unverified.

## CSB Modern Rive idle model

The F31 C08 idle aspect is now a three-dimensional field of lights
authored with Bob and fitted to the G607 envelope. The reproducible
export produces 672 vertices and 1,232 triangles. Regeneration matched
the checked-in mesh byte for byte. Focused shared-creature tests and
F31E/J GPU probes on Radeon and software rendering verified the
front, mirrored and attack transitions. The probes construct a C08 group in original
dungeon data and do not establish a natural encounter or full parity.

## CSB Modern optional GPU resolution control

The panoramic presenter can opt into nonblocking GL elapsed-time queries
with FIRESTAFF_CSB_WIDE_DYNAMIC_SCALE=1. It starts at 70 percent and
uses the existing 30-sample hysteresis and 120-sample cooldown to select
55, 70, 85 or 100 percent. A fixed FIRESTAFF_CSB_WIDE_PERCENT takes
precedence. Queries measure scene GPU work and exclude SDL composition.
The query test verified ring exhaustion and preservation of host queries
and query-buffer bindings. F31E/J live SDL tests exercised 36 adaptive
frames, fixed override and return to automatic control. These tests do
not establish sustained frame rates or visual quality at each scale.

## CSB Modern full-packet preparation

The live panorama now builds the full geometry packet once. Previously
it built a visibility-filtered packet and discarded it before building
the full packet. The standalone visibility path is unchanged. F31E/J
tests compared all live packet vertices and wall segments with the
direct full builder at 16:9 and 32:9. Original-media GPU and SDL
tests passed. The visibility filter still needs calibration to the
live projection before it can safely reduce submitted geometry.

## CSB Modern Rive attack and facing

The G608 attack now uses a separate Bob-authored 3D model with 2,770
vertices and 5,044 triangles. The model includes the source fissure,
yellow eyes and red strands. G0243 flags and F0115 select front or
attack without side or rear aspects, so the geometry faces the viewer
in all directions. The original mirror bit remains a separate operation.
The Bob export regenerated byte for byte. Shared-mesh tests checked
bounds, palette slots and directional identity. F31E/J GPU probes on
Radeon and llvmpipe checked attack and mirror transitions, unchanged
side and rear poses, and restoration. The encounter was constructed.
The upper strand touches the ceiling in the probe pose and needs
review during natural play.

## CSB Modern combined 4K-height and 32:9

The opt-in high-resolution SDL regression now includes 7680x2160,
which combines 2160-pixel height with a 32:9 aspect. Both F31 editions
passed with the scene at native resolution, including full HUD pixel
checks, world variation and pointer routing. A separate source-pose
GPU capture succeeded at the same dimensions. These offscreen tests
do not establish sustained frame rates on physical displays.

## CSB Modern flying axes

The wide admission check now accepts the source-selected axe projectile
aspects already handled by the blade builder. F31E/J GPU tests checked
both axe subtypes in four directions and an off-center D3 placement.
The controlled source-media fixture also compared CPU and shared output.
A naturally thrown axe in a live encounter remains unverified.

## CSB Modern ceiling tint

Modern now averages the source ceiling stipple in linear color space
before applying the world-space rock material. This prevents the
perspective-painted source raster from stretching across the ceiling.
The mean is refreshed with palette uploads. F31E/J original-media
tests checked the mean against the decoded stipple histogram, and
the wide GPU and live SDL tests passed. A 1920x1080 pose comparison
showed the affected ceiling region. Original mode is unchanged.

## CSB Modern front-door masonry

GPT-6.3 Astra and Bob authored beveled G87 jambs and the G91 lintel
for the nearest centered front-door view. The renderer retains the
native mask, source placement and separate button. Other graphics and
depths retain their existing drawing path. Bob validated 16 watertight
solids and the regenerated export matched byte for byte. F31E/J GPU
tests checked submitted geometry and button placement. Wide SDL tests
passed. The model was also viewed at 1920x1080 and 3840x2160 in
controlled source poses. Other frame views still need modernization.

## CSB Modern flying Inquisitor

The wide admission check now accepts The Inquisitor's source-selected
sword projectile aspect. F31E/J GPU tests checked all four directions
and CPU/shared output. The fixture inserts a queued projectile into
original data. A naturally thrown Inquisitor remains unverified.

## CSB Modern wide benchmark extent

The benchmark accepts the renderer width bound, including 7680x2160.
On the local Radeon integrated GPU, controlled F31 corridor shared
completion medians were 123.79 ms native and 95.59 ms at 70 percent
at 7680x2160, over three samples. At 1920x1080 five-sample medians
were 8.86 ms and 5.42 ms. These include GPU completion and exclude
SDL composition. Sustained performance remains unverified.

## CSB Modern flying bows

F31E/J GPU fixtures verified source-selected bow, crossbow and Speedbow
objects in flight, including the source fallback for a zero projectile
ordinal. CPU and shared output matched. Natural throws remain open.

## CSB Modern distant front-door masonry

Astra and Bob added G88/G92 D2C and G89 D3C relief. The source
selects no D3C lintel. Bob validated 41 watertight solids and the
export regenerated byte for byte. F31E/J GPU tests checked geometry
submission, source identity and button placement. The D1C capture
remained unchanged. Other wall sets and lateral views remain open.

## CSB Modern shared projectile objects

F31E/J GPU fixtures verified source-selected staff, Morningstar and
Speedbow object aspects without separate projectile ordinals. CPU and
shared output matched. The shared staff model does not distinguish every
subtype. Natural throws remain open.

## CSB Modern lateral front-door masonry

Astra and Bob added G90 lateral jamb relief and reused source-aliased
G91/G92 lintels. Native C696 anchors, mirrors and the D3R button are
retained. Bob validated 54 watertight solids and the export regenerated
byte for byte. F31E/J GPU tests checked lateral geometry and unchanged
centered views. The D1R source lintel extends left of the iron panel in
the controlled pose. Natural encounters and other wall sets remain open.

## CSB Modern panoramic horizontal tint

The source projection is preserved within the central 224:136 aperture.
Beyond it, the projected tint fades to continuous world-space material,
avoiding repeated floor motifs on ultrawide displays. F31E/J GPU tests
checked the fade at 3840x2160 and 7680x2160 and the wide presentation
regressions passed. The native SDL test also passed for both editions at
7680x2160. Natural peripheral appearance remains to be reviewed.

## CSB Modern peripheral tint sampling

The shared floor material skips the four bilinear source-tint samples
where the projection weight is zero. Native coverage is still fetched
separately. F31E/J horizontal tint, wide floor and SDL presentation
regressions passed. The nonshared path retains its original sampling.
GPU timing improvement has not been measured.

## CSB Modern damaged grate color

Without the optional PBR pack, the renderer now excludes transparent
texels from G248 tint filtering in the G439 damage slot too. The native
coverage test, cutout positions and shadow sampling stay unchanged.

The F31E/J prison test faces (18,6) from (17,6) east and controls state
5 in memory. At 704×216, replacing only invisible palette entry 10 with
entry 0 used to change 352 pixels by more than one RGB step, with a
maximum difference of 93. The damaged and closed gate now each differ
by zero on default and software GL. The optional PBR path retained its
zero difference. To exercise the fallback in a checkout with bundled
maps, run the focused test from the build directory.

```sh
FIRESTAFF_CSB_PBR_DIR='' ctest -j2 -R '^csb_v22_wide_door_button_gl_original_[EJ]$' --output-on-failure
```

This checks color at a fixed pose. Natural destruction remains unverified.

## CSB Modern grate edge lighting

The F31 source detail atlas stores zero RGBA in transparent holes.
Linear filtering mixed those zeros into visible G248 normals and
roughness. The fallback shader now divides the filtered detail by
filtered albedo alpha, the sum of the visible sample weights. The
G439 mask still uses nearest coverage, and the optional PBR pack
retains its own material.

The 384×176 GL probe samples each original F31E/J atlas slot. On the
default GPU, 48 of 4,676 visible edge samples on the intact grate and
78 of 1,869 on the damaged grate had backward normals. Another check
found 824 and 286 samples respectively below the source roughness
range. Both counts now reach zero for each grate on default and
software GL. These are isolated material samples. Runtime appearance
under moving lights still needs review.

## CSB Modern iron grate relief

The set-zero closed front grate uses Astra-reviewed, Bob-authored
uprights, bars and square fasteners fitted to the D1C–D3C openings.
The F31 G248 alpha mask remains authoritative. Its transparent palette
entry is excluded from filtered color, and the shared timber-door
material is replaced with neutral iron grain for this set.

Bob's strict export regenerated byte for byte with 60 watertight parts.
F31E/J wide-scene and SDL tests passed, including 7680x2160 SDL. Original-media GPU door tests
verified the selected G248 digest, panel bounds, button placement and
transparent-color invariance. The baseline palette probe differed by
65 RGB steps, while the revised probe differed by zero. Other door
states retain their existing geometry. The source mask still has
stepped edges, and natural encounters need visual review.

## CSB Modern G453 door button

The F31 button now has a beveled rim, recessed socket and raised switch.
The same Bob mesh fits the original D1C, D2C, D3C and D3R rectangles.
Each view retains its own source texture and palette mapping.

Two strict exports produced byte-identical geometry. The original-media
F31E/J GPU test verified the G453 digest, 42 triangles per button, visible
bounds and the existing shared-output comparisons. The D1C pose at
(17,6) east is natural. The lateral approaches were opened in memory.

## CSB F31E corridor capture comparison

Five naturally reached poses at (12,6) east, (12,7) south, (14,7)
east, (14,8) south and (14,9) south matched Tsugaru at 152,320
logical pixels. The original-media route viewport regression checks
their raster digests using camera overrides. This does not verify
movement timing or Modern shading.

## CSB Chaos reaction after victory

The direct group-reaction scheduler now follows ReDMCSB GROUP.C F0209
by suppressing the archenemy reaction on the party map after victory.
The local tick regression checks C24 cage lifetime and C29 reactions
before and after victory. The F31E/J original-dungeon fixtures also pass
with controlled Chaos substitutions and both victory states.

These checks do not establish a naturally reachable post-victory cast
or an emulator-matched Chaos encounter.

## CSB Modern iron grate contours

Modern interpolates G248 alpha between native texel centers before
the cutout test. The original source palette remains independent of
coverage. Other masks and Original mode retain their existing behavior.

The F31E/J GPU tests passed on default and software GL. The production
filter matched CPU bilinear interpolation within one byte over 67,584
samples, including 242 threshold changes relative to nearest sampling.
The shadow mask still uses nearest coverage and may differ at corners.

## CSB Modern timber door relief

Set-one G251 has six Bob-authored boards fitted to the five source
joints. The shader follows the source tone and knot with filtered
colour, grain normals and roughness. It does not use the shared
door knocker. Complete closed front panels receive relief, while the
original alpha mask continues to define their outline and shadow.

Both Bob exports regenerated byte for byte. F31E/J wide-scene,
door GPU and SDL tests passed, including software GL and the
nonshared-material fallback for the door test. In the controlled
(19,2) fixture the door is closed in memory. All five joints remained
visible, and the mean vertical red-channel second difference across
board interiors was 1.78 compared with 8.19 for the previous shader.
Natural closed-door encounters and Tsugaru comparison remain open.

## CSB Modern grate shadow contours

The G248 torch shadow now uses the same clamped bilinear coverage as the
visible grate. Other door materials retain native nearest coverage.
F31E/J GPU door regressions passed with default and software GL. The
production shadow helper matched the CPU bilinear reference within one
byte across 67,584 samples, and the other-mask path matched nearest exactly.
The original full-rectangle comparison missed rising leaves. G696 zones
3791–3793, 3761–3763 and 3731–3733 select subrectangles of the panel.
The shadow shader now recognizes masks inside G248 and clamps sampling
to the same full source rectangle as the visible surface. Across those
nine crops, 2,093 of 608,256 sampled visibility decisions disagreed
before the change in each edition. Default and software GL now report
zero disagreements. These are isolated coverage samples. Natural oblique
encounters still need visual review.

The wide-frame contract also passes at 7680×2160 across 50–100% render
scales. This checks dimensions and pointer routing without allocating a
physical 4K ultrawide display or establishing frame rate.

## CSB Modern bloom at fractional scene scales

The HDR extraction shader now thresholds individual scene texels
before averaging. When a dimension does not divide by four, each
output pixel weights the covered area of up to five texels on that
axis. Dimensions divisible by four still use four samples per axis.
This prevents a dark neighbour from suppressing a bright spark before
the luminance threshold is applied.

The F31E/J GL test uses the 401 yellow pixels above the waist of the
G630 Vexirk cast (index FNV-1a `198c503d`, ReDMCSB DUNVIEW.C G0219
line 1641 and F0115 lines 5330–5345). It applies LIGHT0 yellow and the
Modern 2.4 emission gain to that mask in isolation. At 448×272 with
55, 70 and 85 percent scene scales, the previous filter retained
52.69–78.79 percent of the expected highlight luminance across three
placements. The new filter retained 99.84–99.86 percent, including
the additional 65 and 100 percent checks. Maximum absolute error per
bloom pixel was 0.00215 against an independent area calculation.
The input and result use half precision. Both editions passed on the
default and software GL drivers, along with the Modern scene and
upscale probes.

A local extraction-only timing check on the default driver measured
0.225 ms before and 0.289 ms after at 1632×918. At 1920×1080 it
measured 0.283 and 0.279 ms. These are medians of three short
20-draw runs with three warm-ups and GL completion after each draw.
They exclude the blur and display passes. Live casts and sustained
frame pacing remain unverified.

## CSB Modern bloom resolve

The multiscale glow is resolved into a quarter-scene-resolution texture
before display composition. The display shader now samples it once.
Original-media F31E/J Modern GL tests passed with default and software GL,
including bloom enable/disable and restoration. Scale allocation and wide
viewport tests also passed.

Three alternating five-frame 7680×2160 runs at 70 percent scene scale
on Mesa RadeonSI produced shared-output median ranges of 80.85–109.62 ms
before and 89.62–101.16 ms after. Readback ranges were 92.79–132.32 ms
before and 107.16–115.50 ms after. The runs overlap substantially.
A/B captures of the controlled mummy pose in F31E/J differed by at most
one 8-bit channel value, with mean absolute channel error 0.0016. This
only covers that pose. The reduced display sampling is verified by the
shader structure, while sustained performance improvement and broader
perceptual equivalence remain unproven.

## CSB F0266 mixed-square kinetic impacts

F0266 admits a kinetic pair in either square and a single kinetic C49 in
the other, including distinct-cell pairs. Source impacts precede
destination impacts, with the current F0176 occupant checked for each.
The tick suite passed 4,630 checks. Twenty-six controlled CDATA/CJDATA
probes passed, including both triple arrangements and three C30 requests.
Larger chains, other categories, natural timing and lethal outcomes
remain unverified.

## CSB G544 and G500 sculpted items

GPT-6.3 Astra authored the Bob geometry for the shared Crossbow and
Speedbow and the offset double-roll scroll. G544 selects the shared
crossbow model for both weapons. G500 reuses the DM1 parchment profile
with CSB-specific offset rolls and shafts, without changing DM1.

Geometry tests and reproducible exports passed. F31E/J Modern GL
original-media probes passed with default and software GL. These
controlled checks establish model selection and visible output.
Natural encounters and close-up visual review remain open.

## CSB original projectile probe mode correction

The original-media probe previously converted its mode argument to a
Boolean, so earlier mode 2–12 runs only exercised mode 1. The CLI now
preserves the integer and the two affected fixtures initialize their
group state explicitly. All 13 modes were rerun for both CDATA and
CJDATA and passed, alongside the 4,630 local checks. This corrects the
coverage claimed by earlier probe runs.

## CSB G513 Claw Bow

GPT-6.3 Astra authored a Bob mesh with asymmetric limbs, wrapped grip
and a separate string. Geometry and reproducible export checks passed.
F31E/J Modern GL probes passed on default and software GL. Natural
close-up and flight appearance remain open.

## CSB native D3L stair viewport

The F31E map-1 pose (15,1,E) exposes the D3L front stair at (18,0).
The source viewport matched all 30,464 indexed pixels decoded from
Tsugaru physical VRAM. A digest regression and invalid camera-level
checks passed in the original-media route test. The probe can select
a map for a camera override without simulating its transition.
The D3C pose containing Rock Pile sprites remains unverified because
the standalone probe does not draw the group overlay.

## CSB F0266 four-projectile boundary

The bounded kinetic path now admits up to two C49s per square, with
source and destination list order and F0176 rechecks. The local tick
suite passed 4,657 checks. All 34 integer-dispatched original-media
probes passed for CDATA/CJDATA, covering modes 0–16 and four C30 requests.
Natural timing, lethal outcomes, other categories and larger per-square
chains remain unverified.

## CSB G516 Dagger

GPT-6.3 Astra authored a distinct Bob dagger and aligned flight to the
horizontal source aspect. Sword and dagger now retain separate vertex
counts. Geometry and reproducible export checks passed, as did F31E/J
Modern GL on default and software GL. Natural combat review remains open.

## CSB native D3C and D2L fakewall viewports

F31E map-1 (18,1,S) matched all 30,464 Tsugaru indices for the D3C
front stair. Map-0 (13,7,E) likewise matched the closed D2L fakewall.
Both digests passed the original-media route test. These are controlled
camera poses and do not verify fakewall traversal or group overlays.

## CSB Modern ultrawide contact occlusion

For scaled outputs of at least 12 million pixels, the contact kernel is
evaluated at scene resolution. The display pass filters the result and
recomputes the kernel when stored depth disagrees across an edge. Smaller
outputs and native scale retain the direct kernel. The threshold reflects
the local benchmark and is subject to hardware retuning.

F31E/J Modern GL tests passed with default and software GL, including
contact toggle and restoration at reduced scale. At 7680×2160 and 70
percent scale, a controlled original-media A/B capture had mean absolute
RGB channel error 0.159 and maximum 2 against the direct kernel.
Three five-frame shared-output runs had median ranges 93.82–95.64 ms
before and 89.46–92.19 ms after. Readback ranges were 109.60–111.56 ms
and 107.20–108.00 ms. At 3840×2160 the direct path was faster in the
comparison, so it remains selected. These offscreen measurements do not
establish sustained frame rate or perceptual quality in motion.

## CSB native wall portrait viewports

F31E map-0 poses (19,1,N) and (15,8,E) matched all 30,464 Tsugaru
indices for the D1C and D2C framed wall portraits respectively.
Both controlled pose digests passed the original-media route test.
Natural interaction and other wall ornament states remain open.

## CSB G512 Axe and Hardcleave

GPT-6.3 Astra authored a shared Bob model with separate crescent blades
and a dark steel and wood palette. Geometry and reproducible export
checks passed. F31E/J Modern GL passed on default and software GL,
including the controlled floor and flight item paths. Natural encounters
remain open.

## CSB Modern per-torch wall filtering

Each light now receives a conservative wall mask. The horizontal envelope
includes the maximum soft endpoint extension, while the shader retains
the existing height, mask and penumbra tests. Shader compilation and link
failures now report the driver log.

The wall UBO test covers mask word boundaries and invalid counts.
F31E/J Modern GL passed on default and software GL, including a new
16-light wall visibility case. A separate controlled 76-wall, 16-light
A/B capture was byte-identical to the previous shader. Three 15-frame
readback runs on Mesa RadeonSI measured 11.87–11.94 ms before and
6.91–7.19 ms after. A single-light probe was approximately unchanged.
This synthetic scene does not establish performance in natural combat
or on other GPU drivers.

## CSB F0267 centered self-target teleporters

The bounded F0267 path handles relative rotations 0–3 for one centered,
active, non-attacking Chaos on a silent open self-target C01. F0262
normalizes the direction and F0181 removes old-square events after
the new C37 is scheduled. The tick suite passed 4,677 checks.
All 44 integer-dispatched F31E/J probes passed. CSB's original
dungeons contain no C01, so the new cases inject a controlled C01
into the in-memory original C04 scene. They do not prove a natural
CSB teleporter encounter.

## CSB native open D1C doorway

F31E map-0 (19,1,S) matched all 30,464 Tsugaru indices for the
open D1C doorway at (19,2). The original-media route regression
passed. This controlled view does not verify door operation or traversal.

## CSB G545 Slayer and G515 Arrow

GPT-6.3 Astra authored separate Bob meshes for the green-vaned Slayer
and striped-feather Arrow. The Arrow's top-down silhouette matched its
original aspect after excluding the shadow. Geometry and reproducible
export checks passed. F31E/J Modern GL passed on default and software
GL with the controlled floor and flight paths. Natural flight and close
views remain open.

## CSB Modern environment resolution

The HDRI and source-light environment now use 128×64 texels, with seven
GGX prefilter levels through 2×1. The 256×128 PFM is integrated over
2×2 source footprints in solid angle. The shader roughness mapping
matches the seven levels.

New CTest checks cover every bundled PFM footprint, constant irradiance,
hemisphere response, prefilter bounds and invalid input preservation.
F31E/J Modern GL passed with the bundled HDRI on default and software GL.
The former full-grid O2 diffuse convolution took about 92 ms and
specular prefiltering 8 ms, versus 6 ms and 2 ms at 64×32.
The renderer caches four environments and prewarms source light rows.
Dynamic uncached palette changes may still incur this startup cost.

## CSB G510 shared weapon shaft

GPT-6.3 Astra authored a Bob shaft with one metal ferrule for six
source-linked weapon subtypes. The top-down projection matched the
original silhouette and color indices after excluding the shadow.
Geometry and F31E/J Modern GL passed on default and software GL.
Natural throws and hand views remain open.

## CSB F0267 absolute self-target rotation

Centered self-target C01 now accepts absolute rotation and assigns the
F0262 direction. The tick suite passed 4,685 checks and all 52 F31E/J
integer-dispatched probes passed. Modes 22–25 cover four absolute
directions with a controlled in-memory C01 in the original C04 scene.
CSB has no native C01 records, so these are source-backed synthetic
teleporter cases. Noncentered, attacking, audible and off-map cases
remain guarded.

## CSB native D2L stair viewport

F31E map-1 (16,1,E) matched all 30,464 Tsugaru indices for the D2L
stair at (18,0). The route regression passed using the extracted local
original media. The controlled camera pose does not verify stair traversal.

## CSB Modern diffuse convolution cost

The broad Lambertian convolution now evaluates a 64×32 angular grid
against all 128×64 input texels, then interpolates with spherical pole
and longitude handling. The isolated O2 measurement fell from about
87 ms to 23 ms. The bundled HDRI comparison had maximum linear error
0.00293 and RMS 0.00055. A high-contrast field is checked against full
quadrature at the seam and poles. Source tests and F31E/J Modern GL
with the bundled HDRI passed on default and software GL.

## CSB audible self-target teleporter

F0267 now requests BUZZ before impact checks for centered active non-attacking
C01 self-target rotations with the audible bit set. The tick suite passed
4,701 checks and all 68 integer-dispatched F31E/J probes passed. These use
controlled in-memory C01 records in original C04 scenes. CSB has no native
C01 records for a natural encounter comparison.

## CSB G511 shared sword

GPT-6.3 Astra authored a Bob sword mesh shared by ten source-linked
weapon types. Its floor projection matched the original silhouette after
excluding the shadow. Sword and Falchion produced identical controlled
images, while dagger geometry and textures remained unchanged. Geometry,
flight winding and F31E/J Modern GL passed on default and software GL.
Natural throws and close views remain to be reviewed.

## CSB D1C map-1 stair viewport

The original-media route test now checks the forward-facing stair at
map 1 (18,5,N). All 30,464 indexed pixels match the Tsugaru reference.
This controlled camera verifies the native viewport, without establishing
a natural stair traversal.

## CSB Modern distant temporal history precision

The RGBA16F motion target now stores the complement of predicted depth.
This retains precision near the far plane when temporal resolve compares
against the 24-bit history depth. The production-shader GL test now uses
a real RGBA16F motion texture and checks matching and disoccluded far
samples. It and F31E/J Modern GL passed on default and software GL.
Natural camera motion and ghosting still need visual review.

## CSB noncentered self-target rotation

F0262 now rotates the first packed cell of a full-size noncentered group
for a bounded self-target C01, preserving the remaining bits. The tick
suite passed 4,829 checks and 100 F31E/J integer-dispatched probes passed.
The added probes use controlled in-memory C01 and group states in original
C04 scenes. Other creature sizes, multiple creatures and off-map targets
remain guarded. CSB has no native C01 records for natural comparison.

## CSB Modern depth-aware temporal reconstruction

Temporal resolve now reconstructs bilinear history from depth-compatible
texels and scales its contribution by their coverage. A production-shader
GL test checks a subpixel silhouette with a differently colored surface
behind it. The temporal test and F31E/J Modern GL passed on default and
software GL. Natural motion still needs visual and performance review.

## CSB Modern native 4K and ultrawide contact cache

Native outputs of at least eight million pixels now resolve contact
occlusion at half resolution, with the existing depth check and direct
shader fallback at discontinuities. The scaled ultrawide path retains
its scene-resolution cache. The opt-in wide benchmark can capture raw
RGBA through FIRESTAFF_CSB_WIDE_BENCH_CAPTURE for local comparison.

Controlled original F31E corridor captures at 3840x2160 and 7680x2160
had mean absolute RGB differences of 0.00329 and 0.00275, with maximum
difference 2 in 8-bit channels. Three synchronous shared-texture runs
on the local Radeon gave median ranges of 34.15–34.67 ms before and
33.28–34.05 ms after at 4K. At 32:9 the ranges were 146.24–149.09 ms
and 141.74–148.58 ms. These measurements do not establish sustained
frame rate. Extent tests, F31E/J default and software GL, and a scaled
32:9 render passed.

## CSB G520 shared mace

GPT-6.3 Astra authored a Bob mace with 1,972 triangles for Mace and
Mace of Order. The floor contour matched the source without its shadow.
Geometry, original floor data and F31E/J Modern GL passed on default and
software GL. Controlled flight was visible for both types. Natural throws
and close views remain to be reviewed.

## CSB one-hop same-map creature teleporter

F0267 follows one open creature C01 to an empty same-map corridor,
preserves the entry C01, rotates Chaos, requests BUZZ at the final target,
and moves C37 while removing old events. The tick suite passed 4,869
checks and 132 F31E/J integer-dispatched probes passed. Controlled in-memory
C01 records cover relative, absolute and audible combinations. Other chains,
occupied targets and cross-map movement remain guarded.

## CSB levitating creature teleporter landing

One-hop C01 traversal now permits C23 to land on an empty closed, open
real or imaginary pit without falling. The tick suite passed 4,965 checks
and 228 F31E/J integer-dispatched probes passed. New probes inject pit states
and C01 into original C04 scenes. Natural C01 encounters, occupied pit
squares, chained targets and cross-map movement remain open.

## CSB Modern grazing ceiling normals

The ceiling uses its own granular rock maps. Its normal attenuation now
accounts for the short axis of a grazing pixel footprint, bounded to 2x
to avoid streaks even when the material sampler supports 8x anisotropy.
The production GLSL test covers aligned, skewed and degenerate footprints.
F31E/J Modern GL passed on default and software GL. A controlled 4K crop
was inspected. Grazing ceiling streaks remain visible, and natural motion
needs review.

## CSB G541 Vorpal Blade

GPT-6.3 Astra authored a Bob Vorpal Blade with 1,940 triangles. The
upper contour matched all 80 original columns. The dark lower edge
merges with the source shadow and remains an interpretation. Geometry,
original floor data and F31E/J Modern GL passed on default and software
GL. The object selection also avoids reading uninitialized projectile
metadata after a failed lookup. Natural flight and close views remain open.

## CSB D1R map-1 stair viewport

The original-media route test checks the stair at map 1 (17,1,N). All
30,464 indexed pixels match the Tsugaru reference. This controlled pose
verifies the viewport after a map transition, without proving traversal.

## CSB Modern wide fixed-weapon flight

The wide viewport now uses the same fixed-weapon classification as the
centered viewport. Mace, Mace of Order and Vorpal Blade no longer reject
the wide frame when their source object aspect is selected. F31E/J wide
projectile tests check each subtype and CPU/shared texture equality. Those
tests and the Modern GL smoke tests passed on default and software GL.
Controlled source poses do not establish natural throw appearance.

## CSB Modern presenter-setting benchmark

The opt-in wide benchmark now accepts FIRESTAFF_CSB_WIDE_BENCH_TEMPORAL=1
to enable the live presenter's TAA and 0.15 motion blur. On the local
Radeon, three-frame shared-texture medians were 43.94/44.01 ms for E/J
at 3840x2160 native and 115.88/109.50 ms at 7680x2160 with 70% scene
scale. The controlled corridor has no moving camera or actors. These
synchronous samples exclude SDL composition and do not establish real-time
performance on other GPUs.

## CSB D1L map-1 stair viewport

The original-media route test checks the stair at map 1 (17,1,E). All
30,464 indexed pixels match the Tsugaru reference. The controlled pose
verifies the view after transition, without proving traversal.

## CSB creature teleporter door landing

One-hop C01 traversal now accepts a C00 door target without an additional
door-state admission check, following F0267 list linking. The tick suite
passed 5,157 checks and 420 F31E/J integer-dispatched probes passed. New
controlled probes relocate an original isolated door and test six raw
states with rotation and sound. Mixed door chains and occupied or
cross-map destinations remain guarded.

## CSB Modern default adaptive resolution

The live panoramic presenter now starts at native resolution and adapts
using GPU timer queries by default. Fixed percentages take precedence,
and disabling adaptation retains the 70 percent default. Missing timer
support also falls back to 70 percent. Configuration tests and F31E/J
live SDL tests passed on default and software GL, including explicit
adaptation and fixed override. Sustained performance remains unverified.

## CSB D1C closed fakewall viewport

The original-media route test checks map 0 (14,6,E) facing the closed
fakewall at (15,6). All 30,464 indexed pixels match Tsugaru. The
controlled pose does not establish interaction or traversal.

## CSB Modern scaled startup allocation

The wide presenter now chooses its initial scale before opening the
viewport. It allocates only the selected scene targets, and retries at
70 percent if native allocation fails during adaptive startup. The scaled
viewport API rejects invalid scales. F31E/J live SDL and Modern GL tests
passed on default and software GL. The original-media benchmark opened
at 70 and 100 percent. Low-memory GPU failure recovery remains untested.

## CSB G550 Serpent Staff

GPT-6.3 Astra authored a Bob Serpent Staff with the red eye and coiling
serpent visible in the original G550 contour. Geometry, export, original
floor data and F31E/J Modern GL passed on default and software GL. The
wide projectile test also admits its fixed object aspect. Natural throws
and close views remain to be reviewed.

## CSB creature teleporter floor-sensor landing

F0267 uses F0163/F0164 directly for a levitating C23, bypassing
generic floor-sensor processing. One isolated C03 corridor target now
accepts Chaos without activating the sensor. The tick suite passed 5,189
checks and 452 F31E/J integer-dispatched probes passed. Controlled probes
relocate an original sensor and inject C01. Mixed chains and cross-map
landings remain guarded.

## CSB two silent relative teleporters

F0267 repeats the teleporter loop before linking a levitating C23 group.
The bounded implementation follows two silent relative same-map C01s
into an empty corridor and combines their rotations. The local tick
suite passed 5,210 checks. The F31E/J original-dungeon probes passed
484 dispatched cases, including 32 new controlled two-hop cases.
Mixed chains, audible or absolute links, pits and cross-map destinations
remain guarded. Natural timing and lethal outcomes remain unverified.

## CSB G529 Sceptre of Lyf

GPT-6.3 Astra authored a Bob model from the original G529 contour.
DUNGEON.C G0237 maps weapon 42 to aspect 30, and DUNVIEW.C G0209
and DEFS.H M612 select G529. G0238 and F0142 retain it in flight.
The F31E M564 name at index 66 confirms the identity.

Seven closed parts match the 73 by 9 native pixel centres in both
editions after excluding the black cast shadow. Depth and finish are
inferred. Deterministic export and six focused geometry, floor and flight
tests passed on default and software GL. Natural throws remain open.

## CSB two-hop absolute teleporter rotation

F0262 sets absolute direction or adds relative rotation at each link.
The second absolute C01 now supersedes the first rotation. The local
suite passed 5,258 checks and 96 additional controlled F31E/J probes
covered absolute and relative combinations. Audible and longer chains
remain guarded.

## CSB Modern masonry frame surface mapping

The source-backed front frame mesh includes returns and lintels.
Their front-projected XY material coordinates collapse on side faces.
Modern now projects shared masonry on the dominant geometric plane and
uses the same derivatives for the normal-map tangent frame. The GPU
projection test covers both orientations of all three planes. It and
the F31E/J wall and Modern GL tests passed with default and software GL.
The appearance of individual returns in natural encounters remains open.

## CSB G531 Dragon Spit

GPT-6.3 Astra authored a Bob model using the original 49 by 4 contour
and flared head. Weapon 41 maps to aspect 32 and M564 name 65. Both
F31 editions retain the source color fields before lighting, excluding
the cast shadow. Depth and finish are inferred. Geometry, export, original
floor objects and staged flight passed six focused tests on default and
software GL. Natural throws and close views remain open.

## CSB F31J D2 portcullis and button

The controlled map 0 (16,6,E) pose checks the closed portcullis and side
button against Tsugaru. F31J has zero differences across 30,464 indexed
viewport pixels. The extracted-media route suite passed. Operation and
traversal remain unverified.

## CSB Modern depth-of-field visibility

The autofocus proxy now samples upper-body triangle interiors and tests
their projected depth against the completed scene on the GPU. Hidden
creatures no longer pull focus when their sampled surfaces fail the depth
test. Eight samples per subject bound work, and the 1 by 1 focus target
avoids a CPU readback. A GPU test covers hidden, visible, cleared and empty
candidate cases. The focused DOF, F31E/J Modern and wall tests passed on
default and software GL. The proxy still approximates the eyes and may miss
a small visible part of a heavily occluded creature.

## CSB F31J D1C framed portrait

The controlled map 0 (19,1,N) portrait matches Tsugaru at all 30,464
indexed viewport pixels. The extracted-media route suite passed. Natural
routing and interaction remain unverified.

## CSB G564 Horn of Fear

GPT-6.3 Astra authored a Bob model from the original G564 contour.
DUNVIEW G0209 maps weapon subtype 43 to the graphic and M564 name 135.
Both F31 editions retain the contour and dark opening before lighting.
Geometry, export, original floor and staged flight passed six focused
tests on default and software GL. Depth and finish are inferred.

## CSB two-hop teleporter sounds

F0267 requests BUZZ for each audible C01 before applying its rotation.
The bounded two-hop route now retains both targets and requests their sounds
in order. The local suite passed 5,450 checks. Both original editions
passed 256 additional controlled direction, absolute and sound combinations.
Longer routes and other destination effects remain guarded.

## CSB F31J D1C closed fakewall

The controlled map 0 (14,6,E) pose matches Tsugaru at all 30,464
indexed viewport pixels. The extracted-media route suite passed.
Interaction and traversal remain unverified.

## CSB Modern resolution-independent UV frame

The tangent and wall parallax Jacobian checks now use a relative
degeneracy threshold, allowing small valid derivatives at high resolution.
Focused wall parallax, frame projection and F31E/J Modern GL tests passed.
A dedicated high-resolution visual comparison remains open.

## CSB G530 Wand and Teowand

GPT-6.3 Astra authored a shared Bob model for subtypes 35 and 36.
The original floor contours match in both editions. Inventory colors
distinguish the two weapons. Geometry, export, original floor and staged
flight passed six focused tests on default and software GL. Depth is
inferred. Natural throws and close views remain open.

## CSB two-hop pit landing

F0267 checks levitation after the teleporter loop. Two-hop Chaos routes
now admit pit endpoints. The local tick suite and 1,092 controlled F31E/J
probes passed. Cross-map and longer routes remain guarded.

## CSB G537 Eye of Time and Stormring

GPT-6.3 Astra authored a shared Bob ring from the six by three pixel
original contour. The inventory icons differ. Both editions passed
geometry, export, original floor and staged flight tests on default and
software GL. The flight test uses cell 1. Natural throws remain open.

## CSB F31J five runtime routes

Five additional runtime command routes match paused Tsugaru captures at
all 30,464 indexed pixels each. The extracted-media route suite passed.
These poses do not establish parity for the complete campaign.

## CSB two-hop plain-door landing

F0267 links the group after the teleporter loop. The isolated C00
door guard also applies to the two-hop route. Local tick tests and
controlled F31E/J dungeon probes passed. Longer routes remain guarded.

## CSB two-hop levitating sensor landing

F0267 links levitating C23 through F0163 without generic F0276 sensor
processing. The isolated C03 guard now applies after two hops. The
local tick suite and controlled F31E/J dungeon probes passed.

## CSB G581 complete Firestaff

GPT-6.3 Astra authored the charged Firestaff in Bob from the original
G581 contour. Its bright core and flames are static. Geometry, export,
original floor and staged flight passed on default and software GL.
Natural throws and close views remain open.

## CSB later F31J route coverage

Ten further runtime command prefixes match Tsugaru-validated indexed
rasters. The private 30-frame comparison found zero differences across
913,920 pixels. The extracted-media route regression passed.

## CSB two-hop inert teleporter endpoint

The bounded route now accepts an isolated C01 that is closed or excludes
creatures. Local tick tests and controlled F31E/J dungeon probes passed.

## CSB F31J stair and wall camera poses

Seven representative camera overrides match Tsugaru-validated indexed
rasters. The private 14-pose comparison found zero differences across
426,496 pixels. The route test passed. These overrides establish static
composition and do not establish saved-state replay.

## CSB G577 Magnifier

GPT-6.3 Astra authored the Bob model from the original contour, excluding
the cast shadow. The lens is opaque. Geometry, export, original floor and
staged flight passed on default and software GL. Close views and natural
throws remain open.

## CSB F31J northern corridor poses

Eight representative camera overrides match Tsugaru-validated indexed
rasters. All 20 captured frames matched across 609,280 pixels. The route
regression passed. These static poses do not establish saved-state replay.

## CSB two-hop self-targeting teleporter endpoint

F0267 applies the second rotation and breaks when C01 targets itself.
Local tick tests and controlled F31E/J dungeon probes passed.

## CSB F31J southern turn poses

Three additional static turn poses match Tsugaru-validated indexed
rasters. Six captured frames matched across 182,784 pixels. The focused
route regression passed. Saved-state replay remains unverified.

## CSB three-hop self-targeting endpoint

Two silent C01 predecessors may reach a self-targeting third C01.
Local tick tests and controlled F31E/J dungeon probes passed.

## CSB G576 Lock Picks

GPT-6.3 Astra authored a Bob case and clasp from the original contour,
excluding its cast shadow. The case depth is inferred. Geometry, export,
original floor and staged flight passed on default and software GL.
Natural throws and close views remain open.

## CSB F31E extended runtime routes

Ten representative prefixes cover both editions. All 29 F31E captures
matched Tsugaru across 883,456 indexed pixels. The route test passed.

## CSB F31E fakewall and stair poses

Five static poses match Tsugaru-validated indexed rasters. All eight
sampled captures matched at 30,464 pixels each. The route test passed.

## CSB generic teleporter traversal

F0267 permits up to 999 C01 moves. The preview accumulates rotation and
ordered BUZZ targets across the chain before committing. Local tick tests
and 1,106 controlled F31E/J probes passed. Cross-map and other effects
remain guarded.

## CSB G574 Choker

GPT-6.3 Astra authored the black band and blue setting in Bob. Both
original contours match before lighting. Geometry, export, original floor
and staged flight passed on default and software GL. Depth and finish are
inferred. Natural throws and close views remain open.

## CSB F31J ornament poses

Three additional wall poses match live-palette Tsugaru captures. All 11
sampled frames matched across 335,104 pixels. The route test passed.

## CSB multiple kinetic projectiles

F0266 scans up to four distinct occupied cells in order. The local tick
suite and 34 F31E/J controlled probes passed. Same-cell chains remain guarded.

## CSB F31J fakewall runtime movement

Three runtime route suffixes matched fresh Tsugaru captures at 91,392
pixels. The focused original-media route test passed.

## CSB G572 Rabbit's Foot

GPT-6.3 Astra authored the Bob charm from both original contours. Geometry,
export, original floor and staged flight passed on default and software GL.
The shape and finish are inferred. Natural throws and close views remain open.

## CSB F31J upper stair runtime route

Six further prefixes match fresh Tsugaru captures. All 19 movement frames
matched across 578,816 indexed pixels. The route test passed.

## CSB G571 Rope

GPT-6.3 Astra authored the coiled Bob rope from both original contours.
Geometry, export, original floor and staged flight passed on default and
software GL. Height and texture are inferred. Natural throws remain open.

## CSB same-cell kinetic projectile scans

The F0266 preview admits bounded lists of kinetic projectiles in one cell.
The synthetic mixed-four case and 36 existing F31E/J probes passed.

## CSB interleaved kinetic projectiles

F0266 follows same-cell and distinct-cell C14s in list order.
The local mixed fixture and 38 controlled F31E/J probes passed.
Cross-map and explosive combinations remain guarded.

## CSB G563 Mirror of Dawn

GPT-6.3 Astra authored the Bob mirror from the original contour. Geometry,
export, original floor and staged flight passed on default and software GL.
Depth and finish are inferred. Close views and natural throws remain open.

## CSB G557 Moonstone

GPT-6.3 Astra authored the Bob Moonstone from both original contours.
Geometry, export, original floor and staged flight passed on default and
software GL. Depth and finish are inferred. Natural throws remain open.

## CSB F31J north corridor runtime route

Five further prefixes matched Tsugaru. All 23 captured frames matched
across 700,672 indexed pixels. The route test passed.

## CSB G558 Hellion and Feral pendants

GPT-6.3 Astra authored a shared Bob model from the original contour.
Both names retain their own inventory icons. Geometry, export, original
floor and staged flight passed on default and software GL. Depth is
inferred. Close views and natural throws remain open.

## CSB F31J lateral and backward movement

Runtime strafe and backward route suffixes matched Tsugaru across 14
frames and 426,496 pixels. The focused original-media route test passed.

## CSB teleporter with ordinary objects

F0267 now accepts a teleporter followed by a bounded, validated list of
ordinary objects. ReDMCSB reads the first teleporter and preserves the
remaining list when linking a levitating group. The focused runtime test
passed. Controlled original-map probes in both editions verified that the
object remains linked before the group. Other owners and cross-map
teleportation remain open.

## CSB Modern motion blur on sloping surfaces

Motion blur now compares each tap against a local projected depth plane.
The smaller one-sided slope prevents a silhouette depth jump from being
treated as a surface slope. GPU tests covered positive and negative slopes
and depth discontinuities. The focused Modern original-media tests passed
for F31E and F31J. Moving-camera visual review remains open.

## CSB G562 and G578 Magical Boxes

GPT-6.3 Astra authored a shared Bob case with separate colored settings.
The original contours match after excluding the cast shadow. Geometry,
mirrored floor poses and staged flight passed on default and software GL.
Depth and finish are inferred. Close views and natural throws remain open.

## CSB F31E lateral and backward movement

The F31E runtime strafe and backward route matched 14 Tsugaru frames
across 426,496 indexed pixels. The focused route regression passed for
both editions.

The depth-plane GPU fixture also sampled a synthetic 5x5 depth texture,
including a discontinuity and an image boundary. Both wide original-media
GL tests passed with the revised shader.

## CSB creature drops through transit squares

F0186/F0188 resolve the F0267 destination before linking dropped objects.
Only the final square receives the arrival sensor. The local regression
checks that a transit C004 stays untouched and failed on the baseline.
Original F31E/J group-record probes passed. Natural drop routes and further
transit combinations remain open.

## CSB Modern atmospheric light paths

Torch illumination now attenuates along the flame-to-surface path.
Volumetric scattering includes both the flame-to-sample and sample-to-eye
paths. GPU tests verified exponential transmission and multiplication across
split paths. F31E/J armour and wide-scene tests passed. Natural scene
appearance and the cost with many torches remain open.

## CSB G539 Ashes

GPT-6.3 Astra authored a Bob ash pile from the original contour, distinct
from the intact creature skeleton. Geometry, export, original floor and
staged flight passed on default and software GL. Height and grain are
inferred. Close views and natural throws remain open.

## CSB F31 imaginary fakewall traversal

Both editions allow passage through the visually closed imaginary fakewall
at the tested coordinates. The native command and viewport matched Tsugaru
at 30,464 pixels per edition. CLIKMENU.C F0366 distinguishes imaginary walls.

## CSB F31J solid-wall collision after imaginary wall

The native route crossed the imaginary wall, advanced and turned like
Tsugaru. Four captured frames matched across 121,856 pixels. The next
forward command was rejected at the solid wall without an output frame.

## CSB G540 Bones

GPT-6.3 Astra authored a shared Bob model for junk entries 5 and 52.
The contour matched 1,452 of 1,600 source pixel centers. Geometry, export,
original floor and staged flight passed on default and software GL.
The rib placement and depth are inferred. Close views and natural throws
remain open.

## CSB Modern post-processing timing

A controlled F31E corridor with temporal AA and motion blur measured
50.77 ms median shared completion at 3840x2160 native and 69.37 ms
at 7680x2160 with 70% scene scale. These three-frame samples used
Mesa radeonsi on the local AMD system. They do not establish sustained
frame pacing or 60 Hz. Natural scenes with multiple torches remain open.

## CSB F31J portcullis collision

After crossing the imaginary wall, the native route reached the closed
portcullis and rejected the next step as in Tsugaru. Four frames matched
across 121,856 pixels. The focused route regression passed.

## CSB G573 Corbum and Zokathra Spell

GPT-6.3 Astra authored a shared Bob model for G573. The earlier Corbum
fixture incorrectly used G572 Rabbit's Foot and is now corrected. The
contour and sparks matched 240 source pixel centers in both editions.
Geometry, export, original floor and staged flight passed on default and
software GL. Facet depth and colors are inferred. Close views and natural
throws remain open.

## CSB DSA cross-map creature carried drops

DSA TELEPORTPARTY now admits bounded distinct carried-object chains for
the supported bare-square nonfixed group case. The local regression
checks sequential drop RNG and F0194/F0195 handoff. Six assertions failed
on the baseline and passed after the fix. Original F31E/J group-record
probes passed. A natural TELEPORTPARTY chain and further sensor cases
remain open.

## CSB projectile grace events during ordered scans

F0266 now skips independently owned C48 grace events while resolving
supported kinetic C14s in intrusive-list order. The focused suite passed
6,160 checks, including all 16 grace masks for four projectiles. The baseline
failed 71 assertions. Related F31E/J group-record probes passed. Natural
combat timing and magical projectiles remain open.

## CSB magical projectile grace events

Ordered F0266 scans now also skip C48-owned magical C14s. All 16 grace
masks passed in the focused 6,160-check suite. The previous runtime failed
75 cases. Related F31E/J group-record probes passed. Natural magic combat
remains unverified.

## CSB G514 shared amulets

GPT-6.3 Astra authored the Bob chain and bezel around the shared DM1 gem.
The four source entries use the same geometry. At 8x8 subsamples the
model covered all 105 original cells and 57 additional cells. CSB floor,
flight, normal and original-media GL tests passed. DM1 amulet CPU and GL
tests passed with the shared builder. Depth and extra coverage are inferred.
Close views and natural throws remain open.

## CSB mixed projectile scans with floor objects

F0266 now traverses ordinary floor objects alongside supported kinetic
and slime projectiles, preserving C48 grace ownership. The focused
10,000-check suite passed with mixed ordering and grace masks. Related
F31E/J group-record probes passed. Exploding spells and natural combat
remain open.

## CSB F31 new dungeon handoff

The F31 C200 entrance now initializes the original dungeon through the
new-game path, with an empty party at the header pose. MINI remains
available through explicit save loading. The focused F31E/J original ZIP
routes passed through the first mirror, DEMA resurrection and MINI reload.
The packed archive launch test also passed. The larger legacy handoff test
failed and crashed on the unchanged baseline in this environment, so its
remaining coverage is still open.

## CSB adjacent fireball impact

The bounded F0266 scan now resolves a single adjacent destination fireball
through the existing F0217/F0213 impact path. The local accumulator suite
passed 10,002 checks, including source-square explosion placement and
surviving group relocation. The prior runtime failed the new regression.
Controlled F0217 group probes passed with both original F31 dungeon records.
Lethal bursts and natural combat remain unverified.

## CSB G517 and G561 keys

GPT-6.3 Astra authored the Bob blade profile with two unequal teeth.
The shared beveled bow retains the two shaft contacts required by DM1.
CSB fits the mesh separately to the two F31 silhouettes and uses distinct
source-selected palettes. Shared geometry, floor mapping, both original
F31 GL routes and wide flight passed on default and software GL. The DM1
key CPU and GL tests passed with the shared builder. Depth and surface
detail are inferred from the source images.

## CSB adjacent lightning impact

The same bounded scan now admits a single adjacent lightning projectile.
The focused suite passed 10,004 checks, including the reduced lightning
attack and source-square explosion. Controlled original F31E/J F0217
group probes passed. Lethal lightning and natural combat remain open.

## CSB adjacent poison bolt impact

The bounded scan also resolves an isolated adjacent poison bolt.
The focused suite passed 10,006 checks, including the reduced poison
burst at the source square. Controlled original F31E/J group probes
passed. Lethal poison and natural combat remain open.

## CSB Modern thin object contact lighting

The floor contact ellipse previously shaded every upward-facing surface
within 0.015 tile of the floor, including the metal face of the object
casting it. The renderer now restricts this term to dungeon geometry
and decals. Torch shadows and the separate screen-space pass are unchanged.

The F31E/J GL regression decodes G503 and G582 and uses the original
palette with the three floor coin variants. A controlled overhead camera
looks down along negative Y. An extra offscreen copy of one triangle
moves the contact ellipse clear of the test area without changing the
visible geometry. A separate empty floor verifies the face is visible.

Before the fix, moving the ellipse changed RGB values at 2,449, 756 and
2,449 of 2,449 interior pixels for subtypes 6, 7 and 8 on the default
GPU. Afterward the face remained identical for each subtype. The floor
still changed at 5,891 pixels outside the rim. Software GL also kept
the face stable and changed 6,083 floor pixels. The F31 footprint decal
regression passed. These close-ups do not measure natural viewing distance
or contact between stacked objects.

## CSB G503 and G582 coins

GPT-6.3 Astra authored the Sar, Silver and Gor stamps in Bob on the
shared milled coin. The source selects the three designs and palettes.
F31E/J floor and wide flight GL tests passed on default and software
rendering, and DM1 coin CPU and GL tests passed. The source metal
contours matched at a 25-degree tilt. Stamp relief is inferred.

## CSB Modern depth of field on sloping surfaces

Aperture samples now compare against the local projected depth plane.
The GPU regression accepts a sloping plane and rejects a depth step.
The flat-depth comparison failed the plane case. The corrected test
and original F31E/J GL routes passed on default and software GL.
Natural focus transitions and physical display review remain open.

## CSB F31 candidate identity and statistics

The native candidate panel now draws C553 identity and C550 through C552
statistics and C555 load using the live candidate ordinal. The rename
dialog retains its own text. Focused F31E/J original ZIP routes passed
identity and foreground checks; both failed with the old compositor.
Candidate slot icons and right-side controls remain incomplete.

## CSB adjacent poison cloud impact

The bounded scan resolves an isolated adjacent poison cloud through
F0217/F0213. The focused suite passed 10,008 checks, including the
centered C007 burst at the source square. Controlled original F31E/J
group probes passed. Natural cloud timing and lethal effects remain open.

## CSB F31 candidate body slots

The candidate compositor draws F0291 slots before the C040 overlay.
F31E/J original ZIP routes passed independent frame and icon decoding
checks for all six body slots. Both failed before the change.
Right-side controls and the complete panel comparison remain open.

## CSB G505 waterskin

GPT-6.3 Astra authored a Bob strap around the shared sewn DM1 pouch.
F31E/J floor and wide-flight GL tests and DM1 waterskin CPU and GL tests
passed. Default and software GL passed. The tilted contour differed at
11 of 520 sampled points after excluding the source shadow edges.
Strap depth is inferred from the source image.

## CSB attacking group teleports

F0267 now clears attack aspects and source attack events when an
attacking group teleports through the supported C01 route. The focused
suite passed 10,728 checks across 180 one-hop variants. The baseline
failed 177 assertions. Controlled closed-teleporter probes passed with
both original F31 dungeon records. Natural attacking teleports remain open.

## CSB focused CI regressions

The Unix CI matrix now runs the self-contained runtime, render extent,
shared item and depth-of-field checks. All four passed locally without
configured game media. The GL check can skip when no context is available.

## CSB F31 candidate controls

The first candidate initializes the spell caster and the candidate panel
hatches the original spell and action control zones. F31E/J focused routes
passed the control checks. The F31J Tsugaru comparison matched the spell,
action and movement regions. The original-media walk and route viewport
tests also passed against the recorded emulator hashes.

## CSB two-hop attacking group regression

The focused suite passed 11,496 checks including 256 two-hop attack
rotation and sound variants. Original F31E/J closed-teleporter probes
passed. Natural attacking teleports remain unverified.

## CSB G501, G579 and G567 flasks

GPT-6.3 Astra fitted a Bob lip and grooved cork to the shared DM1 flask.
F31E/J original-media floor and GL tests and DM1 potion CPU/GL tests passed
on default and software GL. The sampled contour matched within one pixel.

## CSB three-hop attacking group regression

The focused suite passed 11,499 checks including a three-hop audible
teleporter chain. Both original closed-teleporter probes passed.

## CSB G527 corn

GPT-6.3 Astra added three folded Bob leaves to the shared DM1 cob.
All 270 sampled front contour points matched both F31 editions after
excluding shadow. Floor and projectile GL, shared geometry and DM1 food
CPU/GL checks passed on default and software GL. Leaf depth is inferred.

## CSB G525 cheese

GPT-6.3 Astra added a Bob wax cap to the shared DM1 cheese wheel.
The source silhouette matched 434 of 435 samples in both editions.
Original floor and wide-flight GL and DM1 food CPU/GL tests passed.
Wax depth and natural throws remain open for visual review.

## CSB F31 candidate cursor

Original-mode candidate panels can composite the authenticated F31 arrow
from the local CHTWE/J executable. The host cursor remains available when
the executable is absent or invalid. Focused F31E/J tests passed raster
and tamper checks. Other F31 cursor states remain open.

## CSB G526 apple

GPT-6.3 Astra added a hooked Bob stem and two leaves to the shared fruit.
The front contour matched 247 of 247 samples in both editions after
excluding shadow. Original floor and flight GL and DM1 food CPU/GL tests
passed. Leaf depth and natural play remain open.

F0282 now restores the arrow when no leader exists. Both original-media
focused routes passed the cursor transition regression.

## CSB F31 recruitment messages

F0282 now publishes the native name and localized confirmation suffix
through the CSB text owner. Original F31E/J routes passed message and
color checks. Full interactive text timing remains open.

## CSB G524 bread

GPT-6.3 Astra authored a Bob cut loaf using the shared scored style.
All 432 sampled front contours matched both original editions after
excluding shadow. Floor and flight GL and DM1 food CPU/GL tests passed.
Depth and scoring remain inferred pending natural visual review.

## CSB G569 Worm Round

GPT-6.3 Astra authored a Bob ring with an open bore, green cut face and
red shell. All 690 sampled contour points matched both editions.
Floor and flight GL and DM1 food CPU/GL tests passed. Bore depth and
folds are inferred and natural throws remain open.

## CSB G570 Screamer Slice

GPT-6.3 Astra authored the cut face, blue rim and dimpled skin in Bob.
All 504 sampled silhouette points matched both editions. Floor and flight
GL and DM1 food CPU/GL tests passed. Thickness and dimples are inferred.

F0282 cancellation now closes the first candidate's spell panel when
the caster is cleared. F31E/J passed cancel, reopen and resurrection.

## CSB G504 Shank

GPT-6.3 Astra fitted a Bob bone and cut face to the shared roast.
All 253 sampled silhouette points matched both editions. Floor and flight
GL and DM1 food CPU/GL tests passed. Joint depth remains inferred.

## CSB G565 Dragon Steak

GPT-6.3 Astra authored the 3,328-triangle closed steak mesh. All 250
silhouette samples matched both editions. Floor and flight GL and DM1
food CPU/GL tests passed. Reverse and depth remain inferred. The eight
food objects now have sampled contour checks.

## CSB G502, G559 and G560 loose gems

GPT-6.3 Astra fitted a shared Bob cut to the three source palettes.
All 88 sampled contour points per gem matched both editions. The G514
bezel retained its byte-identical compact gem. CSB floor and flight GL
and DM1 amulet CPU/GL tests passed. Gem depth remains inferred.

## CSB G566 and G567 round flasks

GPT-6.3 Astra replaced the generic round flask profile with a Bob model.
The original-media audit found 48 degenerate triangles per old round
bottle across ten routes. The replacement removes them and matches
256 sampled silhouette points per aspect and edition. Floor, wide flight
and DM1 potion CPU/GL tests passed. Depth remains inferred.

F0282 resets the last party movement time on first recruitment.
F31E/J passed the focused stale-time regression.

## CSB G570 distance detail

GPT-6.3 Astra authored a Bob distance mesh with 608 versus 6,272
triangles for F31 C14 at D2 and beyond. The near mesh and C21 remain
unchanged. Both meshes matched all 504 front silhouette samples in E/J.
Projected near/far IoU was 96.8 percent or better at four angles.
Controlled GL verified the D1/D2/D1 switch and restoration. CSB and DM1
tests passed. The isolated placement benchmark improved, but does not
measure game frame rate. Natural transitions remain open.
Post-recruit turns and strafe passed in both original F31 routes.

## CSB G569 distance detail

GPT-6.3 Astra authored a 768-triangle C14 mesh versus 5,888 near.
The bore and eight material bands remain. Both meshes matched 690
silhouette samples per edition. Controlled GL verified D1/D2/D1 restoration.
CSB and DM1 tests passed. Moving-packet CPU time improved in an isolated
benchmark. Natural transitions and sustained frame times remain open.

F0280/F0282 now stage and commit supported weapon and armour items.
Focused F31E/J tests use the original object tables with injected
equipment and check occupied slots and malformed chains.

## CSB Bob export cap indexing

Corrected generated cap-centre indexing before subsequent OBJ objects.
All 54 exports were audited. Six models used generated centres, and
only the round flask had subsequent objects. All six passed edge
pairing, positive volume, nonzero area and vertex usage checks. The
flask bounds regression failed before the fix. F31E/J and DM1 tests passed.

## CSB G527 distance detail

GPT-6.3 Astra authored a 704-triangle C14 mesh versus 4,820 near.
Both matched 270 silhouette samples per edition. The cob and leaves
passed closed-volume checks. Controlled GL verified the D1/D2/D1 switch
and exact near restoration. CSB and DM1 tests passed. Natural transitions
and sustained performance remain open.
F0280/F0388 action-hand flags and previous acting state now follow the source on supported recruitment. F31E/J passed original and injected equipment checks.

## CSB G525 distance detail

GPT-6.3 Astra authored a 864-triangle C14 mesh versus 4,184 near.
The far mesh matched all 435 silhouette samples. Controlled GL verified
the detail switch and exact near restoration. CSB and DM1 tests passed.
Natural transitions and sustained frame times remain open.

## CSB G565 distance detail

GPT-6.3 Astra authored an 880-triangle C14 mesh versus 3,328 near.
Both matched 250 silhouette samples per edition. Controlled GL verified
the detail switch and exact near restoration. CSB and DM1 tests passed.
Natural transitions and sustained frame times remain open.
F0282 reincarnation now maps source RNG stat indices to runtime storage. A fixed-seed F31E/J regression passed after failing on the baseline.

## CSB G498 chest distance detail

GPT-6.3 Astra authored a 672-triangle C14 chest versus 3,000 near.
Controlled GL verified D1/D2/D1 restoration in both editions. CSB and
DM1 chest tests passed. Side views in natural play remain open.
F0304 preserves nonmagical maximum mana above 900 during Fighter and Ninja level-ups. F31E/J passed controlled level-up regressions.

## CSB G504 distance detail

GPT-6.3 Astra authored a 918-triangle C14 Shank versus 2,968 near.
Both matched the 253 silhouette samples in E/J. Controlled GL verified
the detail switch and exact near restoration. CSB and DM1 tests passed.
Natural throws and sustained performance remain open.

## CSB Modern panoramic framebuffer dimensions

The F31 source projection and HUD remain calibrated to the drawable. The
panoramic frame now reports the same independently rounded internal dimensions
as the GL renderer and rejects extents outside its allocation budget. The
local regression covers 4K, 32:9, odd dimensions and every 50–100% scale.
The original-media E/J panoramic GL tests passed with software OpenGL.
Physical-display performance remains unmeasured by these tests.

## CSB G526 apple distance detail

GPT-6.3 Astra authored a 736-triangle far mesh versus 2,900 near.
Both editions matched 247 silhouette samples. The overhead test confirms
both leaves and stalk remain visible. Controlled GL verified D1/D2/D1
restoration. CSB shared-item and DM1 food CPU/GL tests passed.
Natural throws and sustained performance remain open.

## CSB G524 bread distance detail

GPT-6.3 Astra authored a 936-triangle far mesh versus 2,376 near.
Both editions matched 432 silhouette samples. Overhead tests verified
three recessed crust scores. Controlled GL verified D1/D2/D1 restoration.
CSB shared-item and DM1 food CPU/GL tests passed. Natural throws and
sustained performance remain open.

## CSB Modern high-resolution output benchmarks

The original F31 scene probe now accepts `--bench-4k`,
`--bench-32-9` and their `-shared` variants. The shared variants avoid CPU
readback and synchronize each frame with GL. The readback variants include
the transfer. Both exclude HUD composition and window presentation.

On the local AMD Radeon integrated GPU using Mesa, five synchronized shared
frames gave median times of 61.25 / 35.11 ms at 100 / 70% scene scale for
3840x2160 and 148.76 / 64.45 ms for 7680x2160. Readback medians were
67.73 / 42.96 ms and 160.23 / 83.03 ms respectively. These short samples
use one original scene and do not establish sustained real-time performance.

## CSB G566/G567 round bottle distance detail

GPT-6.3 Astra authored a shared 768-triangle far mesh versus 2,048 near.
Both editions matched 256 silhouette samples per bottle. Ten subtypes
passed controlled D1/D2/D1 restoration, with distinct source palettes.
The CSB original-media GL and shared-item tests and DM1 red-potion CPU/GL
tests passed. The G505 waterskin and long flasks retain separate models.
Natural throws and sustained performance remain open.

## CSB Modern temporal output benchmark

The high-resolution probe now enables the viewport's temporal AA, motion
blur and depth-of-field settings and primes history before timing. The
previous measurements above used the raw renderer defaults.

On the same AMD integrated GPU, five synchronized shared frames measured
86.24 / 41.21 ms median at 100 / 70% for 3840x2160 and
178.32 / 79.09 ms for 7680x2160. Readback measured 87.44 / 45.72 ms
and 186.85 / 92.72 ms. This static source packet has no moving actors,
HUD or window presentation. It does not measure full gameplay throughput.

## CSB G505 waterskin distance detail

GPT-6.3 Astra authored a 968-triangle far mesh versus 2,048 near.
Both editions retained the full strap and closure in controlled views.
The source silhouette test matched 520 far samples excluding the shadow.
Controlled GL verified D1/D2/D1 restoration. CSB original-media GL,
shared-item and DM1 waterskin CPU/GL tests passed. Natural throws and
sustained performance remain open.

## CSB cross-map party scent

ReDMCSB MOVESENS.C F0267 restores the source current map before its
F0317 strength updates, while the appended scent stores the destination
map. Runtime updates now use the source map for both lookups. A synthetic
cross-map teleporter and the original F31E MINI pit from map 0 (4,20) to
map 1 (14,27) passed. The original fixture produced 30/30 strength on
the matching source entries. Both tests failed on the previous code.
The full runtime accumulator regression also passed. F31J MINI is too small
for this original-media pit fixture. Natural monster tracking across maps
remains unverified.

## CSB Modern live viewport output benchmark

`--bench-live-4k` and `--bench-live-32-9` exercise the actual panoramic
viewport, including bundled PBR/HDR assets when available, temporal AA and
motion blur. They use the same original map-0 pose (5,4), east, in both
editions. Each scale primes history and times five GPU-synchronized frames.
The measurement includes viewport preparation and drawing, excluding HUD,
window presentation and gameplay simulation.

On the local AMD Radeon integrated GPU, F31E median milliseconds at
100/85/70/55% were 58.72/52.13/38.48/26.23 at 3840x2160 and
157.21/131.72/85.78/45.58 at 7680x2160. F31J measured
59.46/53.60/34.26/27.16 and 147.03/125.16/89.00/45.11.
These short static samples do not establish sustained gameplay performance.

## CSB G540 Bones at C14

Both F31 editions select the same 80 by 20 source graphic (2ac60ef8)
for C10 subtypes 5 and 52. The distant Bob mesh keeps all 25 components,
including the unchanged skull, with 1,388 triangles instead of 2,020.
The near packet stayed byte-identical. Direct overhead tests verified
eleven rib positions, ten gaps and the two recessed eye sockets.

The comparison excluded 175 black samples because black represents
both shadows and recesses. The near mesh matched 1,359 of the remaining
1,425 silhouette positions. The distant mesh matched 1,360. Projected
near and distant silhouettes overlapped by 95.1% to 96.5% across four
angles. The remaining contour differences are visible in the thin bones.

Both subtypes submitted 6,060, 4,164 and 6,060 vertices at D1, D2 and D1.
Both GL paths restored D1 exactly. D2 changed 4,185 pixels on default GL
and 4,163 on software GL. Alternating all 25 fixed item types preserved
shape and texture identities on the floor and in flight. All 63 prior
exports were unchanged. The DM1 item and waterskin CPU and GL tests passed.

Three local runs of 2,000 moving placements measured median floor
packet CPU time of 3.28 microseconds nearby and 2.08 at distance.
Flight took 7.90 and 5.63 microseconds. The timings exclude GPU drawing.

## CSB shared door PBR probe coverage

The optional original-media probe indexed eight doors through a seven-entry
array. It also expected shared iron maps to affect the three intact authored
door materials. The probe now enumerates all eight source surfaces explicitly
and checks the expected shared-map response separately from authored materials.

The registered F31E and F31J shared PBR tests passed locally on software GL.
They exercise constant source UVs for all eight surfaces, failed-load retention
and source restoration. They do not establish natural door motion or visual
parity with an emulator.
### F31J spell failure messages

F31J F0410 now prints the original Japanese failure fragments into the
persistent C015 message area. SPELFAIL.C MEDIA689 and TEXT.C F0819 own
the Shift-JIS suffixes and the separate name print. F0408 still clears
the incantation for meaningless or practice failures and retains it when
a flask or magic map is missing. F31E retains its English path.

The focused original-media spell probe checks the public cast and rune
paths, including the F31J meaningless-spell message against the native
fragment sequence. All five Japanese suffix byte strings also match
CHTWJ.EXP. The probe does not establish glyph appearance without the
authorized FM Towns font ROM or cover every failure reason through live
input. The full handoff suite has unrelated existing failures on this
checkout, including C436 resume and map presentation.

## CSB G549 Stick at C14

Both original F31 editions decode G549 to the same 60 by 11 graphic
(db4583f9). The distant Bob model keeps all shaft and spur sections
with 12 and 8 sides respectively. It reduces the triangle count from
2,008 to 960. Both models cover the same 160 source pixel centres,
including the two dark pixels inside the fork and excluding cast shadow.
Projected silhouette overlap ranged from 95.7% to 98.0% at four angles.
All 64 prior exports and the near mesh packet remained byte-identical.

The fixed projectile dispatch now sends C05 subtype 33 to the mesh
when F0142 selects G549. Wide admission alone had left this flight on
the raster path. On both editions, the GL probe submitted 6,024, 2,880
and 6,024 vertices at D1, D2 and D1 on the floor and in controlled flight.
Both default and software GL restored the near frames exactly and drew all 180
floor objects. DM1 item rendering passed on CPU and both GL paths.

Three runs of 2,000 placements measured median floor packet CPU time
of 2.89 microseconds nearby and 1.47 at distance. Flight took 7.47
and 3.69 microseconds. These timings exclude GPU drawing.

## CSB Rock and Flamitt flight submission

F0142 resolves the Rock (C05 subtype 30, G546) and Flamitt (subtype 3,
G536) as object projectiles. Their floor meshes were already available,
but the fixed flight dispatch still used the raster fallback. Both now
use their existing Bob meshes in the source-framed and wide scene paths.

The original F31E/J GL probes passed on default and software GL. In a
controlled visible lateral cell, primitive queries reported 1,540 extra
primitives for the Rock and 1,576 for the Flamitt relative to the empty
scene. Before the fix the Rock added only 84. The test also checks visible
pixels. Natural throws, rotation and close-up motion remain unreviewed.

## CSB G511 shared sword at C14

The two original F31 editions agree on G511 (8021beb4) and G479
(8d297a39). The Bob mesh retains all five grip wraps, the curled
guard tips and eight palette bands while reducing the triangle count
from 2,004 to 1,056. The near mesh packet was byte-identical.
Both meshes matched all 576 overhead G511 samples including 230
non-shadow pixels. Both differed at the same 25 of 1,512 samples in
the horizontally reflected G479 broadside. Near and distant projected
silhouettes overlapped by 95.6% to 99.5% across four angles in each pose.

Both editions passed the default and software GL probes with all 180
floor objects drawn. The controlled G479 throw and G511 floor sequence
submitted 6,012, 3,168 and 6,012 vertices and restored D1 exactly.
Sword and Falchion produced identical draws. All four flight directions
passed winding and tip tests. DM1 item rendering passed on CPU and both
GL paths. Axe and Dagger retained one shape each per direction.

Median CPU packet time across three runs of 2,000 placements fell from
3.40 to 1.70 microseconds on the floor and 31.11 to 16.33 in side flight.
These local measurements exclude GPU drawing.
## CSB combat skill modifiers

F0230 now obtains PARRY through F0303, including the equipped Firestaff
and live temporary experience. F0231 uses the same source skill lookup
for its action critical roll. The focused runtime suite passed 11,758
checks; the previous code failed the Firestaff hit-threshold regression.
The F31E/J original-dungeon probes use a loaded C07 record with controlled
Firestaff and completed-Firestaff subtypes to verify the +1/+2 modifiers.
Natural combat with these weapons and the complete action-critical path
remain unverified in original gameplay.

## CSB G542 Wooden Club at C14

Both F31 editions select the same G542 (93c349ec) and G471 through
G473 flight images for C05 subtype 23. The distant Bob mesh keeps all
34 longitudinal sections and 16 of the 30 original angles, including
the lip and depression of the knot. This reduces 2,036 triangles to
1,088. The near mesh packet and all 65 prior exports remained identical.

Counting enclosed black pixels as part of the wood and excluding the
cast shadow, the overhead comparison matched 633 of 640 source samples
nearby and 634 at distance. Projected silhouettes overlapped by at least
96.3% at four angles. Geometry tests cover the knot depth, shoulder
and four palette bands, plus all three flight graphics with four flips.

Both editions passed the default and software GL probes with 180 floor
objects. The G542 floor and G473 flight sequences each submitted 6,108,
3,264 and 6,108 vertices and restored the near frames exactly. Seven
other weapon shapes remained unchanged at distance. DM1 item rendering
passed on CPU and both GL paths.

Median CPU time across three runs of 2,000 placements fell from 4.65
to 2.58 microseconds for floor geometry and from 9.26 to 5.14 for the
G473 flight packet. These timings exclude GPU drawing.

## CSB F0266 party projectile crossing

F0267 checks source and leading destination cells for kinetic C14 impacts
before moving the party. The bounded implementation authenticates the
projectile and event, applies F0216/F0217 damage, materializes the associated
object and retires the event. It restores the runtime and dungeon bytes if a
step fails. Impact RNG is published before object sensor consequences.

The runtime accumulator and the original CDATA MINI corridor test passed.
The latter uses original C05 records with controlled projectiles in the
source and destination squares. Before the fix the projectile remained
active and the champion took no pending damage. CJDATA MINI lacks the
required campaign tail. Multiple projectiles, non-kinetic impacts and
non-corridor crossings remain on the existing fallback.

## Modern floor grazing-angle normal filtering

A Tsugaru FM Towns capture of the original prison entrance at level 0,
(9, 0), facing south was compared with the Modern viewport at the same
pose. The original shows grey flagstones receding toward the dark passage.
The shared PBR floor produced pronounced screen-space streaks at grazing
angles. Modern now attenuates unresolved floor normal slopes using the
same anisotropic pixel-footprint estimate already used for ceilings.
The source tint, geometry, reflected pass and actor materials are unchanged.

The original-media shared-PBR GL probes compare filtering on and off in
the central floor region and verify exact restoration. On the local Mesa
software renderer, the sum of vertical second differences fell from
334,873 to 194,490. Both English and Japanese probes and the ordinary
Modern GL probes passed. Disabling the shader change made the regression
fail. This measures reduced high-frequency variation in one view. It
does not establish temporal stability during free movement or full
visual parity with the original.


## CSB G543 Stone Club at C14

Both original F31 editions agree on G543 (10625dcf) and the three
G468 through G470 projectile graphics. The distant Bob mesh keeps all
25 profile sections and eight pale fracture patches. It uses 960 triangles
instead of 1,836. Both meshes agreed at every G543 sample and matched
1,166 of the 1,197 original samples after excluding the cast shadow.
Projected near and distant silhouettes overlapped by at least 98.0%
across four angles. The near packet and 67 prior exports were unchanged.

A local test scenario exercised a controlled G470 throw and G543 floor
placement at D1, D2 and D1. Both F31 editions passed on default and
software GL with exact near restoration and all 180 floor objects drawn.
The instrumented draws submitted 5,508, 2,880 and 5,508 vertices.
All twelve flight variants passed geometry checks. DM1 item rendering
passed on CPU and both GL paths.

Median CPU time across three runs of 2,000 placements fell from 4.47
to 2.27 microseconds for floor geometry and 8.15 to 4.28 for the G470
flight packet. These local measurements exclude GPU drawing.


## CSB F0366 party map collision context

F0366 now probes the runtime party map rather than the globally selected
dungeon map. Temporary world-map selections could otherwise block a corridor
or allow a step into a wall. Invalid party map indices fail closed.

The focused original CDATA MINI test selected a different map with the
opposite square type, then checked both movement outcomes. The baseline
failed and the corrected probe passed. This checks map ownership under a
deliberately different global context, not a natural gameplay capture.

## Adaptive scaling with shared CSB OpenGL output

The shared OpenGL session now accepts dynamic scaling at high resolutions.
It measures completed producer GPU queries without waiting and applies
the existing 100/85/70/55 percent scale policy. If timer initialization
fails, it keeps shared presentation and attempts the 70 percent fallback.
CPU readback storage is allocated only when the CPU draw path needs it.

The F31E/J shared-output probes compared the source viewport and SDL
texture at 1280x720 with dynamic scaling enabled, and at 448x272 with
scaling disabled. Both had zero differing bytes. The probes also check
the CPU-only overlay fallback. GPU timer and scale-policy tests cover
query ownership and hysteresis separately. These checks do not prove
sustained 4K throughput or natural dynamic transitions. Shared GL remains
opt-in through FIRESTAFF_CSB_SHARED_GL=1.


## CSB G548 Throwing Star at C14

Both original F31 editions agree on G548 (eedf2bc6), G480 (4d08e9a9)
and G481 (e34346cf). The Bob mesh retains twelve cross sections on
each swept blade, both cutting edges and the concentric hub. At C14 it
uses 960 triangles instead of 2,000. All 68 previous exports and the
near packet remained unchanged.

The projected near and distant silhouettes overlapped by at least 97.9%
across four angles. At the G481 broadside sampling grid they matched
each other at all 182 positions. Both matched 124 of 182 original samples
when counting every nontransparent pixel. The 3D blades are thinner
than the source artwork. All four tips, palette changes and outward
winding passed tests in each flight direction.

The F31E/J default and software GL runs drew all 180 floor objects and
restored the D1 frame exactly. A creature in the test cell hid both
broadside poses even when forcing the near mesh. A separate local
scenario omitted the creature draw to isolate the projectile. D2
changed 126 to 130 pixels edge-on and 436 to 450 broadside. All four
directions and the floor submitted 6,000, 2,880 and 6,000 vertices
at D1, D2 and D1. DM1 item rendering passed on CPU and both GL paths.

Median CPU packet time across three runs of 2,000 placements fell from
3.49 to 1.26 microseconds on the floor and 10.69 to 5.09 in flight.
These local measurements exclude GPU drawing.


## Signed F0325 stamina adjustments

ReDMCSB CHAMPION.C F0325 accepts signed stamina decrements. Negative
values restore stamina up to the champion's maximum, and zero still
marks load and statistics for redraw. The CSB runtime now admits these
source-defined adjustments. Underflow continues to queue F0321 damage
for F0320.

The focused runtime suite passed 11,760 checks. The F0303 original-media
probe also passed with both F31E and F31J dungeon files, exercising
controlled F0325 restoration and underflow alongside original C07
records. Champion values in this probe are controlled, so it does not
establish natural gameplay recovery timing or visual parity.

## CSB Modern GPU timing at 4K and 32:9

The wide GL benchmark used original F31E graphics and a controlled
corridor in the decoded dungeon. On the local AMD Radeon integrated
GPU (Mesa 26.2.4), with temporal AA and motion blur enabled, shared
output completed in a median 44.86 ms at 3840x2160 and native scene
resolution. At 70 percent scene scale it took 25.68 ms. At 3840x1080
the corresponding medians were 30.40 and 16.94 ms. Three frames at
7680x2160 and 55 percent took 44.16 ms median.

These are GL completion times with a finish per frame, excluding
SDL composition and gameplay. The first four cases used eight
measured frames after warm-up. They do not establish sustained 60 fps
or performance on a discrete GPU. The CPU readback path was slower
in each case. The benchmark can be repeated with
`bench_csb_v22_wide_viewport_gl_original` and
`FIRESTAFF_CSB_WIDE_BENCH_TEMPORAL=1`.

## CSB Modern temporal history sampling

The temporal resolve now uses a single hardware-linear color sample when
all four history depths pass the existing compatibility test. At depth
boundaries it retains the individual weighted, depth-tested color samples.
The history textures are linear-filtered and clamp at their edges.

F31E/J Modern, shared-PBR and shared-output GL probes passed on Radeon
and software GL. A local software A/B of the fixed temporal viewport
changed 8 of 256,000 RGB pixels, by at most one 8-bit channel value.
Alternating hardware 4K controlled-corridor runs at 70 percent scene scale
gave 29.73–30.93 ms before and 28.13–28.20 ms after for shared output.
Each run measured eight frames with temporal AA and motion blur enabled.
The result is local and does not establish a general frame-rate gain.
Natural moving-view and disocclusion review remains open.


## CSB G547 Poison Dart at C14

Both original F31 editions agree on G547 (74753947) and the G474,
G475 and G476 projectile graphics. The Bob model reduces the circular
sections from 20 sides to eight while retaining all four collars, both
creased vanes and the needle. The distant mesh uses 976 triangles
instead of 1,972. The near packet and 69 prior exports were unchanged.

Both meshes covered all 59 non-shadow G547 samples. The shaft continues
through one additional dark sample under the vanes at column 23.
Projected silhouettes overlapped by at least 96.6% at four angles.
Tests verified all four flight directions and the red to white tip change.

Both F31 editions passed default and software GL with all 180 floor
objects drawn. A local scenario omitted the creature draw during flight
to measure the dart alone. All four directions and the floor submitted
5,916, 2,928 and 5,916 vertices at D1, D2 and D1, with exact restoration.
The distant dart changed 68 to 319 pixels in flight and 203 to 210 on
the floor. DM1 item rendering passed on CPU and both GL paths.

Median CPU packet time across three runs of 2,000 placements fell from
3.13 to 1.51 microseconds on the floor and 9.34 to 4.58 in flight.
These measurements exclude GPU drawing.


## CSB G515 Arrow at C14

Both original F31 editions agree on G515 (db898a07) and the three
G454 through G456 flight graphics. The Bob model keeps all seven stripes
on each feather, the raised ridge and the open back of the point.
The distant mesh uses 1,076 triangles instead of 1,992. Both meshes
matched all 230 G515 silhouette samples, including 82 foreground pixels.
Projected silhouettes overlapped by at least 96.8% at four angles.
The near packet and all 70 earlier exports remained identical.

Both editions passed default and software GL with 180 floor objects.
A local scenario omitted the creature draw during projectile measurements.
The floor and all four flight directions submitted 5,976, 3,228 and 5,976
vertices at D1, D2 and D1. All near frames returned exactly. D2 changed
118 to 503 pixels in flight and 547 to 555 on the floor. Slayer retained
its own geometry in every direction. DM1 item rendering passed on CPU
and both GL paths.

Median CPU time across three runs of 2,000 placements fell from 4.67
to 2.60 microseconds for floor geometry and 9.18 to 4.81 for the flight
packet. These local measurements exclude GPU drawing.

## CSB PC-9801 pcrecomp recheck

The existing local original CSB.EXE was checked again with the local
pcrecomp checkout, Capstone and Unicorn. The reachable-candidate
wrapper compared 32 instructions across 512 vectors. The four
0x400-byte load-module windows compared 2,768, 2,048, 1,920 and
2,000 pairs respectively. All comparisons agreed.

These are isolated instruction comparisons with the wrappers' checksum
and code-segment adjustments. They do not execute the game or verify
FM Towns gameplay or video. The original executable and tool copies
remain outside the repository.


## CSB G545 Slayer at C14

Both original F31 editions agree on G545 (e43f2c51) and the three
G465 through G467 projectile graphics. The distant Bob mesh uses
976 triangles instead of 1,888. It retains both swept wings of the
broadhead and two diagonal barbs on each feather. Counting the black
shaft and excluding the cast shadow, both meshes matched the same 322
of 329 source samples. Projected silhouettes overlapped by at least
96.4% at four angles. The near packet and 71 prior exports were unchanged.

Both editions passed default and software GL with 180 floor objects.
A local scenario omitted the creature draw during projectile measurements.
The floor and all four flight directions submitted 5,664, 2,928 and 5,664
vertices at D1, D2 and D1. All near frames returned exactly. D2 changed
158 to 519 pixels in flight and 575 to 580 on the floor. Arrow and
Slayer retained distinct geometry and stable texture IDs. DM1 item
rendering passed on CPU and both GL paths.

Median CPU time across three runs of 2,000 placements fell from 3.96
to 2.05 microseconds for floor geometry and 6.87 to 3.56 for the flight
packet. These local measurements exclude GPU drawing.

## CSB projectile-associated object transit

F0215/F0267 now resolves an associated object's teleporter, pit and stair
chain before linking it and processing the destination sensor. A focused
F31E MINI.DAT test inserts a controlled teleporter before an original
sensor in memory. It verifies the object reaches the destination without
consuming the transit sensor and fails on the previous implementation.
Other projectile impact behavior and full campaign parity remain open.

## CSB self-teleporter arrival sensors

F0267 now evaluates actual party occupancy for destination sensor additions,
including when a self-targeting teleporter rotates an object in place.
A controlled F31E original-dungeon test verifies both empty-party and
occupied-party cases; the former failed before the fix. Natural encounter
coverage remains open.



## CSB Footprints counter on cast

MENU.C F0412:1980-1982 increments G0407.Event79CountFootprints
when casting Footprints. The runtime previously updated its live counter
without updating the corresponding native party field until expiration.
Both now change together on each successful cast.

The local F0412 regression checks two overlapping casts and their existing
expiry behavior. The F31E and F31J original-media spell-cast checks also
verify the native party field through public rune input. Full handoff parity
remains open.


## CSB G512 Axe and Hardcleave at C14

Both original F31 editions agree on G512 (b92aa55e) and the three
G460 through G462 projectile graphics. The distant Bob mesh uses
1,088 triangles instead of 1,988. Each crescent retains 16 sections
along its length and all four cheek and bevel bands. Both meshes
agreed at all 1,088 overhead positions. Black denotes both shadow and
blade faces, so the source comparison excluded 166 black samples.
Both matched 912 of the remaining 922 positions. Projected silhouettes
overlapped by at least 97.2% at four angles. The near packet and the
72 earlier exports on this base were unchanged.

F31E/J passed default and software GL with 180 floor objects. Both
weapon subtypes drew identical near frames. A local scenario omitted
the creature draw during projectile measurements. Both floor subtypes
and all four flight directions submitted 5,964, 3,264 and 5,964 vertices
at D1, D2 and D1. All near frames returned exactly. The test cell used
G460 and G462. A separate 160-case source selection test covered G461
on even map parity. DM1 item rendering passed on CPU and both GL paths.

Median CPU packet time across three runs of 2,000 placements fell from
3.45 to 1.75 microseconds on the floor and 10.52 to 5.71 in flight.
These measurements exclude GPU drawing.

## CSB F0267 empty destinations

Object movement now admits an empty destination with a free first-thing
slot, including after teleporter resolution. The F31E original-dungeon test
checks direct and teleported placement and rejection when the slot table is
full. It fails on the previous implementation. Source-slot compaction after
unlinking the last object remains a separate limitation.

The focused F31 English and Japanese spell checks passed. The unscoped
handoff executable reported earlier dialog and combat checks failing and
terminated with a segmentation fault in this local build. Its complete
handoff coverage remains unverified.


## CSB G516 Dagger at C14

Both original F31 editions agree on G516 (ce0b1883) and the three
G457 through G459 projectile graphics. The distant Bob mesh uses
960 triangles instead of 1,636. All six pieces have closed edges and
nonzero triangle areas. The near packet remained byte-identical.
Both meshes matched the same 210 of 234 G516 floor samples excluding
the black shadow and 346 of 352 reflected G459 broadside samples.

A local GL harness checked the floor pose and all four flight directions
on X11 and software GL with both editions. It hid the creature during
the flight measurement to isolate the projectile. All views restored
the near frame. The full 180 floor routes and DM1 item checks passed.

## CSB F0164 first-thing compaction

F0267 object moves reclaim the source first-thing slot when its last object
leaves. A controlled F31E original-dungeon test verifies insertion with a
full slot table and checks every unaffected square's first Thing. The test
fails on the previous implementation. Other unlink callers still use the
existing non-compacting helper.

full when the source slot cannot be reclaimed. It fails on the previous implementation.

## CSB Modern grazing ceiling color

The F31 ceiling uses a separate granular material above the source wall
geometry. At shallow angles, anisotropic color sampling stretched the grain
into horizontal bands. The shader now fades unresolved ceiling color toward
its material mean using the same footprint bounds as the normal filter.
Floor, wall, actor and original presentation paths remain unchanged.

The bundled-PBR original E/J GL checks measure vertical curvature in the
ceiling of a fixed corridor pose. On software GL the old shader measured
7.985 and failed the new bound of 5.5. The updated shader measured 3.774
on both editions and 3.571 on the local hardware GL run. A Tsugaru capture
of the corresponding pose also showed reduced banding in Modern.
Continuous camera motion and physical ultrawide display review remain open.

## CSB floor pickup slot ownership

F0373 floor pickup now reclaims the source first-thing slot when the
picked object was alone. The F31E original-dungeon test verifies the
leader receives the object and the square no longer has a Thing list.
The previous implementation fails that check. The full local CSB runtime
test passed. Other non-F0267 unlink paths remain to be audited.


### Zokathra floor placement through transit

ReDMCSB MENU.C F0412 calls F0267 with CM1_MAPX_NOT_ON_A_SQUARE when both
hands are occupied. The runtime now resolves the complete object transit
before linking the new junk and processing arrival sensors, matching
MOVESENS.C F0267/F0276. The original FM Towns English MINI probe inserts
a teleporter ahead of an original floor sensor and checks the final junk
placement and unchanged transit sensor. The probe also passes before this
change, so it establishes the resulting state for this case and does not
independently distinguish the prior implementation. Full visual parity and
other sensor types remain unverified.

### Action light refreshes the dungeon palette

MENU.C F0407 C038 calls F0404 after adding light. F0404 schedules C70
and invokes F0337 before F0405 decrements the held charge. The runtime
now refreshes the native palette at that point. The local test and the
original English FM Towns MINI probe cross the 99-light palette threshold
and check the immediate palette change. The original probe fails without
the fix. This checks palette state, and does not establish visual parity
for all lighting and hand-item combinations.


## CSB G513 Bow at C14

Both original F31 editions decode the same 80 by 17 bow (a8018673).
The Bob mesh keeps all 31 stave sections, all four red grip wraps and
the full string profile. The distant shape has 1,248 triangles instead
of 1,944. Both shapes agree at all 1,360 sample centres and match
1,348 original samples with the cast shadow excluded. The near vertex
packet and the 74 existing exports remained byte-identical.

The fixed flight aspect and floor object restored their near frames on
X11 and software GL in both editions. All 180 floor routes, shared item
geometry and DM1 item checks passed. The local harness checked both
shape IDs and the shared flight texture across the distance transition.


## CSB G544 Crossbow and Speedbow at C14

Both original F31 editions decode G544 as 73 by 25 (da6c53c5).
The distant Bob mesh uses 1,140 triangles instead of 1,700. It retains
the curved limbs and string, simplifies the pins and rails and uses
17 sections for the stock. Both meshes agree at all 1,825 native sample
centres. They match 1,740 source samples when black shadow pixels are
excluded from the object. The near packet and 75 previous exports
remained byte-identical.

A local GL harness checked weapons 26 and 44 on the floor and in fixed
flight on X11 and software GL for both editions. Both weapons restored
the near frame after D2. All 180 floor routes, shared geometry and DM1
item checks passed.

## CSB Modern continuous wall relief

The source wall normal atlas now uses cubic B-spline reconstruction between
native texels. The source color, coverage and shared fine grain remain
unchanged. This reduces the stepped normal transitions visible at large
output sizes while retaining the original joint placement.

The bundled-PBR original E/J GL checks measured fixed-pose wall curvature
of 6.800 on software GL and 6.408 on the local hardware. The previous
bilinear normal reconstruction measured 8.171 on software GL and failed
the new 7.5 bound. A Tsugaru pose comparison showed the wall joint
locations remain recognizable. Natural motion and other wall sets still
need visual review.

## CSB handoff test stack usage

Six large view snapshots in the F31 handoff test now use heap storage.
The registered English test completes on the default 8 MiB stack instead
of crashing in the source renderer. It still reports 29 assertions.
Their sorted messages match a selectively reconstructed origin/main
baseline run with a larger stack. The reconstruction used current
focused libraries for unrelated objects, so a pristine full-build
comparison remains open. The scoped English and Japanese spell checks pass.

### FLIP shares the native CSB random stream

MENU.C F0407 C005 uses M005, which calls BASE.C F0028 and advances
G0349. The CSB action path now draws from the same native stream as the
preceding stamina calculation and subsequent gameplay. The original FM
Towns English and Japanese handoff probes verify two exact LCG advances;
the English probe fails with the previous world-RNG path. The probe checks
stream ownership, not the original text rendering or all RNG consumers.

## CSB file-picker border oracle

The F31 handoff test previously required the same border pixels to be both
white and gray. ReDMCSB CEDTDATA G2256 and F7072/F7030 place the outer
white strips at rows 48–49 and 148–149, with gray inside. Correcting the
test samples removes that contradictory assertion. The registered English
handoff completes with 28 other failures remaining, down from 29.


## CSB G571 Rope at C14

Both original F31 editions decode the same 32 by 15 coil (4cf4dea6).
The distant Bob tube keeps all 83 stations and reduces the cross section
from twelve sides to eight. Both meshes reproduce all 355 occupied and
125 empty sample centres, including the small opening by the raised end.
The same twelve-texel wrap places all 332 shared strand coordinates at
identical positions. The distant mesh uses 1,324 triangles instead of
1,988. The near packet and 76 prior exports remained byte-identical.

The floor and fixed flight views restored the near frame after D2 on
X11 and software GL in both editions. All 180 floor routes, shared
geometry and DM1 item checks passed.


## CSB G510 Staff at C14

Both original F31 editions decode the same 64 by 4 aspect (dffa179e).
The Bob mesh keeps all shaft and ferrule sections and reduces the
circumference from 24 sides to 12. Both shapes reproduce all 248
occupied palette samples and eight empty samples after excluding
the cast shadow. The distant mesh uses 984 triangles instead of 1,960.
The near packet, both bow and crossbow packets at both distances and
77 prior mesh exports remained byte-identical.

A local GL harness checked subtypes 4, 29, 34, 37, 38 and 39 in fixed
flight and on the floor. Every near frame returned after D2 on X11 and
software GL in both editions. All 180 floor routes, shared geometry
and DM1 item checks passed.

## CSB entrance switch delay

F0441 retains the closed entrance and selected C011 row during F0022(20).
The F31 handoff now uses the closed entrance composition until the delay
ends. The registered English handoff fell from 28 to 23 failures, removing
four C436 checks and one C011 check without adding failures. The scoped
English and Japanese spell and FLIP checks pass. The full handoff remains open.

## CSB Modern linear HDR display target

The Modern GL renderer can now produce an optional linear Rec.709
RGBA16F display target with SDR-white-relative highlight headroom.
The compositor owns display gamut conversion and HDR transfer encoding.
The standard SDR target remains the default and is restored when HDR
is disabled. This target alone does not negotiate an HDR10 display mode.

Original F31E/J bundled-PBR GL tests compared the one-white-point linear
readback to the normal sRGB frame and found zero channel mismatches above
the test tolerance. With four-times headroom, the test recorded peaks of
1.188 on software GL and 1.208 on the local hardware. Physical HDR10
display output remains unverified.


## CSB G550 Serpent Staff at C14

Both original F31 editions agree on G550 (adffad1e) and the C064
inventory icon on G044. The distant Bob mesh keeps all coil stations
and the raised eye. It uses 1,328 triangles instead of 1,980. Both
meshes match all 868 silhouette samples excluding the cast shadow and
show the red eye at columns 52 and 53 of row 1. In a separate C check,
14 of the 232 occupied samples changed palette bands between meshes.
Compared with G550, 83 near and 80 distant samples differed in shade.

The near packet and 78 previous mesh exports remained byte-identical.
On X11 and software GL in both editions the floor and fixed flight views
restored their near frames after D2. All 180 floor routes, shared geometry
and DM1 item checks passed.

## CSB Modern panoramic HDR output

The opt-in SDL linear output path carries the Modern world and source HUD in
linear Rec.709. The panoramic path retains the SDR pointer mapping and uses a
fixed scene scale. E and J original-media GL tests passed for the panoramic
floor scene, extended highlights, short read rejection and restoration of SDR.
The local HUD test checks linear palette conversion and untouched world pixels.
The SDL software test passed with the HDR request and verified SDR fallback.

Physical HDR10 signaling, monitor calibration and performance on a supported
HDR display remain unverified. CPU readback and upload can be expensive at 4K
and 32:9. The Original presenter continues to use source SDR content.

The panoramic private GL session also passed E and J original-media checks
on software GL and X11, including context restoration after HDR readback and
session close. A synthetic 3840×2160 HUD-only benchmark measured 10.7 ms/frame
before and 7.3 ms/frame after reusing repeated source rows on one local run.
This excludes GL readback and SDL upload and does not establish HDR frame rate.

## CSB F0266 slime during party movement

ReDMCSB MOVESENS.C F0266 scans the source before the destination and calls
F0217 for an occupied champion cell. PROJEXPL.C excludes slime from explosion
creation and deletes its C14 without placing a physical associated object.
The bounded corridor crossing now admits one slime or kinetic projectile per
square, using the existing source attack and poison resolution.

The original F31E MINI fixture failed on slime before the change. It now
passes source and destination crossings for both arrow and slime. The local
accumulator suite also passed. An additional fixture hits two champions with
slime from the source and destination in the same move. Multiple projectiles
in one square were subsequently covered by the ordered-list extension below.
Non-corridor crossings and natural encounters remain open.
## CSB G541 Vorpal Blade at C14

Both original F31 editions decode G541 as 80 by 15 (pixel FNV-1a
2015e39f). The distant Bob model uses 1,412 triangles versus 1,940.
Both cuts match all 80 upper contour columns and agree with each other
on coverage and palette bands across 1,200 samples in GCC and Clang.
The near packet and repeated mesh exports were byte-identical.
The GCC comparison against G541 found 31 shade differences among 298
covered samples. Another 78 black source samples lie outside the modeled
edge. Separating blade and shadow remains an interpretation.

Controlled F31E/J X11 and software GL checks restored the near frame
exactly after D2 on the floor and in fixed flight. A separate F31E
trace confirmed the change from 5,820 to 4,236 vertices and back on both
paths. All 180 floor routes and wide projectile readback checks passed.

## CSB F0266 ordered party crossings

The corridor crossing now walks each C14 list in source order before the
adjacent destination list, matching MOVESENS.C F0266. It resolves multiple
kinetic or slime owners and skips C48 grace events. A controlled F31E MINI
fixture failed with two same-cell slimes before the change and passed after it.
The fixture also checks a grace-owned fireball alongside an active slime.
The local accumulator suite passed. Other explosive impacts and natural combat
remain open for this party-crossing path.
## CSB G563 Mirror of Dawn at C14

Both original F31 editions agree on G563 (30 by 13, pixel FNV-1a
331a87c7) and G046 (383cbce1). The Bob distance mesh uses 1,100 triangles
versus 1,960. GCC and Clang checks matched the G563 silhouette across all
390 samples, including the two-pixel gap under the joint. Near and distant
palette bands agree on all 161 occupied samples. The pale face and glint
follow G046 icon 134. The floor bitmap has a gold face. Depth and finish
are inferred. Repeat exports and the near vertex packet were byte-identical.

Controlled F31E/J X11 and software GL checks restored the near frames
exactly after D2 on the floor and in fixed flight. A separate F31E trace
confirmed 5,880 to 3,300 vertices and back on both paths. All 180 floor
routes and wide projectile readback checks passed.

## CSB F0266 fireball crossings

Fireball impacts during a corridor move now create the source C15 at the
projectile square, apply the F0213 initial burst and schedule its C25. The
existing C14 identity check guards the new owner. The controlled F31E MINI
fixture failed before this change and passes for both source and destination
fireballs, including the explosion location, owner, initial-burst marker and
scheduled event. The local accumulator suite passed. Other explosive subtypes,
non-corridor movement and natural encounters remain open.

## CSB F0266 lightning and poison-bolt crossings

The same bounded corridor route now accepts lightning and poison bolts.
The original projectile resolver supplies the C15 type and adjusted energy.
Lightning uses the F0213 initial burst; poison bolts retain their own C15
lifecycle. The F31E MINI fixture failed on lightning before the change and
now passes source and destination cases for both spells. It verifies the C15
owner, location and C25 event. The local accumulator suite passed. Poison
clouds, potion impacts and non-corridor crossings remain open.
## CSB G576 Lock Picks at C14

Both original F31 editions agree on G576 (15 by 8, pixel FNV-1a
130eb0e3) and G048 (32043193, icon 192). The Bob distance mesh uses
736 triangles versus 1,240. GCC and Clang projection checks matched all
62 colored source samples, including the clasp at (8,3). The ten black
cast-shadow samples were treated as transparent. The near vertex packet
and repeat mesh exports remained byte-identical.

Controlled X11 and software GL checks on both editions restored the
near frames exactly after D2 on the floor and in fixed flight. A separate
F31E trace confirmed 3,720 to 2,208 vertices and back on both paths.
All 180 floor routes and wide projectile readback checks passed.
Case depth remains inferred.

## CSB F0266 poison-cloud crossings

Poison clouds now create a centered C15 on the projectile square. F0216
returns zero direct attack, so F0217 skips the champion damage call and
leaves the random seed unchanged at impact. The F31E MINI fixture checks
both source and destination, the centered C15 and its C25 event. The local
accumulator suite passed. Potion impacts and non-corridor crossings remain open.

## CSB F0266 closed-pit crossings

F0366 admits closed pits, and F0267 checks F0266 before resolving movement.
The bounded projectile crossing now accepts closed pits on either side of
an adjacent corridor. The F31E MINI fixture failed on the closed-pit source
case before the change and passed source/destination projectile cases with
the pit on either side afterward. The accumulator suite passed. Open pits,
teleporters, stairs and their transition chains remain unverified here.
## CSB G574 Choker at C14

Both original F31 editions agree on G574 (15 by 9, pixel FNV-1a
5c99f9dd) and G046 (383cbce1, icon 139). The Bob distance mesh uses
976 triangles versus 1,400. The reduced band preserves the full height
and keeps the opening, both side bars and the cyan glint. GCC and Clang
projection checks matched all 135 original palette indices, including 67
black samples. The near vertex packet and repeat exports were byte-identical.

Controlled X11 and software GL checks on both editions restored the
near frames exactly after D2 on the floor and in fixed flight. A separate
F31E trace confirmed 4,200 to 2,928 vertices and back on both paths.
All 180 floor routes and wide projectile readback checks passed.
The depth and finish remain inferred.

## CSB F0266 open-pit arrivals

The projectile check now also runs before an adjacent open-pit fall.
The F31E MINI fixture selects a destination with a valid F0154 downward
mapping. Source and destination projectiles are retired before the fall,
which the fixture confirms through the level transition. Both cases failed
before the change. The local accumulator suite passed. Teleporter and stair
transitions remain outside this bounded crossing path.

## CSB F0266 teleporter arrivals

The adjacent destination may now be a teleporter. F0266 resolves projectile
impacts before F0267 follows the party-scoped C01. The F31E MINI fixture moves
an original C01 to the destination and points it back to the source square.
Both source and destination projectile cases failed before the change and
passed afterward, including the teleport transition. The accumulator suite
passed. Stair transitions and projectile-bearing chained arrivals remain open.
## CSB G557 Moonstone at C14

Both original F31 editions agree on G557 (16 by 8, pixel FNV-1a
3013463a) and G045 (2166f051, icon 122). The Bob distance mesh uses
992 triangles versus 1,476. It retains each bend of the chain and all
levels of the setting. GCC and Clang projection checks matched all 128
original palette indices before lighting, including the eight samples on
the inset stone. The near packet and repeat exports were byte-identical.

Controlled X11 and software GL checks on both editions restored the
near frames exactly after D2 on the floor and in fixed flight. A separate
F31E trace confirmed 4,428 to 2,976 vertices and back on both paths.
All 180 floor routes and wide projectile readback checks passed.
The depth and finish remain inferred.

## CSB F0266 departures from doors and fake walls

F0267 checks projectiles before resolving a move, regardless of the
source square type. F0366 permits departure from open, one-quarter-closed
and destroyed doors, and from open or imaginary fake walls. The bounded
party crossing now admits these source squares. The F31E MINI fixture
moves an original C00 onto the source door and checks source and destination
projectile hits for both geometries. The first new case failed before the
change. The accumulator suite and original-media fixture pass. Natural
encounters and potion impacts remain unverified on this path.
## CSB G558 Hellion and Feral pendants at C14

Both original F31 editions agree on G558 (16 by 7, pixel FNV-1a
5270e39d). The Hellion and Pendant Feral retain separate icons 123 and
124 on G045 (2166f051). Their shared Bob distance mesh uses 1,272
triangles versus 1,972. GCC and Clang checks matched all 112 original
palette indices before lighting. The near packet and repeat exports
were byte-identical. Bob reports a 0.0116 gap between the cord and
stone on both meshes. Cross sections through both cord ends and the
stone confirmed that each overlaps the mount.

Controlled F31E/J X11 and software GL checks matched the two near floor
frames and restored each near frame exactly after D2 on the floor and
in fixed flight. A separate F31E trace confirmed 5,916 to 3,816 vertices
and back for both subtypes on both paths. All 180 floor routes and wide
projectile readback checks passed. Depth and finish remain inferred.

## CSB G573 Corbum and Zokathra at C14

Both original F31 editions agree on G573 (16 by 15, pixel FNV-1a
42ece3cb). Corbum and Zokathra retain distinct icons 138 and 197.
Their shared Bob distance mesh uses 480 triangles versus 720. The
reduction preserves all upper facets and the outlines of nine sparks.
GCC and Clang checks matched the original silhouette and spark locations
at all 240 samples. Both meshes project identical palette bands, with
52 of 99 core samples differing in shade from G573. The near vertex
packet and repeat exports were byte-identical.

Controlled F31E/J X11 and software GL checks restored each near frame
exactly after D2 on the floor and in fixed flight. A separate F31E trace
confirmed 2,160 to 1,440 vertices and back for both subtypes on both
paths. All 180 floor routes and wide projectile readback checks passed.

## CSB Modern neutral masonry under indirect light

A fresh Tsugaru F31E capture at level 0 (9,0), facing south, showed
neutral grey prison walls. The Modern pose at the same coordinates had a
strong brown cast on the left wall. The shared indirect environment contains
both wall and floor colors. Modern now reduces that cast on near-neutral
source masonry, preserving indirect luminance and leaving direct torch light
and colored source walls unchanged. ReDMCSB DUNVIEW.C F0128:8318-8431
owns the original surface presentation. The color adaptation is a Modern
interpretation.

In the same 135 by 120 pixel left-wall region, mean RGB channel spread was
0.0 in Tsugaru, 32.23 before the change and 5.28 afterward. The right-wall
region changed from 5.5 to 1.55 against 0.0 in the capture. A GPU test checks
neutral and colored source inputs. Both original-media Modern GL tests
passed on software GL. The comparison covers one static pose and does not
establish full scene or physical lighting parity. Natural movement, other
wall sets and physical HDR display output remain open.

The F31 handoff test also passed with the supplied font ROM and a local
media root containing the original CUE/IMG. An extracted-only root lacks
CDDA and fails its audio assertion. No ROM or game media is tracked.

## CSB Modern horizontal geometry at the source horizon

F31 DUNVIEW.C F0098 draws the floor and ceiling across the viewport,
while F0128 places wall geometry through D3 and draws D4 objects separately.
Modern's finite floor and ceiling meshes could end at a visible straight
black boundary. The last part of the D4 horizontal planes now fades toward
the unlit background before the mesh ends. This also applies in the
reflection pass and leaves walls and actors unchanged.

The GPU test checks both endpoints and the intervening fade. Both F31
original-media Modern GL tests passed. A Tsugaru comparison of the prison
entrance at (9,0) showed a softer boundary in the controlled Modern pose.
The original's projected texture still differs from the 3D horizon, and
continuous movement and other scenes remain open for visual review.

A second Tsugaru capture after one forward step was compared with the
Modern camera at (9,1), facing south. The source and Modern wall edges
occupy corresponding positions in this view. The distant texture and
lighting still differ. The Modern probe places the camera directly and
does not verify the animation or input timing of the move.
## CSB G539 Ashes at C14

Both original F31 editions agree on G539 (48 by 14, pixel FNV-1a
36e2ff48) and G046 (383cbce1, icon 146). The Bob distance mesh uses
1,052 triangles versus 1,456. GCC and Clang checks matched the original
silhouette across 672 samples, retaining both ridges and the three smaller
pieces. The grain is inferred. Of the 503 covered samples, 53 changed
palette band between meshes. Compared with G539, 280 near and 262 distant
samples differed in shade. The near packet and repeat exports remained
byte-identical.

Controlled F31E/J X11 and software GL checks restored the near frames
exactly after D2 on the floor and in fixed flight. A separate F31E trace
confirmed 4,368 to 3,156 vertices and back on both paths. All 180 floor
routes and wide projectile readback checks passed.

The full F31 handoff passed separately for English and Japanese with the
original archive and supplied font ROM. The wide shared-output and wide
viewport GL tests also passed for both editions after the horizon change.
An extracted-only root selected English during the Japanese handoff check,
so the archive was used to verify both native variants.

## CSB Modern neutral floor indirect lighting

The F31 prison entrance floor is neutral in the original Tsugaru capture.
The source-derived environment cast a warm tint over the Modern floor.
The same source-aware indirect adaptation used for walls now applies to
the base floor plane within its atlas rectangle. Colored source samples
retain their color response, and direct torch lighting is unchanged.

At (9,0), facing south, mean RGB channel spread in the 170 by 70 floor
region was 0.00 in the original, 19.64 before the change and 3.33 after it.
The normal-filter GPU test and both English and Japanese original-media
wide shared-output GL tests passed, as did the atmosphere GPU test on
software GL. The capture is a controlled static pose. Other floor sets,
continuous movement and physical HDR output still need visual review.
## CSB G529 Sceptre of Lyf at C14

Both original F31 editions agree on G529 (73 by 9, pixel FNV-1a
895c385f) and G044 (559e20fa, icon 66). Both Bob meshes have seven
watertight parts. The distant mesh keeps the stone and two extra facets
on the stem at the red boundary near column 59, using 1,216 triangles
versus 1,772. GCC and Clang checks matched the silhouette without the
cast shadow and found identical near and distant palette bands at all
657 samples. Both differ in shade from G529 at 15 of 214 covered samples.
The near packet and repeat exports were byte-identical.

Controlled F31E/J X11 and software GL checks restored the near frames
exactly after D2 on the floor and in fixed flight. A separate F31E trace
confirmed 5,316 to 3,648 vertices and back on both paths. All 180 floor
routes and wide projectile readback checks passed.

## CSB thrown Ven and Ful Bombs at party crossings

ReDMCSB PROJEXPL.C F0216/F0217 and OBJECT.C F0140 use the associated
object and its weight when resolving impact. The F0266 crossing path now
authenticates the live champion-thrown C08 bomb and its power, resolves the
impact, and consumes the potion when it explodes. Energy exhaustion still
places the associated object through the existing materialization path.

The original MINI.DAT focused crossing test passed 39 cases, including
source and destination crossings, zero power and mismatched power rejection.
The same regression failed against the previous runtime because the projectile
remained without an explosion. The full runtime tick accumulator passed
11,763 assertions with dummy audio. Natural throws, other potion ownership
and visual explosion presentation remain open.

## CSB panoramic HDR adaptive scene scale

The panoramic HDR presenter now uses the existing hysteresis policy on
completed private-context draw and readback time. It keeps the HUD and
output at drawable resolution. Fixed wide percentages and the explicit
dynamic-scale disable setting still take precedence. A failed resize
disables adaptation and retains the last successful scale.

Both original F31 GL tests passed after exercising 100% to 70% to 100%
scene resizing with a private HDR session, finite bounded output and
context restoration. A small highlight fell below HDR white at 70% in
the software GL test, so reduced scale can lose subpixel highlights.
Automatic timing decisions and physical HDR display presentation remain
unverified on a supported display backend. Readback and upload bandwidth
remain full resolution.
## CSB G531 Dragon Spit at C14

Both original F31 editions agree on G531 (49 by 4, pixel FNV-1a
41c9400e) and G044 (559e20fa, icon 65). Both Bob meshes have five
watertight parts. The distant mesh keeps every grip ring and the tip
profile with 992 triangles versus 1,628. GCC and Clang checks matched
the silhouette without the cast shadow and found identical near and
distant palette bands at all 196 samples. Both show red where G531
shows brown at column 46 on row 1. The other 65 covered samples match
the original palette. The near packet and repeat exports were byte-identical.

Controlled F31E/J X11 and software GL checks restored the near frames
exactly after D2 on the floor and in fixed flight. A separate F31E trace
confirmed 4,884 to 2,976 vertices and back on both paths. All 180 floor
routes and wide projectile readback checks passed.

## CSB Modern diffuse bounce on the base floor

ReDMCSB DUNVIEW.C F0098 copies the floor raster across the viewport.
In a Tsugaru prison corridor capture it remains legible beyond the direct
torch-lit foreground. Modern now adds a restrained diffuse bounce to the
base floor plane, under the existing contact occlusion and PBR relief.
This is a Modern lighting interpretation, not a change to Original mode.

At the controlled (9,1) pose facing south, mean RGB brightness in the
eight-row region at y=200 rose from 65.1 to 81.6. The original measured
167.8 in the corresponding crop. Near the foreground at y=260 the
Modern value rose from 205.4 to 209.8 against 197.9 in the original.
The change improves mid-distance legibility but leaves a substantial
brightness difference. Original F31E/J wide floor and shared-output GL
tests and the normal-filter GPU test passed on software GL. Continuous
movement and other lighting conditions still need visual review.
## CSB G564 Horn of Fear at C14

Both original F31 editions agree on G564 (32 by 14, pixel FNV-1a
d591863d) and G046 (383cbce1, icon 135). Both Bob meshes have a
watertight body and bell. The distance mesh preserves the rolled rim
and recessed throat with 1,412 triangles versus 1,940. GCC and Clang
checks matched the contour at all 448 samples, including the dark
opening and excluding the trailing cast shadow. Both meshes project
identical palette bands. Of the 209 covered samples, 84 differ in
shade from G564. The near packet and repeat exports were byte-identical.

Controlled F31E/J X11 and software GL checks restored the near frames
exactly after D2 on the floor and in fixed flight. A separate F31E trace
confirmed 5,820 to 4,236 vertices and back on both paths. All 180 floor
routes and wide projectile readback checks passed.

## CSB panoramic HDR packed readback

Panoramic HDR now tries GL binary16 readback and SDL RGBA64_FLOAT
presentation. The HUD uses the same representation. If the path fails,
the session falls back to the existing float32 transfer. SDR remains
unchanged. CPU screenshots decode the packed values on demand.

The F31E/J software GL tests compared every component of the packed
readback to float32 and exercised the existing adaptive scale transitions.
The HUD test compared all output components to rounded float32 and
round-tripped every finite binary16 value. The SDL dummy test confirmed
that both HDR formats reject unsupported presentation while SDR works.
Application-side pixel storage and transfer are halved. Physical HDR
presentation, backend conversions and real-device performance remain
unverified.

## CSB Modern floor color outside the source aperture

The wide view uses world-space material detail beyond the original
224-pixel viewport. Its floor tint previously substituted a fixed neutral
value there. It now uses the linear-light mean of the active F31 G78 floor
raster, as the ceiling already does for G79. Palette changes therefore
reach the peripheral floor without sampling stretched source pixels.

Original F31E/J horizontal-tint tests checked both raster means against
their decoded histograms and passed. The wide shared-output GL tests
also passed. The test shader had referenced a removed spline helper;
it now invokes the production source cubic filter and its independent
16-tap comparison passes. Physical ultrawide palette transitions remain
open for visual review.
## CSB corridor generator occupied placement

F0245 calls F0185, which places its C04 through F0267. If the party or
another group occupies the destination, F0265 schedules a silent C60 retry
five ticks later. The generator must leave the new group detached until
that retry, without starting C37 or playing the placement buzz.

The focused original F31E dungeon test covers an unoccupied square and
squares occupied by the party or an original group, with a controlled
once-only silent C006. It verifies the allocated C04, unchanged square list,
retry timing and absence of premature C37 or buzz. The prior runtime fails
the party case. This checks placement and scheduling, not continuous play
or later retry resolution.

The original-media wide GL test now rebuilds the atlas from F31 palette
rows 0 and 5, as selected by the source PANEL.C F0337 lighting path.
For both editions the controlled scene RGB sum changed from 56,267,107
to 7,226,376 and returned to the exact original frame after restoring
row 0. This verifies material refresh and a bounded brightness response.
It does not establish a natural torch depletion transition.
## CSB optional planar reflection receivers

The optional planar pass now applies its reflection only to the structural
source floor atlas region at the selected height. Source floor ornaments and
upward-facing actor triangles retain their own materials. Decals above the
plane can still appear in the reflected scene.

ReDMCSB DUNVIEW.C G0193/F0107 identifies the fountain as wall ornament
35. CSB has no independent water terrain plane, so this change does not add
water or enable planar reflections in gameplay.

The F31E/J software GL test retained 9,495 reflection-only wall-decal
pixels in each edition. Of 8,863 visible floor-decal samples, four differed
with reflection enabled in the controlled scene. The previous shader
altered all 8,745 comparable samples in the English test. Physical GPU
rasterization and any future water material remain unverified.
## CSB Animated Armour guard, stride and strike

The original F31E and F31J archives agree on G643 through G646. Their
pixel FNV-1a hashes are ee211cae, 7a9389c4, 04d56d60 and af275d43.
The CSB Bob model adapts the existing shared Animated Armour study's
grip angles, visor and overlapping waist plates. A raised rear foot and
opposing blade slopes distinguish the side view. The guard and attack
poses follow the separate sword grips in G643 and G646. Normals smooth
the curved steel while retaining the edges of the blades, trim and vents.
The three poses each use 984 of 1,024 available mesh records.

The original-media armour test compares an orthographic projection
with each original image's alpha mask. Intersection over union improved
from 53.2% to 76.8% in front, 38.6% to 72.5% in profile, 60.4% to 69.8%
from behind and 42.7% to 78.4% in attack. The rear reuses the guard.
Depth and finish are inferred.

Strict Bob checks reported watertight parts and the repeat export matched
byte for byte. GCC and Clang verified normals, mirrored winding and UVs.
F31E/J X11 and software GL checks passed for material, shadows and the
four poses. The controlled probe exercised both side directions and the
independent front and attack flip bits, then restored the previous frames
exactly. Front and attack captures from the substituted F31E group were
reviewed. A natural encounter remains open.
## CSB generated groups and floor sensors

F0185 places a group through F0267. F0264 distinguishes levitating
creatures, and F0276 processes floor sensors for a nonlevitating group
before F0163 appends it to the square list. Generated groups now retain
the existing list order and process the applicable creature sensors.

A controlled original F31E dungeon test moves a C002 onto a C006 square.
A nonlevitating generation disables the once-only C002 and queues its
effect, while a levitating generation leaves it untouched. The test
also checks the group is at the list tail. The previous runtime fails
the nonlevitating case. The full local accumulator suite passed after
updating its list-order expectations to match F0163. This does not
establish natural encounter timing or all floor-sensor interactions.

## CSB Modern ambient haze follows dungeon light

PANEL.C F0337 selects the F31 dungeon palette from the party light.
Modern now scales ambient light scattered by the medium with the same
source-light estimate used for specular illumination. Local torch scattering
remains independent. The palette thresholds are not physical intensities,
so this is an interpretation of the original lighting state.

The F31E/J wide GL tests passed with ambient haze enabled and disabled,
including invalid setter values and restoration. The original palette
0/5 material refresh test also passed for both editions. Natural
torch-depletion transitions and physical display appearance remain open.

## CSB Modern torch scattering at open pits

ReDMCSB DUNVIEW.C F0116–F0118 selects the visible floor-pit view.
Modern represents its opening as an inset shaft. Torch scattering on
shaft-wall views now tests below-floor samples against that opening,
matching the direct-light visibility approximation. Samples in other
squares cannot receive light through this opening.

The production GLSL GPU test covered above-floor, open, blocked, adjacent
and below-floor light cases. F31E/J wide floor-type GL tests and shared
viewport comparisons passed with original media. These tests establish
the visibility calculation and scene submission. A natural pit encounter
and volumetric appearance against Tsugaru remain unreviewed.

### Wall storage hand transfers

ReDMCSB MOVESENS.C F0275 uses F0297/F0298 for leader-hand transfers.
The runtime now routes wall storage hand changes through the existing
leader load accounting and LOAD redraw flag handling. Explicit caller-owned
hands remain independent of party load.

A controlled original F31E MINI.DAT test picks up and deposits an existing
object through a C013 wall sensor. It checks the hand, load and LOAD flag
after each action. The prior runtime fails the pickup load check; the
updated runtime and full local accumulator suite pass. This does not verify
natural input timing or every wall sensor effect.

## CSB C10 Mummy poses and linen folds

The CSB Bob model adapts the shared Mummy study's staggered wrists and
turned linen folds to G613-616. Separate front, side and rear poses use
968 mesh records each. The 988-record strike raises both fists and opens
the mouth. Both side directions and the attack flip follow F0115.
Unrelated Bob records remain byte-identical.

The two original editions agree on G613, G614 and G615 (pixel FNV-1a
7eea5811, a64c2807 and 958a92d0). G616 is 53 by 83 in F31E (3c776ab0)
and 54 by 82 in F31J (f6ff2876). The original-media test compares
orthographic silhouettes, retaining facial features and excluding black
trailing pixels below the top quarter, as in the cloth projection.
Intersection over union rose from 67.6% to 87.0% in front, 40.5% to
82.9% in profile and 71.5% to 87.6% from behind. Attack improved from
52.9% to 84.8% in F31E and from 51.3% to 85.2% in F31J.

The previous attack check left the Mummy facing sideways, selecting
G614 again. The corrected probe turns it back, checks G616 and its flip,
then verifies exact restoration. For the carried projectile test only,
the probe places the Mummies on the left to avoid hiding the potion and
restores their cells afterwards. Both F31 editions passed the X11 and
software GL checks, including all 180 floor routes. Strict Bob checks,
repeat export and GCC and Clang geometry checks passed. The F31E group,
side, rear and strike captures were reviewed. Depth and cloth finish
remain inferred.

## CSB Modern diffuse bounce on grazing walls

DUNVIEW.C F0128 presents the F31 wall set. A Tsugaru comparison at
(9,0), facing south, showed that Modern's grazing wall faces fell
substantially below the source brightness. Modern now adds a diffuse
bounce to structural wall faces as their geometric normal turns away
from the key light. It fades with the source light estimate and leaves
key-lit faces, actors, decals and pit shafts unchanged. The bounce is a
Modern lighting interpretation.

In three left-wall crops the original mean luminance was 181.64,
152.13 and 120.89. Modern measured 204.18, 108.81 and 78.58 before,
and 204.18, 125.40 and 120.62 after. A right-wall crop improved from
75.50 to 100.36 against 144.07 in the original. The production GLSL
test checked the grazing transition and dark source row. F31E/J wide
floor-type and shared-output GL tests passed. Other wall sets and
continuous movement still need visual review.

## CSB Modern diffuse bounce on grazing ceilings

The F31 source ceiling remains visible above the far corridor in the
Tsugaru prison entrance capture. The Modern ceiling lost much of its
brightness as the key light became tangential. The same source-aware
diffuse bounce used on walls now applies to the base ceiling surface.

At (9,0), facing south, the center ceiling crop at y=30 measured
137.7 in the original, 59.0 before and 71.8 after. At y=40 it moved
from 36.5 to 67.3 against 108.8 in the source. The horizon fade still
limits the far ceiling. The normal-filter GLSL test and F31E/J wide
floor-type and shared-output GL tests passed. Other scenes and motion
remain unreviewed.

## CSB teleported explosion arrival sensors

ReDMCSB MOVESENS.C F0264/F0267 distinguishes C15 explosions from C14
projectiles. F0267:893 calls F0276 at the destination of a C15 move.
The authenticated C15 transition now supports a single remote C001 floor
sensor without immediate side effects. A failed timer insertion restores
the source link. Complex sensors, wall destinations and chained teleporters
remain deferred.

A controlled original F31E test retargets a C01 to an original C001 and
attaches a live C15. The destination opens the selected fakewall during
the tick. The prior runtime leaves the C15 at its source. The full local
accumulator suite also passed. Natural explosion and teleporter timing
remain unverified.

## CSB C08 Rive lights and attack

F31E and F31J agree on G607 (64 by 13, pixel FNV-1a e5546287) and G608
(64 by 93, 7b332497). The Bob model places 28 white and nine grey lights
above the empty floor row. Its front projection matches the palette slots
at all 832 G607 pixel centres before lighting, including 72 lit samples.

The attack has four tapered eyes, a jagged white rim of varying width,
unequal red strands, a shadow and scattered ash. Its front silhouette
intersection over union rose from 42.7% to 57.6%. The mesh matches 215
of 262 yellow and 655 of 762 black samples in G608. Retaining the
original width and reducing the height from 1.0207 to 0.99 leaves
clearance under the one-unit ceiling. The depth and overlapping strands
remain interpretations of the front artwork.

Strict Bob checks reported watertight parts. Repeat exports matched
byte for byte. GCC and Clang passed the geometry checks. The F31E/J X11
and software GL probes switched the C07 group to C08, checked the F0115
mirror bit in both poses and restored the original frame exactly. The
F31E idle and attack captures showed the lights and full upper strand.
A natural encounter remains unverified.

## CSB once-only teleported explosion sensor

F0272 disables a OnceOnly sensor before publishing its effect. The
bounded C15 arrival path now admits a single remote C001 with OnceOnly
set and restores its type if timer publication fails. Audible and local
effects remain deferred.

The original F31E controlled C01/C001 test now checks both reusable and
once-only arrivals, including the disabled sensor and opened fakewall.
Natural timing and failure injection remain unverified.

## CSB Modern ceiling bounce at intermediate angles

The ceiling now retains a diffuse bounce even on faces directly lit by
the source key. The grazing contribution remains in place. At the F31E
prison entrance, the center ceiling crop at y=20 rose from 109.0 to
121.2 against the source 158.2. At y=30 it rose from 71.8 to 82.9
against 137.7. The source and Modern perspective and lighting still
differ. The production GLSL test checks the direct, grazing and dark
limits. F31E/J wide floor-type and shared-output GL tests passed.
A narrower horizon fade was also tried and rejected because it brightened
the wall boundary without improving these ceiling crops.

## V2.2 shared Vexirk palette and casting height

F31E/J LIGHT0 decoded identically for G627..630 (30x49, 29x49,
30x49, 64x56). ReDMCSB DUNGEON.C G0243:708 and DUNVIEW.C
G0219:1641, F0115:5321-5343 select side and rear before frontal
attack. The live viewport selects the shared Bob mesh before its
bitmap fallback. CSB now routes eyes to active index 8, hands to
0 at rest and 8 in attack, and sparks to 11. It restores the
56/49 height ratio after per-pose normalization.

Bob 1.3.1 strict checks passed for the existing 26 parts at rest and
hit. The focused shared creature test checked packet material slots,
palette sampling and height. The original F31 material test passed
on both editions.

A private fixed-camera GL check used the original FM Towns disc's
CDATA and CJDATA MINI.DAT members. Both matched the boot profile's
FNV-1a values and the dungeon tail checksums. Map 8 contains twelve
placed C14 groups. F0195 activated 34 groups on that map. The CSB
viewport submitted 23,994 C14 vertices per facing with the shared
mesh and LIGHT0. All 22 pairs of 640x400 English and Japanese frames
matched byte for byte. Looking south from (3,25) shows the original
0x105A group at (3,26). Looking south from (4,26) shows two Vexirks.
The initial captures showed grey robes, dark hands and red eyes, though
the eyes were faint and the yellow waist tie was missing. This check used
camera overrides without changing group records or forcing attacks.
Walking there, casting in live gameplay and matched emulator frames
remain unverified.
## CSB Modern neutral ceiling illumination

The source-derived environment contains warm floor samples. Apply the
existing source-chroma adaptation to the structural ceiling as well as
the walls and floor. Colored surfaces retain their source-dependent
adaptation. The change excludes decals and nonstructural geometry.

At the F31E prison entrance, the original ceiling crop at y=20..29 was
neutral grey. In the corresponding Modern crop, the range between mean
RGB channels fell from 3.43 to 1.00 byte values. At y=30..39 it fell
from 4.25 to 1.83. A wall control crop was unchanged. These measurements
use a fixed camera and software GL. The original and Modern brightness
still differ, especially near the horizon.

The normal-filter GLSL test, shared creature and Bob checks, and F31E/J
wide shared-output GL tests passed. Natural motion and physical HDR
display output remain unverified.

The ceiling's indirect lobe now broadens at intermediate distance from
the source key. At the same entrance, mean brightness at y=30..34
rose from 80.7 to 92.0 against the original 131.9. At y=40..44 it rose
from 69.7 to 84.6 against 97.8. The near and far crops were unchanged.
A constant far boost was rejected because it overlit y=50..54.
The production GLSL transition test and F31E/J floor-type and shared
output tests passed. The lobe is an approximation and needs review in
other scenes and during movement.


## CSB audible teleported explosion sensor

F0276 requests an audible C001 switch sound at the destination before
F0272 publishes the effect. The bounded C15 arrival path now permits
that sound and restores pending audio state if publication fails.

The controlled original F31E test checks a reusable silent C001 and an
audible once-only C001. The latter opens the fakewall, disables the
sensor and plays the FM Towns switch sound. Natural timing and failed
timer injection remain unverified. Local effects remain deferred.

## CSB Modern Vexirk woven materials

The sash mask now uses 4×4 subpixel sampling around the original
G627–630 row and arc coordinates. This smooths the narrow knot and band
edges at larger output sizes while retaining the source palette. The
focused test checks the original interior colors and 1,939 blended atlas
texels. The controlled 1792×1088 view and F31E/J GL tests passed. The
subpixel edge width is a Modern interpretation.

The Vexirk's robe and sash now have separate roughness and tangent-space
weave normals. The source-derived sash mask selects the smoother fabric.
The eye, hood and discharge bands retain flat normals with separate
roughness. The atlas is generated once per viewport and uses the existing
filtered actor-detail path.

The focused test checks normal length, distinct cloth and sash roughness,
and the unchanged flat bands. F31E/J Modern GL, wide door GL, wide scene
and native door animation tests passed. The weave is an interpretation
of G627–630. Its appearance during natural movement and at physical 4K
display distances remains unverified.

## CSB Modern G630 Vexirk discharge

The Modern cast gives only the yellow discharge an emissive contribution.
The red eyes and hands retain ordinary lighting. The fourth atlas band is
reserved for the appended G630 sparks during a cast. The shared creature
test checks every preceding body corner stays outside that band. Both F31
original-media GL probes passed with the cast, flip and restoration checks.
The emissive strength is a Modern interpretation and does not establish
the original game's cast timing.

The discharge also uses a warm-white emissive core on front-facing
surfaces. Its higher HDR radiance feeds the existing bloom pass. The
controlled 1792×1088 F31E scene shows the effect with bundled PBR and HDRI.
The GL probe checks the core changes emissive pixels and rejects nonfinite
values. Both original-media editions passed. The core is an artistic
interpretation of G630 and does not change the source silhouette.

During a cast, a single bounded point light at the Vexirk's upper body
also illuminates nearby surfaces in the active palette's yellow. It shares
the torch visibility, wall masks and 16-light budget. A black palette entry
disables the light. The renderer accepts optional linear RGB spectra and
uses the original warm spectrum when none is supplied. Both direct light
and atmospheric scattering use the selected spectrum.

The F31E/J GL probes passed. A controlled source-scene test changed 218,669
pixels when switching the light spectrum and restored the warm output exactly.
The test also rejects a nonfinite spectrum and verifies that changing the
spectrum resets temporal history. The light is an artistic
approximation and does not model individual sparks or establish physical
light intensity. Crowded scenes can exhaust the shared light budget.

ReDMCSB `DUNVIEW.C` G0219:1641 and F0115:5321-5346,5465-5468
select the frontal cast and its flip for C14 (`DUNGEON.C` G0243:708).
Both F31 editions decode G630 to 64 by 56 with index FNV-1a
`198c503d`. The open hands now span the original 46 columns, up
from 36.75. CSB keeps the shared Bob body and replaces its four
trailing light parts during a cast. The new branching discharge uses
246 points and 440 triangles. The full cast fits in 24,258 of the
24,300 available vertices. A packed cast keeps the central 18 columns
at full width and bends the outer edges into its quarter square.

Bob 1.3.1 strict checks passed for all 26 shared parts at rest and
in attack and both new spark parts. Re-exporting the CSB mesh produced
identical bytes. The local eightfold supersampled mask comparison
improved cast intersection over union from 61.5% to 73.5%. The other
three views remained at 92.2%, 79.6% and 92.8%. Sampling visible
triangles at native pixel centers gave 1318/1808 for G630. Of the 401
yellow pixels above the waist, 226 aligned with the modeled arcs, up
from 42. Matching red samples rose from 26 to 70 of 113. Depth and
individual forks remain interpretations of the original artwork.

GCC and Clang shared creature checks passed. Both F31 editions passed
the default and software GL probes with a mirrored cast and exact
restoration of the original Rockpile frame. A separate MINI map 8
check used 22 fixed camera positions per edition. All resting frame
hashes matched the previous build. English and Japanese hashes also
matched after setting the attack bit on the placed group at (3,26),
then on five additional packed groups, and with the cast flip. All 23
submitted cast packets per edition stayed inside their source squares
in each six-group run. Live attack timing and a matched emulator
comparison remain open.

## CSB Modern Mon Vexirk waist tie

ReDMCSB DUNVIEW.C G0219:1641 and F0115:5319-5394 select G627..630.
Both F31 editions show a yellow band over a tan edge (indices 11 and
10). The front knot and tails span rows 28..35 at rest and 35..42 in
the attack. The CSB adapter uses rest-space coordinates on the existing
robe and overlap. The tie is a material detail. The geometry is unchanged.

The focused adapter test checked palette slots, the gap between the tails,
casting UVs and the rear seam. Fixed-camera GL captures of the original
map 8 groups with LIGHT0 matched byte for byte across 22 F31E/J pairs.
The same 22 pairs matched between editions after setting the attack bit
on group 0x105A in a separate diagnostic run. Looking south from (3,25)
showed the tie in both poses. The shorter end is partly obscured at rest
and the longer end appears slightly broad.

The available Tsugaru state reproduced the prison entrance. The admitted
Japanese user save also starts on map 0. No matched map 8 emulator frame,
walked approach or naturally timed cast was verified.

## CSB wall object sensor rotation

MOVESENS.C F0276:1790 passes CM1_CELL_ANY to F0272 for both
floor and wall object arrivals. F0271 consequently rotates the full
sensor run on the wall, even when only one cell was triggered.

A controlled original F31E wall fixture retains the source sensor
records, assigns distinct packed cells and drops an object through the
alcove path. The corrected runtime rotates the run; the prior runtime
leaves the first sensor in place. The local accumulator suite passed.
Natural multi-sensor encounters and other local effects remain unreviewed.

## CSB Modern Armoured Worm pose heights

ReDMCSB DUNVIEW.C G0219:1642 and F0115:5321-5346 select G631..634.
The original English and Japanese frames decoded identically at 62x59,
112x43, 57x58 and 64x67. The shared mesh previously had the same
59-row height for every pose. The CSB adapter now applies 59 rows at
rest from the front, 43 from either side, 58 from behind and 67 when
striking from the front. Side and rear aspects take precedence over a
strike. The adapter adjusts normals with the height scale.

The focused geometry regression failed on the old adapter and passed
after the change. The original F31 material and scene Things checks
passed for both editions. Bob strict checks passed for both shared poses.
The mesh and DM1 code are unchanged.

Private GL checks used the checksum-verified F31E/J MINI.DAT dungeon
tails. Map 4 has C15 groups at (21,18), (23,18) and (22,13). The map
order 15, 3, 9, 0 selected LIGHT0 replacement sets 0 and 2 for slots
9 and 10. Cameras at (20,18) looking east and (24,18) looking west
showed placed groups. A separate diagnostic facing and attack override
for 0x1097 showed the lower side profile and raised jaws. The frontal
rest view from (20,18) remained unchanged in F31E. This baseline showed wall
intersections and rejected nearby camera views. No natural attack timing
or matching Tsugaru encounter was verified.

## CSB held-object transit and floor sensors

CLIKVIEW.C F0374:171 places the held object via F0267 with
CM1_MAPX_NOT_ON_A_SQUARE. MOVESENS.C F0267 resolves the destination
chain before calling F0276 at the final destination (lines 441–538,
896). It does not notify the intermediate teleporter square.

A controlled original F31E fixture moves a C001 onto an original
teleporter and drops a held weapon through it. The prior runtime
incorrectly activates the intermediate sensor; the corrected runtime
links the weapon at the destination without activating it. The local
accumulator suite passed. Natural chained drops, special altar effects,
and resource-exhaustion behavior remain unverified.

## CSB F0255 consumed bones and square-list capacity

TIMELINE.C F0255 step 1 calls DUNGEON.C F0164 when it finds matching
bones. F0164:1894-1908 removes the square's first-Thing table entry
and updates column counters when the Thing is the square's last one.
The F31 path then marks the bones record unused.

A controlled checksum-verified F31E fixture changes a sole original
junk Thing to bones and dispatches C13 step 1. The prior runtime left
the square-list flag set; the corrected runtime reclaims the slot and
queues step 0. The full focused accumulator passed. Natural altar
placement and multi-stage rebirth timing remain unverified here.

## CSB Modern Armoured Worm corridor clearance

ReDMCSB DUNGEON.C:709 assigns C15 a half-square. GROUP.C F0176:86-99
pairs the cells by direction. DUNVIEW.C F0115:5244-5284 draws a column
or row according to facing. Normal and wide views now center each worm
along the length of its occupied half. Centered singletons stay centered.
The viewport fits each new C15 template to 0.48 by 0.98 squares, leaving
0.01 on each edge. This is a Modern clearance choice. It preserves pose
height, packed group cells, the shared model and normal depth testing.

In the original F31E MINI.DAT map 4 view from (24,18) facing west,
0x1098 at (23,18) formerly extended to x=-0.6946 past the x=-0.5
wall. Of 16,296 submitted vertices, 2,088 lay inside wall cells.
Its corrected rear pose spans x=-0.49..-0.01 and z=-1.49..-0.51.
The tip is visible again. The foreground worm appears narrower and
the side profile flatter. The renderer keeps this footprint in open
space too, avoiding changes in scale as nearby walls come into view.

A private GL check used the original F31E/J placements and LIGHT0 with
map 4 replacements. Each edition covered the original orientation and
five controlled poses of 0x1098 (four directions and a frontal attack).
All 24 submissions of 0x1097 and 0x1098 stayed within their own squares.
The scene and wide placement checks passed with original media in both
editions. Controlled tests covered all camera directions and cells,
paired and centered placement, pose heights and normals. These fixed
cameras do not establish parity during movement or a live Tsugaru match.

## CSB Modern Rockpile quarter-cell clearance

ReDMCSB DUNGEON.C G0243:686 assigns C07 quarter-square size.
DUNVIEW.C F0115:5225,5244 distinguishes a centered singleton from
the packed cells. On original F31E/J prison map 1, the two Rockpiles
at (15,5) use cells 0x01. Looking south from (15,4), the second
member formerly reached x=0.6483 across the wall at x=0.5. Of 15,600
submitted vertices, 788 lay in wall cells. The first member also
extended into its neighbor's space.

The viewport now fits a noncentered C07 copy to 0.48 by 0.48 squares
before translation. It keeps both source pivots and pose heights.
The two visible footprints are narrower and the piles are easier to
distinguish. Centered 0xff copies retain the original dimensions.
The world and GPU caches distinguish the two variants.

Private GL checks used ten fixed cameras in each edition with LIGHT0
and default F0093 sets 8 and 12. A second run forced the first member
of groups 0x100A and 0x1007 to attack. All 176 submitted Rockpiles
stayed inside their squares. The centered-only captures at (16,6)
looking south and (17,7) looking west remained byte-identical to their
baselines. The focused scene and wide placement checks passed with the
original English and Japanese data. A controlled attack flag does not
verify natural combat timing or a matched emulator frame.

## CSB F0212 projectile exhaustion placement

PROJEXPL.C F0212 calls F0267 with CM1_MAPX_NOT_ON_A_SQUARE when
a non-C15 projectile cannot be allocated (lines 60–66). MOVESENS.C
F0267 rotates ordinary objects on relative teleporters and notifies
only the final square. CM2's rotation exemption applies to F0215
projectile-associated objects instead.

A controlled original F31E fixture fills the projectile list and
throws a weapon on a relative teleporter. The previous fallback left
the weapon's cell unrotated; the corrected fallback places it in the
rotated cell at the destination. The focused accumulator passed.
Natural exhaustion and chained launcher cases remain unverified.

## CSB F0249 pit object unlink

MOVESENS.C F0276:1616 calls F0164 when removing a non-party
Thing. DUNGEON.C F0164 clears the square's list flag and compacts
the first-Thing table when the last Thing leaves. The runtime's pit
consequence path previously left an empty list entry behind.

A focused test opens an original F31E closed pit after placing a
source C05 on it in memory. It checks the destination object and
the vacated source flag. The old path failed the flag check; the
corrected path passed. Natural play and other consequence paths
remain outside this test.
## CSB Modern crowded scene capacity

The renderer now accepts 32 actor draws. Torch lights retain a separate
16-entry shader budget.
Additional actors retain their geometry, depth and material. Focus
sampling stops at the existing 128-sample texture capacity.

The original English MINI campaign at map 6 (11,17) east renders through
the full viewport. An F31-derived armour test puts the first 31 draws
outside the view and verifies that the final draw changes visible pixels.
The F31E/J material and controlled viewport tests pass. Separate local
original-media probes rendered all 15 selected campaign views in both
editions, including the three previously rejected views.
This does not establish parity for lighting beyond the budget or scenes
with more than 32 draws.

## CSB Modern crowded focus sampling

The 128-candidate focus pass now shares its budget among all potential
creature subjects. With 32 subjects it samples up to four triangles each,
so later subjects can contribute to the nearest-visible-depth selection.
Scenes with at most 16 subjects retain up to eight samples per subject.

The focused budget checks and GPU visibility test passed, as did the
F31E/J armour and viewport tests. These checks do not measure focus
stability during live combat or on a physical display.

## CSB F0318 death inventory transit

CHAMPION.C F0318:1547 calls F0267 with CM1_MAPX_NOT_ON_A_SQUARE.
Inventory objects now resolve the transit chain before linking and
processing destination sensors. The previous path linked and notified
the party square first.

The focused original F31E test places a controlled C004 on a C01 and
kills a champion carrying a matching weapon. The baseline triggered
the intermediate sensor; the fixed path leaves it armed and places
the weapon at the destination. Natural death on chained transit
squares and the separate F0319 bones placement remain unverified.

## CSB Modern crowded actor shadows

Contact ellipses and body shadow proxies now cover all 32 actor draws.
The torch-light budget remains 16. An F31-derived armour test puts the
shadow caster after 16 offscreen actors and verifies that it shadows
volumetric light. Both editions passed. Hardware GPU uniform limits and
crowded-scene frame times still need measurement.

## CSB F0319 champion bones transit

CHAMPION.C F0319:1616 places the protected C10 bones through F0267
from nowhere. The runtime now resolves transit before linking and
processing the destination's floor sensors.

A controlled original F31E fixture kills a champion on a C01 with
a C004 matching the bones. The baseline consumed the intermediate
sensor; the corrected path keeps it armed and places the protected
bones at the destination. Natural deaths on chained transit squares
remain unverified.

## CSB Modern Rockpile surface grain

The generic creature color texture put regular brick courses on C07
boulders and timber. C07 now uses the same periodic stone and timber
height fields as its normal map to vary the source palette colors.
The eye and attack arc colors remain unchanged.

F31E/J G605 contain 466 pixels matching the stone palette entry and
199 matching the timber entry in the base-palette check. The generated
stone color range was 84–121 in the initial test. The focused texture and original
GL tests passed. A 1792×1088 PBR/HDRI capture at the Slogar arrival
removed the visible brick courses. Surface detail is procedural and
still needs review during movement and at other distances.

## CSB Modern Rockpile fine grain

The C07 stone height and color fields now include a restrained 59×127
periodic component. The F31E/J source and focused texture tests passed.
The measured red-channel range was 83–120 with the test palette. The
1792×1088 PBR/HDRI arrival capture retains the original palette and shape.
Long fragments still show some directional stretching.

## CSB PCRecomp differential recheck

The local PCRecomp harness compared the authenticated CSB.EXE load module
at windows 0x400, 0x800, 0xc00 and 0x1000. All 2,768, 2,048, 1,920
and 2,000 instruction-vector pairs respectively agreed with x86 execution.
This checks isolated instruction semantics. It does not establish
whole-game execution or visual parity.

## CSB Modern pit-floor contact isolation

The actor contact and surface-shadow passes now apply the party-level
floor proxy only to the matching y=0 plane. Actors below that plane are
excluded from the proxy. The old one-sided height check also shaded lower
pit floors.

In a controlled F31 GL test, a transparent actor changed 776 pixels on a
floor one unit below the party. The corrected pass changes none there and
still shades the party-level floor. Actor-bound checks and both editions'
original viewport tests passed. Contacts for actors on separately rendered
lower floors need a height-aware proxy.

## CSB Modern Rockpile object-space stone projection

The C07 sculpt's narrow UV islands stretched the stone grain across
individual facets. Modern now samples the existing CSB palette and relief
fields along three object-space axes, blending by the surface normal.
The projection follows the source pose and its reflection. Timber, eyes
and attack arcs retain their existing UVs and colors.

The focused GL test checked color and normal invariance across four
rotated and reflected poses. F31E/J wide GL tests passed. A natural
1792×1088 Slogar-route capture showed the changed stone surface in both
editions. An English before/after comparison confined changed pixels to
the actors' bounding region and found no changes in the sampled background.
Live attack appearance and sustained GPU performance remain unverified.

## CSB Modern contact on sloping surfaces

The contact pass now compares neighboring depths with the local projected
depth plane. A sloping floor no longer counts its own depth gradient as
an occluder. The plane uses the smaller compatible one-sided slope at
silhouettes to avoid following a depth discontinuity.

The focused GL fixture measured 0.034877 false occlusion on a sloped
plane before the change. Flat and both slope directions now measure
zero within 0.0001, and a nearby occluder still registers. The temporal,
Rockpile projection and F31E/J wide GL tests passed. A natural Slogar
capture showed no obvious new artifacts. The extra depth samples need
measurement on physical 4K GPUs.

The shared depth-plane helper also uses a one-sided slope at the image
border, where the second neighbor is unavailable. Before this correction
the right-edge fixture reported 0.100656 false occlusion on a plane.
The contact fixture now covers all four edges and two corners.

## CSB HDR renderer capability fallback

The CSB opt-in driver loop now checks the created renderer's linear
output colorspace and native FP16 texture support before accepting it.
An unsuitable renderer is destroyed and the next driver is tried. If no
driver qualifies, normal SDL renderer creation remains the fallback.
Headroom is checked separately at presentation so an SDR window can move
to an HDR display without recreating a suitable renderer.

The focused SDL property test rejects missing FP16 formats and nonlinear
output, and retains a suitable renderer across an SDR/HDR property change.
The dummy-driver test also passed with SDR presentation. Physical HDR
driver selection and monitor signaling remain unverified.


## CSB F0266 source kinetic and destination fireball

MOVESENS.C F0266 (lines 302–329) scans the source list before the
destination list. A single destination fireball can now follow validated
simple source impacts. PROJEXPL.C F0217 owns the fireball burst and its
effects before the group is linked to the destination.

The focused original F31E/J dungeon checks passed with a relocated original
C04, controlled source arrow and destination fireball. Both failed against
the previous runtime. The tick suite passed 11,769 checks. Natural timing,
lethal outcomes and other mixed explosive categories remain open.


## CSB F0266 mixed fireball source validation

The mixed source-impact and destination-fireball route now checks the
F0216 source identity before modifying the dungeon. MOVESENS.C F0266:292-310
scans both lists, while PROJEXPL.C F0216:294-305 reads the associated
weapon or explosion Thing. Missing weapons, mismatched spell Slots and
unsupported owners are rejected before the impact.

Original F31E/J dungeon checks passed with a copied original C05, a
controlled C04 and C49s, including corrupted Slot rejection without
changes to the raw dungeon, RNG or queued moves. The focused tick suite
passed 11,777 checks. The new negative checks failed against the previous
runtime. This validates ownership, not natural timing or F0216 damage
and RNG parity in the F0266 collision helper.


## CSB F0266 mixed fireball impact rolls

The authenticated mixed source and destination fireball path now calls the
existing F0216 source resolver before F0190, using the same G0349 stream for
the impact and its consequences. PROJEXPL.C F0217:535-539 calls F0216
before applying creature damage. Other F0266 paths retain their existing
behavior.

The focused original F31E/J dungeon tests passed with controlled C04/C05/C49
owners. The tick suite passed 11,787 checks. An independent C05 F0216
receipt and RNG oracle failed on the previous runtime and passed now.
Lord Chaos has Defense 255, so its unchanged health does not prove lethal
damage behavior. Natural combat timing and other F0266 routes remain open.

## CSB F0349 charged consumable verification

The F31 English and Japanese original dungeon tests allocate C09 and C08
entries from the loaded dungeon pool and initialize controlled consumables.
They verify two waterskin charges, the +800 water gain and 2048 cap, retained
ownership, load changes, and rejection when empty. A power-250 C13 EE potion
checks the 900 mana cap, excess-mana reduction, retained power and empty-flask
weight. The champion and consumables are controlled fixtures. Natural
campaign encounters and paired emulator timing remain unverified.

## CSB Modern center field behind a closed D2C wall

ReDMCSB DUNVIEW.C F0128 calls F0118 before F0121, whose F0765
copies the D2C wall without transparency. The C704 center field at
(77,25), 70x49, is entirely inside the C709 wall at (59,19), 106x74.
DUNGEON.C F0172 resolves a closed fake wall to the same wall element.
The viewport now omits the covered field and accepts this bounded case,
including foreground geometry and Things. Other overlapping field cases
retain their existing checks.

The original F31E/J GL tests compare solid and closed fake walls against
the field-free baseline with side walls present. They verify the field
is covered and an unsupported nearer wall still rejects the frame.
A private MINI startup probe also rendered map 4 from (18,4) north with
group 0x104E in both editions after the previous renderer rejected it.
This is a controlled camera placement. Matching emulator frames and
natural movement remain open.

The same original-media tests also exercise shared GPU output, which
otherwise rejects CPU-only field overlays.

The shared SDL HDR merge also checks the window and renderer headroom
together. The focused CSB presenter test now mocks the HDR entry points
and verifies that a rejected upload restores SDR and redraws the frame.
The SDL dummy-driver test verifies the unsupported-display fallback.
Physical HDR output remains unverified.


## CSB F0349 original floor-food pickup

The English F31 MINI.DAT contains a checksummed original dungeon segment.
The focused test selects a single edible Thing actually linked on a corridor
square, positions a controlled party on that square and invokes the runtime
F0373 pickup, F0297 hand ownership and F0349 consumption. It checks square-list
removal, the held and consumed load, the G0242 food gain and detached Thing.
ReDMCSB CLIKVIEW.C F0373, CHAMPION.C F0297 and PANEL.C F0349 provide the
source ordering. This extends the controlled allocated-Thing checks to an
original floor chain. The party position and champion are controlled, and
the test does not establish a naturally travelled route, M11 pointer or
animation timing. The Japanese MINI.DAT is not the same dungeon segment.

## CSB F0193 original Giggler ownership

The focused F31E MINI.DAT test authenticates the embedded dungeon and finds a
linked C04 Giggler at map 2 (0,4). It checks the F0175/F0193 receipt against
the actual group record, rejects an out-of-range creature and wrong square,
and rejects a dead champion. Only the behavior nibble is set to the F0193
attack state in the loaded copy. GROUP.C F0193 and F0175 supply the ownership
and creature-count rules. This checks source ownership, not a naturally
executed theft or its combat timing.

## CSB Modern scaled scene luminance resolve

The display pass now restores bounded local luminance contrast when the
scene is rendered below output resolution. The RGB ratios remain unchanged
and the native-resolution path skips the four neighborhood samples.
The production GLSL test checks native bypass, scaled contrast, chroma and
an extended-range highlight bound. F31E/J wide floor tests and the wide
viewport shader tests passed with software GL. A controlled F31E corridor
on the local Radeon at 3840x2160 measured 41.80 ms median shared at native
scale and 27.02 ms at 70 percent, over three samples each. These include GL
completion and do not establish sustained gameplay throughput.
The F31J 7680x2160 corridor at 70 percent measured 61.54 ms shared and
76.91 ms readback over two samples on the same GPU.

## CSB material remapping and mirrored normal regression

The G439 material remap exposed a synthetic mirrored-normal probe that
sampled the new damaged Ra rectangle. The probe now uses unused atlas rows,
so it tests tangent handedness without invoking the door material.
The scene shader also captures UV derivatives before the material-specific
translation, avoiding artificial atlas jumps in the material footprint.
The original F31E/J Modern GL and wide door tests passed with software GL,
along with the DOF shader test. The mirrored-normal test does not validate
natural door destruction timing.

## CSB F0193 carried-object order

ReDMCSB GROUP.C F0193 calls DUNGEON.C F0163 when a Giggler already
carries a possession. The runtime now appends the stolen object at the
end of that chain instead of replacing its head. The empty-group case
retains the source's documented BUG0_12 behavior. Invalid or cyclic
chains are rejected without modifying the links.

The original F31E MINI.DAT regression uses a linked C04 Giggler and two
original floor foods, with controlled party placement, inventory and RNG.
It dispatches a queued C38 attack and checks the unchanged head, appended
object, terminator, load and health. The previous implementation fails
this check. This does not establish a natural theft encounter or the
F31 magic-map-panel slot-selection branch.


## CSB F0193 inventory redraw ownership

CHAMPION.C F0300 marks the viewport when the affected champion owns
G0423, and marks the panel for an action-hand scroll or closed chest.
The queued F0193 theft path now receives the displayed inventory owner
before the CSB tick and applies those redraw flags on removal. An inactive
inventory does not receive either flag. This covers the theft path, not
every caller of F0300 or a natural encounter.

The original F31E MINI.DAT regression dispatches a linked Giggler against
controlled ready-hand food and action-hand scroll possessions. It checks
selected and inactive ownership, scroll closure, carried links, load and
identical RNG outcomes across the two ownership states. The previous
runtime fails the ownership check.


## CSB F0193 selected panel refresh

CHAMDRAW.C F0292:1060-78 draws the normal inventory panel through
PANEL.C F0347 when F0300 marks a selected action-hand scroll or chest.
The CSB runtime now signals this specific refresh to M11 after the tick.
M11 restores its normal panel and closes the chest cache through its
existing source-backed path. Eye, mouth and candidate overlays retain
ownership until their normal release paths restore the panel.

The original F31E MINI.DAT queued theft test checks that the refresh
is requested only for the selected action-hand scroll or chest, and
that ready-hand theft and inactive inventory do not request it. This test
does not exercise the complete SDL panel presentation or a natural theft.
The focused M11 target also compiled and linked.


## CSB F0368 candidate leader redraw ownership

CLIKCHAM.C F0368:51-68 assigns the leader and transfers the held
object's load even for the open G0299 candidate. It requests the new
leader's icon, load and name redraw only when that champion is not the
candidate. The CSB runtime now preserves that distinction without clearing
existing candidate flags or suppressing the previous leader's redraw.

The focused original F31E MINI.DAT test imports a decoded mirror record
into a controlled party and exercises candidate and ordinary leader
selection. It checks direction, leader identity and both redraw owners.
The previous runtime fails the candidate flag check. The fixture reuses
the single decoded mirror record and does not establish a natural
candidate-panel death or full SDL presentation.


## CSB F0331 selected time-effect panel

CHAMPION.C F0331:2483-2492 marks the selected inventory's panel after
a time-effects pass only when its content is food/water/poisoned or
skills/statistics. The CSB runtime now marks that owner. M11 supplies
the active food or statistics page before the source tick. Other
panels and the open mirror candidate retain their ownership.

The original F31E MINI.DAT regression imports a decoded mirror and
uses a controlled three-champion party. It checks the selected page,
a non-qualifying chest/scroll page and the excluded candidate. The
previous runtime fails the selected-page assertion. The M11 source
compiles in syntax-only mode. This test checks runtime redraw flags,
not the complete SDL panel raster or natural inventory timing.

## CSB Modern static geometry reuse

The panoramic presenter retains the static mesh and draw packet when the
source projection, door record fields and animation, atlas coordinates and
viewport dimensions are unchanged. The source Thing list and live group
ownership are still resolved each frame. Other scene preparation calls
invalidate the cache association.

The F31E/J original-dungeon regression compares cached and uncached mesh,
packet and Thing data through pose, door state, set, atlas and aspect
changes. It also checks live group updates on a cache hit and invalidation
after another preparation call or a failed frame. The Modern GL, wide door,
floor and MINI wall probes passed with software GL, and M11 built.

A local CPU-only run of 1,000 unchanged frames took 35–62 ms uncached and
3–6 ms cached across the two editions and aspects. This measures scene
preparation alone. Continuous movement, GPU upload costs and end-to-end
frame times still require profiling.

## CSB Modern G536 Flamitt

GPT-6.3 Astra and Bob revised the CSB-specific Flamitt glove and added a
distant cut. G0237 and G0209 select G536 for C05 subtype 3. F0142 and F0115
retain the same flight aspect without a lateral flip. The charge icon
changes from C014 to C015 while the floor aspect stays G536.

The F31E/J original G536 comparison matches all 192 pre-light palette
samples at both detail levels. Both cuts have 22 closed volumes. Controlled
floor and flight probes passed with hardware and software GL. Black was
interpreted as leather. Natural throws and oblique views against Tsugaru
remain unreviewed.

## CSB Modern static GPU vertex uploads

A separate scene VAO and VBO retain the structural geometry across draws.
Actor, decal and relief submissions keep their dynamic buffer. The renderer
compares vertex bytes so an in-place packet edit also uploads correctly.
The mirrored and primary passes share the same scene upload.

F31E/J Modern GL probes verify no upload on an unchanged packet, one upload
on an in-place edit, and another on restoration with identical restored
pixels. Wide door and floor probes passed with software GL. M11 built.
The counter measures uploads, and does not establish a frame-time gain on
a physical GPU during movement. The CPU comparison and temporal signature
still traverse scene data.

The temporal signature now reuses a scene vertex digest only after the
exact byte comparison succeeds. Changed vertices receive a fresh digest.
The F31E/J Modern GL temporal, camera and actor motion probes and the wide
GL probes passed with software GL. The digest change has no separate
end-to-end timing measurement.
## CSB F0300/F0301 selected inventory redraw

CHAMPION.C F0300/F0301 mark the selected inventory's viewport on
slot changes. An action-hand chest or scroll also marks the panel.
The CSB slot setter now publishes these flags for the selected champion
on removal and addition. Other champions retain their own display state.

The focused F31E MINI.DAT test selects allocated chest, scroll and
ordinary junk records and exercises both directions in a controlled party.
It checks selected and unselected owners and a scroll in the ready hand.
The previous setter fails the test. This verifies redraw ownership flags
and slot transitions, not the complete SDL panel raster or natural input.

## CSB Modern invalid GPU timing fallback

The shared panoramic and source-framed presenters now reject unusable
elapsed-query results. If a driver returns an absolute timestamp or zero,
the query ring is destroyed and the scene uses a fixed 70 percent scale
when allocation succeeds. A failed resize retains the actual prior level.
The independent HDR session retains its wall-time fallback.

The dynamic-scale unit test covers successful and failed fallback state.
The GL timer test and F31E/J Modern GL probes passed with software GL,
and M11 built. The unit test does not force a driver error in a live
shared SDL window.

## CSB Modern G520 Mace

GPT-6.3 Astra and Bob revised the shared Mace and Mace of Order model.
G0237/G0238 select G520 for both, and F0142 retains the flight aspect.
The revised shaft highlights and bevels remove 35 mismatches in the
896-sample F31E/J projection. Exterior black beneath the shaft and right
bevel was interpreted as cast shadow. Bob verifies four closed volumes.

The shared-item and original-media GL floor and flight tests passed with
both standard and software rendering. D1 restoration was exact.
Natural throws and oblique views remain unreviewed.

## CSB Modern wall color reconstruction

Shared-material wall color now uses the existing cubic source filter.
Native coverage remains nearest-sampled and the world-space PBR maps retain
their own filtering. A fixed F31E PBR comparison showed a subtle change
(mean absolute channel difference about 0.42 on the 8-bit output).

The original F31E/J Modern, wide wall, shared luminance and shared PBR
probes passed with software GL. The PBR test previously expected damaged
timber, riveted and Ra doors to change with the shared maps. Its expectation
now follows the existing authored-material remapping. The same test failed
at Door 5 on the unchanged renderer. This comparison does not establish
visual equivalence to a moving Tsugaru scene.
