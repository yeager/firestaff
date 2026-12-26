# Shared dungeon HDR lighting study

`dungeon-panorama.png` is an AI-generated equirectangular dungeon study
with warm torchlight and cool ambient tones. It contains no original game
media. `dungeon-light.pfm` is a 256 × 128 linear RGB lighting image.

The offline conversion decodes sRGB, estimates extra radiance for bright
warm pixels, and blends the longitude boundary. The added radiance is an
artistic estimate. The panorama is not a measured HDR capture.

Rebuild or verify the PFM with Pillow installed.

```sh
python3 tools/generate_shared_dungeon_hdri.py
python3 tools/generate_shared_dungeon_hdri.py --verify
```

The CSB OpenGL preview averages this image into its bounded 64 × 32
lighting map. Other consumers may use the full PFM. Runtime integration
for DM1 remains open.
