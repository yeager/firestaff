# Modern DM1 creature rendering

V2.2 uses the procedural mesh for each source-visible creature by default.
PC34 F0115 receipts determine the visible group members and their projected
placement. F0147 supplies each member's facing. The active group's per-member
aspect attack latch selects the strike pose. No game state is changed.

The CPU and OpenGL paths share the same directional transform and quantized
pose cache. OpenGL submits indexed triangles expanded into its vertex stream
and reserves space for the actual index count. The CPU rasterizer interpolates
depth, normals and material properties. Source draw order masks later floor
objects, projectiles and creature cutouts without clipping the mesh to the
creature's original silhouette. World geometry supplies depth occlusion.

A complete F0128 schedule can prove a corridor sensor outside the D3 L2/R2
range has no visible floor ornament. A visible sensor with a positive ornament
ordinal remains guarded until its artwork is supported. A closed door can
still require the CPU Modern presenter. Other unsupported source states can
fall back to Classic.

The meshes are procedural interpretations of the original creature families.
They do not reproduce the original sprites exactly. The motion vectors cover
camera and actor translation; articulated pose motion is not yet included.

For original-media coverage, run the GL-enabled
`test_m11_dm1_pc34_projectile_impact_real` with
`FIRESTAFF_DM1_PC34_ARCHIVE` set to the authorized PC34 archive,
`FIRESTAFF_DM1_MONSTER_MESH_PROBE=1` and `SDL_VIDEODRIVER=offscreen`.
The probe compares a two-member CPU/GPU scene and checks a five-member scene
with a source-invisible corridor sensor. GPU availability for the second
scene remains subject to the door guard.
