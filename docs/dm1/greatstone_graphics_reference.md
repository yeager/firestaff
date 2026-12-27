# Greatstone DM1 graphics reference

The [Greatstone DM graphics index](http://greatstone.free.fr/dm/g_dm.html)
links to extracted graphics for individual editions. The
[PC 3.4 index](http://greatstone.free.fr/dm/db_data/dm_pc_34/graphics.dat/graphics.dat.html)
is the reference for the Modern DM1 source identities. Compare it with the
[Amiga 2.2](http://greatstone.free.fr/dm/db_data/dm_amiga_22_en/graphics.dat/graphics.dat.html)
and [Atari ST 1.2](http://greatstone.free.fr/dm/db_data/dm_atari_12_en_stx/graphics.dat/graphics.dat.html)
indexes when reviewing shared artwork.

The following front-view PNGs were compared after decoding to RGBA. Each
sample matched pixel for pixel across these three Greatstone indexes.

| Creature | PC 3.4 image | Amiga 2.2 image | Atari ST 1.2 image |
| --- | ---: | ---: | ---: |
| Giggler | 590 | 452 | 452 |
| Wizard Eye | 594 | 456 | 456 |
| Ruster | 600 | 462 | 462 |
| Ghost | 607 | 469 | 469 |
| Stone Golem | 609 | 471 | 471 |
| Mummy | 613 | 475 | 475 |
| Black Flame | 617 | 479 | 479 |

Image numbers differ between editions. Matching these sampled PNGs does not
establish that every frame, palette, dungeon object or platform is identical.
The [FM Towns index](http://greatstone.free.fr/dm/db_data/dm_fmtowns_20_enjp/graphics.dat.en/graphics.dat.html)
also lists these creatures, but several have different dimensions. Verify
each edition and pose before reusing a model. Prefer locally decoded game
media for runtime source ownership and avoid committing extracted artwork.

## Full creature and floor PNG comparison

The optional `tools/compare_greatstone_dm1.py` check compares dimensions and
decoded RGBA bytes directly from the HTTP indexes, keeping images in memory.
It requires Pillow and makes a request for each image. Run it explicitly
with `--group creatures` or `--group floor`.

All 87 creature images, including every listed pose, matched between
PC 3.4, Amiga 2.2 and Atari ST 1.2. All 86 floor images matched between
Amiga and Atari ST. Against PC 3.4, 32 floor images matched exactly and
54 differed in dimensions or RGBA. The latter include the platform's
16-pixel width padding. This comparison does not establish that the
underlying unpadded artwork differs. Continue to verify local source
dimensions, palette and projection before sharing floor geometry.

## Index comparison beyond the seven front views

The three linked HTML indexes give image numbers, labels and display
dimensions. The table compares each PC entry with both other editions.
Amiga and Atari ST agree with each other on all listed labels and sizes.

| Group | PC 3.4 | Amiga 2.2 and Atari ST 1.2 | Matching labels | Matching dimensions |
| --- | --- | --- | ---: | ---: |
| Inventory sheets | 42–48 | 42–48 | 7/7 | 7/7 |
| Missiles | 454–485 | 316–347 | 32/32 | 3/32 |
| Floor items | 498–583 | 360–445 | 86/86 | 32/86 |
| Creatures | 584–670 | 446–532 | 87/87 | 87/87 |

The creature rows cover 27 identities with 29 front images, 17 sides,
17 backs and 24 attacks. Materializer accounts for three numbered fronts
and an attack at PC 647–650. Swamp Slime, Wizard Eye, Screamer, Rockpile,
Ghost, Black Flame and Water Elemental have only front and attack images.
Their attack immediately follows the front. Lord Order and Grey Lord have
only a front. Keep pose selection conditional on the available images.

For all 86 floor images, the Amiga and Atari ST widths equal the PC width
rounded up to a multiple of 16. Dragon Spit is the sole height difference,
49×4 at PC 531 and 64×5 at Amiga and Atari ST 393. These measurements
alone cannot distinguish padding from changes to the art. Use the local
edition's decoded dimensions for blitting. The 138-entry offset applies
to the listed missile, floor and creature ranges. Inventory sheets keep
their numbers. Sheet metadata gives no individual slot comparison.
This wider comparison checked HTML metadata only.

## PC 3.4 runtime check

ReDMCSB `DUNGEON.C` G0237 maps 180 object rows to 85 aspects.
`DUNVIEW.C` G0209 (MEDIA720, lines 1423–1508) gives the native
offset in its first column. F0115 adds that offset to 498 and selects
499 separately for a chest in an alcove. The derived cache has extra
slots for flipped views. Using its layout for native graphics shifted
20 aspects and 32 object rows, including the complete Firestaff, silver
coin and halter into the first three creature images.

The viewport metadata test checks every native offset. The F0115
floor-item runtime capture test checks all 32 affected type and subtype
mappings and loads G564–583 from local PC 3.4 media to verify dimensions.
Potion subtypes 0–5 use G566. Only bomb subtypes 16–19 use the G567
red flask model. One picture can serve multiple objects, so the live
Thing type and subtype remain necessary to identify an item.
