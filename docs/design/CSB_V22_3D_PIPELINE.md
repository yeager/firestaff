# CSB V2.2 Modern: 3D renderer contract

V2.2 Modern is the requested CSB 3D presentation mode. The game simulation,
click zones and Original renderer remain source-owned. This document records
the implementation boundary; it is not a claim that the 3D mode is available.

## Source inputs and admission

ReDMCSB `DUNVIEW.C` F0111 draws doors, F0115 draws objects, creatures and
projectiles, and F0128 copies source floor and ceiling bitmaps. These call
sites fix the order and source identity of visible surfaces. The V2.2 scene
builder must consume the already admitted dungeon state, bitmap indices and
active RGB6 palette; archive decoding stays in bounded memory. Original game
media under `.firestaff/data` supply colors and silhouettes. No generated
artpack, host PNG cache, emulator or BIOS is a runtime input.

The first material component, `csb_v22_material_from_indexed`, converts a
bounded indexed plane and its source RGB6 palette to linear albedo. Its flat
normal, roughness 1 and metallic 0 are conservative defaults. They do not
represent authored normal or roughness maps. Material maps need a documented
derivation or an original-media source before they can be enabled.
`csb_v22_fmtowns_material_from_graphics` now decodes eight source material slots
from an admitted FM Towns `GRAPHICS.DAT`: floor 78, ceiling 79, D1C wall 97,
door-set-0 D1C panel 248, visible/invisible D1C pits 55/61, teleporter
field 76 and a destroyed D1C panel derived from 248 with mask 439. The base
LIGHT palette is scanned from the original F31 executable with the source
G8151 signature and six-row
validation. The English and Japanese original-media tests check dimensions,
palette values, color variation and conservative material defaults. F0093
dynamic color replacements, later wall/floor/door sets and reviewed texture
UVs remain open. The eight slots are bound in the separate GPU probe below.
`csb_v22_live_material_build_f31` can now rebuild those atlases from the
boot profile's already loaded F31 graphics bytes and the active 16 RGB6
registers retained by M11. It publishes a new immutable material allocation
only after color and detail atlases both pass. ReDMCSB `DUNVIEW.C` F0093
changes creature replacement colors 9/10, while dungeon light selects the
G8151 palette row; the active registers capture both effects. English and
Japanese original-media tests match the base atlases byte for byte, exercise
both packed and generic in-memory graphics buffers, and find 72,936 changed
atlas RGB texels with stable alpha after a valid palette change. This includes
transparent texels and does not count displayed pixels. This seam is
not connected to the active M11 renderer yet; actual frame timing and palette
change cadence still need measurement.

