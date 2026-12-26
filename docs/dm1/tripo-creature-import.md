# Importing a Tripo creature into DM1 Modern

The offline tool reads one static GLB 2.0 and generates a C include for
`DM1ModernCreatureMesh`. It never connects to Tripo. The input must be an
authorized export. Keep the GLB and any source-media references private.
Each generated file records the input SHA-256, PC34 creature ID, original
triangle count, requested reduction, smoothing and seam options. A hash identifies the
input for regeneration and does not establish its author or reference source.

## Preparing a full-resolution or meshopt export

`tools/dm1-tripo-lod/prepare.mjs` uses glTF Transform and meshoptimizer
offline. Install the pinned packages once. The conversion and tests then
use local files only. Tested with Node.js 24.24 and pnpm 11.25.

```sh
pnpm --dir tools/dm1-tripo-lod install --frozen-lockfile --ignore-scripts
node --test tools/dm1-tripo-lod/test.mjs
mkdir -p .codex-scratch
node tools/dm1-tripo-lod/prepare.mjs "$FULL_GLB" .codex-scratch/reduced.glb 5000
```

Choose an unused output path. The command prints both file hashes, triangle
counts, welded positions and material/texture counts. Pass the resulting
GLB to the Python importer with `--weld-seams`. No Node dependencies are
needed to build or run the game.

This optional pass accepts a single static indexed triangle primitive with
embedded resources, including `EXT_meshopt_compression` and
`KHR_mesh_quantization`. It decodes and dequantizes the data, welds exact
duplicates and fits a budget of 1–5,461 triangles (default 5,000).
The simplifier considers normals, UVs and vertex colors while allowing
collapses across atlas seams and pruning small components. It retains
material bindings and original texture images. Review the result for
texture distortion or missing geometry. Lower the target when the result
exceeds 4,096 welded positions. Geometry-only exports have no PBR maps or
colors to recover. The downstream native shading limitations still apply.

Static 4K Tripo exports can include two unused optional declarations,
`KHR_materials_volume` and `FB_ngon_encoding`. The loader accepts these
only when the file contains no corresponding payload or requirement.
glTF Transform may log the missing optional extensions in this case.
The prepass discards a malformed VEC3 tangent placeholder only if every
component is zero or NaN. Nonempty malformed tangent streams are rejected.
Input limits are 256 MiB, four million vertices and six million triangles.

## Four-view Giggler (ID 2)

The registered Giggler uses a textured four-view Tripo export guided by
Bob rest-pose renders. The full source GLB has 1,999,802 triangles and
SHA-256 `d351c2db847fb85db74850bb399a159e18162569c65a0b78fb543d5a7410fa18`.
Set `FULL_GLB` to that private export. Use the Node dependencies above
and the Python dependencies below. Run once with a fresh intermediate path.

```sh
node tools/dm1-tripo-lod/prepare.mjs "$FULL_GLB" .codex-scratch/giggler.glb 5000
python3 tools/import_dm1_tripo_glb.py .codex-scratch/giggler.glb \
  src/engine/dm1_modern_tripo_giggler.inc --creature 2 --weld-seams \
  --correct-four-view-giggler --check
```

The intermediate GLB keeps the three embedded JPEG images byte-for-byte.
Seam collapses at this reduction can smear textures in a full UV renderer.
The native table uses corner samples and 2,502 positions with 5,000 triangles.
The four-view export placed a second face on the rear. The correction
compresses the rear relief toward an ellipsoid, blends the rear normals and
brown color, and restores pale eyes, dark mouth and red tongue based on
PC34 G590 and G592. It preserves front XY coordinates, UVs and the sampled
roughness and metallic values. The option only accepts this exact reduced
GLB hash. A low ridge remains visible at some side angles. This is a
visual correction on the original triangulation, so compressed folds remain
in the rear geometry. The stance and proportions still follow the Bob pose
and differ from the original running sprite. No joint rig is present.

## Mummy (ID 10) and Python setup

The registered Mummy (ID 10) is a static Tripo interpretation guided by a
PC34 front graphic G613, with 4,488 triangles. The GLB has 10,408 split vertices.
Welding gives 2,242 positions, compatible with the native renderer without
triangle reduction. The original GLB is private. Set `GLB` to the local
export with SHA-256
`f6f9ccb031597d5c53369d2585f003d5f3b0e8589b7a94b22f62caf86f864d0d`.
The original text-only study is a different file.

The tested environment uses Python 3.14 on Linux. SciPy and fast-simplification
are needed only for triangle reduction.

```sh
python3 -m venv .codex-scratch/import-env
. .codex-scratch/import-env/bin/activate
python3 -m pip install numpy==2.4.6 Pillow==12.3.0
python3 -m pip install scipy==1.17.1 fast-simplification==0.2.0
python3 tools/import_dm1_tripo_glb.py "$GLB" src/engine/dm1_modern_tripo_mummy.inc \
  --creature 10 --weld-seams --smooth 2 --average-seam-colors --check
python3 tests/test_import_dm1_tripo_glb.py
```

Omit `--check` to regenerate the file. A plain conversion preserves indexed
geometry. `--weld-seams` merges only identical positions in each primitive.
A second index stream preserves the corner normals, UVs and surface samples,
including discontinuities. Try this before requesting any reduction.

