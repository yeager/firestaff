# Modern mode assets

The packages include the 3D files that Modern mode loads. None of them holds
original game data, and none was made from it. You need your own copy of the
games to play.

| Files | Origin |
| --- | --- |
| `creatures/skins` | Creature models generated with [Tripo](https://www.tripo3d.ai) from written descriptions, then rigged, animated and edited for Firestaff |
| `items/pictures` | Pictures of carried items, rendered from models generated with Tripo and from shapes made by `tools/render_dm1_item_pictures.py` and `tools/render_dm2_item_pictures.py` |
| `items/skins` | Surfaces of floor items, baked from models generated with [Tripo](https://www.tripo3d.ai) |
| `csb/shared-dungeon-pbr-v1` | Floor and iron surfaces derived from AI-generated images |
| `csb/shared-dungeon-hdri-v1` | Light map derived from an AI-generated panorama |

The Firestaff project distributes these four sets under the same MIT license as
its code, see `Firestaff-LICENSE.txt`. No other attribution is needed.

The files are decoded with [stb_image](https://github.com/nothings/stb) by
Sean Barrett and contributors, used under its public domain dedication.

## Real-ESRGAN

`upscale/realesr-general-x4v3.weights` holds the network
`realesr-general-x4v3` from
[Real-ESRGAN](https://github.com/xinntao/Real-ESRGAN), copyright (c) 2021
Xintao Wang, converted to 16-bit numbers. The BSD 3-Clause license in
`Real-ESRGAN-LICENSE.txt` applies. The V2.1 view of DM1 and CSB uses it when the scaling
filter is set to `REAL-ESRGAN`.
