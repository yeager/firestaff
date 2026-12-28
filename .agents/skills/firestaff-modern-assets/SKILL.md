---
name: firestaff-modern-assets
description: Prepare and verify Firestaff Modern 3D assets, PBR maps, canopy lighting and offline mesh optimization while preserving source identity.
---

# Modern assets

Read AGENTS.md and inspect git status before editing. Work on the assigned game
only. Check for an existing matching model before authoring a new one. Keep
original media local and unchanged. Preserve source silhouette, palette and
animation identity.

Use the existing Tripo and Bob workflow for authored creatures and objects.
Check the Tripo price before each paid operation and stay within the project
credit limit. Keep editable sources and verify exported geometry.

Review mesh ordering for indexed assets. Disable it for index-sensitive
imports when needed. Preserve
all vertex streams and compare oriented triangles after remapping. The current
draw-array renderer does not establish a cache-order speedup by itself.

For canopy lighting, bake realized Blender meshes with
`tools/bake_modern_canopy_blender.py`. Infinigen geometry must first be realized
and reviewed for the intended scene. The generated grid is opt-in and needs
explicit scene ownership. Do not treat synthetic test geometry as game evidence.

Check upstream shader licenses before using external LYGIA code. Use the
local GLSL expander only with an authorized source tree. Run focused asset,
renderer and relevant original-media tests before claiming integration.

The [OpenAI Game Studio asset skill](https://github.com/openai/plugins/tree/main/plugins/game-studio/skills/web-3d-asset-pipeline)
informs the GLB checks for pivots, transforms, material reuse and LODs.
Apply those checks to the native SDL/OpenGL pipeline. Its browser-specific
runtime recommendations do not change Firestaff's engine.
