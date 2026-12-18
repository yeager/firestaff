# Modern DM1 Mummy

[Full figure](mummy-review.png) · [Three-quarter view](mummy-three-quarter.png) · [Portrait](mummy-head.png)

Open [mummy.blend](mummy.blend) in Blender 5.0.1. The **Mummy**
collection contains the figure. Select a limb pivot in the Outliner to
adjust the pose. Search for `| wrap` to find the 135 separate bands.
Each band has an editable thickness modifier. The loose strips and their
frayed ends are separate meshes. Check their placement when moving a limb.

The **Presentation** collection holds the dais, lights, backdrop and
four cameras. The scene opens on **Full figure**. Select **Front**,
**Three quarter** or **Portrait** and press Ctrl+Numpad 0 to switch.
F12 renders the selected view with the procedural linen and skin shaders.

## Design references

The [DMWeb Atari ST view](http://dmweb.free.fr/games/dungeon-master/solutions/creatures/#mummy)
informed the staggered feet, bent arms and open hands. The warm eyes,
exposed face and diagonal folds follow the [project card](../../../../assets/cards/creatures/mummy.png).
The stance, cloth tears, colours and facial anatomy are artistic choices.
The model uses original geometry and materials.

The [DMWeb creature table](http://dmweb.free.fr/community/documentation/dungeon-master-and-chaos-strikes-back/creature-details/)
lists view index 10 and size 0, allowing up to four Mummies per tile.
ReDMCSB WIP 20210206 defines `C10_CREATURE_MUMMY` in `DEFS.H` line 1349.
The switch in `F0186_GROUP_DropCreatureFixedPossessions` in `GROUP.C`
lines 579–609 has no entry for this type. Firestaff's
[fixed possession table](../../../../src/dm1/dm1_v1_creature_ai_behavior_pc34_compat.c#L659)
also returns no list for the Mummy. The figure carries no equipment.

## Exchange model

[mummy.glb](mummy.glb) contains the figure with applied band thickness.
Reimport in Blender yielded 318 meshes, 188,282 triangles, 16 pivots
and 12 materials. All 334 object transforms matched the source scene
within 0.00001 per matrix element. The GLB preserves the base colours,
roughness and eye emission. Procedural stains and surface relief remain
in the Blender file. To re-export, work on a copy, disconnect the
Principled BSDF base colour and normal inputs, assign each material's
viewport colour as its base colour, and export only the Mummy collection.

These are studio renders of a static model. Rigging, animation, mesh
reduction, distance views and gameplay integration remain open. The
in-game scale, pose, timing and appearance still need verification.
