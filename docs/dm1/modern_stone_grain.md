# Modern dungeon stone grain

The dungeon uses the [Rock 01 scan](https://polyhaven.com/a/rock_01) from
Poly Haven under [CC0](https://polyhaven.com/license). The original
palette, masonry joints and source-owned boundaries remain intact.
The scan contributes surface normals, centered pigment variation and
roughness variation at a larger scale than individual mineral grains.

The packed 128 × 128 tile is bilinearly expanded into the existing
stone material maps. The normal map alpha stores the scan roughness.
The renderer applies this detail to procedural stone materials and
fades it between two and six world units. Custom material maps retain
their own finish. CPU and OpenGL use the same tile and coordinate scale.
The scan does not reconstruct missing geometry or replace source joints.
Modern uses smooth cubic interpolation for source-owned stone luminance and
floor relief. The four source taps remain restricted to the same surface
owner, preserving the visible boundaries while giving joints a softer bevel.
The older presentation and ornament sampling retain their existing behavior.

To reproduce the tile, download the 1K [diffuse](https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rock_01/rock_01_diff_1k.jpg),
[normal](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/rock_01/rock_01_nor_gl_1k.png)
and [roughness](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/rock_01/rock_01_rough_1k.png)
files into a directory as `Diffuse.jpg`, `nor_gl.png` and `Rough.png`.
With Pillow 12.3.0, run

```sh
python3 tools/bake_dm1_rock_grain.py "$INPUT" include/dm1_modern_rock_grain.inc
```

The baker checks the source SHA-256 digests. The original files are
unnecessary for normal builds.
