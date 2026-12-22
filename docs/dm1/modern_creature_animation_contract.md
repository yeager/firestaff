# Modern DM1 creature animation contract

## Asset audit

The repository has two animated GLB studies. Their source IDs follow the
ReDMCSB creature enum in `dm1_v1_creature_render_pc34_compat.h`.

| Source creature | GLB study | Geometry | Motion data | Runtime implication |
|---|---|---:|---|---|
| Giant Scorpion, type 0 | `assets-v2/creatures/modern3d/giant-scorpion-blender/giant-scorpion-animated.glb` | 14,114 triangles, 118 meshes, six PBR materials | One 2.0-second clip, 36 rotation channels, no skin | Rigid-pivot transform evaluation is feasible. The clip combines stalking, sting, and guard. |
| Animated Armour, type 18 | `assets-v2/creatures/modern3d/animated-armour-blender/animated-armour-rig.glb` | 21,644 triangles, 20 meshes, four PBR materials | One 1.46-second clip, 48 translation/rotation/scale channels, one skin | Requires joint hierarchy and skin matrices. The clip combines guard, walk, and strike. |

Neither GLB has an authored normal texture. Both retain surface normals and
PBR roughness factors. Both clips contain STEP and LINEAR key interpolation;
neither is a set of independently labelled gameplay clips. The scorpion is
the smaller first runtime candidate because its parts use rigid pivots and
its study needs no skinning.

## Missing source signal

`Dm1ModernPrimitive` currently carries source creature type, placement,
previous placement, size, material, and optional sprite. It carries no
source-authored pose, attack state, aspect frame, animation deadline, or game
tick. The original source compatibility layer exposes `attacking` and
`animation_ticks` in `DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34`, and
`DM1_CreatureRenderEntry` has `pose` and `animFrame`, but the live Modern
primitive bridge does not carry a validated per-creature mapping from those
records. The artist's scorpion clip plays stalking and sting over 49 Blender
frames; advancing it by render time would invent attack timing and could
depict an attack while source gameplay is idle. Selecting a fixed frame from
`attacking` alone would also omit the source aspect timing and phase.

No animated creature path is enabled until that mapping is tested. The
existing reviewed sprite or neutral billboard remains the GPU fallback.

A read-only query, `dm1_modern_creature_signal_read`, can now copy the live
active-group Aspect byte and game tick for a named raw C04 group and living
creature slot. It validates the decoded group against its raw Thing owner and
the active group row against creature type and party map. The query exposes
the source attack latch (Aspect bit `0x80`), flip flag (`0x40`), and the packed
horizontal and vertical offsets. ReDMCSB `DEFS.H` defines those bit masks;
Firestaff's `dm1_v1_group_timeline_f0179_f0181_pc34_compat.h` and
`dm1_v1_creature_render_pc34_compat.h` carry the same definitions. This is
an observation API only: the host has not yet mapped a primitive to a
validated aspect query, and the Aspect byte does not give a continuous
scorpion clip phase. Invalid or inactive owners return no signal.

## Next bounded slice

1. Extend the source primitive contract with an explicit valid source type,
   source pose, aspect frame, attack flag, and source game tick/deadline. The
   host must fill them from the same live group records used by the classic
   viewport and reset previous state on camera cuts or object replacement.
2. Record a deterministic original-media scorpion encounter and compare
   source pose and attack transitions with the classic viewport over several
   ticks. Define a reviewed table from those transitions to labelled scorpion
   study frame ranges; leave any unmapped state on the sprite fallback.
3. Bake the scorpion GLB's rigid mesh hierarchy and keyed quaternions into
   bounded data, as done for the static swamp slime. Evaluate current and
   previous source phases for vertex velocity. Test depth, normal, material,
   and velocity outputs plus frame budget in a hidden GL context.

The authored GLB remains a study. Its joints, attack contact, and source
timing need review before gameplay-facing animation is admitted.
