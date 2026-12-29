# Editable DM1 Modern rigs

Each GLB is named for its two-digit PC34 creature ID. These are editing
previews of the default Modern meshes. Import a file in Blender to edit
the armature, weights, six corrective shape keys and Idle, Walk and Attack
actions. Keep the shape keys active to replay the native sample positions.

## Provenance

The [native sampler](../../../../tools/dump_dm1_creature_pose.c) evaluates
the repository's [Bob geometry](../bob/README.md) and [reviewed reduced
imports](../../../../docs/dm1/tripo-creature-import.md). The [binding
definitions](../../../../tools/dm1_creature_rig_bindings.py) describe the
joint trees and weights on that vertex order. The [exporter](../../../../tools/export_dm1_creature_rig.py)
reads those sources and fits editable controls to six sampled poses.
The files contain the native geometry, linear material-slot colors,
skin, corrections and sampled animation. They contain no images,
external resources, original game files or private GLB inputs.

The original mesh set was verified at `5db4c7e2b17`. The updated
Materializer uses paired fork controls and the corresponding coil parents.
The Mummy was rebuilt from the fitted multiview proportions and Bob
linen at `0e63185effa`. Its 16 joints still control 2,738 vertices.
The Demon uses the deeper Bob stance and fitted knee pivots from
`bf52597c545`. Its 16 joints control 2,787 vertices.
The two Ghost wisps from `504b3d441bb` preserve the 16-joint rig and
the original count of 1,509 vertices.
The fitted Vexirk robe and sash from `fd07013dd86` retain the 11-joint
rig and 4,055 vertices.
The binding script for these exports has SHA-256
`9bed8e305f915c76d94d058208cd7c979f0ac5d3cc7215ec1ea3302e5ab83064`.

The output is separate
from the game renderer and omits texture atlases, runtime lighting,
alternate forms and the original encounter timing. Export edits are not
read back by the game. Change the source definitions to retain edits
across regeneration.

## Regeneration

Use an existing CMake build directory and an empty output directory.
[Tool requirements and fitting details](../../../../docs/dm1/modern-creature-rigs.md)
explain how the authored and measured motions differ.

```bash
build=/dev/shm/dm1-build
out=/dev/shm/dm1-glbs
mkdir -p "$out"
cmake --build "$build" --target dump_dm1_creature_pose -j1
dump="$build/dump_dm1_creature_pose"
for id in {0..26}; do
    python3 tools/export_dm1_creature_rig.py "$dump" "$id" "$out/$(printf '%02d' "$id").glb"
done
python3 -B tests/test_dm1_creature_rig_bindings.py "$dump" --glbs "$out"
blender -b -t 1 --factory-startup --python-exit-code 1 \
    --python tools/verify_dm1_creature_rig.py -- "$dump" "$out"/*.glb \
    --report "$out/report.md"
```

## Verification

Khronos glTF Validator 2.0.0-dev.3.10 reported no errors or warnings
on these 27 files. Blender 5.3.1 evaluated 19 keys per model. The Idle,
Walk and Attack columns give the relative RMS error of skin-only
displacements against the sampled native motion. Lower is better.
The peak column gives the maximum absolute coordinate error with shape
keys enabled, in normalized model units. These checks cover sampled
geometry and cannot verify motion between keys or visual fidelity.
The Ruster's gait, Lord Chaos's robe and Black Flame
depend heavily on corrective deformation.

| ID | Creature | Joints | Idle | Walk | Attack | Peak error |
| ---: | --- | ---: | ---: | ---: | ---: | ---: |
| 0 | Giant Scorpion | 22 | 1.16% | 0.69% | 9.30% | 5.96e-07 |
| 1 | Swamp Slime | 18 | 5.50% | 5.50% | 43.01% | 4.81e-07 |
| 2 | Giggler | 16 | 29.33% | 28.98% | 10.32% | 3.63e-07 |
| 3 | Wizard Eye | 22 | 38.32% | 38.32% | 17.51% | 4.8e-07 |
| 4 | Pain Rat | 9 | 24.13% | 24.13% | 19.73% | 4.79e-07 |
| 5 | Ruster | 11 | 60.37% | 60.08% | 24.06% | 4.81e-07 |
| 6 | Screamer | 31 | 24.32% | 24.31% | 5.83% | 4.82e-07 |
| 7 | Rockpile | 38 | 29.62% | 29.62% | 35.98% | 4.81e-07 |
| 8 | Ghost | 16 | 9.37% | 11.04% | 36.26% | 6e-07 |
| 9 | Stone Golem | 16 | 15.46% | 15.46% | 8.48% | 3.62e-07 |
| 10 | Mummy | 16 | 5.22% | 5.22% | 14.59% | 4.78e-07 |
| 11 | Black Flame | 31 | 54.25% | 53.93% | 52.44% | 3.63e-07 |
| 12 | Skeleton | 17 | 9.09% | 9.09% | 10.43% | 4.82e-07 |
| 13 | Couatl | 14 | 27.59% | 27.59% | 29.43% | 5.37e-07 |
| 14 | Vexirk | 11 | 10.00% | 9.99% | 34.07% | 4.77e-07 |
| 15 | Magenta Worm | 14 | 15.69% | 15.69% | 18.49% | 1.37e-06 |
| 16 | Trolin | 16 | 13.93% | 13.93% | 20.62% | 3.62e-07 |
| 17 | Giant Wasp | 19 | 19.89% | 20.15% | 34.50% | 4.32e-07 |
| 18 | Animated Armour | 16 | 18.80% | 18.81% | 34.78% | 3.63e-07 |
| 19 | Materializer | 44 | 43.25% | 43.26% | 20.96% | 4.81e-07 |
| 20 | Water Elemental | 63 | 33.16% | 33.16% | 43.53% | 7.74e-07 |
| 21 | Oitu | 14 | 4.75% | 4.58% | 18.12% | 4.17e-07 |
| 22 | Demon | 16 | 6.60% | 5.98% | 16.44% | 5.91e-07 |
| 23 | Lord Chaos | 50 | 64.18% | 64.18% | 16.43% | 4.75e-07 |
| 24 | Red Dragon | 20 | 14.16% | 13.47% | 28.07% | 6.01e-07 |
| 25 | Lord Order | 10 | 33.74% | 33.74% | 5.76% | 3.62e-07 |
| 26 | Grey Lord | 10 | 33.14% | 33.14% | 6.84% | 3.61e-07 |