`csb_v22_scene_cell_from_pc34_view_square` maps the PC/I34 view-square IDs
in ReDMCSB `DEFS.H` MEDIA720 to depth and lateral offsets, including D2L2,
D2R2, D3L2 and D3R2. It establishes local coordinates only. The runtime
must still join these coordinates to actual dungeon cell state before it
creates geometry.
The coordinate function also rotates source depth and lateral offsets by
the party direction into dungeon map coordinates. A focused loose-DAT test
loads each local original FM Towns English/Japanese dungeon and resolves all
19 view squares at its initial party pose. It does not infer a wall mesh,
door animation or drawable texture from those square bytes.
`csb_v22_scene_snapshot_build` now reads the 19 mapped cells through a
caller-owned source F0151 adapter. It records source square type and door
state without advancing simulation or modifying the map. A missing source
square rejects the whole snapshot. The original FM Towns English/Japanese
tests also locate a closed D1C door at map 0 (7,15), state 4. Object chains,
additional door metadata and moving state must be joined before complete
mesh generation.
`csb_v22_live_scene_build_pc34` now reads the active CSB runtime profile's
loaded dungeon handle, level, party position and direction. It builds the
snapshot and mesh atomically without media reload or simulation mutation.
English and Japanese F31 tests exercise the original entrance and a closed
door pose through this adapter, yielding 60 and 78 quads. This is the live
source ownership seam; M11 does not yet present its output.
`csb_v22_scene_mesh_build` now constructs unit-scale wall faces and corridor
floor/ceiling quads from a valid source snapshot. It validates the source
square byte and local coordinate before emitting geometry. Both original
FM Towns start views produce 60 quads from 11 walls and eight corridors.
Closed door state 4 now emits a two-sided panel, oriented by the source
square's door-direction bit. Open state 0 emits traversable floor and ceiling
without a panel, matching ReDMCSB `DUNVIEW.C` F0111:4247-4249. The scene
snapshot can now read the source DOOR.Vertical bit (ReDMCSB `DEFS.H`:
1123-1135) through a caller-owned adapter. The authentic F31 D1C door at
(7,15) is vertical in both editions. Its states 1-3 lift a clipped panel in
quarter-height V2.2 modelling steps. Source-split moving doors now emit two
panels, each displaced by a quarter of its half-span per state. Front and
side orientations are covered locally. Both F31 startup dungeons have four
vertical doors and no split door, so the split GPU pose overrides the
authentic door metadata and cannot establish original visual parity.
Destroyed state 5 now uses the same two-sided panel geometry with a distinct
source-masked material. ReDMCSB `DUNVIEW.C` F0111:4301-4302 applies the C15
mask before the final color-10-transparent door blit. Original F31 item 439
is a 96x88 two-color mask; 3,270 pixels are transparent color 9 and 5,178
are cutting color 10. The alpha atlas preserves the source mask per pixel.
The tested
original D1C door at (7,15) builds in isolation from its source byte, but
the complete original view now produces 78 quads, including a front-facing
down stair. ReDMCSB `DUNGEON.C` F0172 maps type-6 fake walls to wall geometry
until the open bit is set, then to corridor geometry; this topology is now
represented in the mesh. This geometry is connected to the diagnostic GPU
path below, but not the game's active viewport, lights or collision/hit zones.
The original-media test clears only the three state bits of that authentic
closed-door byte to exercise state 0; it does not claim to observe a live
opening event.
The focused original-media test also sets state 3 on that authentic vertical
door byte and checks the lower panel edge at y=0.25. It does not claim that
the original game produced a live moving-door frame. A synthetic GPU probe
renders this lifted state in both languages; its capture was inspected.
Closed pits use corridor floor and ceiling, following ReDMCSB `DUNGEON.C`
F0172:2628-2646. Open visible pits emit a ceiling, four floor-rim pieces and
four inward shaft walls; the rim width and shaft depth are V2.2 modelling
choices based on the source's pit bitmap call in `DUNVIEW.C`:7005-7013.
Open invisible pits retain a distinct floor surface so the source-selected
invisible-pit bitmap can be bound without changing geometry or game state.
The probe now samples the original D1C invisible-pit image. The
focused mesh test checks counts, surface classes and winding. Neither
available F31 startup dungeon contains a pit square, so the English/Japanese
original-media scene tests only show that existing entrance and closed-door
views still build. A bounded scan of the authenticated Japanese F31 user-save
dungeon also found two maps and no pit squares. The pit probe below replaces
the authentic D1C door byte with source pit flags to test material delivery;
it is not a recorded game pose.
Stairs use the source up flag and orientation test to build four treads and
risers along the view axis for front stairs or the lateral axis for side
stairs. The number, dimensions and lateral rise direction are V2.2 modelling
choices, not a reconstruction of F0114 bitmap pixels. The English and
Japanese F31 tests isolate the authentic map-0 (6,15) stair byte and check
its side classification in a rotated source view. Landing continuity, the
next-map connection and emulator appearance comparison remain open.
The offscreen GPU diagnostic substitutes that authentic stair byte at its
door-view cell and rotates view parity. English and Japanese source-media
runs draw 82 quads and 492 vertices. The English capture was inspected; its
source floor/wall images stretch over the new 3D surfaces. This verifies GPU
delivery, not a live stair pose or visual parity.
ReDMCSB `DUNGEON.C` F0172:2683-2692 treats closed teleporters as
corridor and open visible teleporters as field squares. Open invisible
teleporters retain corridor geometry. The V2.2 mesh adds a two-sided field
plane for the visible case. Its position is a 3D modelling choice; the
original F31 startup maps contain no teleporter square.

