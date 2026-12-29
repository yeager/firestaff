# CSB humanoid rigs

Mummy (C10, F31 G613–616), Animated Armour (C18, G643–646) and Lord Order
(C25, G669) use the existing Bob meshes in `mummy.pipe`,
`animated_armour.pipe` and `lord_order.pipe`. No new geometry is generated for the rig. The
editable anchor expressions, hierarchy and weighting parameters live in
`humanoid_rig.json`. The exporter evaluates the same Bob pose controls used
by `export_meshes.py` and checks every vertex against the committed mesh
table before emitting `src/csb/csb_v22_humanoid_rig.inc`.

The C table references the existing bind vertices and faces. A face corner
indexes the corresponding vertex's four bone IDs and byte weights. Each
weight tuple sums to 255. Pivots are in the same local, Y-up coordinates as
the bind vertices. Runtime mirroring and view rotation must also be applied
to the pivots and face corner order. C10 and C18 each have four independent
bind poses, with the original geometry and material boundaries retained.
Armour weapons and visor pieces are rigid; other plates use rigid component
weights where practical. These are authored deformation weights, not recovered
original-game skeletons or motion capture.

F31E/J G669 is a transparent 3×3 placeholder. C25 uses one inferred
bind pose for all directions and motion states. The sleeve path supplies
the arm pivots. The waist and pleat rings guide the hidden leg joints.
The skirt and trim share leg influences, while the beard, hood, circlet,
face and eyes follow the head. The cuffs follow their respective hands.

## Regenerate and validate

Use a private working directory for intermediate OBJ files.

```sh
python3 tools/csb_models/export_humanoid_rig.py --work-dir /path/to/rig-work
python3 tools/csb_models/export_humanoid_rig.py --work-dir /path/to/rig-work --check
python3 tests/test_csb_humanoid_rig.py
```

Bob must be on PATH or supplied with `--bob /path/to/bob`. The last test
checks the committed tables without Bob. The exporter checks source vertex
identity, hierarchy and weight normalization. It does not establish that
runtime motion looks correct.

## Edit in Blender

Export a temporary interchange file and create an editable scene.

```sh
python3 tools/csb_models/export_humanoid_rig.py --work-dir /path/to/rig-work \
  --authoring-output /path/to/rig-work/rig-data.json --check
blender -b -P tools/csb_models/blender_humanoid_rig.py -- \
  import /path/to/rig-work/rig-data.json /path/to/rig-work/rig.blend
```

Each pose is in its own collection. Edit armature bone heads in Edit Mode
or vertex groups on the matching mesh. Keep mesh topology, vertex positions,
object transforms and the bone hierarchy unchanged. Each vertex must have
one to four nonzero influences. Bone tails, roll, pose-mode transforms and
animation clips are not exported. The runtime defines its own motion.

```sh
blender -b /path/to/rig-work/rig.blend \
  -P tools/csb_models/blender_humanoid_rig.py -- \
  export /path/to/rig-work/rig-data.json /path/to/rig-work/rig-edits.json
python3 tools/csb_models/export_humanoid_rig.py --work-dir /path/to/rig-work \
  --overrides /path/to/rig-work/rig-edits.json
```

Keep the edited JSON with any committed regenerated include to reproduce
those edits. The exporter rejects edits for a different source mesh digest.
Without `--overrides`, it recreates the procedural default weights.
