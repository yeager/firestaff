# Editable DM1 Modern creature rigs

Build the optional native sampler in an existing CMake build directory.
The sampler reads the same default pose builder as the game. It requires
no game archive. The exporter uses Python 3.10+, NumPy and SciPy 1.11+.
The standalone verifier runs in Blender 5.3 with factory settings.

```bash
build=/dev/shm/dm1-build
out=/dev/shm/dm1-glbs
mkdir -p "$out"
cmake --build "$build" --target dump_dm1_creature_pose -j1
dump="$build/dump_dm1_creature_pose"
for id in 12 24; do
    python3 tools/export_dm1_creature_rig.py "$dump" "$id" "$out/$id.glb"
done
blender -b -t 1 --factory-startup --python-exit-code 1 \
    --python tools/verify_dm1_creature_rig.py -- "$dump" "$out"/*.glb \
    --report "$out/report.md"
```

For the full set use `for id in {0..26}; do` in Bash. Name each GLB
by decimal creature ID. Rebuild the sampler and regenerate the exports
when geometry, poses or bindings change. The verifier uses the current
sampler as the reference and checks every imported key in every file.
Run it against files from this exporter in a separate Blender process.

## Inputs and actions

The [sampler](../../tools/dump_dm1_creature_pose.c) emits normalized
Y-up rest vertices, triangle indices, material slot colors and six
native samples. The [exporter](../../tools/export_dm1_creature_rig.py)
calls `dm1_creature_rig_bindings.build_bindings(mesh)`. To supply an
explicit rig instead, pass `--bindings path.json`. The binding object
contains the matching integer `type`, a `joints` list and one `weights`
list per native vertex. Joints have unique names, a parent index and a
model-space `head` point. The first joint has parent −1 and every other
joint follows its parent. Each vertex has one to four distinct
`[jointIndex, weight]` pairs with positive weights summing to one.

The exporter fits a weighted rigid rotation and translation to each
joint at each sample. It uses translation alone for degenerate fits
and rotations beyond about 75 degrees to keep the blended transforms
invertible. Six shape keys store the remaining position and normal
changes in pre-skinning space. The glTF armature can be edited without
regenerating the source mesh. Changes to exported controls stay in the
authoring file. The native renderer still uses its existing pose code.

Idle uses the two half-gait samples, Walk adds both extremes and Attack
uses half and full attack at zero phase. The preview durations of 2,
1 and 0.6 seconds are authoring choices. They do not represent measured
PC34 timing. Preview vertex colors omit runtime shading, textures and
map palette overrides. Alternate views and source-controlled visibility
are outside this export.

## Reading the verification report

The [Blender verifier](../../tools/verify_dm1_creature_rig.py) compares
all vertex coordinates at 19 keys per model, converting Blender's
Z-up coordinates to Y-up. Peak error is the largest absolute coordinate
difference with the full rig enabled. The limit is 0.00001 model units.
The three percentages measure error after muting all residual shape
keys. For each clip the verifier divides the root mean square distance
between skin-only and native positions by the root mean square native
displacement from rest. Lower values mean a closer joint-only fit.
A high percentage indicates that the shape keys carry substantial
motion. These errors are not additive shares of motion. The checks
require actual joint-driven displacement for each clip. They do not
measure between-key interpolation, anatomy, contact or visual quality.

## Current exports

The [editable GLBs and per-clip report](../../assets-v2/creatures/modern3d/generated-rigs/README.md)
use the revised bindings. Their 580 joints include separate controls
for individual roots, stones, coils and waves.

## Compact native endpoint controls

The [offline baker](../../tools/bake_dm1_rig_poses.py) uses the same
binding order and weighted rigid fits as the GLB exporter. Run
`python3 tools/bake_dm1_rig_poses.py "$dump" --check` to compare the
tracked table or omit `--check` to regenerate it. Add
`--report "$out/endpoints.md"` to measure the three skin-only errors
against native displacement and the maximum coordinate error introduced
by packing. The hash covers the binding definitions and the rest and
endpoint positions used for fitting. Regenerate on the same host when
checking byte identity because math-library rounding can differ.

Each row holds the negative gait peak, positive gait peak and full
strike. Divide quaternion XYZ by 32767 and recover the positive scalar
from unit length. Divide pivot displacement by 8192. For each joint,
rotate the rest vertex around its rest head, add the displacement,
then blend using the vertex weights. These are absolute model-space
controls. Applying them to an already posed mesh would duplicate the
motion. The compact table excludes residual shapes. Across 580 joints
including the revised Materializer, packing changed the fitted position by at most
0.000103 model units. That bound describes quantization alone.

## Native shared rig controls

The [native rig adapter](../../src/engine/dm1_modern_rig.c) uses the same
authored joint hierarchy and vertex weights as the GLB exporter for all
27 creatures. The [binding generator](../../tools/generate_dm1_runtime_rig.py)
reads rest vertices and ordered triangle indices from
`export_dm1_rig_rest`. Compile that small tool against the native mesh
and viewport sources, or use the existing pose sampler to supply equivalent
records. The shared recipe rejects changed topology or rest positions before
generating the tables. Regenerate the tables and pose keys whenever the
recipe or geometry changes.

The native pose evaluator decodes the global joint transforms from the
[shared pose keys](../../src/engine/dm1_modern_rig_poses.inc). The ordinary
renderer takes a fast path through the original source pose builder. This
is the equivalent of applying the shared skin together with its corrective
shape, and preserves the source's nonrigid motion. The renderer does not
evaluate a per-vertex inverse or a second deformation for the default pose.

Use `dm1_modern_rig_build_pose` with `DM1RigOverride` entries to change
individual global joint transforms. The adapter recovers the source
corrective in bind space and applies the replacement skin once. The caller
must explicitly replace descendants when moving an entire chain. Singular
blended transforms are rejected before modifying the mesh. The direct
`dm1_modern_rig_apply` function instead expects an unposed rest mesh.

The shared keys are fitted at the negative and positive gait extremes and
full attack. Interpolation between those keys is an approximation for the
joint controls. The native source pose supplies the corrective at the
requested phase, while exported GLBs interpolate their sampled shape keys.
Between-key control behavior can therefore differ. Alternate directional
forms retain their existing source builders and are outside the override API.
The [native rig test](../../tests/test_dm1_modern_rig.c) checks one named
control per creature, including the displacement of weighted vertices and
the immobility of unrelated vertices.
