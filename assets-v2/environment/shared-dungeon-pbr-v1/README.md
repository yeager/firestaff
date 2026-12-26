# Shared dungeon PBR materials

This original, AI-generated art study is intended for shared DM1 and CSB
Modern 3D surfaces. It contains four independent materials.

| Material | Use | UV behavior |
| --- | --- | --- |
| Wall | Hand-cut basalt masonry | Repeat |
| Floor | Worn flagstone | Repeat |
| Ceiling | Small soot-darkened masonry | Repeat |
| Iron door | Riveted, blackened iron panel | One panel per UV square |

## Files

Each material has a 2048 × 2048 base-color map, OpenGL tangent-space normal map,
packed ORM map and 16-bit grayscale height map in `maps/`. The ORM channels are
red ambient occlusion, green roughness and blue metallic. Load base color as sRGB
and the other maps as linear data. Flip the normal map's green channel for a
DirectX convention. Use restrained displacement or parallax at dungeon scale.

The three stone base-color maps have blended opposite borders. The door is a
single panel and is not intended to repeat. Source artwork is preserved in
`sources/` at its generated 1254 × 1254 resolution. The 2048 exports are
resampled, not native 2K artwork.

The normal, height, occlusion and material response maps are estimated from
color and artistic rules. They are editable approximations, not measured
surface scans. The generated albedo may retain some painted shading. Review
lighting, scale and seams in the target renderer before production use.

## Rebuild and verify

The offline generator requires Python, Pillow, NumPy and SciPy. It does not
require an image-generation service.

```sh
python3 tools/generate_shared_dungeon_pbr.py
python3 tools/generate_shared_dungeon_pbr.py --verify
```

`manifest.json` records dimensions, channel conventions and SHA-256 hashes.
See `PROMPTS.md` for the image-generation prompts. This pack contains no
original game media and is not connected to the runtime renderer.

## Blender import

Run the importer with Blender's Python to create the four node materials.
The optional output packs the textures into a portable Blender file.

```sh
blender --background --python tools/import_shared_dungeon_pbr_blender.py -- --output /path/to/dungeon.blend
```

The ORM red channel is exposed for export but is not connected to the
Principled shader. The importer uses a restrained bump layer over the normal
map. Adjust it to suit your scene scale.
