# DM1 Modern creature motion

## Editable controls

The [binding recipes](../../tools/dm1_creature_rig_bindings.py) assign
a parented hierarchy to each of the 27 native rest meshes. The family of
controls follows the [available PC34 references](modern-creature-views.md).
The 27 exports contain 580 joint nodes including roots and 84,858 vertex
bindings. Each binding is rigid or interpolates between two controls.

The rig heads use model-space coordinates with Y up, positive Z forward
and height 1.8. Suffixes L and R follow negative and positive X in
the rest pose. Some original Bob labels use the opposite convention.
Changing a pose by moving joints in a 3D editor is distinct from
sampling a game attack. Keep the corrective shape keys when inspecting
the [editable animation clips](modern-creature-rigs.md).

| Models | Basis for the control assignments |
| --- | --- |
| Skeleton, Animated Armour, Stone Golem, Trolin, Demon | Bob limb and hand groups. Weapons travel with the grip. The Skeleton's left heel crosses the origin, so the entire heel follows the left ankle. |
| Mummy, Giggler | Spatial blends across imported surfaces. The Mummy's higher hand reaches forward on the negative X side. The Giggler's arms swing in opposing depth directions. |
| Lord Chaos, Vexirk, Lord Order, Grey Lord | Sleeves, wrists, collar and head. Lord Chaos has separate frayed edges. The Vexirk has a spell control. |
| Red Dragon | Skull and mandible, paired forelimbs and haunches, six controls following the 23 tail rings. |
| Giant Scorpion, Giant Wasp, Oitu | Segmented limbs, wing roots, mandibles and pincers as applicable. The Scorpion groups alternating legs. |
| Couatl, Magenta Worm | Bind each tube by ring order so neighbouring coils do not share joints merely because they touch. |
| Swamp Slime, Wizard Eye | Five siphons on the mantle and ten stalks with separate satellite eyes. |
| Pain Rat, Ruster | Regional weights approximate the haunches, muzzle, limbs and feelers of the imported rest shapes. |
| Screamer | Two alternating five-root fans, ten fork pivots and four tiers of opposing fronds. |
| Rockpile, Ghost, Black Flame | Opening stones, stake and eye, hooked claws and wisps, or nine flame sheets with separate tips. |
| Materializer, Water Elemental | Five coil chains or separate washes, crests, foam, jets and drops. Their cross-sections also change shape. |

These assignments are editable interpretations. The original sprites
do not record joints or skin weights. Vertex movement alone cannot
validate where an anatomical pivot belongs. The current controls still
rely on nonrigid corrections, especially for the Materializer's widening
coils and Lord Chaos's flowing hem. Ruster's legs, the Black Flame's
twisting sheets and the Water Elemental's contracting pool also need
corrective motion.

The Materializer's G650 dark trails start on the inner and turning coils
at (35,45) and (16,48). Each trail attaches to the nearest control on
ring 12 of its own coil. Six and seven joints respectively follow pairs
of rings along these trails. In Blender 5.3.1 this reduced skin-only
relative RMS attack error from 72.31% to 20.96%. Idle and walk remain
at 43.25% and 43.26% without corrections.

## Binding checks

The SHA-256 guard hashes ordered little-endian 16-bit triangle indices
followed by signed 16-bit XYZ coordinates in vertex order, each rounded
to the nearest hundredth in normalized model space. It catches changes
to connectivity and positions crossing that rounding boundary. Coincident
points and smaller edits within a bin may still match. Review ranges,
landmarks and both poses before updating a fingerprint for a changed mesh.

Run the [binding test](../../tests/test_dm1_creature_rig_bindings.py)
with the sampler built from the same source. The optional directory
checks joint names, parent relationships, rest pivots and every packed
weight pair against the canonical recipe. This test assumes the layout
of the project's exporter.

```bash
python3 -B tests/test_dm1_creature_rig_bindings.py "$build/dump_dm1_creature_pose" \
  --glbs "$out"
```

All 27 exports matched the assigned weights within 0.000001. For every
ID the test also rejected a swapped triangle edge and a moved vertex
without any change to the number of vertices or indices.

## Runtime baseline before full rig integration

The [Bob baker](../../tools/bake_dm1_bob_creatures.py) evaluates rest,
two gait extremes and a strike. It exports vertex offsets. Rotating a
joint while authoring those endpoints does not export a live bone.
The [runtime builder](../../src/engine/dm1_modern_creature_mesh.c)
blends offsets and rebuilds normals. Nine imported meshes use a fitted
shear and additional per-vertex motion. The Dragon also carries two parented runtime joints with one rigid binding
per attached part. Skeleton, Trolin, Animated Armour and Rockpile use
weighted runtime controls described in [runtime skinning](../dm1-modern-skinning.md).
These are partial bindings. The other models still use baked or procedural motion.

The [game loop](../../src/engine/main_loop_m11.c) advances phase by
0.22 radians per game tick with member offsets. The [mesh cache](../../include/dm1_modern_creature_transform.h)
uses 16 phases and a binary attack. Some source forms reserve the
two gait samples for profile and rear. Their live step or wing beat
uses a separate deformation. The Materializer core freezes phase.
Eligibility, source pose selection and fallback still determine
whether a particular mesh appears. See the [native references](modern-creature-views.md).

## Measured movement

The table records the initial audit before the Rockpile idle joint was added.
The regression below now verifies movement for all 27 default meshes.

Build the full default mesh with `dm1_modern_creature_mesh_build_pose`.
Compare (phase, attack) of (0,0) with (π/2,0) for the phase column
and (0,1) for the strike column. Count vertices where the sum of
absolute XYZ differences exceeds 0.001 in normalized model units.
Translation, shear and height normalization count. A nonzero value
cannot establish articulation or a real encounter. A requested strike
can move a mesh even where PC34 supplies no separate attack frame.

