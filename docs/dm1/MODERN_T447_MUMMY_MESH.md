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

`FIRESTAFF_DM1_MODERN_T447_ANATOMY_MESH=1` additionally places the
procedural Y-up Mummy anatomy inside the existing authenticated T447 mesh
gate. The silhouette plane remains behind it and the same screen-space G613
alpha test clips every anatomical fragment. Per-vertex bandage, body, and
shadow roughness and color modulate the source art. This is a fixed front
pose prototype; it does not claim matching anatomy for other views.

An original PC34 T447 hidden-GL host run made one successful GPU call with
zero Mummy mask mismatches and no HUD changes. The anatomy opt-in changed
6,204 displayed RGB pixels against the thin-mesh capture. An injected GPU
callback failure made one call, then used the CPU renderer with zero mask
mismatches and no HUD changes. Captures used private local media and are not
stored in Git.

The GL backend now caches this deterministic anatomy once per backend and
frees it on backend destruction, including context-loss cleanup. The
allocation is bounded by the fixed mesh type (about 192 KiB), and build or
allocation failure rejects GPU rendering. A local 1,000-build benchmark
measured 0.048 ms per build. A repeated original PC34 T447 GPU render on the
same backend preserved the exact source mask; forced GPU failure still used
the CPU fallback with zero mask mismatches.
