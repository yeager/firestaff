# Modern DM1 creature studies

These are separately authored 3D concept assets for the approved Modern DM1
presentation. They do not replace authenticated Original-mode art or change
creature rules, timing, item drops or campaign state.

The [27 editable runtime-mesh exports](generated-rigs/README.md) include
armatures, skin weights, corrective shape keys and three preview actions.
Their verification report covers each creature and action.

| Creature | Editable scene | Exchange model | Review images | Evidence basis |
|---|---|---|---|---|
| Pain Rat | [pain-rat.blend](pain-rat-blender/pain-rat.blend) | [pain-rat.glb](pain-rat-blender/pain-rat.glb) | [front](pain-rat-blender/pain-rat-front.png), [three-quarter](pain-rat-blender/pain-rat-three-quarter.png), [profile](pain-rat-blender/pain-rat-profile.png) | [Greatstone frame sizes, DMWeb creature entry and ReDMCSB type 4](pain-rat-blender/README.md) |
| Skeleton | [skeleton.blend](skeleton-blender/skeleton.blend) | [skeleton.glb](skeleton-blender/skeleton.glb) | [front](skeleton-blender/skeleton-front.png), [three-quarter](skeleton-blender/skeleton-three-quarter.png) | DM1 skeleton card; fixed falchion and wooden shield checked against ReDMCSB `DUNGEON.C` / `GROUP.C` |
| Stone Golem | [stone-golem.blend](stone-golem-blender/stone-golem.blend) | [stone-golem.glb](stone-golem-blender/stone-golem.glb) | [full figure](stone-golem-blender/stone-golem-review.png), [three-quarter](stone-golem-blender/stone-golem-three-quarter.png), [head](stone-golem-blender/stone-golem-head.png) | DM1 stone-golem card; DMWeb view index/size and fixed Stone Club checked against ReDMCSB `DUNGEON.C` / `GROUP.C` |
| Mummy | [mummy.blend](mummy-blender/mummy.blend) | [mummy.glb](mummy-blender/mummy.glb) | [full figure](mummy-blender/mummy-review.png), [three-quarter](mummy-blender/mummy-three-quarter.png), [portrait](mummy-blender/mummy-head.png) | DMWeb Atari ST view and creature table; ReDMCSB confirms creature type 10 has no fixed possessions |
| Giant Scorpion | [giant-scorpion.blend](giant-scorpion-blender/giant-scorpion.blend) | [giant-scorpion.glb](giant-scorpion-blender/giant-scorpion.glb) | [three-quarter](giant-scorpion-blender/giant-scorpion-three-quarter.png) | DM1 giant-scorpion card and DMWeb creature imagery; conceptual proportions only |
| Red Dragon | [red-dragon.blend](red-dragon-blender/red-dragon.blend) | [red-dragon.glb](red-dragon-blender/red-dragon.glb) | [three-quarter](red-dragon-blender/red-dragon-three-quarter.png) | [DMWeb Atari ST stance and DM1 card details](red-dragon-blender/README.md#visual-references) |
| Magenta Worm | [magenta-worm.blend](magenta-worm-blender/magenta-worm.blend) | [magenta-worm.glb](magenta-worm-blender/magenta-worm.glb) | [front](magenta-worm-blender/magenta-worm-front.png), [three-quarter](magenta-worm-blender/magenta-worm-three-quarter.png), [profile](magenta-worm-blender/magenta-worm-profile.png) | [Greatstone four-view frame dimensions, DMWeb creature entry and ReDMCSB creature table](magenta-worm-blender/README.md) |
| Swamp Slime | [swamp-slime.blend](swamp-slime-blender/swamp-slime.blend) | [swamp-slime.glb](swamp-slime-blender/swamp-slime.glb) | [front](swamp-slime-blender/swamp-slime-front.png), [three-quarter](swamp-slime-blender/swamp-slime-three-quarter.png) | [DMWeb Atari ST view and ReDMCSB projectile data](swamp-slime-blender/README.md) |
| Giant Wasp | [giant-wasp.blend](giant-wasp-blender/giant-wasp.blend) | [giant-wasp.glb](giant-wasp-blender/giant-wasp.glb) | [front](giant-wasp-blender/giant-wasp-front.png), [three-quarter](giant-wasp-blender/giant-wasp-three-quarter.png), [profile](giant-wasp-blender/giant-wasp-profile.png) | [Greatstone frame sizes, DMWeb creature entry and ReDMCSB type 17](giant-wasp-blender/README.md) |
| Animated Armour | [animated-armour.blend](animated-armour-blender/animated-armour.blend) | [animated-armour.glb](animated-armour-blender/animated-armour.glb) | [front](animated-armour-blender/animated-armour-front.png), [three-quarter](animated-armour-blender/animated-armour-three-quarter.png), [helmet](animated-armour-blender/animated-armour-helmet.png) | [Greatstone frame sizes and equipment in DMWeb and ReDMCSB](animated-armour-blender/README.md) |

Most models are static art studies. Separate animated GLB pose studies exist
for Giant Scorpion and Animated Armour; their clip timing is not mapped to
source gameplay. The static Swamp Slime GLB has a bounded optional GPU mesh
path. Source-matched animation, distance variants, broader runtime mesh
coverage and original-media gameplay verification remain open. See the
[runtime animation contract](../../../docs/dm1/modern_creature_animation_contract.md).
The preview images are Blender renders, not Firestaff runtime captures.
