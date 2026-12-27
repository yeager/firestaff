# Modern DM1 planar water

The scene supports explicitly authored horizontal water cells through
`planarWater[z][x]`. Set `waterTimeSeconds` to elapsed simulation time
to animate the ripple normals. Ordinary floor cells, pits, stairs and
solid cells retain their existing geometry. The original source-backed
dungeon does not declare horizontal water cells. Its wall-water artwork
remains source-owned.

OpenGL mirrors the scene across the floor plane at Y = -0.5 into a
depth-tested HDR target. The water surface samples this target with
subtle ripple distortion and a dielectric Fresnel response. Unlike the
screen-space reflection pass, the mirrored draw can include geometry
outside the original camera view. The extra pass and its render targets
are allocated only when water is present.

The CPU renderer traces reflected rays against static dungeon walls
and ceilings. It does not reflect posed creatures or items. Source-page
projection cannot be reused for a reflected camera, so this feature is
disabled for source-page-backed scenes. The GPU reflection uses the
scene's geometric materials in the mirrored view.

Focused offscreen tests cover water ownership, animation and the CPU
static reflection. Real hardware performance and authored in-game water
placement remain unverified.
