# Importing a Tripo creature into DM1 Modern

The offline tool reads one static GLB 2.0 and generates a C include for
`DM1ModernCreatureMesh`. It never connects to Tripo. The input must be an
authorized export. Keep the GLB and any source-media references private.
Each generated file records the input SHA-256, PC34 creature ID, original
triangle count, requested reduction and seam option. A hash identifies the
input for regeneration and does not establish its author or reference source.

## Convert and verify

The following example uses a local Mummy export. The tested environment
uses Python 3.14 on Linux. SciPy and fast-simplification are needed only
for triangle reduction.

```sh
python3 -m venv .codex-scratch/import-env
. .codex-scratch/import-env/bin/activate
python3 -m pip install numpy==2.4.6 Pillow==12.3.0
python3 -m pip install scipy==1.17.1 fast-simplification==0.2.0
python3 tools/import_dm1_tripo_glb.py "$GLB" .codex-scratch/mummy.inc --creature 10 --weld-seams
python3 tools/import_dm1_tripo_glb.py "$GLB" .codex-scratch/mummy.inc --creature 10 --weld-seams --check
python3 tests/test_import_dm1_tripo_glb.py
```

A plain conversion preserves indexed geometry. `--weld-seams` merges only
identical position and normal pairs in each primitive. A second index stream
preserves the corner UVs and surface samples, including discontinuities. Try
this before requesting any reduction. For larger sources, use a smaller
retopologized Tripo export or explicitly request a lossy triangle target,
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
  The source texture images are not shipped. The original normal, emissive
  and occlusion maps are not imported. Vertex normals, constant emissive
  factors and the engine's detail shading remain available.
- Both renderers share the same sampled surface and geometry. Registered
  models use a ground-anchored affine fit to the existing Bob gait and
  strike displacements. This transfers sway and lunge to a different
  topology. It does not reproduce joint articulation or create a rig.
  Unregistered models continue to use their full Bob poses.
