# Modern DM1 Animated Armour

[Front](animated-armour-front.png) · [Three-quarter](animated-armour-three-quarter.png) · [Helmet](animated-armour-helmet.png) · [Blender scene](animated-armour.blend) · [GLB](animated-armour.glb)

One sword guards the shoulder while the other points down and forward.
The ridged steel, brass trim, glowing visor and lozenge on the breastplate
are original design choices for Modern DM1.

[DMWeb](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/#animated-armour)
and ReDMCSB `DUNGEON.C` lines 525–531 list an armet, torso, leg and foot
plates and two swords. `GROUP.C` lines 591–594 select those possessions for
creature 18 and mark them cursed. [Greatstone’s Atari ST 1.2 catalogue](http://greatstone.free.fr/dm/db_data/dm_atari_12_en_stx/graphics.dat/graphics.dat.html)
lists four 64 × 89 frames at entries 505–508. Their portrait proportions
informed the pose. The studio renders show one static stance.

## Editing the model

Move **Cuirass** to place the figure. Rotate **Armet** to turn the head.
Each **Pauldron** carries its **Vambrace**, **Gauntlet** and **Sword**.
The legs pivot at **Cuisse**, **Greave** and **Sabatons**. The parts overlap
at the joints, so check the plates for clipping when changing the pose.

Run this in the study directory to overwrite the generated files. Append
`-- --draft` to produce smaller previews only.

```sh
blender -b --factory-startup -t 2 --python-exit-code 1 --python build_armour.py
```

[The generator](build_armour.py) builds geometry and colours without
external media. Blender 5.0.1 reopened the scene and imported the GLB with
the same 20 mesh objects, 21,644 triangles, four materials, pivots, bounds
and hierarchy. The GLB includes emissive details. The procedural metal
texture, floor, lights and cameras stay in Blender.

Rigging, animation, attack poses and runtime integration remain open.

## Astra 6.3 pose and animation study

![Guard, walk and strike poses](animated-armour-rig-poses.png)

The separate `animated-armour-rig.blend` and `.glb` add a hierarchical pose
rig and keyed guard, walk and strike poses. The articulated plates are rigidly
weighted to shoulder, elbow, hand, hip, knee and ankle joints; the scene has
keys at frames 1, 12, 24 and 36. Run
`blender -b --factory-startup -t 4 --python-exit-code 1 --python build_armour.py -- --draft --rig-study`
to rebuild the compact study. Remove `--draft` for full size renders.

This establishes a poseable asset and a first timing/shape pass. Joint clipping,
continuous foot contact, attack follow-through, game-scale retopology and
runtime animation playback still need work. The armored parts are rigidly
weighted rather than deforming, by design; animation should rotate plates at
their real joints.
