# DM1 object visual review

The [85 visual assessments](modern-object-visual-review.json) cover the
initial 76 imports at `00e82bd1cd6`, four floor imports at `9a84c4c09ba`,
three gem display variants, Foot Plate and the blue magical box displays. The item report combines these judgments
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
and after the change. The earlier three-view assessments follow the
unchanged [floor cut](../../tools/bake_dm1_gems.py) for G502, G559
and G560. The shared G514 amulet bezel still uses that blue floor cut.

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
