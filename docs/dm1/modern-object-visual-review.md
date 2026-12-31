# DM1 object visual review

The [111 visual assessments](modern-object-visual-review.json) cover the
initial 76 imports at `00e82bd1cd6`, four floor imports at `9a84c4c09ba`,
three gem display variants, Foot Plate and the blue magical box displays,
and 26 floor weapons. The item report combines these judgments
with its separate technical checks. Each assessment covers the first
registered type and subtype for the named mesh and pose. Shared meshes
can serve several source identities.

## Initial 76 imports

- Inspect the PC34 I34E graphics loaded by the native archive reader.
  Use the G0237 and G0209 mapping for the primary subtype, light table 0
  of map 0 for the floor or wall sample, and transparent index 10. The
  wall ring uses G272. No reference images are included in Git.
- For items, inspect the base 16 × 16 icon using the object info row
  and `dm1_v1_object_icon_source_zone_pc34` with palette bank 0.
  Two blank base potion slots, 148 and 164, give no visual evidence.
  Evaluate these bottles against the floor graphic alone. State changes
  such as compass rotations are outside the base icon comparison.
- Review three isolated orthographic projections of each native mesh,
  with camera directions (2.4,1.45,3.8), (−3.2,1.1,2.1) and
  (2.2,3.2,−2.8). Use per-corner linear colours and normals, diffuse
  key and fill plus a fixed specular highlight. The second pass fits
  the source rectangle using the horizontal bounding circle, normalized
  height, inverse-transpose normals and display pitch. Inspect thin
  pieces in the unscaled mesh views too. Floor placement adjustments,
  physical roughness, scene textures, reflections and live game lighting
  are outside this review. A thin or edge-on projection should prompt a
  check of the actual placement before reworking geometry.
- Recheck G570, G569 and G565 after the food correction. Their editable
  Bob lofts are [Screamer Slice](../../tools/csb_models/screamer_slice.pipe),
  [Worm Round](../../tools/csb_models/worm_round.pipe) and
  [Dragon Steak](../../tools/csb_models/dragon_steak.pipe).
  The [DM1 baker](../../tools/bake_dm1_food.py) uses the matching shared
  geometry with DM1 colours. It reduces angular samples on the slice
  and round to fit the index limit. The source graphics and base icons
  independently confirm the three distinct colour patterns.

## Four additional floor imports

