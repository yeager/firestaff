# Modern DM1 external tools

These tools are evaluated for Modern asset preparation and rendering.
Original mode and gameplay do not depend on them.

## meshoptimizer

[meshoptimizer](https://github.com/zeux/meshoptimizer/tree/67a14bf4845963b35b67f857234ab3baf62260d9)
is MIT licensed. The pinned JavaScript package in `tools/dm1-tripo-lod`
decodes compressed Tripo meshes and simplifies them with attribute-aware
error. The preparation step also optimizes triangle order and remaps every
vertex attribute together. Tests check UV alignment and PBR preservation.

The current GL renderer expands triangles before drawing. The offline
ordering does not establish a runtime vertex-cache speedup. An indexed
draw path would need separate profiling.

## Infinigen

[Infinigen](https://github.com/princeton-vl/infinigen/tree/3a33ea7191a9cece395eb572ee6136643b3c2a80)
is BSD-3-Clause and provides procedural Blender scenes. It could generate
offline natural materials or geometry for source-authenticated locations.
Its current Python package requires Python 3.11 and Blender Python 4.2.
The installed system tools are newer, and Infinigen is not installed.
No Infinigen assets have been integrated or verified. Use an isolated
environment and review source fidelity before importing any output.

## LYGIA

[LYGIA](https://github.com/patriciogonzalezvivo/lygia/tree/5a0a52309830c71c67782699d0e92d73f28f42ef)
provides reusable shader functions. Its
[Prosperity Public License](https://github.com/patriciogonzalezvivo/lygia/blob/5a0a52309830c71c67782699d0e92d73f28f42ef/LICENSE.md)
limits free use to noncommercial purposes and a 30-day commercial trial.
No LYGIA source is vendored. Modern retains its independently implemented
shaders pending an appropriate license for any direct reuse.

## Codex skills

The [OpenAI skills catalog](https://github.com/openai/skills/tree/49f948faa9258a0c61caceaf225e179651397431)
marks itself deprecated and points to the current
[plugins repository](https://github.com/openai/plugins). The
[Game Studio asset pipeline guide](https://github.com/openai/plugins/tree/main/plugins/game-studio/skills/web-3d-asset-pipeline)
informs pivot, material, LOD and runtime validation. Its browser-specific
export recommendations do not change Firestaff's native asset format.
Skills are authoring aids and add no catalog dependency to the game.
