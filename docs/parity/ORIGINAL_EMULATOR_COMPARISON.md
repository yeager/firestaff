# Original games in emulators against Firestaff

How Original mode was compared with the original programs from 2026-12-30 to
2027-01-02. Emulators are a measuring tool here. Firestaff has no emulator or
BIOS dependency at runtime, and no game data belongs in the repository.

## What was run

| Game | Original | Emulator |
| --- | --- | --- |
| DM1 | PC 3.4 English | DOSBox 0.74 |
| DM1 | Atari ST 1.2 English | Hatari, with the free EmuTOS 1.3 (192 KB) |
| DM1 | Amiga 3.6 English | FS-UAE 3.1.66, patched, with the free AROS ROM |
| CSB | Atari ST 2.1 | Hatari, with a TOS image owned by the user |
| DM2 | DOS English | DOSBox 0.74 |

The FM Towns originals were not run: no FM Towns system ROM was available. Of the
Amiga editions only DM1 3.6 was run, without its picture: AROS does not show the
program's own copper list, so this compares state only.

## Method

- Party, seed, position and active groups are written to both sides, then both
  run one tick at a time. Champions, groups, events and seed are compared after
  each tick.
- A hook on the original's random functions logs each draw with its caller. The
  first draw that differs from Firestaff's names the function at fault.
- Pictures are compared pixel by pixel on the same squares and directions.

## Addresses

DM1 PC 3.4 in DOSBox, relative to DGROUP (0x2bd80): party x 3c94, y 3ce0,
direction 3c92, next party map 1a7e, seed 1a80, stop flag G0321 1a7c, G0301
3c9c, champions 3592 (319 bytes each), thing data pointers 33f0 + 4 * type.

DM1 Atari ST 1.2 in Hatari: map 3369a, direction 3369c, y 3369e, x 336a0, new
map 33672, game time 33690, event count 3318e, thing data pointers 33936 + 4 *
type, map data e0b22, active groups pointer 33186. Writing 7fffffff to 30a36
stops the disk check that otherwise ends the game.

To hold DM1 Atari ST 1.2 between ticks: game loop gate 336aa (0 holds it after
the next tick), vertical blank count 33688 and its limit 33686, stop flag G0321
3367e, random seed 33584, champion count 336a2. Set the count to 7000 and the
limit to 7f00, then the stop flag and the gate to 1, and wait until the clock
has moved. When G0321 is set after a tick, a step was taken and the next tick
must begin at once. The event list is at the pointers 33196 (records) and 33192
(order), with the count at 33190.

DM1 Amiga 3.6 in FS-UAE (A500, 68000, 1 MB chip and 8 MB fast memory, A5 =
0x2fe8bc; decimal offsets from A5): seed -12904, game time -16232 (long), blank
count -16228 and its limit -16226, next party map -16274, stop flag -16276, game
loop gate -16256, direction, x, y and map -16246, -16244, -16242, -16240,
champion count -16248, champions -8716 (320 bytes each), thing data pointers
-9334 + 4 * type, first things -9338, map table -9360, active groups -9022, event
records -4072, event order -4068 and count -4064. Two patches in memory are
needed. AROS waits for ever in RemakeDisplay: its two waits become no-ops. The
program takes all free memory, so its AvailMem result is made 4096 smaller; the
loader checks a byte sum, which the patch must keep. A file of commands served
once per frame reads, writes and clicks.

CSB Atari ST 2.1 in Hatari (A4 = 0x35c58): map 32e9c, direction 32e9e, y 32ea0,
x 32ea2, next party map 32e74, game time 32e92, seed 32d86, champions 31bf6
(0x320 bytes each), active groups pointer 32986, events pointer 32996, creature
information table 33698 (26 bytes each). Tick control: 32e88 and 32e8a.

DM2 DOS in DOSBox, guest addresses: direction 1fc254, x 1fc26c, y 1fc26e, map
1fc262, map to load 1ee7f4 (0xffff when idle), light recompute flag 1fc38c, tick
1fc22c. In general a data address is the SKULLWIN name + 1bffc, and a code
address is the label `m_XXXXX` + 192f4f. The random seed is 1ed518, the game
loop's own small generator 1f22e8.

DM2's rules are compared from recordings. The original is held between ticks
while the party's own actions are made with the mouse, and every tick's records,
timers, creatures and champions are saved with each random draw and its caller.
Firestaff then replays the same save, seed and actions offline, and the replay
stops at the first tick that differs.

To save DM1 Atari ST 1.2: the disk icon is at (178,40) in the inventory, and
the file is DMGAME.DAT on a formatted floppy. To load it, press RESUME at the
entrance with that floppy in the drive, then put the game disk back.

## Pitfalls that gave false differences

