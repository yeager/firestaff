# Modern DM1 Giant Scorpion

[Three-quarter render](giant-scorpion-three-quarter.png)

Open [giant-scorpion.blend](giant-scorpion.blend) in Blender 5.0.1. The
**Giant Scorpion | articulated study** collection holds the creature parts;
the **Studio | render only** collection holds the camera, lights and plinth.
The named leg, claw and tail sections can be repositioned from their pivots.
The saved scene has 118 mesh objects, 38 pivots, six materials and 99,116
triangles after subdivision, with three cameras and five lights. It has no
external file references.

The model was built in Blender by GPT-6.3 Astra using the local card at
[`assets/cards/creatures/giant-scorpion.png`](../../../../assets/cards/creatures/giant-scorpion.png)
and the creature imagery in [DMWeb's solution reference](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/).
Its low stance, broad claws, arched segmented tail, stinger and amber eyes are
visual choices based on those references. This is a new Modern interpretation,
not an extracted or reconstructed original-game model. No game archive data was
used to build or render it.

Run `blender -b -t 2 --python build_scorpion.py` to recreate the `.blend`,
`.glb` and preview in this folder. The GLB contains the creature meshes and
materials, without the render-only plinth or studio objects.

This is a static concept study: it has no rig, animation, distance variants,
runtime integration or in-game verification. Dimensions and creature-count
rules have not been inferred from the illustration.
