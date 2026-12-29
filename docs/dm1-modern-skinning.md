# DM1 Modern runtime skinning

The shared [skinning API](../include/dm1_modern_skinning.h) supports up to
four weighted rigid joints per vertex. A joint contains an orthonormal
rotation and translation in model space. The pivot helper constructs the
transform from a rotation about a model-space pivot. The blend helper binds
a vertex to a parent and one joint. The skinning function transforms positions
and optional normals, normalizes blended normals, and rejects invalid weights
or joint indices.

The CPU and GL presenters both consume meshes from
`dm1_modern_creature_mesh_build_pose`. The current runtime adapters are

- Skeleton, Trolin and Animated Armour use pelvis and left/right hip controls
  for the existing source-derived stride. Ground-weighted translations preserve
  the Bob pose and the upper-body twist.
- Rockpile uses a root and a weighted body rotation for a restrained idle.
  Low stones remain fixed. The idle fades out on the full attack pose.

The initial hip adapters preserved the previous deformation to floating-point
precision. A comparison of 47,056 vertices across four phases and three
creatures measured a maximum absolute position/normal component difference
of 0.00000239. Skeleton now binds paired leg parts by their Bob source ranges
instead of splitting individual vertices at the centreline. This corrects
condyles and heels that cross that line. The Rockpile idle is an artistic
addition because the native front and attack graphics do not supply a
walking cycle.

These are runtime control bindings. Bob-authored pose displacements and
source-specific procedural adjustments still drive other models and poses.
The project does not yet provide editable skeletal hierarchies, persistent
painted weights or animation clips for every model. Future adapters should
bind actual model regions and pivots, retain source-specific pose ownership,
and validate CPU and GL output before enabling them.

Run `ctest -R '^dm1_modern_skinning$' --output-on-failure` in a configured
build. The focused test covers pivot rotation, blending, invalid inputs,
normal normalization, grounded Rockpile movement and humanoid movement.
