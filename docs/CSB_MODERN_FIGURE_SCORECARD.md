# CSB Modern figure quality scorecard

The scorecard covers C00–C26. It measures the current local builders and
keeps visual review separate. A missing review remains unknown. A score of
100 requires all automated checks and all four documented visual criteria
to receive full credit. This is a review rubric, not a claim of photorealism.

## Reproduce

Build the focused `csb_v22_quality_measure` target with testing enabled, using
the project’s build environment. Run the resulting executable and save
its JSONL output outside the source tree.

```sh
cmake --build "$BUILD" --target csb_v22_quality_measure -j1
"$BUILD/csb_v22_quality_measure" > "$WORK/metrics.jsonl"
python3 tools/csb_quality/score.py --template > "$WORK/reviews.json"
python3 tools/csb_quality/score.py "$WORK/metrics.jsonl"
python3 tools/csb_quality/score.py "$WORK/metrics.jsonl" --reviews "$WORK/reviews.json"
ctest --test-dir "$BUILD" -R '^csb_v22_quality_(measure|score)$' --output-on-failure -j2
```

Use a task-specific directory for `WORK`. Keep original media and captures
local and outside Git. The script prints SHA-256 digests of review evidence
files so a report can be tied to the files actually reviewed. Rebuild after
changing models or rigs. The measurement program uses the viewport’s shared
creature builder, shared Skeleton builder, Golem builder and Bob builders.
The alternate Tripo Skeleton builder is not the Modern viewport’s C12 path.
Bob geometry is built with a synthetic DAC row and no source image.
Measurements therefore do not establish original palette, texture, pose
selection, placement, rendering or full gameplay parity.

For private visual tooling, create an output directory and pass
`--dump-dir "$WORK/vertices"` to the measurement executable. Each
`Cxx-dN-aN.f32` contains native-endian float32 expanded triangle corners
with eight values per corner in XYZ, UV, normal XYZ order. File size divided
by 32 gives the corner count. C12 has no attack dump at nonfront directions.
The option overwrites matching files in the supplied directory.

## Automated checks

| Criterion | Points | Measurement |
|---|---:|---|
| Geometry | 15 | Fraction of triangles with nonzero area and a mesh spanning all three axes |
| UV | 10 | Fraction of vertices with finite attributes and UVs within the unit square |
| Normals | 10 | Fraction of approximately unit-length normals multiplied by the fraction of nondegenerate triangles with positively aligned averaged normals |
| Motion | 5 | Fraction of sampled pose/state combinations that deform positions while retaining finite attributes, unit normals and unchanged UVs |

The tool samples four direction deltas and both attack flags, except C12
where the source permits the strike only at delta 2. Motion is sampled at
tick 3 in idle, walk and attack with full locomotion strength. The program
also reports UV triangle area coverage and aligned-normal counts in JSONL
for diagnosis. A planar UV mapping, overlapping UV islands or a duplicated
triangle may be deliberate. Bounds alone do not prove good texture layout.
Some authored quads triangulate to degenerate faces and some winding differs
from the average normal. Inspect these before interpreting a lower score.
A single tick cannot establish animation quality or temporal stability.

## Visual review

The remaining 60 points require a reviewer. Score each criterion from 0 to
5, then multiply by its weight divided by 5.

| Criterion | Points | Review |
|---|---:|---|
| Detail | 15 | Inspect close and normal gameplay views for modeled anatomy, layered features and coherent silhouette |
| Reference | 20 | Compare available original F31 views and poses with matching Modern captures, including proportions, silhouette and palette |
| Material | 15 | Inspect albedo, roughness, normal detail and metal response under multiple lights for appropriate surface variation |
| Photoreal | 10 | Inspect rendered views for believable volume, lighting, contact and material response without obvious flatness or plastic artifacts |

Use 0 for clearly failing evidence, 1 for major problems, 2 for several
substantial problems, 3 for a usable result with visible defects, 4 for minor
defects and 5 for a thoroughly reviewed result meeting the criterion.
Leave a criterion null when it has not been reviewed. Record the reviewer,
ISO date, notes and paths to nonempty local evidence files for every scored
criterion. Paths are relative to the reviews file, or absolute. For example

```json
{
  "0": {
    "reference_availability": "available",
    "reviewer": "Reviewer name",
    "date": "2026-12-22",
    "reference": {
      "score": 4,
      "notes": "Front and side match closely; rear silhouette needs review.",
      "evidence": ["C00-original.png", "C00-modern.png"]
    }
  }
}
```

Reference availability is `available`, `partial`, `unillustrated` or
`unknown`. Only available or partial references can receive a reference
score. Partial evidence cannot receive 5. A maximum reference score requires
at least two distinct evidence files. See MODERN_CREATURE_REFERENCES.md for
the source inventory where available. Confirm each actual source view and
capture before rating it. An unillustrated figure may receive other visual
scores, but its reference score remains unknown and its total incomplete.

The [controlled viewport baseline](CSB_MODERN_FIGURE_BASELINE.md) records
provisional visual ratings for all 27 figures. The review records include
hashes for the private contact sheets. Supply their directory with
`--evidence-dir` to validate the records. Set `provisional` to true while
the review lacks the required lighting or gameplay coverage.

The report shows earned points as a lower bound while review is incomplete.
Only fully scored figures with exact full credit can display 100. Evidence
existence and hashes do not verify its content or the reviewer’s judgment.
