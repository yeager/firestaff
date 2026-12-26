# T447 Mummy silhouette mesh prototype

`FIRESTAFF_DM1_MODERN_T447_MUMMY_MESH=1` enables a bounded GPU Mummy
prototype only for the authenticated original PC34 T447 draw: map 1 party
`(6,0,S)`, Thing `0x10a9`, G613, and source rectangle `(80,62,64,82)`.
It uses the original F0115 RGBA cutout and the reviewed CSB V2.2 thin
silhouette extrusion. The fixed south-facing mesh has shallow side depth;
its PBR material still uses normal and roughness maps. A screen-space G613
alpha lookup clips the projected sides to the exact source front mask.
The CPU renderer retains its source cutout and handles GPU rejection.

The original PC34 T447 composite fixture retained all 7,520 doubled
Mummy pixels with zero object-mask mismatches, including door frame,
button, and Scroll. In a diagnostic quarter turn, 584 visible mesh pixels
changed depth and 540 changed normals against the billboard. This turn
tests geometry only; its source front art is authenticated at T447.

A normal host capture with a hidden GL backend made one successful mesh
render call, kept the source Mummy material mask exact, and left HUD pixels
unchanged. A forced GPU failure made one call, then completed the same pose
through the CPU path with the exact source mask and unchanged HUD. The
prototype remains opt-in because it covers one front pose and does not
provide authored Mummy anatomy or multi-angle source parity. Software GL
fixture timings are not a full gameplay frame budget.
