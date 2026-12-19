# Modern DM1 Pain Rat

[Front](pain-rat-front.png) · [Three-quarter](pain-rat-three-quarter.png) · [Profile](pain-rat-profile.png) · [Blender scene](pain-rat.blend) · [GLB](pain-rat.glb)

The rat crouches with its forepaws spread and its weight over the hind legs.
The chipped ear, copper guard hairs, exposed incisors and curled tail are
original design choices. Astra 6.3 authored the procedural geometry and
vertex colours in [build_rat.py](build_rat.py). The script uses no game media.

ReDMCSB `DEFS.H:1343` identifies DM1 creature 4 as the Pain Rat.
[DMWeb](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/#pain-rat)
lists groups of one or two on level 8.
[Greatstone's Atari ST 1.2 catalogue](http://greatstone.free.fr/dm/db_data/dm_atari_12_en_stx/graphics.dat/graphics.dat.html)
lists frames 458 through 461 at 64 × 64 pixels for the front, back and
attack, and 112 × 64 for the side. These proportions guided the crouch.

## Posing and export

Move **Spine** to place the figure. **Skull** carries the ears, eyes and
whiskers. **Jaw** moves the lower incisors. The four limbs have separate
upper, lower and paw pivots. The tail moves as one piece.

Run this in the study directory to regenerate the scene, model and three
960 × 960 studio renders. Append `-- --draft` for preview renders only.

```sh
TMPDIR=/dev/shm blender -b --factory-startup -t 2 --python-exit-code 1 --python build_rat.py
```

Blender 5.0.1 reopened the scene and imported the standalone GLB into a
blank scene. Both models have 29 mesh objects, 46,592 triangles and four
materials. Parent links and world bounds match, with all four paws on the
ground plane. The studio, cameras and fine surface bump stay in Blender.
This is a static study. Rigging, animation and runtime integration remain open.
