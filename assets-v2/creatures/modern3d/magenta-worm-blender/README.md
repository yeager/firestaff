# Modern DM1 Magenta Worm

[Front](magenta-worm-front.png) · [Three-quarter](magenta-worm-three-quarter.png) · [Profile](magenta-worm-profile.png) · [Blender scene](magenta-worm.blend) · [GLB](magenta-worm.glb)

The worm raises its first segments above the floor, exposing a russet
underside. A dark mouth framed by two hooked jaws gives the player a clear
frontal view. The tapered back and paired hooks are easiest to see in
profile. The lantern and cool rim light match the
[Swamp Slime study](../swamp-slime-blender/README.md).

## References and design choices

[Greatstone's Atari ST 1.2 graphics catalogue](http://greatstone.free.fr/dm/db_data/dm_atari_12_en_stx/graphics.dat/graphics.dat.html)
lists creature 15 in four views. Entries 493–496 use 64 × 59, 112 × 43,
64 × 59 and 64 × 67 pixels for front, side, back and attack. Those frame
sizes informed the choice of a longer profile. They don't establish a
physical scale or collision bounds.

The local Modern concept `creature_worm_hero_01.png` suggested the raised
neck, hooked limbs and warm belly. This study uses magenta plates in place
of that sketch's green shell. The ridges, amber eyes and two concentric rows
of teeth are art choices. No image or game file is embedded in the model.

[DMWeb's Magenta Worm entry](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/#magenta-worm)
lists one to three Worm Rounds per kill. ReDMCSB `GROUP.C` lines 604–605
select the creature 15 table in `DUNGEON.C` lines 543–546. This static
study illustrates one creature. It contains no encounter or drop logic.

## Editing and rebuilding

Move **Trunk** to position the whole model. Rotate **Skull** for small head
adjustments. Each **Sickle jaw** and **Hook** has its own root. To reshape
the neck, edit the centreline in [build_worm.py](build_worm.py). Adjacent
segments share a continuous skin. Large changes to the curvature can fold
the inside of a bend back on itself.

Run this command from the study directory in a fresh background session.

```sh
blender -b --factory-startup -t 2 --python-exit-code 1 --python build_worm.py
```

The script writes both model files and three studio renders. Append
`-- --draft` to produce only smaller `.draft.png` previews. The generator
uses procedural geometry and vertex colours and reads no external media.

Blender 5.0.1 reimported the GLB with the same 55 meshes, 27,612 triangles,
six materials and bounds as the source figure. All meshes are closed. The
GLB retains the pivots, vertex colours and amber emission. The floor,
cameras, lights and procedural bump detail stay in Blender.

Rigging, animation, attack and rear views, distance variants, dungeon
lighting and runtime integration remain open. The PNGs are studio renders.
