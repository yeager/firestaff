# Optional Modern primitive floor contacts

`primitiveContactShadowStrength` defaults to zero. When enabled, the CPU scene and optional OpenGL readback run the same bounded screen-space floor projection for source-owned creature, item, and projectile primitives. The projected center follows the scene light direction or active point light, and the soft radius follows the primitive width. The pass reads depth, floor material ID, and world normal, then darkens only visible upward floor samples. It leaves gameplay state, primitive placement, depth, normals, velocity, and material IDs untouched.

This is a soft 2.5D blob approximation. It does not trace a mesh silhouette or account for an object casting onto walls. On the GPU backend it runs after HDR readback; rendering without readback has no contact overlay. An enabled render needs the normal attachment in the caller frame. The default disabled path requires no normal readback beyond the renderer's existing contract.

The 448×272 hidden OpenGL fixture finds 3,554 affected floor pixels in each renderer with complete coverage overlap for one item. It also checks the CPU path for all three primitive kinds. A local software GL run measured the shared overlay itself at about 0.11 ms for one primitive; cost scales with primitive count. Full frame timing varies with driver warmup and readback.
