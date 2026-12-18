# Modern DM1 Stone Golem

Open [stone-golem.blend](stone-golem.blend) in Blender 5.0.1. The
**Stone Golem** collection contains the figure and its club. Sixteen
pivots group the stone plates around the head, spine and limbs. Rotate
**Stone Club | weapon 24** to adjust the weapon at the grip. The fingers
are separate pieces and may need repositioning after a large change.

The **Presentation** collection holds the dais, lights, backdrop and
four cameras. The scene opens on **Full figure**. To use another camera,
select **Front**, **Three quarter** or **Head** in the Outliner and
press Ctrl+Numpad 0. Render with F12 for the procedural mineral grain,
fractures and reflected amber light.

[Full figure](stone-golem-review.png) · [Three-quarter view](stone-golem-three-quarter.png) · [Head](stone-golem-head.png)

## Visual references

The [project card](../../../../assets/cards/creatures/stone-golem.png)
guided the angular brows, crown, glowing eyes and overlapping shoulder
plates. The broad stance and raised club are choices for this study.

DMWeb's [creature table](http://dmweb.free.fr/community/documentation/dungeon-master-and-chaos-strikes-back/creature-details/)
lists the Stone Golem at view index 9 with size 2, one creature per
tile. ReDMCSB WIP 20210206 defines the Stone Club as weapon 24 in
`DEFS.H` line 1408. `DUNGEON.C` lines 521–522 and 757–758 list it as
the golem's fixed possession. `F0186_GROUP_DropCreatureFixedPossessions`
selects that list in `GROUP.C` lines 585–586. Firestaff records the
[same drop](../../../../src/dm1/dm1_v1_creature_ai_behavior_pc34_compat.c#L598).
These records specify the item dropped. They do not determine the pose.

## Exchange model

[stone-golem.glb](stone-golem.glb) contains the figure and club with
seven materials. The export applies the bevels and merges vertices
within 0.00026 Blender units on each mesh to remove tiny slivers.
Blender reimport yielded 164 meshes, 84,368 triangles and 16 pivots.
The GLB retains the base colours and eye emission. The Blender shader
graphs for surface detail and the studio setup stay in the source file.

This static study has no armature, animations, distance variants or
runtime bindings. The images are Blender renders. In-game scale,
lighting, attack timing and placement still need separate verification.