| ID | Creature | Vertices | Phase | Strike | Authoring and runtime motion |
| --- | --- | ---: | ---: | ---: | --- |
| 00 | Giant Scorpion | 2860 | 1273 | 2860 | Leg and claw pivots, linked tail plates baked to poses |
| 01 | Swamp Slime | 2793 | 2615 | 2774 | Imported mantle, moving siphons and mantle scaling |
| 02 | Giggler | 2667 | 467 | 2646 | Imported body, knee and ankle guides baked into gait |
| 03 | Wizard Eye | 2786 | 2555 | 2755 | Imported orb with stalk and slit movement |
| 04 | Pain Rat | 2776 | 2607 | 2726 | Imported rat with separate baked skull and jaw targets |
| 05 | Ruster | 3814 | 681 | 3778 | Imported shell and offset leg groups |
| 06 | Screamer | 2987 | 1607 | 2987 | Root, fork and frond deformation |
| 07 | Rockpile | 2704 | 0 | 2702 | Imported stones, strike opens the pile. No measured idle movement |
| 08 | Ghost | 1509 | 1509 | 1509 | Imported eyes, Bob shroud and procedural wisp bend |
| 09 | Stone Golem | 3583 | 2535 | 3583 | Baked arm and leg poses with a procedural step |
| 10 | Mummy | 2738 | 2673 | 2723 | Imported bandages and joint targets baked into strike |
| 11 | Black Flame | 2804 | 2767 | 2787 | Imported flame with procedural twist and ripple |
| 12 | Skeleton | 4018 | 3542 | 4018 | Baked shoulder, elbow and leg poses with a procedural step |
| 13 | Couatl | 3258 | 3258 | 3258 | Baked coil and wing poses with a procedural beat |
| 14 | Vexirk | 4055 | 4054 | 4055 | Baked face, sleeve and finger motion |
| 15 | Magenta Worm | 2814 | 2814 | 2814 | Baked bending segments and jaw pivots |
| 16 | Trolin | 3811 | 2857 | 3811 | Baked limb poses with a procedural step |
| 17 | Giant Wasp | 2872 | 2872 | 2872 | Baked wing, wrist, antenna and leg pivots |
| 18 | Animated Armour | 3935 | 3394 | 3935 | Baked limb and weapon poses with a procedural step |
| 19 | Materializer | 2972 | 2544 | 2972 | Coil and spark deformation with separate directional forms |
| 20 | Water Elemental | 2809 | 1158 | 2809 | Wave, foam and jet deformation |
| 21 | Oitu | 2710 | 2710 | 2710 | Baked knee, ankle and foot poses |
| 22 | Demon | 2787 | 2787 | 2787 | Baked shoulder, arm and torso motion |
| 23 | Lord Chaos | 2782 | 1862 | 2720 | Baked drape, claw and sleeve movement |
| 24 | Red Dragon | 4038 | 2041 | 4038 | Runtime neck and mandible joints plus baked body motion |
| 25 | Lord Order | 4045 | 3864 | 4013 | Baked head, cuff and sleeve movement |
| 26 | Grey Lord | 3931 | 3789 | 3856 | Baked palm, head and drape movement |

## Dragon joint controls

Edit [24-red-dragon.pipe](../../assets-v2/creatures/modern3d/bob/24-red-dragon.pipe).
Each `#pitch` entry names a joint, parent, two Y/Z pivots in Bob space
(rest and strike before lunge) and two angles in degrees. Each `#bind`
entry attaches the listed parts to a joint. The baker adds rotations
to the assembled Pipe and exports those same joints for the runtime.
The neck carries the skull, muzzle, brow, sockets, lenses, pupils,
upper fangs and throat. Its child carries the tongue, jaw and lower teeth.

In the assembled scene set `breath` to −1, 0 or 1. Use `s=breath` for
a resting preview and `s=0;hit=1` for the strike before lunge.
Runtime breath is the sine of the phase. The neck pitches ±2.4°
at rest and ±1.2° during attack. Jaw pitch adds 5.6° or 2.8° times
breath squared. This allows the jaw to close twice per cycle without
crossing the closed pose. PC34 supplies no intermediate timing.
The tail and chest still add separate gait offsets during the strike.

The [mesh test](../../tests/test_dm1_modern_creature_mesh.c) measures
rotations between parts at all 16 phases for each attack state.
Across six Bob previews the maximum coordinate difference on the
bound parts was below 0.00018 after axis conversion, strike translation
and normalization to 1.8 units. This bound excludes unbound geometry.
The [map 13 comparison](../parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#red-dragon-anatomy-and-palette)
covers all four native graphics. The profile loses a small amount of
overlap at the sampled moving pose. Neither the rig nor the numerical
comparison verifies photorealism.

## Motion regression

Run `ctest -R '^dm1_modern_creature_motion$' --output-on-failure`
in the configured build directory after building
`test_dm1_modern_creature_motion`. The [test](../../tests/test_dm1_modern_creature_motion.c)
samples all 27 default meshes at phases 0, ±π/6 and ±π/2. At each
phase it compares zero, half and full attack. Zero must match the
ordinary gait builder. Every pair of ordinary gait phases and every
pair of attack amounts at a fixed phase must move at least 16 distinct
indexed vertices by more than 0.0005 model units in Euclidean distance.
This excludes rounding noise and isolated outliers. The test also
checks stable triangle indices, finite positions and unit normals.

Half attack probes the builder's blend, independent of the binary
cache. This test can detect frozen geometry, including the former
Rockpile gait. It cannot distinguish whole-body drift from joint
motion or verify alternate forms, source timing, visibility or
the quality of rendered frames.
