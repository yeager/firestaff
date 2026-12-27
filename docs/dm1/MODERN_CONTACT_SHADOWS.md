# Modern floor contacts

`primitiveContactShadowStrength` defaults to zero. The progressive Modern
DM1 presenter sets it to 0.6. CPU and OpenGL restrict contact shading to
visible upward-facing floor samples. Grounded meshes must also match the
floor plane, so a lower pit floor cannot receive the same contact. These
passes leave gameplay state, geometry, visibility and input unchanged.

For meshes, the renderer projects the lowest posed vertices onto the
floor along the camera ray. A broad shadow covers the stance. Mummies,
skeletons, Trolins and Demons have distinct left and right soles on
opposite sides of the mesh's local X axis throughout the sampled poses.
Each sole gets a smaller soft contact. Where two contacts overlap, the
stronger contribution wins. Other meshes retain one contact. Primitives
without mesh bounds use the broad light-directed projection.

OpenGL stores two ellipses per primitive in a bounded texture. An unused
ellipse has zero radii. The GPU adapter applies contacts to its linear HDR
target before temporal resolve. The CPU path can also apply the same
projection to HDR readback. Both paths approximate floor shading with
ellipses and do not trace the caster silhouette onto adjacent surfaces.

## Two-foot projection checks

The contact test compares independently transformed sole centers over
four meshes, sixteen animation phases, two attack states and four
facings. A separate 448×272 test isolates floor receivers under the
Mummy by adding the caster after rasterization. On RadeonSI the CPU
and GL red-channel samples were 54/54 and 57/57 under the soles, and
89/88 between them at full strength. The floor retained 20%, 23% and
62% of its linear red component at those positions.

A controlled original-media PC34 test used the Chani mirror and open
door at map 1 (6,0,S). The near G613 comparison changed only the
foot region, within x=373–522 and y=559–591 in the 1280×800 output.
The distant G819 frame stayed byte-identical in both renderers.
This tests a selected pose and does not establish live combat coverage.

## Earlier single-item fixture

The 448×272 hidden OpenGL fixture finds 3,554 affected floor pixels in each renderer with complete coverage overlap for one item. It also checks the CPU path for all three primitive kinds. A local software GL run measured the shared overlay itself at about 0.11 ms for one primitive; cost scales with primitive count. Full frame timing varies with driver warmup and readback.