## GPU geometry diagnostic

`probes/firestaff_csb_v22_gl_mesh_probe.c` opens an offscreen OpenGL 3.3 core
context and draws the source-derived entrance or west-door mesh with depth
testing and face culling. It decodes the eight source material slots and
packs their sRGB albedo into a bounded 512x256 atlas in RAM and uploads it
as an sRGB GPU texture. On this host, Mesa 4.6 rendered 360 vertices for the
English and Japanese entrance views and 468 for the closed-door views. The
English and Japanese original-media tests each find 61,634 opaque atlas
pixels. GPU readback records 75,310 horizontal color transitions for the
entrance and 67,861 for the English closed-door view, confirming source detail
reaches the framebuffer. The 90-degree vertical diagnostic camera
approximates the Hatari west-door width. This tests source texture delivery,
not that the 3D mode runs in M11. The original bitmap views are already
perspective-projected, so the current tile UVs repeat and stretch their
patterns. Their mapping needs review against the emulator and a real 3D
material plan. The subsequent diagnostic lighting is described below; no
playable PBR, HDR, shadows, reflections, temporal effects or performance
budget is verified.

`csb_v22_fmtowns_estimate_detail_atlas` computes a tangent-space normal and
roughness estimate from local linear-light differences in each original
bitmap, staying inside the eight source rectangles. The English and Japanese
original-media tests cover all 61,634 admitted pixels and find 31,543 with
non-flat estimates. These are artistic estimates from already perspective-projected
color images, not physical measurements or authored source maps. The GPU
probe now samples both atlases and applies a direct-light dielectric GGX
BRDF to every mesh surface, followed by a bounded filmic curve. The English
and Japanese door probes each draw 468 vertices. This establishes that the
estimated detail and lighting affect the GPU image, not physical fidelity.
The scene pass now writes linear radiance to an RGBA16F color attachment,
with depth in a separate renderbuffer. A full-screen pass applies the filmic
curve after scene rendering. Both original-media entrance and door probes
originally reported a 1.577 peak linear channel, but that measurement used an
incorrect texture-unit binding. See the corrected reusable-renderer evidence
below.
The diagnostic light is at the camera so the admitted surfaces exercise the
full range. A captured door frame was inspected locally. Surface orientation
and UVs must be reviewed before a playable PBR path. There is no shadow,
physically prefiltered reflection, temporal history or live game integration
in this probe.
`csb_v22_source_environment_build` now forms a bounded 64x32 linear-light
equirectangular image from column means of the original F31 ceiling, wall
and floor atlas rectangles. The GPU diagnostic uploads it as RGB16F and
samples diffuse and reflection directions for every admitted mesh surface.
The banded spatial interpretation and roughness response are V2.2 estimates,
not measured radiance or physically prefiltered GGX IBL. English and Japanese
original-media environment tests pass and verify that a palette change also
changes this image. Both original-media door GPU probes pass; an English
IBL/no-IBL capture pair differs in 253,283 of 256,000 pixels, and the HDR
peak rises from 1.826 to 2.127 after correcting the detail-atlas texture
binding. The IBL capture was inspected locally. The earlier 1.515/1.855 peaks
were invalid because the scene shader sampled the HDR target instead of the
detail atlas. This
proves image-based lighting reaches the diagnostic GPU, not the playable
V2.2 viewport or physical reflection accuracy.

