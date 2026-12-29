# C09 Stone Golem rig

`golem_rig.pipe` contains the editable Bob joint hierarchy, bind-space
pivots, influence radii and idle/walk/attack rotation profiles. Coordinates
use the runtime's Y-up frame with +Z forward. Rotations are in milliradians.
The motions are authored Modern interpretations.

The exporter reads the committed Tripo mesh and the existing Bob pose tables.
The mesh header records the original Tripo GLB SHA-256. The generated rig
records a combined SHA-256 of the mesh and pose tables. The mesh remains
unchanged. The source contains 4,002 vertices and 7,999 triangles. Weights
address source vertices, so UV seams share deformation. The raised club has
a separate child joint on the right hand. The exporter transports the joint
pivots through the existing pose offsets using nearby surface samples.
Those transported pivots are approximations.

```sh
python3 tools/csb_models/export_golem_rig.py --bob /path/to/bob
python3 tools/csb_models/export_golem_rig.py --bob /path/to/bob --check
```

The runtime adapter accepts the complete expanded packet from the C09
builder. It checks the source pose and placement before changing any vertex.
It preserves UVs, skins the source-indexed positions, and rebuilds smooth
normals from the deformed triangles. Unsupported or modified packets remain
unchanged. Animation is deterministic and partial strides blend
into the current idle phase. The viewport selects idle at rest. An
explicit walk with zero weight still returns the bind pose.
The adapter does not generate geometry, recover original animation, or
perform foot locking. Original F31 G609–612 and ReDMCSB DUNVIEW.C
G0219/F0115 identify the source appearances. The existing per-view Bob
adjustments remain the bind poses.

The focused `test_csb_v22_golem_skin.c` exercises both source poses in all
directions, zero motion, opposing gait, club motion, seam continuity and
failure without mutation. It does not establish emulator motion parity.
