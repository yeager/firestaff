# Modern cellar image lighting

Modern uses a compact radiance panorama derived from
[Drachenfels Cellar](https://polyhaven.com/a/drachenfels_cellar) by Andreas
Mischok, available under [CC0](https://polyhaven.com/license). The capture
provides an indoor distribution of light and warm stone reflections. The
original game palette and direct lights remain responsible for dungeon
appearance. The older presentation retains its synthetic atrium.

The 1024 × 512 source is area-reduced to 128 × 64 in linear light.
Exposure is normalized using spherical solid-angle weights and very bright
samples are capped at 16 before RGBE quantization. CPU and OpenGL share the
decoded panorama and its existing diffuse and specular prefilters. The
original HDR file is not needed to build or run the game.

To reproduce the table, download the
[1K Radiance source](https://dl.polyhaven.org/file/ph-assets/HDRIs/hdr/1k/drachenfels_cellar_1k.hdr)
and run

```sh
python3 tools/bake_dm1_cellar_hdri.py "$SOURCE" include/dm1_modern_cellar_rgbe.inc --verify
```

Omit `--verify` to regenerate the table. The baker checks the source
SHA-256 before decoding it. Explicit preview bundles can still override the
built-in environment.