Astra 6.3 reviewed the editable Bob sources for
[Ashes](../../tools/csb_models/ashes.pipe), [Bones](../../tools/csb_models/bones.pipe),
[Choker](../../tools/csb_models/choker.pipe) and
[Lock Picks](../../tools/csb_models/lock_picks.pipe).
The comparison used raw PC34 LIGHT0 graphics with transparent index 10
and the native indexed, CPU and OpenGL host images from the
[controlled D1C placement](modern-object-quality.md#coverage-and-exclusions).
The `shared_floor_check` fixture substitutes each subtype at map 2
(24,3) facing south, including both G540 identities. The percentages
in these four reviews measure projected mask intersection over union
at 4×. They do not measure colour agreement.

The dark room obscures the blue stone on G574 and the stud on G576.
A second inspection multiplied the rendered RGB values by five to
distinguish the geometry. This adjustment adds no independent lighting
evidence. Each model has one reviewed floor angle. Other viewpoints,
inventory appearances and physical response under different lighting
remain unverified. No source artwork or captures are distributed.

## Mirror of Dawn inventory revision

Astra 6.3 reviewed the [updated display pose](tripo-item-import.md#mirror-of-dawn)
against PC34 icon 134 and the original and revised inventory captures.
The blue frame is visible in the host image. This observation supersedes
the initial isolated preview. The new review covers one inventory view,
with no independent lighting study. The floor score remains unchanged.

## Gem display revision

Astra 6.3 authored the [Bob icon cut](../../tools/bob/dm1_gem_icon.pipe)
and reviewed G046 icons 129–131 against 4× inventory captures before
and after the change. The [loose floor gems](#floor-gem-revision)
use a separate cut for G502, G559 and G560.

The controlled backpack and ready-hand tests use original PC34 Things
0x2820, 0x2878 and 0x2848. Each icon has a 10 × 8 stone at (2,5).
Nine detached glint pixels expand the full bounds to 15 × 11.
The slot keeps the glints from its verified indexed writer. The F0702
pointer reads them from the resident icon atlas and keeps the full
pointer bounds and shadow offset. These glints earn no modeled detail
points. The old display stretched the floor cut across the full bounds.

For all three colours, silhouette intersection over union rose from
40.8% to 91.9% (911/991) including the glints. The white highlight
rose from zero to 61.8% (152/246), using all RGB channels above 160.
CPU and GL host runs share the CPU inventory renderer. Separate CPU and
GL mesh tests check both poses with and without a later occluder.
The measured view does not establish other angles or light transmission.

Regenerate the display mesh with Bob 1.3.1.

```sh
python3 tools/bob/export_dm1_gem_icon.py --work-dir build-gem \
  --output src/engine/dm1_modern_gem_icon_mesh.inc
```

## Floor gem revision

Claude Opus 5.6 made and reviewed this change. Astra was not available
and has not reviewed it. The [CSB Bob cut](../../tools/csb_models/gem.pipe)
is based on the same 11 × 8 images, so DM1 reuses it for G502, G559 and
G560. DM1 keeps its own finishes. The bottom edge is a dark tone of the
stone where CSB uses the grey source shadow. The G514 amulet bezel keeps
the earlier [compact cut](../../tools/bake_dm1_gems.py).

A controlled test replaces the subtype of Rabbit's Foot 0x28b5 on map 2.
At 4×, the CPU mask was compared with the native stone without its grey
shadow pixels. A second Bob cut, resting on one pavilion facet, reached
76.9% near and 70.9% far, but it was too low and its table edge read as
a flat outline. It was not added.

| View | Native size | Earlier cut | CSB cut |
| --- | --- | ---: | ---: |
| (24,5) north | 9 × 7 | 65.6% | 71.9% |
| (25,4) west | 9 × 7 | not measured | 71.7% |
| (24,3) south | 7 × 5 | 63.8% | 72.1% |
| (23,4) east | 7 × 5 | not measured | 72.1% |

The cyan, red and light green bodies, the reflections and the darker
lower facets now follow the source palette. The stones are still opaque,
the reflections are fixed pigment and their edges look ragged up close.
Piled gems, natural placements and side lanes were not checked.

`gem_floor_check` passed when called on its own with the PC34 archive.
In the software-rendered cloud build, `test_m11_dm1_modern_progressive_real`
stops before it reaches that check. The previous code stops at the same
place with the same output, on both the CPU and OpenGL paths.

## Visual scoring limits

Detail out of 20 rewards modeled seams, joins and distinct secondary
features. Scores of 6–9 indicate simple forms, 10–13 multiple readable
features. Full marks require fine modeled variation across views.
Reference out of 15 assesses recognizable shape, colour and landmarks
against the applicable floor or display art. A display item can differ
from a folded floor sprite. Scores below 8 indicate major discrepancies,
8–10 partial agreement and 11–12 close agreement with visible gaps.
These reviews lack registered multi-view palette and silhouette checks.
Photorealism out of 15 evaluates the plausibility of shape, surface
scale and light response. Scores of 2–3 indicate obvious stylization
and 4–5 partial material or structural plausibility. Full credit requires
credible response under different lights. The diagnostic previews
cannot establish that result or serve as game screenshots.

## Worn metal and leather

Claude Opus 5.6 compared the items with and without the wear pass on the
floor of PC34 map 0 at two distances, and in the inventory at 4×. One light
setup was used in each place. The torso plates, closed helmets and three pairs
of boots have their own floor models, reviewed below.

## Floor weapons

Claude Opus 5.6 fitted the Tripo weapon models and compared them with the
PC34 graphics in the native CPU view. Each weapon was placed on the floor of
map 0 at two distances and cropped at 4× beside the original viewport.
Overlap figures compare the fitted model outline with the opaque pixels of
the native graphic at its own size. Shading is baked into the vertices, so
fine texture is lost close up. The far view is dark because the room light
hardly reaches the items there. One light setup was used.

## Scanned floor armour

Claude Opus 5.6 posed the Tripo armour and boots after the PC34 graphics
and compared them in the native CPU view, at two distances on map 0 as for
the weapons. Light reaching each vertex is baked into its colour, so the
insides are dark. The models are only used on the open floor. Alcoves and
the inventory keep the earlier models. Mirrored views and alcoves were not
reviewed by eye. A later OpenGL review showed the items hovering above their
torch shadow. The shadow now starts at the drawn item.

## Scanned floor food, waterskin, mail and Boots of Speed

Claude Opus 5.6 posed these Tripo models after G504, G505, G518, G524, G526,
G527 and G580 and compared them with the earlier models in the OpenGL view of
one corridor on map 2. Scores rose from 60–63 to 68–73. A Tripo cheese was
tried for G525 and rejected: its wax looked like a flat red disc. The
waterskin is bent by the import tool because Tripo made it straight. All mail
and the Hosen show the same rolled mail, as G518 does. The Hosen lose their
earlier stocking model on the floor.

## Scanned floor clothes, flasks, shields and other objects

Claude Opus 5.6 posed 21 Tripo models after 26 PC34 floor graphics and
reviewed them in the OpenGL view of one corridor, unmirrored. They score
62–72. `dm1_modern_fabric_finish()` keeps only the folds of the garment scans
and lays the colours of the floor graphic over them: red brown leather, white
with a turquoise hem, blue with a lighter edge, and green with brown and gold.
The hem is soft because the models carry one colour per corner. The lacing and
red beads of G506 are missing. Boots, sandals
and rolled mail get darker, scuffed and dusty leather in the same pass. CSB
Modern draws the same finish.
The Bones face the way G540 does, but the skull is smaller. The foot plates
slope the other way. The flask bellies are opaque. An item partly hidden by the
centre wall in D1R or D2R is drawn with the G555 wall projection, so it no
longer vanishes. Its torch shadow then falls below the item.

## Foot Plate display

Astra 6.3 compared the [paired Bob greaves](../../tools/csb_models/plate_greaves.pipe),
ordinary steel finish and 64 × 64 native CPU backpack crop against the
PC34 G045 icon 116 palette indices. The crop used nearest-neighbour
enlargement for inspection. The [G555 study](../parity/DM1_PC34_G555_SUPPORT_2026-12-27.md)
records the mask comparison for both hosts and distinguishes the display
projection from floor placement. This review covers the inventory light
and angle only.

## Blue magical box display

Astra 6.3 adapted the [Bob box](../../tools/bob/dm1_floor_box.pipe)
surface colours to PC34 G046 icon 132. The display shares the G578 mesh,
including its cross clasp. A 55° turn before a 30° pitch exposes the
white left wall, cyan lid and blue front. The floor keeps its own pose
and colours. The 64 × 64 native CPU backpack crop for Thing 0x28eb was
reviewed at 5× nearest-neighbour enlargement against the original palette
indices. Its mask overlapped the source by 2,181 of 2,621 union samples
(83.2%). The PC34 chest test checks the second box, Thing 0x28ec, in
slot six. Both hosts use the CPU inventory compositor.
