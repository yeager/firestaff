# Modern DM1 Red Dragon

[Three-quarter render](red-dragon-three-quarter.png) · [Blender scene](red-dragon.blend) · [Exchange model](red-dragon.glb)

In Blender 5.0.1, the **Red Dragon | crouching study** collection holds
the figure. Rotate **Skull** to turn the head or **Jaw hinge** to open
the mouth. Each wing has its own shoulder and wrist. The membrane follows
the wrist as one piece. Large pose changes may require adjustments where
the wings meet the shoulders.

The **Studio | render only** collection contains the floor, five lights
and four cameras. **Three-quarter study** is active when the scene opens.
Select **Front**, **Profile** or **Portrait** and press Ctrl+Numpad 0 to
switch cameras. Press F12 to render the procedural scales and lighting.

## Visual references

The [Atari ST image on DMWeb](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/#red-dragon)
guided the low stance, broad forefeet, red hide and curving tail. The
[project card](../../../../assets/cards/creatures/red-dragon.png) guided
the swept horns, glowing eyes, cheek spines and wings. The crouch, half-open
wings and proportions are choices for Modern DM1.

## Rebuild and export

From this directory, run `blender -b -t 2 --python build_dragon.py` in a
fresh background session. The [script](build_dragon.py) builds the meshes
from cross sections and curves, then writes the scene, preview and GLB
alongside the script. It reads no external models, textures or game files.

Blender 5.0.1 reimported the GLB with the same 223 mesh objects and
21 pivots as the source, plus ten creature materials and 170,728 triangles.
Both files have no external dependencies. The GLB retains the hierarchy,
base colours and eye emission. The procedural surface detail and studio
setup stay in the Blender file.

This static study has no armature, animations, distance variants, runtime
binding or in-game verification.
