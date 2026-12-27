# Modern asset tools

## Meshoptimizer

The DM1 offline GLB preparer uses the pinned meshoptimizer package. The default
pass reorders the indexed mesh and all vertex streams. Use `--no-gpu-order`
to disable it. The report includes simulated 16-entry LRU misses before and
after ordering. This preserves the published preparer default. The current native draw-array path
does not demonstrate a runtime benefit from this optimization.

See [the preparer workflow](../dm1/tripo-creature-import.md) and
[meshoptimizer](https://github.com/zeux/meshoptimizer).

## Infinigen and canopy lighting

[Infinigen](https://github.com/princeton-vl/infinigen) can provide procedural
Blender foliage for a reviewed Modern scene. It is an optional authoring
dependency and is not required by the game. Realize the intended canopy
instances as named mesh objects before baking. Preserve the game's coordinate
scale and silhouette. The bake maps Blender X/Y to engine X/Z and Blender Z to
height.

Run the following on an authored Blender scene, substituting the object name
and coordinates. The output must be a new file.

```sh
blender --background scene.blend --threads 1 --python-exit-code 1 \
  --python tools/bake_modern_canopy_blender.py -- \
  --object Canopy --origin-x 0 --origin-z 0 --cell-size 1 --height 3 \
  --output canopy.h
```

Include the generated header after `dm1_modern_scene.h` and assign
`scene.canopy = modern_canopy` in the appropriate reviewed scene owner.
The grid stores the fraction of unblocked vertical rays in each cell.
Sunlight is projected through that plane along the scene light direction.
The grid is disabled by default and opaque outside its bounds.

The Blender regression uses synthetic geometry to verify coverage and
transforms. Infinigen itself was not installed or exercised in that test.
Run the test with

```sh
blender --background --factory-startup --threads 1 --python-exit-code 1 \
  --python tests/test_modern_canopy_blender.py
```

## Shaders and agent guidance

See [LYGIA shader workflow](LYGIA_SHADER_WORKFLOW.md) for the optional GLSL
expander and licensing constraints. The project-local
`firestaff-modern-assets` skill records the review workflow. It adapts the
GLB checks from the [OpenAI Game Studio asset skill](https://github.com/openai/plugins/tree/main/plugins/game-studio/skills/web-3d-asset-pipeline)
to the native renderer. The old [OpenAI skills catalog](https://github.com/openai/skills)
points to the [OpenAI Plugins repository](https://github.com/openai/plugins).
Game Studio's browser runtime and playtest tools are outside this pipeline.