The OpenGL 3.3 render path is now also available as the isolated
`csb_v22_gl_renderer` module. It owns persistent atlas/environment textures,
an RGBA16F scene target, a filmic display pass and bounded RGBA8 readback;
the caller supplies a draw packet and camera matrix. It lives outside the
game's `CSB_V2_SOURCES` glob because M11 does not yet create or own a CSB 3D
context. A focused original-media probe uses the retained F31 graphics and
live scene adapter to render the English and Japanese D1C closed-door views
(78 quads) and entrance views (60 quads). A repeated door frame is byte
identical, and changing the pose changes 29,062 of 256,000 pixels. After the
legacy probe explicitly rebinds all three scene textures, its English and
Japanese closed-door captures are pixel identical to the reusable renderer.
The old probe had accidentally rebound its HDR color target on texture unit
1, replacing the estimated normal/roughness atlas. This invalidated previous
quantitative lighting/detail comparisons, but not the source decoding and
topology checks. The module has no live M11 connection or frame-time result.
The renderer can now re-upload its albedo, detail and environment textures
when the active palette changes, without recreating the GL context. This
follows ReDMCSB `DUNVIEW.C` F0093:1996-2020 and F0128:2805-2814, while the
CPU source builder still owns palette interpretation. On both original F31
editions, a synthetic valid inversion of all sixteen RGB6 registers changes
252,763 of 256,000 door pixels; a short environment buffer is rejected with
an unchanged frame, and restoring the original materials restores the exact
original frame. This tests GPU updates and input rejection, not live palette
timing, source-accurate palette transitions or frame-time cost.
The reusable renderer also supports per-surface Beer-Lambert distance
attenuation before the filmic pass. Scattered light is approximated by a
directional sample of the admitted source-image environment; the distance is
measured from the diagnostic camera to each fragment. With a synthetic 0.2
world-unit density, the English and Japanese original-media door images each
change 224,763 of 256,000 pixels. Negative density is rejected without a
frame change, and setting density back to zero restores the reference frame
exactly. This verifies a consistent scene-linear atmospheric path on the
admitted mesh, not physical scattering, calibrated fog, live M11 presentation
or coverage of objects and creatures that lack meshes.
The display pass now has a bounded exposure control before the filmic curve.
The isolated renderer defaults to 0.45 for the bright original F31 D1C
source material, while the probe explicitly selects 1.0 to retain its
pixel-identical legacy diagnostic reference. In both language editions,
changing 1.0 to 0.45 changes all 256,000 display pixels; restoring 1.0
restores the original frame exactly. On the English door frame, mean RGB
falls from 195.0 to 151.0, and pixels with mean RGB at least 240 fall from
5,423 to zero. The lower-exposure capture was visually inspected. This is a
reviewable diagnostic default, not a calibrated scene exposure across maps or
a live M11 presentation result.
`csb_v22_gl_viewport` now assembles the admitted source scene and retained F31
boot-profile graphics into a persistent offscreen session. Each draw reads
the current PC/I34 runtime party pose, rebuilds source-derived material when
the active RGB6 registers change, and delivers a top-left RGBA8 frame. The
adapter does not advance simulation or retain a stale mesh after movement.
On both English and Japanese original-media tests, its door frame matches
the lower-exposure renderer frame byte for byte, entrance movement changes
the frame and yields 60 rather than 78 quads, a valid synthetic palette
change updates and restores the frame, and an invalid palette leaves the
output and quad count unchanged. It still needs an M11-owned GL context,
presentation surface, live palette trigger and lifecycle integration;
objects and creatures remain unmeshed.
`csb_v22_scene_things_collect_pc34` now walks the source F0162/F0159 Thing
chains for the nineteen sampled squares without changing the dungeon. It
records handle, type, cell, map coordinate and GROUP.Type as bounded 3D-scene
candidates. ReDMCSB `DUNVIEW.C` F0115:4547-4579 performs the object/creature
draw traversal; its cell order, occlusion and image selection remain to be
ported. Both original F31 editions have no drawable Things in the tested
entrance view, but at map 1 pose (0,9) facing east the collector finds the
same C04 mummy group handle 0x1003 at (1,10). An injected cycle in the
in-memory copy of that original record is rejected without changing the
output. The original source raster for this group is still not in the 3D
atlas, so the viewport must not claim creature-complete play. The offscreen
viewport now rejects a scene with any unresolved Thing candidate before
touching its output buffer or quad count. English and Japanese original-media
probes confirm this on the map 1 mummy pose, while the empty entrance and door
poses still render. This is a temporary admission boundary; the 3D mode must
render all source actors before release.
The first actor material is now decoded separately from the wall atlas:
ReDMCSB `DEFS.H` MEDIA720 sets first creature graphic 584, and `DUNVIEW.C`
G0219 assigns mummy front offset 29 and transparent color 4. Thus original
F31 item 613 provides a 49x81 mummy image. A bounded sRGB8/alpha builder
uses the active RGB6 palette without writing media to disk. English and
Japanese original files produce byte-identical material pixels with 1,880
opaque and 2,089 transparent pixels. Invalid palette input leaves output
unchanged. This material is not yet a mesh or GPU actor draw.
The Thing collector also retains raw GROUP Count, packed Cells and Direction
from ReDMCSB `DEFS.H` GROUP:1310-1336. The authentic map 1 mummy record in
both F31 editions has three creatures, packed cell byte 0x2c and direction
0. These bytes belong to an inactive group in the original startup dungeon;
when its map is active, `GROUP.Cells` becomes an active-group index. The 3D
actor placement must resolve that active state before drawing a moving group.
`csb_v22_scene_things_resolve_active_groups_pc34` now joins a collected C04
candidate to its exact live active-group owner by type/index, map and cell
coordinates. It copies current Cells, Directions and Aspects only after every
candidate resolves; a missing owner leaves output unchanged. This mirrors
ReDMCSB `DUNVIEW.C` F0115:5220-5224 and 5244-5257. The English/Japanese
original-media test uses the real mummy record and a synthetic current-map
active-group state to verify the join and missing-owner rejection. It does
not establish live movement or appearance parity.
The mummy material builder now admits all four G0219 aspect images, original
F31 items 613-616, with the same source transparency index 4. English and
Japanese front (49x81), side (44x79) and back (36x80) pixels match byte for
byte. The attack image is edition-specific: English 53x83 with 2,072 opaque
pixels, Japanese 54x82 with 2,076 opaque pixels. The builder keeps each
edition's decoded dimensions instead of assuming a shared art rectangle.
Aspect selection from live active-group Directions/Aspects and 3D delivery
remain open.
`csb_v22_mummy_aspect_for_group_pc34` now selects the front, side, back or
attack source image from a resolved active group. It uses ReDMCSB
`DUNGEON.C` G0243 mummy GraphicInfo 0x11B8, `DEFS.H` M050's packed two-bit
directions and the existing F0115 aspect rule. A focused original-media
test pairs the authentic mummy group with synthetic active Directions and
Aspects, checking front/side/back/attack selection, side mirroring and
rejection without an active owner. The image selection rule is source-backed;
actual movement/attack frames and GPU creature placement remain unverified.
`csb_v22_mummy_mesh_build` now gives each original aspect a shallow 3D
silhouette: source-alpha textured front/back faces and outward-wound side
quads along every opaque/transparent boundary. World height 0.9 and
thickness 0.12 are explicit V2.2 modelling choices. English original front,
side, back and attack images produce 434/460/310/502 quads; Japanese produces
434/460/310/504. Original-media tests check all face normals against vertex
winding and reject undersized input atomically. This creates a true bounded
volume from original media, but it is still a thin relief rather than an
anatomically modeled mummy; GPU drawing and source cell placement remain
open.
`csb_v22_actor_packet_from_mummy` now translates the source-silhouette volume
to the scene shader's shared position/UV/normal vertex format. The isolated
GL renderer can composite one original-media actor packet in the same depth,
scene-linear HDR, source-environment and filmic passes as the dungeon mesh.
It uses a flat dielectric detail texel pending reviewed creature maps. The
English and Japanese F31 GPU probes each draw the original front mummy in a
synthetic position in front of the authentic D1C closed-door scene, changing
19,624 of 256,000 pixels; a short actor texture buffer is rejected without
changing output. The English capture was visually inspected. This verifies
GPU delivery and pass sharing, not actual map 1 group placement, 3D anatomy,
emulator parity, cached actor textures or live gameplay.
The original-media viewport probe can also run `--bench`, which warms twenty
frames and times 120 steady closed-door frames including source-scene build,
GL draw and synchronous 640x400 RGBA readback. On the local Mesa radeonsi
Raphael/Mendocino renderer, the English run measured p50 0.882 ms and p95
1.057 ms; Japanese measured p50 0.873 ms and p95 0.898 ms. This is a narrow
single-view GPU diagnostic. It does not measure M11 composition, camera
movement, palette refresh, missing actors, post-processing beyond the
current passes or sustained gameplay; those remain performance gates.
Repeating the short benchmark after the Thing gate produced English p50 values
from 0.752 to 1.338 ms under changing local load. This probe is useful for
gross regressions but is too variable to set a frame budget.
The source D1C pit images decode as 139x24 visible and 144x24 invisible in
both languages. Synthetic pit/invisible-pit poses from the original door view
draw 498/456 vertices with their respective image families; their English
GPU captures differ in 32,445 of 256,000 pixels. Both captures were inspected
locally and show significant projection distortion. This verifies original
image selection and GPU delivery, not pit appearance parity with an emulator.

