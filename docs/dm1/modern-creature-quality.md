# DM1 Modern creature quality review

The [27 assessments](modern-creature-quality.json) describe the native
meshes, including the [Mummy revision](tripo-creature-import.md#mummy-multiview-fit),
[Demon fit](tripo-creature-import.md#native-demon-proportion-fit),
[Ghost](#ghost) and [Vexirk](#vexirk). All 86 independent PC 3.4 records
were inspected beside isolated CPU projections. Scores are a review of this revision.
Re-evaluate affected rows after geometry, material, animation or camera
changes. No model demonstrated photorealism. The OpenGL renderer uses
[jointed bodies](modern-creature-skins.md#scores) with their own scores.

## What was measured

1. Load I34E GRAPHICS.DAT (MD5 `fa6b1aa29e191418713bf2cda93d962e`)
   through the [real-media loader](../../tests/test_m11_dm1_modern_progressive_real.c).
   Use [the inventory](../dm1-creature-reference-inventory.json) in
   front, profile, rear, attack order, skipping every reused slot.
   Call `dm1_creature_transparent_color` for the low nibble of the
   corresponding G0219 aspect. Preserve every other pixel, including
   black shadows. Do not remove isolated sparks.
2. For the colour reference, take the first map in dungeon order listing
   the type. The map index appears in each row. Use D1 indices and call
   `dm1_viewport_3d_build_pc34_indexed_palette_for_map` with that map's
   ordered allowed list and light table 0. Read bank 16–31 and scale the
   six-bit values by 255/63, truncating to bytes. See the
   [replacement rules](modern-creature-views.md#edition-and-colour).
   The CPU test uses its own isolated material lighting, without the
   host's live palette receipt. Observed colour differences are review
   prompts. They cannot establish a palette defect in gameplay.
3. Use the [CPU test's render function](../../tests/test_dm1_modern_creature_render.c)
   at 448 × 272, phase 0.7 and zero atmosphere density. Widen the field
   of view from 1.10 to 1.55 radians to avoid clipping. Use facings
   3, 2, 1, 3 respectively and attack 1 only for the last pose. Set
   `rearReceipt` only for the Materializer rear. The indexed bitmap
   never clips the model. Select the pixels of material 6, checking
   that none touch the frame border. Inspect RGB clamped to 0–1 with a
   1/2.2 display exponent.
4. Independently crop both binary masks to occupied bounds. Scale each
   longest side to 215 pixels using nearest neighbour and round the
   other side to the nearest pixel. Centre on a 216 × 216 canvas,
   putting any odd leftover pixel at the right or bottom. Divide the
   intersection area by the union area. Report percentages to one
   decimal place, then average the rounded percentages equally over
   the available native records. The review used Pillow 12.3.0.

The comparison discards placement and absolute scale. It preserves
aspect ratio. The masks include source shadows but the isolated model
has no cast floor shadow. Sparse outlines such as the Ghost and the
Materializer's dots are especially sensitive to single-pixel shifts.
A large robe can yield high overlap while lacking facial detail. These
values cannot replace a registered in-game viewport comparison. An
attack is a pose. A mirrored profile adds no independent evidence.

## How to interpret the seven scores

- **Geometry, 15.** Review mass, articulation, silhouette and proportions
  through turns. Scores of 8–10 indicate readable volumes with simplified
  or misplaced major forms. Scores of 11–12 indicate coherent articulated
  anatomy with visible proportion or joint issues. Full credit requires
  convincing close-up construction from other angles too.
- **Materials, 15.** Review colour separation, surface response and
  consistency under the test light. The observed 6–9 range reflects
  missing colour cues through to identifiable different surfaces.
  Verify the active game palette, roughness and normal response under
  several lights before awarding full credit.
- **Motion, 10.** Eight points reflect editable bindings, three clips with
  measured joint displacement and agreement at all 19 sampled keys with
  corrections. Reserve two for contact and between-key playback review.
  Withhold one when any skin-only relative RMS exceeds 40% to flag
  dependence on corrective keys when editing. Withhold another when
  there is no independent attack reference. This threshold concerns
  editability. It does not measure visible errors in full playback.
  See [Blender measurements](../../assets-v2/creatures/modern3d/generated-rigs/README.md)
  and [the native controls](modern-creature-rigs.md).
- **Source, 10.** Seven points cover verified edition, graphic selection,
  map palette and [editable mesh provenance](modern-creature-views.md).
  Add one for a second native record and one for any independent profile
  and rear pair. The final point requires a documented view-to-authoring
  history. Native availability alone cannot prove generator inputs.
- **Detail, 20.** Inspect modeled landmarks, local variation and readability
  at the review size. Scores through 10 indicate large cues with sparse
  secondary relief. Scores of 11–14 identify multiple distinct fine
  features with unresolved regions. Full credit requires close-up modeled
  detail and material variation across views.
- **Reference, 15.** Round mean IoU in percent divided by ten to the
  nearest whole point, with halves rounded up. Up to five more points
  assess identifying landmarks, pose and colour cues. Two indicates a
  major pose discrepancy, three a recognizable body with conspicuous
  differences and four a strong match with residual differences. Five
  requires silhouette and active palette verification across all native
  records. No absent view contributes a perfect match.
- **Photorealism, 15.** These visual judgments cover anatomy, material
  scale and light response. Two or three indicates stylized effects
  or rigid parts, four to six some convincing depth with visible
  simplifications. Full credit requires plausible surfaces and anatomy
  in close views under multiple lighting conditions. The single test
  light and small original frames cannot establish that.

The source art, private diagnostic images and generator inputs stay
outside version control. The measures describe the native game models.
The editable GLBs omit runtime textures, active palette overrides and
some directional forms.

## Ghost

The [editable shroud](../../assets-v2/creatures/modern3d/bob/details/08-ghost.pipe)
retains the [Tripo eye shells](tripo-creature-import.md#ghost-id-8)
and eight independently controlled fingers. Two short strokes now trace
the inner curl in G607 and sweep right during G608. The thicker ribs
keep the previous centre lines. Moving the entire tail in a trial
misaligned the outline, reducing isolated overlap to 20.4% and 17.7%.

| CPU mask | G607 front | G608 attack |
| --- | ---: | ---: |
| Previous | 35.6% | 25.2% |
| Fitted | 35.7% | 26.2% |

The normalized mask's bottom 72 rows gained visible structure, from
353 to 511 occupied pixels at rest and 275 to 450 on attack. This
counts coverage only. The transparent interior still lacks many isolated
source dots. The side and rear were inspected for continuity, but PC34
has no independent references for those views. The focused real-media
map 3 check covered both reflections at D1–D3. At D1, the 4× projection
covered 398.8–399.0 source pixel equivalents at rest and 533.7–533.9 on
attack, against 388 and 502 source pixels. The cast remains more solid
than its reference. The mesh retains 1,509 vertices and 16 joints.

## Vexirk

The private Tripo trial (SHA-256
`fdc2c7995d433afbca9929413d7c65238de385b073f9e045e3facfa2f7b6fc18`)
was reduced from 1,677,014 to 4,998 triangles for local inspection.
Excluding four detached corner fragments left 4,860 triangles.
Using the [Demon orthographic method](tripo-creature-import.md#demon-multiview-trial-declined)
with cameras +X, −Z and −X for the trial produced these mask overlaps.

| Orthographic mask | G627 | G628 | G629 |
| --- | ---: | ---: | ---: |
| Previous native | 91.8% | 81.3% | 92.7% |
| Reduced trial | 51.2% | 93.8% | 51.1% |
| Largest component | 89.4% | 94.6% | 90.0% |

The trial's palms merge into the sleeves and the face loses its blue
eyes. Cyan flecks remain on the robe. It lacks a rig and a G630 pose.
The G628 profile informed [Bob robe depth](../../assets-v2/creatures/modern3d/bob/14-vexirk.pipe)
only. A narrower hood cost 0.5 percentage points in the CPU rear view,
so the original hood remains. The fit carries the sash forward with the
waist and flares the third ring of the train behind the grounded hem.
At rest, 424 vertices changed depth. All horizontal and vertical
coordinates, both contact rings, triangle order and 11 controls remain.

| CPU mask | G627 front | G628 profile | G629 rear | G630 attack |
| --- | ---: | ---: | ---: | ---: |
| Previous | 93.1% | 81.4% | 92.7% | 65.1% |
| Fitted | 93.1% | 83.2% | 92.7% | 65.1% |

The profile improvement leaves the rounded reference score unchanged.
The attack arcs remain narrower than the source. Neither fit establishes
photorealistic cloth or volumetric light scattering.
