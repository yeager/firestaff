# DM1 Modern object quality audit

The [assessments](modern-object-quality.json) cover every distinct static
import returned by the native object catalog, including
floor-only models, display variants and the masked G272 wall ring.
Measurements include the revised G570 Screamer Slice, G569 Worm Round
and G565 Dragon Steak. A model here is a mesh plus its material and
corner data. There are **151
imports using 133 rest-mesh buffers**. Shared geometry does not necessarily
mean shared appearance. For example, the three gems share one floor cut and
a separate [inventory cut](modern-object-visual-review.md#gem-display-revision) with three finishes. The `geometry_owner` field identifies the first catalog
entry sharing the same native rest buffer. A display role records catalog
availability. It does not claim that every inventory slot uses a 3D model.

## Coverage and exclusions

The [PC34 object mapping](../../src/dm1/dm1_v1_object_aspects_pc34.inc)
uses ReDMCSB G0237 and G0209. All 180 source identities have at least
one mesh. A single import can serve many identities. The probe resolves
266 item roles plus the wall fixture.

| Thing type | Covered | Unmodeled subtypes |
| --- | ---: | --- |
| 5 Weapon | 46/46 | None |
| 6 Armour | 58/58 | None |
| 7 Scroll | 1/1 | None |
| 8 Potion | 21/21 | None |
| 9 Container | 1/1 | None |
| 10 Junk | 53/53 | None |

Cape (icon 80) and Powertowers (icon 142) reuse the G522 folded hide
and G521 leg plate respectively on the floor only. Their inventory icons
remain native.

The [shared Bob floor imports](../../src/engine/dm1_modern_bob_finds.inc)
use the existing editable [CSB pipelines](../../tools/csb_models/) and
their indexed meshes. A controlled C2500 D1C test replaces the subtype
of the Rabbit’s Foot at map 2, viewed south from (24,3). It measures
projected mask intersection over union at 4× and checks the GPU against
CPU material coverage. These are controlled placements. Natural dungeon
placements and other floor angles remain unverified. These
imports carry face color and roughness. The procedural grain from the
CSB Ashes texture is absent.

| Floor graphic | Junk subtype | Native icon | Mask overlap |
| --- | --- | --- | ---: |
| G539 Ashes | 4 | 146 | 86.2% |
| G540 Bones | 5, 52 | 147, 198 | 70.8% |
| G574 Choker | 48 | 139 | 73.9% |
| G576 Lock Picks | 49 | 192 | 76.9% |

The Choker also has a display pose. F0033 selects G046 icon 139 for
the PC34 Thing 0x2807. A 25° camera orbit centres the blue stone between
the two bright fittings within the icon’s 10×5 footprint. At 4× the backpack mask
overlaps 473 of 734 union samples (64.4%). The band is more diagonal
than the source icon. Status hand and F0702 pointer tests check the
same display pose separately from G574. On the open floor, scans of Tripo models
and two models made in Python have replaced Ashes, Bones, Choker, Lock Picks,
Rabbit’s Foot and 14 more, see
[the import notes](tripo-item-import.md). Ashes,
both Bones identities and Lock Picks keep their original icons.

The Rabbit’s Foot uses the existing [Bob paw](../../tools/bob/dm1_rabbit_foot.pipe)
for both G572 and icon 137. In the 13×14 icon footprint the reflected
55° pose places the gold loop at the upper left and the white toes at
the lower right. The controlled 4× backpack mask matched 1,019 of
1,321 union samples (77.1%). The toes spread wider than the original.
The test picks up Thing 0x28b5 from a status hand and returns it
after checking the F0702 pointer and shadow. G572 keeps its floor fit.

All 46 floor weapons share 27 [Tripo models](tripo-item-import.md#textured-floor-weapons),
one per PC34 graphic. The [weapon import](../../src/engine/dm1_modern_weapons.c)
unpacks them. Hands, backpack, chest and pointer show a
[rendered picture](tripo-item-import.md#pictures-of-carried-items) of each
object. Weapons on the party's
own square use the models in the OpenGL carved views only. Checks place each identity on PC34 map 0 at two
distances. The original Wand has no visible row at either. Modern draws its
model there anyway, so a wand on the floor can be found. Mirrored weapons and OpenGL output were not reviewed.

The [wear pass](../../src/engine/dm1_modern_weathering.c) redraws the plain
metal and leather items when a renderer first needs them. It splits their
triangles, rounds coarse steel and bakes stains, dents, worn edges and grime
into the corners. Fits and picking use the authored mesh. The audit measures
the drawn copy.

On the floor, the Leather Jerkin, Robe, Fine Robe, both mail shirts and
Flamebain use the folded model made for the same graphic. Their upright
models remain in the inventory and alcoves.

The G number is the object's primary floor graphic. It does not substitute
for the individual inventory icon, flipped view or alcove pose. The
[static pose lookup](../../src/engine/dm1_modern_item_mesh.c) selects the
separate sandal and greave floor models. The [wall-ring host](../../src/engine/main_loop_m11.c)
checks G272 in `m11_dm1_modern_wall_ring`. The probe checks the mask gate
with a test pixel. It does not read original media or exercise a live frame.

The audit excludes procedural walls, floors, ceilings, stair and pit
surfaces, door slabs, jambs and panel slices. The [GL scene builder](../../src/engine/dm1_modern_gl.c)
constructs room quads in `build_vertices` and `door_geometry`.
The [CPU scene](../../src/engine/dm1_modern_scene.c) uses `wall_hit`
and surface sampling. Water reflections, source ornament layers,
billboards and projectiles are also unassessed. These presentation paths
are outside the indexed object catalog. The only separate wall fixture
found on its mesh path is G272. No additional authored room mesh was
identified. Creature meshes, including special Mummy rendering, belong
to the separate creature review. Standalone studies outside the native
catalog are not counted as additional runtime objects.

## Measurement and limits

The [probe](../../tools/dump_dm1_object_quality.c) calls the real catalog,
validates indices and finite attributes, groups imports by address within
one process and measures the indexed triangles. The [scorer](../../tools/score_dm1_objects.py)
assigns these points under the common 100-point rubric.

| Criterion | Measured points | Still requires evidence |
| --- | --- | --- |
| Geometry /15 | 4 for three nonzero spans and no unused vertices, 4 for no zero-area triangles, 4 for usable normals at every corner | Intentional topology and complete visible forms |
| Materials /15 | 3 for unit-range RGB, 3 for unit-range roughness and metallic, 1 for varying color, 2 for varying roughness or metallic | Appropriate map detail and response under varied lighting |
| Motion /10 | 4 for matching pose lookups across every alias, 4 for stable vertex transforms across creature gait and attack at four headings | Correct placement and behavior in live scenes |
| Source /10 | 4 for a traceable catalog identity, 4 for the expected PC34 aspect or documented G272 gate | Reproduction from editable inputs |

The probe also returns the native vertex count. The portable report uses
indexed triangle counts because [cuirass welding](../../src/engine/dm1_modern_plate_cuirass.c)
compares all eight floating-point attributes exactly. Optimized Clang
and default GCC builds produced 4,083 and 4,086 vertices respectively
from the same 1,388 triangles, with identical score inputs.

Corner normals use the renderer's vertex fallback when all three surface
normal components are zero. The squared length tolerance is 0.01.
Variation means a channel differs from the first indexed corner by more
than 0.01. The material checks measure native inputs before shader detail
and palette overrides. Uniformity can be intentional. The Mirror of Dawn
display face deliberately boosts a highlight above one in
[its finish](../../src/engine/dm1_modern_bob_floor_items.c), so it misses
the bounded-color points. This is a measurement, not proof of clipping.
The compass check also switches direction and requires that only needle
vertices move.

Detail, reference fidelity and photorealism receive no automatic points.
The [reviewed observations](modern-object-visual-review.md) cover three
isolated projections for the initial 76 imports and a native D1C view for
the four additional floor imports. The [weapon review](modern-object-visual-review.md#floor-weapons) uses native
floor views at two distances. Three new gem display imports also have
matched host and PC34 icon comparisons. The
[review file](modern-object-visual-review.json) maps object IDs to those
criterion names and their reviewed score and evidence. A missing review
leaves the score null. An automated score alone cannot reach 100.

## Reproduction

In a configured build, run from the repository root with the actual
build directory in `build`.

```bash
cmake --build "$build" --target dump_dm1_object_quality -j1
python3 tools/score_dm1_objects.py "$build/dump_dm1_object_quality" --check
```

Omit `--check` to refresh the assessment. Update the manifest and coverage
notes when the catalog changes. Use `--reviews path.json` to test a separate
set of visual reviews and `--output path.json` to avoid changing the tracked
assessment.
