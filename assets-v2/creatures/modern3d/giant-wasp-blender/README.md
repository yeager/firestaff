# Modern DM1 Giant Wasp

[Front](giant-wasp-front.png) · [Three-quarter](giant-wasp-three-quarter.png) · [Profile](giant-wasp-profile.png) · [Blender scene](giant-wasp.blend) · [GLB](giant-wasp.glb)

The wasp hovers with its abdomen curled under the thorax. From the front,
the antennae and legs frame the mandibles. The side view shows the sting
pointing forward. The dark teal shell, red compound eyes, gold bands and
veined wings are original design choices for Modern DM1.

[DMWeb](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/#giant-wasp)
lists the Giant Wasp in groups of one to four. ReDMCSB `DEFS.H` line 1356
assigns creature 17 to the Giant Wasp in DM1 and Muncher in CSB.
[Greatstone's Atari ST 1.2 catalogue](http://greatstone.free.fr/dm/db_data/dm_atari_12_en_stx/graphics.dat/graphics.dat.html)
lists frames 501–504 for the front, side, back and attack at 48 × 49,
48 × 53, 48 × 49 and 48 × 53 pixels. These near-square frames guided the
folded posture. Scene units and wing clearance are artistic choices.

## Posing and export

Move **Thorax** to reposition the whole figure. Rotate **Petiole and abdomen**
to bring the sting under the head. Each wing carries its veins. The legs
bend at **Femur** and **Tibia**. The mandibles and antennae rotate relative
to **Head**. The three cameras and studio lights stay in the Blender file.

To regenerate the model files and three 1024 × 1024 studio renders, run
this command in the study directory. It overwrites the generated files.
Append `-- --draft` for smaller preview images only.

```sh
blender -b --factory-startup -t 2 --python-exit-code 1 --python build_wasp.py
```

[The generator](build_wasp.py) uses procedural geometry and vertex colours.
It reads no external media. The saved scene reopened in Blender 5.0.1.
Importing the GLB in a blank scene preserved all 30 mesh objects, 22,208
triangles, four materials, object origins, parenting and bounds. Wing
transparency uses glTF alpha blending. The fine bump detail stays in Blender.

This static study has no rig, animation or runtime integration. The PNGs are
studio views. Rear and attack poses, dungeon lighting and in-game coverage
remain open.
