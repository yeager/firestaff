# Procedural DM1 Modern Mummy anatomy

`dm1_modern_mummy_mesh_build` generates a bounded, deterministic V2.2 mesh.
It is a standalone art asset. No runtime host or OpenGL path uses it yet.

Coordinates are local world units: Y is up, the ground is Y=0, the face
points toward +Z, and the origin is centered between the feet. The mesh
reaches Y=1.8 and spans approximately X=-0.467 to 0.464 and Z=-0.278 to
0.275. The future actor transform must rotate +Z toward the creature facing
and place local Y=0 on the floor. No scale is baked from a PC34 sprite.

The body uses rounded head and torso surfaces, separate tapered upper and
lower arm and leg segments, hands, feet, and dark eye shapes.
Raised helical ribbons wrap the torso, head, arms and legs as actual geometry.
Vertices provide analytic unit normals, continuous strip UVs, per-vertex
roughness and body/bandage/shadow material IDs. The triangle index stream
has outward winding. The caller chooses colors and textures; the material
IDs alone do not claim finished visual parity.

The focused C11 test verifies deterministic vertices and indices, finite
positions/UVs/roughness, unit normals, index bounds, outward triangle
winding, material coverage and silhouette limits. Current output is 2,624
vertices and 3,552 triangles. The fixed capacities are 4,096 vertices and
16,384 indices, and construction publishes output only on success.

ReDMCSB `DUNVIEW.C:F0115`, lines 5319–5394, owns the original sprite
selection and blit. The procedural mesh is new Modern art and has no
source-authentic animation or screenshot comparison yet.