Original F31 `GRAPHICS.DAT` item 76 supplies the teleporter field. Its 32x32
indexed image has 930 pixels of transparent palette index 10 and 94 opaque
pixels in both languages. The atlas and GPU alpha test preserve that mask.
Synthetic visible/hidden teleporter poses draw 468/456 vertices; their
English captures differ in 5,373 of 256,000 pixels. This confirms GPU
delivery and source mask handling, not a live teleporter event, animation or
emulator parity.

The destroyed-door diagnostic changes only state bits on the authentic F31
D1C door square. English and Japanese source-media GPU runs draw 468 vertices;
the English closed and destroyed captures differ in 11,869 of 256,000 pixels.
The destroyed capture was inspected and shows a hole through the panel. This
proves mask delivery, not a live destruction event or emulator parity.

`csb_v22_draw_packet_build` now translates every admitted mesh surface into
interleaved position, source-atlas UV and world normal triangles outside the
probe. It checks atlas bounds, UVs and surface class before atomically
publishing the packet. A focused local test covers all eleven surface classes
and invalid inputs. The GPU probe now consumes this packet; English and
Japanese original-media runs still draw 360/468 vertices for entrance/door
and 498/456 for synthetic visible/invisible pit poses. This is a reusable
CPU-to-GPU boundary, not a live M11 renderer or frame-time result.

