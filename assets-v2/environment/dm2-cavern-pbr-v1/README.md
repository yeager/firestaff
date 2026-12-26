# DM2 V2.2 cavern material study

This separate, original generated art study uses warm ochre rock and cool
blue-gray metal to evoke the DM2 dungeon palette with finer surface detail.
It contains no original game pixels or media. It is not connected to the live
renderer and does not establish visual parity.

The three source images are 1254 × 1254 RGB PNGs. `wall` and `floor` are
intended to repeat; `bluegray-metal` is a single-panel source. The offline
generator exports 2048 × 2048 base-color, OpenGL normal, packed ORM, and
16-bit height maps to `.codex-scratch/generated-3d-materials/dm2-cavern-pbr-v1/`.
That directory is ignored by Git. The 2K maps are resampled exports, not
native 2K source artwork.

The normal, height, ambient-occlusion, roughness and metallic maps are
estimated from color and artistic rules. They are editable approximations,
not measured physical surfaces. Review seams, scale, lighting and material
response in a rendered scene before using them in gameplay.
The local generator blends and exactly matches opposite borders on the
repeating wall and floor exports, including their normal and ORM maps.

```sh
python3 tools/generate_dm2_cavern_pbr.py
python3 tools/generate_dm2_cavern_pbr.py --verify
```

The generator requires Pillow, NumPy and SciPy. It reuses the established
shared-dungeon map derivation algorithm without changing that DM1/CSB pack.
Load base color as sRGB and normal/ORM/height as linear data. ORM channels
are red ambient occlusion, green roughness, blue metallic. The pack may only
be admitted through an explicit DM2 V2.2 experimental renderer path with
per-face fallback to authenticated GDAT material. V1 is unaffected.
