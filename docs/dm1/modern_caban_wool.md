# Modern Vexirk wool

The robe uses the [Caban wool scan](https://polyhaven.com/a/caban) from
Poly Haven. Poly Haven releases its assets under [CC0](https://polyhaven.com/license).
The original orange-brown DM1 palette remains the base color. The scan
contributes centered luminance variation, linear roughness and tangent-space
normals from the scan.

The checked-in tile contains 128 × 128 packed normal, luminance and roughness
samples. Both renderers use the same bilinear sampling and fade the
detail with distance. The baker compensates normal amplitude by 1.75 to
offset the 8:1 reduction. The wool sheen remains a separate shading term.
The scan adds material detail to the existing modeled folds. The robe
retains its source-guided silhouette and remains visibly stylized.

To reproduce the tile, download the 1K [diffuse](https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/caban/caban_diff_1k.jpg),
[normal](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/caban/caban_nor_gl_1k.png)
and [roughness](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/caban/caban_rough_1k.png)
files into a directory as `Diffuse.jpg`, `nor_gl.png` and `Rough.png`. With Pillow 12.3.0,
run the following from the repository root.

```sh
python3 tools/bake_dm1_caban_wool.py "$INPUT" include/dm1_modern_caban_tile.inc
```

The baker checks both SHA-256 digests before processing. The original
downloads are not needed at runtime.