The probe builds without touching game files or extracting media to disk:

```sh
cc -std=c11 -O2 -ffunction-sections -fdata-sections -Iinclude \
  -Wl,--gc-sections probes/firestaff_csb_v22_gl_mesh_probe.c \
  src/csb/csb_v22_draw_packet.c \
  src/csb/csb_v22_door_source.c \
  src/csb/csb_v22_scene_cell.c src/csb/csb_v22_scene_snapshot.c \
  src/csb/csb_v22_scene_mesh.c src/csb/csb_v22_fmtowns_atlas.c \
  src/csb/csb_v22_fmtowns_material.c \
  src/csb/csb_v22_material.c src/csb/csb_v1_fmtowns_graphics_dat.c \
  src/csb/csb_v1_dungeon_loader_pc34_compat.c \
  src/shared/dungeon_decompressor_ftl.c \
  -o /dev/shm/firestaff-csb-v22-gl-mesh-probe \
  $(pkg-config --cflags --libs sdl3 gl) -lm
SDL_VIDEODRIVER=offscreen /dev/shm/firestaff-csb-v22-gl-mesh-probe \
  "$FIRESTAFF_CSB_DUNGEON_DAT" "$FIRESTAFF_CSB_GRAPHICS_DAT" \
  "$FIRESTAFF_CSB_F31_EXECUTABLE" entrance
```

## Required render path

1. Construct camera and meshes for every visible wall, floor, ceiling, door,
   object, creature, projectile and effect from current simulation state.
   Keep source draw order and interaction ownership available for parity
   checks.
2. Upload source-derived color and verified normal/roughness maps. Use one
   consistent linear-light BRDF and image-based environment lighting for all
   mesh classes. The environment map must be derived from admitted source
   media or generated procedurally from the scene without external artwork.
