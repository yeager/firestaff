# DM1 Modern creature references and runtime meshes

The PC 3.4 archive supplies 86 usable creature images for 27 identities.
Sixteen creatures have a front, one profile, a rear and an attack.
The attack is a pose, usually facing the viewer. F0115 reflects the
single profile for the opposite side. These frames cannot establish
four independent camera angles. Additional angles and hidden anatomy
need interpretation.

The [PC34 media test](../../tests/test_m11_dm1_modern_progressive_real.c)
checks the pose flags and loads G584–G670 directly through the native
loader. The 86 selected records contain more than one palette index.
G593 is a uniform 48×48 slot. The Giggler reuses G590 on attack.
The Ruster also has no separate strike. Seven creatures have only a
front and attack. Lord Order and the Grey Lord have only a front.
A dash below means there is no separate source record.

The IDs follow ReDMCSB DUNVIEW.C G0219, F0115:5314–5368 and DEFS.H
M618 as implemented in the [PC34 pose selector](../../src/dm1/dm1_v1_creature_render_pc34_compat.c).
Dimensions are the decoded native sizes in pixels before distance scaling.
Triangle counts come from the [runtime mesh builder](../../src/engine/dm1_modern_creature_mesh.c)
at phase zero with the full resting model. They exclude separate effects
and distance-specific omissions.

| ID | Creature | Front | Profile | Rear | Attack | Runtime source | Triangles |
| ---: | --- | --- | --- | --- | --- | --- | ---: |
| 00 | Giant Scorpion | G584 112×84 | G585 112×84 | G586 112×84 | G587 112×84 | [Bob](../../assets-v2/creatures/modern3d/bob/00-giant-scorpion.pipe) | 5,444 |
| 01 | Swamp Slime | G588 64×66 | — | — | G589 64×69 | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/01-swamp-slime.pipe) | 5,446 |
| 02 | Giggler | G590 48×48 | G591 48×48 | G592 48×48 | — | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/02-giggler.pipe) | 5,346 |
| 03 | Wizard Eye | G594 64×61 | — | — | G595 64×61 | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/03-wizard-eye.pipe) | 5,440 |
| 04 | Pain Rat | G596 64×64 | G597 112×64 | G598 64×64 | G599 64×64 | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/04-pain-rat.pipe) | 5,454 |
| 05 | Ruster | G600 48×49 | G601 80×49 | G602 48×49 | — | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/05-ruster.pipe) | 6,972 |
| 06 | Screamer | G603 64×60 | — | — | G604 64×60 | [Bob + samples](../../assets-v2/creatures/modern3d/bob/06-screamer.pipe) | 5,414 |
| 07 | Rockpile | G605 64×43 | — | — | G606 64×64 | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/07-rockpile.pipe) | 5,200 |
| 08 | Ghost | G607 64×83 | — | — | G608 64×93 | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/08-ghost.pipe) | 2,926 |
| 09 | Stone Golem | G609 64×101 | G610 64×101 | G611 64×101 | G612 64×101 | [Bob + samples](../../assets-v2/creatures/modern3d/bob/09-stone-golem.pipe) | 6,746 |
| 10 | Mummy | G613 64×82 | G614 64×82 | G615 64×82 | G616 64×83 | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/10-mummy.pipe) | 5,460 |
| 11 | Black Flame | G617 64×80 | — | — | G618 64×99 | [Tripo + Bob](../../assets-v2/creatures/modern3d/bob/details/11-black-flame.pipe) | 5,456 |
| 12 | Skeleton | G619 64×80 | G620 64×80 | G621 64×80 | G622 64×76 | [Bob](../../assets-v2/creatures/modern3d/bob/12-skeleton.pipe) | 7,476 |
| 13 | Couatl | G623 64×96 | G624 112×93 | G625 64×96 | G626 64×90 | [Bob](../../assets-v2/creatures/modern3d/bob/13-couatl.pipe) | 6,292 |
| 14 | Vexirk | G627 64×49 | G628 32×49 | G629 64×49 | G630 64×56 | [Bob](../../assets-v2/creatures/modern3d/bob/14-vexirk.pipe) | 7,998 |
| 15 | Magenta Worm | G631 64×59 | G632 112×43 | G633 64×59 | G634 64×67 | [Bob](../../assets-v2/creatures/modern3d/bob/15-magenta-worm.pipe) | 5,432 |
| 16 | Trolin | G635 64×83 | G636 64×74 | G637 64×83 | G638 64×74 | [Bob](../../assets-v2/creatures/modern3d/bob/16-trolin.pipe) | 7,458 |
| 17 | Giant Wasp | G639 48×49 | G640 48×53 | G641 48×49 | G642 48×53 | [Bob](../../assets-v2/creatures/modern3d/bob/17-giant-wasp.pipe) | 5,440 |
| 18 | Animated Armour | G643 64×89 | G644 64×89 | G645 64×89 | G646 64×89 | [Bob](../../assets-v2/creatures/modern3d/bob/18-animated-armour.pipe) | 7,374 |
| 19 | Materializer | G647 64×84 | G648 64×84 | G649 64×84 | G650 64×84 | [Bob](../../assets-v2/creatures/modern3d/bob/19-materializer.pipe) | 5,452 |
| 20 | Water Elemental | G651 112×27 | — | — | G652 112×80 | [Bob](../../assets-v2/creatures/modern3d/bob/20-water-elemental.pipe) | 5,370 |
| 21 | Oitu | G653 112×77 | G654 112×81 | G655 112×77 | G656 112×77 | [Bob](../../assets-v2/creatures/modern3d/bob/21-oitu.pipe) | 5,200 |
| 22 | Demon | G657 64×87 | G658 64×89 | G659 64×87 | G660 64×89 | [Bob](../../assets-v2/creatures/modern3d/bob/22-demon.pipe) | 5,410 |
| 23 | Lord Chaos | G661 64×96 | G662 64×94 | G663 64×96 | G664 64×96 | [Bob](../../assets-v2/creatures/modern3d/bob/23-lord-chaos.pipe) | 5,300 |
| 24 | Red Dragon | G665 128×94 | G666 144×94 | G667 128×94 | G668 128×94 | [Bob](../../assets-v2/creatures/modern3d/bob/24-red-dragon.pipe) | 7,588 |
| 25 | Lord Order | G669 64×93 | — | — | — | [Bob](../../assets-v2/creatures/modern3d/bob/25-lord-order.pipe) | 7,962 |
| 26 | Grey Lord | G670 64×93 | — | — | — | [Bob](../../assets-v2/creatures/modern3d/bob/26-grey-lord.pipe) | 7,758 |

