# CSB Modern figure review baseline

The controlled F31E viewport review covers C00–C26. These are provisional
visual judgments from four poses under one scene light. They do not establish
photorealism, material response under multiple lights, natural encounter
placement or 4K motion quality. The source reference uses the base DAC except
for Water Elemental and Dragon. Their controlled references and captures
use the F0093 row 0 owners for maps 6 and 3/9 respectively.
The images show two controlled actors per view. The C05 and C25 F31
references are unillustrated, and C26 has only a front view.

Geometry, UV, normals and motion are measured by the current builders.
Visual criteria use the 0–5 rubric in [the scorecard](CSB_MODERN_FIGURE_SCORECARD.md).
The weighted totals below are provisional earned points. Missing reference
points remain unearned. No figure has a final 100/100 approval.

| Figure | Detail /5 | Reference /5 | Material /5 | Photoreal /5 | Earned /100 |
|---|---:|---:|---:|---:|---:|
| C00 Scorpion | 3 | 3 | 2 | 2 | 70.9 |
| C01 Slime Devil | 2 | 3 | 1 | 1 | 62.9 |
| C02 Giggler | 2 | 3 | 1 | 1 | 62.7 |
| C03 Flying Eye | 2 | 3 | 1 | 1 | 62.9 |
| C04 Hellhound | 3 | 3 | 2 | 2 | 70.9 |
| C05 Ruster | 2 | — | 2 | 1 | 54.0 |
| C06 Screamer | 2 | 3 | 1 | 1 | 62.9 |
| C07 Rockpile | 2 | 3 | 2 | 2 | 67.8 |
| C08 Rive | 1 | 3 | 1 | 1 | 59.8 |
| C09 Stone Golem | 3 | 3 | 2 | 2 | 70.8 |
| C10 Mummy | 3 | 3 | 2 | 2 | 71.0 |
| C11 Black Flame | 2 | 3 | 1 | 1 | 62.6 |
| C12 Skeleton | 3 | 3 | 2 | 2 | 70.9 |
| C13 Couatl | 2 | 3 | 1 | 1 | 62.8 |
| C14 Vexirk | 2 | 3 | 2 | 2 | 67.9 |
| C15 Magenta Worm | 3 | 3 | 2 | 2 | 70.9 |
| C16 Trolin | 2 | 3 | 1 | 1 | 62.9 |
| C17 Giant Wasp | 2 | 3 | 1 | 1 | 62.9 |
| C18 Animated Armour | 3 | 3 | 3 | 2 | 74.0 |
| C19 Zytaz | 2 | 3 | 1 | 1 | 63.0 |
| C20 Water Elemental | 2 | 3 | 1 | 1 | 62.8 |
| C21 Oitu | 2 | 3 | 2 | 1 | 65.8 |
| C22 Demon | 3 | 3 | 2 | 2 | 70.9 |
| C23 Lord Chaos | 2 | 2 | 2 | 1 | 61.9 |
| C24 Red Dragon | 3 | 3 | 2 | 2 | 70.9 |
| C25 Lord Order | 2 | — | 1 | 1 | 51.0 |
| C26 Grey Lord | 2 | 3 | 2 | 1 | 65.9 |

## Evidence and reproduction

The [review records](../tools/csb_quality/figure_reviews.json) contain notes
and SHA-256 hashes for the private contact sheets. The sheets include original
game graphics and are deliberately excluded from Git. The review records identify
the geometry and renderer revisions used. A changed model or renderer requires
a new capture and review.

Build the Modern original-media GL test and the F31 reference decoder in
a local build. Follow the [reference exporter](csb/MODERN_CREATURE_REFERENCES.md)
to produce a private F31E reference directory. Run the E GL test with
`FIRESTAFF_CSB_PRIVATE_ALL_CAPTURE` set to an existing private directory,
then assemble the sheets with the following command. Export the references
with `--review-f0093` to match the controlled map palettes.

```sh
python3 tools/csb_models/modern_review_sheet.py \
  --references "$WORK/references" --captures "$WORK/captures" --output "$WORK/sheets"
python3 tools/csb_quality/score.py "$WORK/metrics.jsonl" \
  --reviews tools/csb_quality/figure_reviews.json --evidence-dir "$WORK/sheets"
```

The hashes identify the reviewed images. Different GPU drivers or image
library versions can produce different files. In that case review the new
images and update the records rather than bypassing the hash check.
Use the measurement command in the scorecard to produce metrics.jsonl.
The controlled screenshot tests are not emulator captures.

## December 29 refresh

The refreshed sheets include the corrected Couatl profile, the Screamer
surface relief and the fitted Grey Lord cowl and hem. Grey Lord uses
weighted cloth and arm motion. Its source is G670 front only. The other
directions and idle movement are inferred. F31E/J projection tests and
controlled GL tests passed. The sheets remain provisional and do not
establish natural encounter parity or photorealism.

## Post-merge projection refresh

The updated shared meshes required CSB-specific adjustments to the Skeleton
guard, Vexirk robe and Red Dragon head and rear tail. The controlled F31E/J
projection and GL tests passed. The rear Dragon silhouette overlap rose from
77.1% to 82.2% in the controlled view. The current sheets were reviewed again
and their hashes recorded. The score remains provisional. The models still
show simplified surfaces, and natural encounters and 4K motion require review.