3. Generate depth, normals and per-object motion vectors. Use them for contact
   shadows, atmospheric depth, screen-space reflections, temporal AA and
   velocity-based blur. Reset temporal history on teleports, scene changes,
   palette changes and presentation-mode switches.
4. Apply cinematic tone mapping and bounded bloom once after scene lighting.
   Compose UI separately so text, hit zones and original gameplay remain
   readable and responsive.
5. Budget texture memory, history buffers and passes explicitly. Measure frame
   time at the target viewport size on supported hardware; use quality tiers
   that retain geometry and gameplay while scaling expensive effects.

## Admission evidence

Keep V2.2 unavailable until a complete original-media dungeon run can enter,
move, interact, fight, and exit using the 3D view. Test each object class and
effect on a scene that actually exercises it. Compare simulation receipts to
Original mode; use emulator captures for source appearance and interaction
reference, not as an expected pixel match for the new 3D art direction.
Record frame-time percentiles and GPU memory on a real-time run. Original mode
pixel parity remains a separate gate.

At present an isolated, source-derived GPU viewport implements a 19-cell
scene, admitted doors and pits, most creature and floor-object silhouette
meshes, estimated normal/roughness maps, source-image GGX lighting,
reflection prefiltering, atmosphere, grounded-actor contact shadows,
filmic sRGB output and bounded bloom. Temporal AA and velocity blur are
available through the frame bridge but remain off by default. English
and Japanese original-media probes exercise these paths with short local
frame-time samples. The playable M11 launch/frame route, remaining Thing
classes, three guarded creature species, calibrated HDRI/reflections,
same-state emulator comparison and live performance are still open.
Original mode remains source-owned.

At the probe's 640x400 size, the declared texture formats imply about
14 MB of raw GPU color/depth storage with all 16 actor texture slots at
their 144x101 maximum: about 1.05 MB for the two 512x256 source atlases,
10.75-11.26 MB for HDR color, motion, two temporal colors, display color
and two 24-bit depth surfaces, up to 1.86 MB for actor albedo/detail, and
about 45 KB for the environment, irradiance and BRDF lookup. The depth
range reflects three or four storage bytes per texel; actual driver
allocation, alignment and CPU caches are additional. This is a source
budget, not measured resident GPU memory or a live M11 frame budget.

## M11 integration handoff

The source Thing collector retains F31 C14 projectile Slot, energy, attack
and event index and C15 explosion type, centered bit and attack, including
special pseudo-explosion Slot handles. English and Japanese original startup
dungeons have no stored C14/C15 records, so the focused check attaches
source-format records to an authentic map-1 Thing chain. The 3D renderer
still rejects those frames until their image, position and timing paths are
verified in a live presentation.
F31 C15 fire, spell, poison and smoke source images are decoded from M614
items 348-350 with the source transparent index 10. Smoke applies the
source G0212 remap to item 350; original F31 English/Japanese item 350 has
no indices 6 or 7, so this produces the same RGBA pixels as poison. The
isolated material test verifies both editions. A constructed C15
Thing on the authentic map-1 Mummy chain now reaches the isolated GPU
viewport in English and Japanese: fire/spell/poison/smoke change
951/265/966/966 pixels on AMD, fluxcage is rejected and source-frame removal restores the
baseline exactly. The source G2028 table gates visible squares; centered
and quarter-cell placements are retained, while world-space effect height
is a V2.2 modelling choice. No natural encounter or emulator parity is
claimed. D0C C15 uses M636's pattern bitmap in ReDMCSB
`DUNVIEW.C` F0115:6025-6054. The isolated renderer now uses the M636
repeated pattern as a screen overlay at D0C, with source color-0/10
transparency and a deterministic visual phase. EN/JP original-media GPU
receipts cover fire, spell, poison and smoke; fluxcage remains gated. The
source render RNG phase, natural events and emulator parity remain open.
The C14 pseudo-Thing `0xff80` fireball material decodes F31 source item 482
(`DUNGEON.C` F0142:1165-1190; `DUNVIEW.C` G0210:1511-1527; `DEFS.H`:2388).
The English/Japanese original-media test verifies its 32x28 indexed image
and index-10 alpha mask. F31 G2028 and F0115:5668-5686 also admit its
source-visible view cells; a controlled C14 on the original map-1 chain
checks quarter-square placement and near/far cell exclusions. The isolated
GPU path draws the nonrotating `0xff80` fireball with the F0115
kinetic-energy factor. Controlled English/Japanese original-media probes
confirm visible pixels, lower-energy scaling, unsupported-Slot rejection and
exact restoration. Natural event timing, a matched emulator pose and M11
admission remain unverified.
The same isolated path now accepts source F0142's other nonrotating C15
pseudo-Things: `0xff81` slime, `0xff83/0xff84` default and `0xff86/0xff87`
poison. Original F31 image items 483-485 match both F31 editions, and the GPU
probe uses a free quarter cell to avoid occlusion by the test Mummy group.
Object projectiles still reject.
The C14 event-direction helper admits only a matching active C48/C49
owner: EVENT.B.Slot matches the full C14 Thing, C.Projectile location
matches its source square, and the event map matches the live map.
ReDMCSB `DEFS.H` EVENT:880-920 and `DUNVIEW.C` F0115:5741 own these
fields. The isolated renderer now selects F31 source lightning images 463/464
and horizontal flips only from this receipt. Controlled English/Japanese
original-media GPU probes show distinct along/across/mirrored frames and
reject a missing event owner. Natural event timing and matched emulator
framing remain open.