## Edition and colour

The [reference inventory](../dm1-creature-reference-inventory.md) records
the PC 3.4 I34E selection flags. A dash in this table corresponds to
`front_reused` there. Treat any separately sculpted pose in that slot
as inferred. The [Bob workflow](../../tools/bob/README.md) provides
the editable models.

The archive contains indexed pixels. See the [palette audit](../dm1-creature-palette-audit.md) for native
replacement ownership and the remaining Modern material mapping gap.
To reproduce a colour comparison, record edition, map and its ordered allowed creatures, light table,
distance and active remapping alongside each graphic ID. For I34E,
[the material receipt](../../src/dm1/dm1_v1_f0115_f0219_creature_item_material_pc34_compat.c)
uses identity at D1 and the G0222 and G0221 tables at D2 and D3.
[The viewport](../../src/dm1/dm1_v1_viewport_3d_pc34_compat.c)
starts with replacement sets 8 and 12. Each nonzero low or high
nibble of the allowed creature’s replacement field overrides its
respective set in map order, converting the ordinal to a zero-based
index. F8160 supplies colours 9 and 10 (bank entries 25 and 26)
for the selected one of six light levels. The checks here cover
indexed records and shape. They do not certify rendered colours
or transfer these mappings to other editions.

## What the sources establish

Nine entries use [Tripo imports with Bob edits](tripo-creature-import.md).
The Ghost keeps only the two imported eyes inside the Bob shroud.
The Screamer and Stone Golem keep Bob geometry and use sampled Tripo
data. The remaining sixteen use the [Bob scenes](../../assets-v2/creatures/modern3d/bob/README.md)
including adapted Blender studies. The links in the table identify
editable geometry. Private GLBs and game images remain outside the repository.

This inventory checks availability and runtime selection. It cannot
establish which reference images were supplied to a generator. For
example, the registered Giggler uses a text-guided study. Its earlier
four-view study is unregistered. No creature has a verified photorealistic
match across four independent original angles. Counts, closed meshes
and source-mask overlap do not measure texture realism, lighting or
anatomical accuracy.

The [Skeleton comparison](../parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-skeleton-projection)
covers all four source records and the reflected profile and strike.
The [Materializer comparison](../parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-materializer-projection)
shows why four records need not describe the same visible surfaces.
Its side image loses most coils and its rear retains only a sparse core.
