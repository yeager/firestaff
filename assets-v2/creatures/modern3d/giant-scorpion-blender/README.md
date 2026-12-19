# Modern DM1 Giant Scorpion

[Original](giant-scorpion-three-quarter.png) · [Stalk pose](giant-scorpion-stalk.png) · [Strike pose](giant-scorpion-strike.png) · [Animated Blender scene](giant-scorpion-animated.blend) · [Animated GLB](giant-scorpion-animated.glb)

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

Run `blender -b -t 2 --python build_scorpion.py` to recreate the static model,
then run `blender -b -t 4 --python build_scorpion_animation.py` for the
separate animated `.blend`, `.glb` and pose renders. The animated GLB contains
the creature meshes, materials and keyed joint transforms, without the
render-only plinth or studio objects.

The animation uses the existing articulated pivots to key an alternating
stalking gait, raised tail, sting and return to guard over 49 frames. The GLB
packages all 36 animated pivot channels into one synchronized clip. The
original static Blender scene and GLB remain unchanged. This is a pose and
timing study, not an in-game animation: joint clipping, attack contact,
distance variants, runtime integration and in-game verification remain open.
Dimensions and creature-count rules have not been inferred from the illustration.
