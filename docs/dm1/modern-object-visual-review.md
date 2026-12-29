# DM1 object visual review

The [76 visual assessments](modern-object-visual-review.json) apply to
the catalog at `00e82bd1cd6`. The item report combines these judgments
with its separate technical checks. Each assessment covers the first
registered type and subtype for the named mesh and pose. Shared meshes
can serve several source identities.

## Evidence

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
