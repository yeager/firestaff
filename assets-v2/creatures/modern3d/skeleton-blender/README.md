# Modern DM1 Skeleton

Open [skeleton.blend](skeleton.blend) in Blender 5.0.1 to edit the model.
The Skeleton collection contains eight groups with individual pivots. The
Presentation collection contains the plinth, lights, backdrop and cameras.
The file opens on the full figure. Select a camera in the Outliner and
press Ctrl+Numpad 0 to switch between the full figure, upper body, front and
three-quarter views. Render with F12 to see the procedural bone and metal
surfaces under the warm key and blue-green rim lights.

[skeleton.glb](skeleton.glb) contains the static figure and equipment.
The export has 285 meshes, 318,457 triangles and ten materials. It retains
the group pivots, base colours, roughness, metal and emissive properties.
The Blender procedural grain and bump maps are absent from this export.

## Art direction and equipment

The [project card](../../../../assets/cards/creatures/skeleton.png) guided
the aged skull, hollow sockets and tightly spaced teeth. The cool eye lights
and bronze shield motif are visual choices for this study. The equipment
follows the game's fixed possessions for creature 12.

- ReDMCSB WIP 20210206 `DUNGEON.C` lines 518–520 and 754–756 define
  `G0245_aui_Graphic559_FixedPossessionsCreature12Skeleton` with a
  falchion and a wooden shield. `GROUP.C` lines 550 and 582–584 select
  this list for the Skeleton in `F0186_GROUP_DropCreatureFixedPossessions`.
- Firestaff's [fixed possessions](../../../../src/dm1/dm1_v1_creature_ai_behavior_pc34_compat.c#L592)
  use weapon 9 and armour 30. ReDMCSB `DEFS.H` lines 1405 and 1436
  name the two types.

## Review renders

[Full figure](skeleton-review.png) · [Front](skeleton-front.png) · [Three-quarter](skeleton-three-quarter.png)

These images come from Blender. This is a static modelling study. The pose
and scale have no gameplay authority. Rigging, animation, mesh reduction,
distance variants, in-game placement and runtime verification remain open.