- Copy the whole champion: luck, all 20 skills, wounds and magical light.
- Place the party on a square without things. Arrival sensors otherwise fire on
  one side only.
- Firestaff must start through the native New Game or save path, so that the
  event queue is the original's.
- Atari ST adds the copy protection event (C22) after a load. It takes an event
  slot, and slots decide the order of simultaneous events. Add it on both sides.
- The original compares some values as unsigned 16-bit numbers. Check the types
  in ReDMCSB before calling a comparison wrong.
- Creature data differs between editions. Atari ST CSB has black flame Ranges
  0x1314, MEDIA720 editions 0x1312, and nine types have other Properties
  (`DUNGEON.C` G0243).

- Things placed for a test need records that no square uses (next thing
  0xffff). Otherwise two squares share a list and the original draws or finds
  things that belong elsewhere.
- Set the load of a champion who is given things. It is not recomputed.
- DM2: the slot number of a timer decides the order of timers due in the same
  tick. Timers must be made and freed in the original's order.
- DM2: leave the original four ticks between two actions. With two, its own
  real-time pauses for clicks change the result.
- DM2: things poked into a hand leave the load and the light as they were.
- DM2: the light is compared as it is when the view is drawn. It stays as it
  was while a champion's sheet is open.
- DM2: a party made smaller for a recording needs empty champion records and a
  leader who exists, or ghosts are drawn.
- Above the creature count, the original leaves old bits in the group's cells.

- The picture of a teleporter field takes two random numbers, every time it is
  drawn (`F0113`). They come after the tick's events and before the party's next step.
- The Megamax compiler of the Atari ST programs compares `unsigned long` values
  as signed. Look at the program itself where a clock can be "before" another.
- A game that is saved and goes on is not the game that the save gives: loading
  starts every creature group afresh. Load it in the original too.
- Creatures turn and missiles fly while pictures are taken. Save the memory
  with the picture and load both into Firestaff.

## Results and limits

- DM1 Atari ST 1.2: every open square in four directions on all 14 levels,
  25,500 pictures of the dungeon. Results in `DONE-dm1.md`.
- DM1 Atari ST 1.2: rounds of random clicks, equal in every tick. Five are
  kept as numbers in `tests/data/dm1_atari_st_rounds` and replayed by
  `m11_dm1_atari12_round_*_real`.
- DM1: 47 scenarios on all 14 maps, 120 ticks each. With diagnostic patches 45
  were identical for all 120 ticks and one for the 87 ticks the original ran.
- CSB, 160 ticks per run. Main at 2ae0ca34: maps 1 and 5 identical. With the
  fifth and sixth CSB playthrough patches on 92f3285e: maps 1 to 7 identical.
  After the corrections of 2026-12-31 maps 0 and 8 are identical too. The
  remaining known differences are listed in `TODO-csb.md`.
- CSB, 2026-12-31: rest, all weapons, spells, food, clothes and throwing, each
  as its own run on map 7. Results in `DONE-csb.md`.
- CSB Atari ST 2.1, 2027-01-02: about 1,400 rounds of random clicks and keys,
  110 to 500 ticks each, on all levels of the main dungeon and in the prison:
  random numbers, party, champions, creatures, the whole dungeon, picture and
  sounds after every tick. The faults found are in `DONE-csb.md`. Seven rounds
  are kept as numbers in `tests/data/csb_atari_st_rounds` and replayed by
  `m11_csb_atari21_round_*_real`.
- CSB Atari ST 2.1, 2027-01-02: a scripted walk from the prison to the ending,
  in 49 sections, each played from its own save in both programs with the same
  input. What still differs comes from ticks that were read halfway and from
  clicks that the original took one step later. Strong champions, healed by
  the script; nobody has played the game by hand.
- DM2 (DOS English): pictures, light and rules. About 900 recordings from all
  levels and three saved games, with walking, clicks, fights, creatures
  against creatures, spells, potions, food, torches, chests, traps, launchers,
  every kind of weapon, magic maps, creatures that arrive where there is no
  room, and the final fight with Dragoth's death. 80 more are random clicks on
  the whole screen, 40 random play with an open sheet and things in the hands,
  15 the choice of champions in the Hall. With diagnostic patches for the
  faults found, all are identical in every tick except some 30 whose fault lies
  in the recording or in values the original reads from unset or evicted
  memory. Main holds items 1 to 249 of the findings, without 248; items 250 to
  276 were handed over on 2027-01-02. The route from New Game to the ending was
  not recorded.
- DM2, whole screens: a picture at every fourth step of random play, some
  8,500 in 28 rounds and more in 504 recordings. What differs with the same
  patches is mostly random grain, mirrored pictures chosen by chance, the
  mouse pointer and single pixels of color. The Original view only, DOS
  English only.
- One run per position is a sample. It does not prove a whole map.