The Mummy uses two optional adjustments, disabled by default.

- `--smooth 2` relaxes coincident vertices together, moving 40% toward
  the mean of their neighbors per pass, recomputing area-weighted normals.
  Every edge must belong to two faces. Displacement is capped at 3% of the
  original primitive height before normalization. Local backtracking keeps
  projected face area above 10% of the original and prevents winding flips.
  Two passes reduce the blocky ridges while retaining more arm width than
  five or nine passes. Private orthographic clay comparisons, normalized
  to 256 px silhouette height, gave front intersection-over-union of 0.921
  after two passes and 0.871 after five. Some sharp bandage edges remain,
  and the side pose still diverges visibly from the source.
- `--average-seam-colors` averages linear RGB samples at welded positions
  to reduce black patches between adjacent atlas fragments. The original UVs,
  roughness and metallic samples remain independent. This can blur intended
  color boundaries on other assets.

Two additional switches support evaluating problematic static exports.

- `--keep-largest` keeps the connected group with the most triangles per
  primitive before reduction. Exact positions connect across atlas seams.
  The earliest source face breaks ties. Separate props, eyes and other
  intentional details can disappear. A cast shadow attached to the main
  body remains connected and requires a different source export.
- `--fit-bob-depth` reads `src/engine/dm1_modern_creature_bob.inc` for the
  matching rest-pose depth-to-height ratio. It rescales only the Z coordinate,
  adjusting vertex and corner normals by the inverse transpose. The front
  orthographic silhouette is unchanged. Check side and back views carefully.
  Scaling cannot reconstruct missing anatomy or recover a flat extrusion.

Neither switch is used in the registered Mummy. The filter removed 16
detached triangles from that sample with little visible change. A separate
single-view Giggler study still had a solid shadow attached to the leg and a poor side
profile after both operations, so it remains outside the catalog.

For larger sources, use a smaller retopologized Tripo export or explicitly
request a lossy triangle target,
for example `--triangles 4000`. Reduction operates per primitive, regenerates
normals and transfers UVs and colors from the nearest original vertex.
Check the silhouette and texture seams after reduction. Lower the budget if
it cannot satisfy the 4,096 vertex and 16,384 index limits.

Before enabling a reviewed model, include the generated table in
`src/engine/dm1_modern_creature_mesh.c` and add its address to the matching
PC34 slot in `imports`, for example `[10]=&dm1_tripo_10_import`. Verify
`test_dm1_modern_creature_mesh`, `test_dm1_modern_creature_catalog` and
the CPU and GL variants of `test_dm1_modern_creature_render`. Review the
actual in-engine result at several orientations. A successful import alone
does not establish PC34 visual fidelity.

## Scope and limitations

The optional `--bake-normal-maps` samples the embedded tangent-space normal
texture into the imported vertex and split-corner normals. The texture's scale
is applied in a UV-derived tangent frame, including mirrored UVs. Vertices
without a usable UV frame retain their geometric normals. This is a coarse
approximation at the mesh resolution, and does not provide per-pixel normal
sampling. Compare runtime lighting before enabling it for a model.

- The active glTF scene supplies hierarchy, transforms and instances.
  Coordinates are Y-up, +Z forward. The importer centers horizontal bounds,
  grounds the lowest vertex and uniformly normalizes height to 1.8.
- Use uncompressed triangle meshes with embedded geometry and PNG or JPEG
  base color and metallic-roughness textures. The importer rejects external
  resources, required extensions including meshopt and Draco, sparse
  accessors, morph targets, animation, skinning, transparency and more than
  four active materials. Input size is capped at 256 MiB. The triangle and
  vertex limits still apply even with `--triangles`.
- At each UV the importer samples the base color texture in sRGB, converts
  to linear RGB and multiplies by the vertex and material colors. It reads
  roughness from green and metallic from blue as linear data. Nearest texels
  and interpolation across triangle corners approximate the original maps.
  The source texture images are not shipped. Normal maps are sampled only
  with `--bake-normal-maps`. Emissive and occlusion maps are not imported.
  Vertex normals, constant emissive
  factors and the engine's detail shading remain available.
- Both renderers share the same sampled surface and geometry. Registered
  models use a ground-anchored affine fit to the existing Bob gait and
  strike displacements. This transfers sway and lunge to a different
  topology. It does not reproduce joint articulation or create a rig.
  Unregistered models continue to use their full Bob poses.

### Pain Rat reference

The reviewed realistic Pain Rat uses PC34 slot 4. The supplied source SHA256
is `7ea2e59b64d46e6c1ceab79763bc46a487593c3475034a32da88bb0b5a23f9c1`.
It was rotated 90 degrees about glTF Y to face +Z, then simplified with the
offline meshoptimizer prepass to 4,990 triangles and imported with
`--weld-seams`. The source's unused extension declarations were removed
before the prepass. The input exceeded the prepass's index-count guard,
which was raised for this offline conversion only. The generated table records
the reduced GLB hash.

The rat fits source draw width to its lateral extent, preserving its longer
body and tail along the forward axis. CPU and GL share the same transform,
including the previous pose. Imported animation remains a ground-anchored
affine fit to Bob motion. Fine fur normal maps and full joint articulation
are still unavailable in the native sampled-surface representation.
