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
use the revised bindings. Their 569 joints include separate controls
for individual roots, stones, coils and waves.

## Initial verification at `eb110e45c1a`

The 27 previews built from this revision passed Khronos glTF Validator
2.0.0-dev.3.10 with zero errors and warnings. Blender 5.3.1 imported
the armatures and reproduced the native positions across all 81 clips.
The Screamer, Water Elemental, Materializer and Black Flame in particular
depend heavily on residual motion. This table records the initial fit
before further binding work.

| ID | Creature | Joints | Idle | Walk | Attack | Peak error |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 0 | Giant Scorpion | 22 | 1.16% | 0.69% | 9.30% | 5.96e-07 |
| 1 | Swamp Slime | 18 | 5.50% | 5.50% | 43.01% | 4.81e-07 |
| 2 | Giggler | 16 | 29.33% | 28.98% | 10.32% | 3.63e-07 |
| 3 | Wizard Eye | 22 | 38.32% | 38.32% | 17.51% | 4.8e-07 |
| 4 | Pain Rat | 9 | 24.13% | 24.13% | 19.73% | 4.79e-07 |
| 5 | Ruster | 11 | 60.37% | 60.08% | 24.06% | 4.81e-07 |
| 6 | Screamer | 5 | 99.90% | 99.90% | 47.30% | 3.62e-07 |
| 7 | Rockpile | 4 | 19.24% | 19.24% | 83.44% | 2.43e-07 |
| 8 | Ghost | 16 | 9.53% | 11.28% | 37.70% | 6e-07 |
| 9 | Stone Golem | 16 | 15.46% | 15.46% | 8.48% | 3.62e-07 |
| 10 | Mummy | 16 | 4.87% | 4.87% | 17.94% | 3.63e-07 |
| 11 | Black Flame | 5 | 81.32% | 77.60% | 83.66% | 4.82e-07 |
| 12 | Skeleton | 17 | 9.09% | 9.09% | 10.43% | 4.82e-07 |
| 13 | Couatl | 14 | 27.59% | 27.59% | 29.43% | 5.37e-07 |
| 14 | Vexirk | 10 | 13.44% | 13.43% | 48.05% | 4.03e-07 |
| 15 | Magenta Worm | 14 | 15.69% | 15.69% | 18.49% | 1.37e-06 |
| 16 | Trolin | 16 | 13.93% | 13.93% | 20.62% | 3.62e-07 |
| 17 | Giant Wasp | 19 | 19.89% | 20.15% | 34.50% | 4.32e-07 |
| 18 | Animated Armour | 16 | 18.80% | 18.81% | 34.78% | 3.63e-07 |
| 19 | Materializer | 12 | 71.89% | 71.89% | 86.57% | 4.78e-07 |
| 20 | Water Elemental | 17 | 74.92% | 74.92% | 93.76% | 3.58e-07 |
| 21 | Oitu | 14 | 4.75% | 4.58% | 18.12% | 4.17e-07 |
| 22 | Demon | 16 | 6.52% | 5.93% | 17.52% | 5.99e-07 |
| 23 | Lord Chaos | 10 | 78.25% | 78.25% | 42.20% | 4.81e-07 |
| 24 | Red Dragon | 20 | 14.16% | 13.47% | 28.07% | 6.01e-07 |
| 25 | Lord Order | 10 | 33.74% | 33.74% | 5.76% | 3.62e-07 |
| 26 | Grey Lord | 10 | 33.14% | 33.14% | 6.84% | 3.61e-07 |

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
motion. The compact table excludes residual shapes. Across 569 joints
at `5db4c7e2b17`, packing changed the fitted position by at most
0.000103 model units. That bound describes quantization alone.