For CSB, the requested `V2.2 Modern` presentation is the 3D mode.
`Original` continues to use the source graphics. A finished bitmap art
pack alone must not admit CSB V2.2 once the 3D route is connected;
`csb_pm_modern_available()` currently accepts either that pack or the
default-off 3D signal, and `M12_StartupMenu_GetLaunchGate()` checks the
pack. Replace both admission decisions as one reviewed launch change
after the live 3D frame hook and full run below are verified. Preserve
V2.1 as the safe fallback for unsupported editions and frame failures.

On Linux with OpenGL, M11 now links `firestaff_csb_v22_gpu` and the
render-thread hook in `m11_csb_v22_present.c`. Platforms without that
build support keep the indexed path. The focused original-media probe
captures the hook's SDL presentation boundary.
`csb_v2_presentation_mode_set_modern_3d_available()` is default-off. It
must be set only for an authenticated English or Japanese F31 boot profile
with an available GPU frame path, and cleared when leaving that session.
The existing finished-art-pack admission remains a separate route.

`M12_StartupMenu_GetLaunchGate()` currently resolves a CSB V2.2 request to
V2.1 unless a finished art pack is admitted. The direct `--game` path in
`main_loop_m11.c` also rewrites the selected graphics setting to V2.1
before the boot profile is loaded. Both decisions must accept the F31-only
3D route together; changing the frame hook alone cannot make V2.2
selectable. `m11_csb_apply_boot_runtime_receipt()` and the in-game
graphics popup in `m11_game_view.c` call the CSB presentation resolver,
so admission must survive those later calls without admitting other CSB
editions.

The M11 present hook retains the source 320x200 page and its HUD,
then uses `csb_v22_gl_frame_bridge_draw()` to replace only the 224x136
source viewport at its authenticated F31 origin. Supply the live runtime,
the active sixteen RGB6 registers and the current view matrix. Close or
reset the owned bridge on game exit, mode switch, renderer reset and
teleport or scene discontinuity; a rejected unsupported Thing frame must
leave the source page usable. Source input, hit zones, timing and Original
mode stay with M11 and ReDMCSB.

Before enabling launch admission, verify a full M11 link and a playable
English and Japanese F31 dungeon run: enter, move, turn, interact, fight,
switch presentation and return to the launcher. Inspect palette changes,
first-use actor uploads and frame-time percentiles with original media.
Compare a synchronized source-mode emulator capture for object placement
and interaction. The focused hook probe uses a controlled pose and a captured presentation
boundary. It does not establish a complete playable application run.
Tsugaru is available for original F31 comparisons using the locally
provided ROM set. Interactive dungeon parity remains open.
