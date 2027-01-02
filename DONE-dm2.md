## Played in the program window, five faults (2027-01-02)

Short scripted sessions with real key presses and clicks in the real window, in
Original and in Modern, on PC, Macintosh, Amiga and FM Towns: title, New, walking,
the sheet, the attack panel, sleep, saving, quitting and resuming. These faults
were found and fixed.

- A short press of a movement key turned or stepped twice. A held key now waits
  250 ms before it repeats, as in DM1 and CSB (`main_loop_m11.c`).
- FM Towns and Amiga: the item on the hand board of the attack panel was missing.
  Those files have no color table for it (INTERFACE_GENERAL/0, raw 7/1); the
  programs hold it (SKULL.EXP function 0x2beb4, table at file offset 0x3be8;
  SKUL.FTL 0xcd8).
- FM Towns: the note on the sheet opened an invisible sound menu that took all
  input. It turns the CD music off and on there (SKULL.EXP event 0x8d at 0x1c19c,
  flag DS 0x64c, drawn dark at 0x3a6f9).
- Escape pauses the game behind a black view with GAME PAUSED, and Escape or a
  click anywhere goes on (`SKWIN/skval1.h` `_4976_13a4` and `_4976_0d9e[12]`;
  `SKULLWIN/c_input.cpp:421-448`; SKULL.EXP 0x1c062, 0x1c083). On PC, Amiga and
  FM Towns Escape did nothing. On Macintosh it only stopped the controls: time
  went on, without any sign on the screen. Two differences are left: an open
  sheet is closed by Escape, where the original pauses, and sound effects stop
  along with the music.

A party was also left to die to a skeleton in the window, in the PC edition.
RESTART GAME in the death menu loaded the save, and the game ran on behind a black
screen: the fresh session was not given its picture provider again, nor its sound
and CD player (`dm2_v1_boot_reset_defeated_session`, `m11_dm2_reset_defeated_session`).
A game started from a save in the launcher closed instead, because only numbered
saves counted as the last one. Both are fixed and were seen to work in the window,
and `dm2_v1_dos_lethal_defeat_real_media` now draws the restarted game. Modern
shows the black sleep and pause screens.

Then the same round in all four editions: save, load, die, restart, die again, and
the ending with its film or credits. Death (except one on PC) and the ending were
forced with a debugger. One more fault came out of it: the world stood still for as
long as a champion's sheet was open, in every edition. The original only skips
drawing the view (`SKULLWIN/startend.cpp:783-905`). Monsters, food, light and
poison now go on behind the sheet, and the sheet of a champion who dies closes
(`SKULLWIN/c_hero.cpp:2655-2683`). Everything played before this, the castle
included, had that rest for free while a sheet was open.

Random clicks and keys sent to the real window (PC in Original and Modern, Mac, Amiga,
FM Towns) found no crash and no black picture, but two faults:

- While a save was being named, the letters S and W also moved the chosen row,
  which threw the name away. Held keys are no longer read as steps there. Checked by
  typing a name in the window; no automatic test holds it.
- The runes could stop answering although their panel was shown, when the view and the
  runtime disagreed about who was casting. The view now follows the runtime
  (`SKWINSPX/v5/skhero.cpp:2973-2997`);
  `test_dm2_v1_dos_m11_spell_cast_real_media` holds it.

`dm2_v1_towns_hand_board_real_media` holds the board, the note, the pause and the
time behind the sheet on FM Towns and Amiga, and `test_dm2_v1_dos_native_cli_boot.sh` the pause on PC. The
pause was not compared with a picture from the original programs.

## The figures of the formation panel (2027-01-02)

- FM Towns and Amiga carry one sheet of figures (INTERFACE_GENERAL/6, field 0)
  for all champions. SKULL.EXP (file offset 0x3a004) fills the 17x17 icon with
  the champion's color, 7, 11, 8 or 14 (table at 0x4570), and lays the sheet
  over it with key 2; SKUL.FTL does the same (0x13f80, table at 0x1a04). The
  icon then goes on the screen with key 12. Firestaff looked for one sheet per
  champion, as on PC, so champions 2 to 4 were missing, champion 1 had a grey
  ring, and the attack panel of the others was not drawn.
- A lifted champion is the pointer until he is put down or the pointer leaves
  the panel (SKULLWIN/c_hero.cpp:4090-4125, hotspot 8,6, no shadow; SKULL.EXP
  0x4b2e4). No edition showed him.
- Checked with pictures of a four-champion party on PC, FM Towns and Amiga (the
  other three champions were placed in memory on the last two), by the disassembly of
  both programs, and by `dm2_v1_held_item_real_media` and
  `test_dm2_v1_amiga_boot_real_media`. No emulator picture of a four-champion
  party on FM Towns or Amiga was compared.

## Leaving the game from the save menu (2027-01)

The disk on the champion's page opens the original's first page: SAVE, QUIT, RESTART and
RESUME (menu 0x1b, `SKULLWIN/c_savegame.cpp:2086-2153`). QUIT goes back to the launcher
and RESTART to the title. Both ask first (menu 0x0c) if more than a hundred ticks have
passed since the game was loaded or saved. CANCEL in the list of games leads back to the
page. Before this, no key or button led out of a running game. Save files are unchanged.
FM Towns has its own page without RESTART (menu 0x12, `SKWIN/SkWinCore.cpp:30613`).

Tried in the real window: all four buttons on PC, QUIT on Macintosh from and back to the
launcher, the page on Amiga and FM Towns. `dm2_v1_towns_hand_board_real_media` holds Amiga and FM Towns.

## Walls, falls and light against the DOS game, findings 277 to 289 (2027-01)

The party was put in front of every wall with a button, lock, lever, alcove or
shop (630) and on every floor square with a plate, pit, teleporter, ladder or
stairs (412) in the DOS game, where it clicked and threw things. Firestaff
replayed the same actions tick by tick. Source: `skproject/SKULLWIN`.

### Walls

277. A click in an alcove takes the thing whose picture is solid at that point,
     otherwise the last one drawn there, not always the first in the pile
     (c_gui_vp.cpp:3835-3890, c_events.cpp:736-960).
278. A glowing thing taken on or off the mouse pointer changes the light at once
     (c_item.cpp:89-95, 1216; c_hero.cpp:2376).
279. A push button that springs back (kinds 0x18 and 0x1c with bit 0x20 of w4)
     acts 16 ticks later (c_events.cpp:3680). There is one: map 11, (16,10).
284. A click on a shop window was tried against the navigation panel's
     rectangle. Upper and lower half belong to the wall's own picture
     (c_events.cpp:715-719, c_gui_vp.cpp:723-790).
285. A shop window offered goods that neither the shop nor the party has: word 0
     was looked up under the record's pool number, not its category
     (c_gui_vp.cpp:5737-5757, c_record.cpp:449).

### Falling, arriving and being pushed

280. Falling through two storeys loads the level in between, which costs one
     more turn of the weather (c_move.cpp:2348-2370, c_loadlevel.cpp:1079).
281. A party that comes by ladder, stairs, pit or teleporter to a square with a
     creature on it: a light creature is hurt and pushed, beside a heavy
     fixture the party is put, and without room the creature waits outside
     (c_moverec.cpp:1020-1110, c_hero.cpp:2382-2429). Only the push has been
     seen in the DOS game.
282. A creature could not be teleported to a square without things on another
     level.
286. A party pushed onto a square with a creature that shares it (flag 0x8000)
     stayed where it was (c_moverec.cpp:1022-1027).
287. A thing that an actuator moves onto a teleporter, pit or stair stayed
     there. It goes on to where that leads (c_moverec.cpp:480-640); seen on map
     39 at (26,14), by way of map 29 into the shop on map 18.
288. A teleporter that leads onto a pit: the fall hurts before the new level
     loads, as it does for a pit alone (startend.cpp:783-797).
289. What the left tile does (a marsh, a plate) comes after the falls of the
     same step, not before (c_moverec.cpp:480-660).

### Light

283. A flying fireball lights the view anew only when it enters a square, not at
     its half step (c_tim_proc.cpp:738-778).

### Through a gate

Things in flight, explosions and clouds on the level behind a gate are drawn in
its hole (`c_gui_vp.cpp:4712`, `DM2_DRAW_STATIC_OBJECT` at 4239). A thing thrown
through a gate used to vanish in the air.
`dm2_v1_dos_new_game_playthrough_real_media` throws one on map 22 and fails
without this. The red frame around the eye, listed as missing earlier, was there
already: it shows a lowered ability (`c_gui_draw.cpp:4580-4590`).

## The arrows of the shops on FM Towns (2027-01)

- In front of a shop's picture on FM Towns only the glass answered a click, and
  only its upper half turned the page; the arrows did nothing and there was no
  way back. The click zone was the glass (96 by 57), but the board with the
  arrows is drawn last and is larger (`SKWIN/SkWinCore.cpp` `_32cb_0f82`), and
  straight ahead any point of that picture counts (`_32cb_0287`).
- Every edition now uses the board. On DOS it is as large as the glass's own
  picture, so nothing changes there.
- `dm2_v1_towns_shop_arrows_real_media` clicks both arrows in the food shop of
  the original disc; it fails without the fix.

## Clicks during a step and pushed things against the DOS game, findings 301 to 306 (2027-01)

About 2,100 recordings of the PC DOS game were replayed tick by tick; each item
was a difference in one of them and is gone now. Line numbers are those of
`skproject/SKULLWIN`.

301. **Who groans at a lift that fails.** The sound asks for the champion by place in the party
     (c_events.cpp:600-614, machine code 0x14193), not by who it is.
302. **Clicks in the view during a waiting step are kept** in the same row as early steps and turns and
     handled once the view is drawn from the new square (c_input.cpp:285-307 and 908, c_move.cpp:609).
     The row holds four clicks (c_eventqueue.cpp:60-90) and gives one event each tick (v1e048c,
     c_input.cpp:626-629, startend.cpp:842); a stopped step empties it. Firestaff dropped such clicks
     and played several early steps in one tick.
303. **The arrows over a thing that is pushed or pulled.** The pointer's place in the view chooses the
     direction. A click outside the view lets go of the thing and does what it always does. By key, a
     stopped step leaves the arrows, a move or a turn takes them away (c_move.cpp:2249-2255).
304. **A missile on the square the party is taken away from strikes first**, also by the X marks'
     TELEPORT command, ladders and holes clicked in the view, and STEP FORWARD with a rope
     (c_moverec.cpp:482).
305. **A shield from a staff with too little mana** also halves the hand's wait (c_engage.cpp:761-773).
306. **A command that stands below one the champion can't use yet did nothing.** The line in the list was
     taken for the row in the command text. It concerned weapon types 14, 16 and 38: a champion who
     could not yet HEAL and chose MELEE was refused.

`dm2_v1_dos_early_view_click_real_media` covers finding 302 with the original
data; the others rest on the recordings. Measured and equal: TELEPORT on and off
the X marks, bows and slings with right and wrong ammunition, and pushing heavy
things by hand and by spell.

## The creatures of FM Towns go by their own rules (2027-01)

- The FM Towns program holds other strategy tables than the DOS one: 42 brains
  against 47 and 56 state machines against 63 (`SKULL.EXP`, data addresses
  0x36a4, 0x35c4 and 0x1870; an address X lies at file offset X + 0x200). 40 of
  the brains are, byte for byte, those of skproject `SKWIN/sk37fc.h`; 30 differ
  from DOS. Firestaff used the DOS tables for every edition.
- It was found by playing: on castle level 8 the Dark Vexirks changed into the
  other kind and back every five ticks without end, and their king stood still
  with the staff that opens the way on. By the tables of FM Towns no creature
  there changes its kind (state machine 43 of DOS).
- `src/dm2/dm2_v1_creature_mind_tables_fmtowns.inc` holds the tables, picked by
  edition in `mind_open`. Commands are 7 lower in that program; the file has
  the DOS numbers.
- `dm2_v1_towns_creature_plans_real_media` plays the original disc: a Dark
  Vexirk on level 8 walks and keeps his kind. It fails with the DOS tables.
- The test of a creature moved on another level in
  `test_dm2_fmtowns_m11_gameplay_real_media.c` now allows other creatures to
  walk in the same tick.
- Not compared: the tables of the Amiga and Macintosh programs. The Amiga
  program uses the DOS numbers.

## Lightning, merchants and teleporters against the DOS game, findings 290 to 300 (2027-01)

About 2,000 recordings of the PC DOS game were replayed tick by tick; each item
below was a difference in one of them and is gone now. Line numbers are those of
`skproject/SKULLWIN`. Other editions were not recorded.

290. **Where lightning can strike.** It picks a square as SUMMARIZE_STONE_ROOM sees it
     (c_gui_vp.cpp:2570-2760): a floor, a closed pit, a teleporter unless its two lowest shape bits say
     it is both seen and open, an open false wall; never a gate that shows another place. Firestaff
     took teleporters only when switched off, and struck gates.
291. **When the light is added up again.** CHECK_RECOMPUTE_LIGHT (c_light.cpp:490-592) walks when the
     party has moved or something that glows has, and adds the light up only if the level or one of the
     two sums of the walk has changed. Firestaff added up every time, so a cloud over the sky showed
     too early. Things in the hands that shine still ask at once.
292. **Light after a teleporter within the level.** It is not asked for on arrival but at the next
     check (c_moverec.cpp:479, c_loadlevel.cpp:1081). Only a new level asks at once.
293. **A creature that waits outside a level on whose list its kind is missing** vanishes when its turn
     comes and drops what it carries (c_moverec.cpp:520-553). Firestaff let it in.
294. **A closing door strikes both** when the party and a creature share its square
     (c_tim_proc.cpp:205-341). Firestaff struck the party only.
295. **The rope's experience** counts with the difficulty of the level that was left: MOVE_RECORD_TO
     puts the old map back before the skill is counted (c_hero.cpp:1166).
296. **The level below a rope** is loaded in the next tick (startend.cpp:780-794, v1d27f8), with its
     weather and the things that react to an arrival.
297. **A door on another level than the party's** strikes a creature that stands in it, with the
     strength of that level's own door (c_tim_proc.cpp:150-360). Firestaff refused, and the door then
     stood still with its timer waiting until the party came back.
298. **A party that a creature pushes aside** is hit by a missile on the square it leaves or comes to,
     as one that walks (c_moverec.cpp:482). Firestaff let the missile hit later in the tick.
299. **A party that is pushed onto something else than a plain floor** (an open door, a false wall, a
     pit, a teleporter) gets there in the same tick (c_moverec.cpp:690-760). Firestaff let it stand and
     made it walk there at the end of the tick, with the step's delay.
300. **What a merchant offers for goods.** Calling DM2_query_48ae_05ae with ecx 0 and argl0 1 takes the
     creature's percentage off, at least one (c_ai.cpp:51 and 1909, c_querydb.cpp:2801-2935).
     Firestaff handed the two switches over in the wrong order, so nothing was taken off: a flask worth
     16 was asked for at 16, not 15. The calls where both are 0 or both 1 were right.

Also measured and equal: payment from both of the party's corners of a shop
table, change and money boxes (88 recordings), and champions whose stamina runs
out while they walk, fight, throw and cast.

## The DOS rules and whole screens, findings 250 to 276 (2027-01)

Compared with the PC DOS game in an emulator: about 900 recordings of play agree in
every tick except for known faults in the recordings, among them 40 rounds of random
clicks on the open sheet and 15 choices of champions. The comments in the code name the
source lines (`skproject/SKULLWIN`).

- The sheet: a champion can be renamed by a click on the name
  (`c_hero.cpp:464-652`, `src/engine/m11_dm2_name_edit.inc`); a scroll in the right
  hand is shown by itself and uses the font's other letters; the mouth held down shows
  food and water, and it chews when food is eaten; the eye on a money box counts the coins. While a champion is on trial
  the right panel is dark and shows the party without the new one.
- Panels: the commands close when a thing is put in the hand they were opened for;
  turn buttons that are not drawn beside an open chest no longer answer.
- Magic map: rings below open pits, minions on every map, closed trick walls.
- The view: doors three squares ahead and two aside, the jambs and the gate of a
  doorway the party stands in, light on raw wall ornaments, shop displays that were
  crossed out although the goods were there, which way a shop panel turns, the last
  half step of a shove, the eye inside a wall after a shove, clear colors.
- Light: only a launched fireball lights the room, and the light waits while the party
  sleeps or a sheet covers the view.
- Rules: creatures share the mask of their goals; one that rams the party stays where it
  is for that tick; taking or dropping the thing on the pointer works the plate under
  the party; beside or on a gate the party also stands on the level behind it.

`test_dm2_v1_dos_m11_spell_cast_real_media` holds the renaming. The other points are held
by the recordings, which are not in the repository.

Random play with the memory checker found one fault in this batch: the button of a door
on the outermost squares was read from beside its table. Corrected before release.

The Amiga program has the same name editor (`SKUL.FTL` 0x1572a). The FM Towns program
never uses the field of the last name, so a click on the name does nothing there
(`dm2_v1_towns_hand_board_real_media` holds both). Mac follows PC and Amiga; its program
was not read for this.

## The DOS rules and whole screens, findings 215 to 249 (2027-01)

Compared with the PC DOS game in an emulator, tick by tick: 597 recordings of
play and 42 of random clicks over the whole screen. The recordings agree in
every tick except for known faults in the recordings. The comments in the code
name the source lines (`skproject/SKULLWIN`).

- The sheet and the panels: the sleep screen with "WAKE UP", dark arrows while a
  sheet is open, faint pictures in the empty neck and belt slots, the right
  mouse button, the right panel beside an open sheet, LOAD with the thing on the
  pointer, enchanted abilities, green skills after a new level.
- Rules: what is shoved onto an open pit or a teleporter is sent on
  (`c_moverec.cpp:421-470`); a message moves a door although a creature stands
  in it; a throw at a closed trick wall; the knock on a wall; fixtures no longer
  think twice after an animation; the weather on arrival.
- What a dying creature leaves goes through MOVE_RECORD_TO
  (`c_record.cpp:1651, 1724`), so it falls through an open pit. Dead bats lay in
  the air over the pit at map 43 (11,6) before. Found while playing;
  `test_dm2_v1_dos_drops_over_pit_real_media` holds it with that bat and pit.
- Magic map: teleporters, held maps and walls that two maps share.
- Menus: the sound menu and the save list cover the view, and the death menu has
  its picture, "THE END" and its two buttons the right way round.

Nobody has listened to the knock.

## The castle with the same four champions, to the ending (2027-01)

PC DOS English, a chain of saves from the game below, no health, food or
position changed by a tool, ordinary clicks and steps sent by a script. Many
parts were played again from a save, with other timing, until they went well.
Solved on the way: the two levels of gears, the four Dark Vexirk, the beast with
the blood key, the furnace and its golems, the valves, the mirror room with the
skull key, the two mirrors of the shooters, the gate on map 3 and the blinking
floor of the void. Food is scarce in the castle; the party went back to the
village for food and weapons before the gate.

Lord Dragoth (2200 health) fell with all four alive, in 26 rounds of trials: four
tries from each save, the best one kept. `source_game_ended` was set two ticks
later, and the save from the end of the fight started the closing film in the
real window. Nobody has played this by hand or in one sitting.

## The thing in the hand and pictures of carried things (2027-01)

- The object in the leader's hand follows the pointer, as the 16x16 icon over a
  black shadow with the hotspot at 8,8 (`SKWINSPX/src/v4/skguidrw.cpp`
  `DRAW_ITEM_IN_HAND`, `DRAW_SHADOWED_HAND_CURSOR`, `CHANGE_CURSOR_HAND_ITEM`).
  Before, nothing showed what one held. `dm2_v1_held_item_real_media` holds every
  object of a DOS save.
- DM2 Modern shows a rendered picture of each carried thing. See
  `docs/dm2/dm2_modern_view.md`, "Carried things". The pages were compared with
  Original by eye, PC DOS English, all things that the dungeon holds.

## From New Game to the castle gate with fresh champions (2027-01)

PC DOS English, one unbroken game with saves in between, no health, food or
position changed by a tool. The walking and fighting were chosen by a search
that tries several sequences of real clicks and steps and keeps the best, so a
person will have a harder time. Nobody died.

Torham (83 health) took three champions out of their cells (95, 91 and 35). The
cells show 28 to 100 health. Then, with clicks on the original interface: the
key in the village tavern and the sun gate, the lightning key and the moon key,
three clan key pieces from the stone tables, the last gate of the wood, the cave
behind it, the hidden button and the two keys of map 23 among pits that open and
close, the coin that turns the table with the fourth piece, the plate that opens
the way west, and the four pieces in the ring, which open the castle gate after
about 60 ticks. The party was then at 163, 173, 91 and 41 health after 12,700
ticks. Thieves stole a shield and a magic sword. No fault in the game was found.

Things on the far half of a stone table cannot be reached; one walks round it,
as in the original (`c_events.cpp:734-945`).

## The rope (2027-01)

- The rope's command looked for plain floor instead of a pit, so it did nothing
  where it is needed and pushed the party a step on floor. It now takes only a
  pit in front (`SKULLWIN/c_engage.cpp:354-384`), and the climb costs each
  champion `weight * 25 / max load + 1` stamina and no health
  (`c_move.cpp:2443-2522`). The rope reaches one storey: a second open pit under
  the first is a fall, and a fall through two storeys hurts twice as much.
- Found by playing: the key that falls into the pit on castle level 3.
  `test_dm2_v1_dos_engage_step_real_media` had locked in the wrong square type.

## The launcher's save list (2027-01)

- DM2 games were missing from the launcher's save list: it looked only in
  `saves/dm2`, for two-digit names, and refused every original body. It now
  reads the folder of each edition, `SKSAVE0-9.DAT`, and shows the player's own
  name, the level and the champions (`save_browser_m12.c
  read_dm2_raw_sksave`). Enter starts the game in the edition of its folder,
  or says that the edition is missing (`menu_startup_m12.c
  m12_select_dm2_edition_for_save`).
- `test_m11_dm2_launcher_save_real` does this with the original game's own
  SKSAVE1.DAT from the DOS archive, from the list to the party's place on
  level 11. Firestaff-only bodies (D2RS) stay listed as not loadable.

## The French and German editions (2027-01)

- The French and the German Jewel Case editions carry the same DUNGEON.DAT as
  the English PC edition, byte for byte. Their GRAPHICS.DAT differ from it only
  in the texts, the small font, one animation of Dragoth (French) and one more
  dialog picture (French, 1A/1C/01/00). A difference in play can therefore only
  come from texts, and what is checked for the English edition holds for them.
- `test_dm2_v1_french_new_game_playthrough_real_media` and
  `test_dm2_v1_jewelcase_new_game_playthrough_real_media` walk from New Game to
  a torch bought and sold in the village, as in the other editions.
- Macintosh: 598e8cdd1f had added a step between overlapping maps from CODE 15
  at 0x2482. That routine is the general LOCATE_OTHER_LEVEL (`skgame.cpp:206`,
  with the same bounds and teleporter test), used for pits, ladders and the map
  view in every edition, not a rule for steps. Taking it out was right.

## Tables, fountains and statues (2027-01)

- List 23 of the comparison with DOS (findings 172-180), seen in recordings of
  the original unless noted. What lies in a fountain is not drawn but can be
  taken out (`c_gui_vp.cpp:3996-4016`), and a far fountain that holds something
  swallows the click (`c_events.cpp:1003-1006`). Nothing can be laid on the
  floor beside a statue (`c_events.cpp:1077-1099`). A chest on a table opens,
  closes, takes and gives (`c_events.cpp:736-960`); a full chest and a thing too
  big for one are read from the source only.
- Each quarter of a table has one zone around its things
  (`c_gui_vp.cpp:3816-3890`). Things on the floor come before the table, and a
  click with something in the hand never turns or pushes it
  (`c_events.cpp:1478`, `1672-1776`). A solid point of a picture is looked up
  where it was drawn.
- A thrown chest hits with the weight of what it holds (`c_item.cpp:496`). A
  pushed table keeps its think timer (`c_move.cpp:614-722`). A step back off a
  gate between levels goes at once (`c_move.cpp:273`).
- `test_dm2_v1_dos_new_game_playthrough_real_media` checks the fountain, the
  statue and the chest with clicks in the PC, Macintosh, Amiga and FM Towns
  editions; the party is put beside them.

## Shoves, rams and failed commands (2027-01)

- List 24 of the comparison with DOS (findings 181-184). Walking into something
  heavy hurts the party first and then tries the push (`c_move.cpp:509-531`).
  Every command of a creature that fails ends the walk it belongs to, also
  blows, spells, shots and thefts (`c_creature.cpp:3191-3208`). A creature that
  rams takes the step as well (`c_creature.cpp:2845-2875`). The two movement
  clocks are counted down at the end of the tick (`startend.cpp:890-901`), and a
  shoved step forward or back adds half the walk delay (`c_move.cpp:598-605`).
- PC DOS English, real clicks, no health, food or money given by a tool: the
  party of four new champions went from the food shop back into the castle and
  killed all four Dark Vexirk on map 8, with every champion alive. The fights
  were searched with many restarts from a save, as a patient player would do.
  The Vexirk King was not beaten. He turns into a Dark Vexirk and back
  (commands 0x3B and 0x3C, CREATURE_TRANSFORM) and is at full health after each
  change. The comparison thread recorded the same in the DOS game (415 health).
  It happens by the altar at map 8 (9,9). The party took too little from him,
  also when it was kept away from there. An ordinary player needs better
  weapons or more training than this party had.
- List 25 (findings 185-186): no enchantment lifts luck in a blow
  (`c_hero.cpp:81-98`), and enchantment timers are removed in the order of their
  slots (`c_hero.cpp:767-800`).
- List 25 (findings 187-188): a text of extended use 0x14 hides what lies on its
  floor (`c_gui_vp.cpp:2963-3041`), and the extended use is read from bits 11-15
  (`c_gui_vp.cpp:2963-2975`).
- Loading a game while a sound was heard could crash: the voices' samples were
  freed while the audio thread still read them (found with AddressSanitizer).
- List 26 (findings 189-201), from 3,409 pictures of random play in the DOS game:
  clouds and explosions are drawn (`c_gui_vp.cpp:1057, 1091, 1322-1376`), things
  straight left and right of the party too; creatures between squares come in
  the original's order (`:3240-3455, 4239-4425`); lightning in flight is as
  large as it should be (`:3571`); things behind a gate come before its frame
  and far gates fade into the haze (`:4712, 4751-4790, 7063-7079`); things in
  alcoves, bags, and things cut by the edge of the view have the right size
  and place. 2,571 of the pictures are identical in the view; the rest differ
  mostly by the pointer and by the random grain in clouds.
  Of the 3,071 still poses, 2,343 are identical (2,289 before), among them all
  80 of map 10, where the gate at 12,11 had looked different.
- List 27 (findings 202-214). Seen on whole screens of the DOS game: messages are
  three lines of 7 pixels that last 90 ticks (`c_gfx_str.cpp:775`,
  `c_gfx_main.cpp:79, 101`, `startend.cpp:720`; Japanese keeps its single line),
  the digits of a hit have red boxes (`c_gui_draw.cpp:289-307`) and its star does
  not depend on hero flag 0x800, the panels behind icons and arrows are opaque
  (`:58`), the hand icons gray at once, the right push or pull arrow is lit
  (`dm2data.cpp:898`), a held table is drawn nearer (`c_gui_vp.cpp:1408,
  2138-2157`), and nothing behind a door button covers it. In the rules: a step
  that waits survives a gate (`startend.cpp:813-835`), no creature is shoved to a
  level that does not know its kind (`c_querydb.cpp:3173-3299`), and a missile
  that hits a champion during a step also hits a creature there
  (`c_move.cpp:1455-1520`). 578 of 597 recordings agree in every tick; the other
  19 are faults in the recordings.
- A bag or chest open in a champion's hand was empty in a game saved then. The
  original goes back to the party's hands before it shows the save menu
  (`c_savegame.cpp:2086-2096`), and so do the menu and the writer now. Found by
  playing: the party's food was gone after loading.
- Things on a table at the far edge of the third square ahead had a size read
  from beyond the end of a table (`table1d6b76`, entry 17).
- A shop's glass case could write to freed memory when it restocked goods: the
  record pools were replaced while two pointers into them were kept
  (`dm2_runtime_shop_glass_transition`).
- FM Towns games are saved in `saves/dm2/fmtowns-ja`. They went to the folder of
  the English PC edition, whose dungeon is another one.
- Random play with AddressSanitizer and UndefinedBehaviorSanitizer on PC DOS,
  Macintosh, Amiga and FM Towns: clicks, steps, jumps to squares with things on
  every map, saving and loading. About 100,000 steps; the faults above are what
  it found. An audit after every tenth step found no item linked twice, no item
  lost and no freed item left on a square.
- All 674 DM2 tests were run, also those that need original media and are skipped
  by CI. 25 tests with outdated expectations were corrected (doubled rectangles,
  the start menu, window size from the player's own settings, keys pressed before
  the launcher's scan was done). What still fails needs the Macintosh retail
  disc, other media that is not at hand, or is listed in TODO-dm2.md.

## Shops, food and the choice after a defeat (2027-01)

- The choice after a defeat shows its two buttons. They were missing, and one
  of them left a grey strip under the picture. `DM2_0aaf_01db`
  (SKULLWIN `c_0aaf.cpp:174-198`) fills each box with colour 1.
- The cause was the code that reads interface rectangles. It counted the offset
  of most of them twice, and a dozen callers halved the result. It follows
  `DM2_SCALE_RECT` and `DM2_QUERY_BLIT_RECT` (`c_xrect.cpp`) now, and the
  callers use what they get. 100 pictures of the PC, Macintosh, Amiga and FM
  Towns editions, with sheets and panels open, are the same before and after.
- The four runes of a magic map can be clicked, and so can the map itself with
  a minion. No click reached them in any edition: the rows of other panels lie
  over them in the flattened table of mouse rectangles, and the separate code
  for the Jewel Case edition looked for the wrong mouse button. All editions
  with the PC interface read the rectangles from their own GDAT first now
  (`uiinput.cpp:350-390`). Tested with real clicks in the playthrough test.
- PC DOS English, real clicks, no health, food or money given by a tool: the
  party of four new champions bought two swords, two machetes, two horned helms
  and a wood shield, and about twenty apples with the coins it had found or
  carried in its money boxes. Change was right every time. A sold out thing is
  crossed out on the board. The merchant returns coins that are not enough.
  Hitting the shop's guard makes it hit back hard; left alone it does nothing.
  A thief took the weapons, carried them to its hoard at map 16 (16,2), and they
  were still there after it was killed.

## Buttons that look pressed (2027-01)

- The movement arrows, hands, speech bubbles, runes, spell bar, actions, close
  boxes and the disk, sleep and close buttons of the champion sheet show their
  pressed picture for 4 or 6 sixtieths of a second after a click, as the small
  programs of SKULLWIN `c_input.cpp:26-36` (table1d3efd) and `DM2_EXEC_EVENT`
  (`c_input.cpp:524-795`) do. An arrow key presses the same arrow. The original
  waits before it acts; Firestaff acts at once and keeps the old panel on the
  screen for that time, so the game's clock is untouched.
  `test_dm2_v1_dos_new_game_playthrough_real_media` checks six of the buttons
  in the PC, Macintosh, Amiga and FM Towns editions. Seen in pictures made by
  Firestaff; not compared with the original program.
- The lever that takes a champion out of a cell goes down for the same time
  (`c_gui_draw.cpp:414`, no wait in the source) and is heard now
  (`c_events.cpp:2027`); it was silent. A rune on a magic map shows its new
  state at once, which is what the original draws as pressed
  (`c_gui_draw.cpp`, DM2_guidraw_29ee_1d03), so nothing is missing there.
- List 22 of the comparison with DOS (findings 169-171): a thing thrown onto a
  teleporter that leads to its own square stays there. It was lost for good,
  which could have been a key. Teleporters do not turn such a thing, and a
  table or chest on the square takes it. The comparison matched 484 recordings;
  the first was also seen in play at map 8 (8,19), before and after, and is
  tested in all four editions with the party put beside the square.
- The second missile of a paired wall shooter: the DOS program passes the same
  energy loss (w6 >> 12) to both missiles (SKULL.EXE, code at 0x57C8F-0x57D10),
  as Firestaff does. `SKWINDOS/dm2byg.cpp:2841` is wrong there.
- The extended spell definitions in GDAT are an addition of SKWINSPX
  (`skspell.cpp:25-34`, `bUseCustomSpells`), not part of the original game. The
  fixed spell table is right.
- A party of four new champions reached the second level of the castle from New
  Game in one unbroken chain of saves without endless health. On the way it
  passed the three timed doors of map 11 with Aura of Speed and took the sword
  Tempest past its pit by throwing it across (an actuator of type 8 opens the
  pit for a party that carries the sword). Four Dark Vexirk on map 8 then beat
  that untrained party.

## The castle with an ordinary party (2026-12)

PC DOS. The four champions of the original program's own save `sksave3.dat`
(137 to 264 health) walked the whole way from map 8 to the platforms before
Dragoth on map 38 without endless health. This was not one sitting:

- The way was cut into 57 stretches. Each starts in a world whose levers, valves
  and doors had been worked earlier by the scripted player with endless health;
  the ordinary party was put there and had to reach the end of the stretch with
  all four alive.
- Steps, blows, spells, doors and ladders were real clicks, chosen by a search
  that tries many continuations and keeps the best, so a person will lose
  champions more often. Food and water were topped up to 1200 between stretches.
- All 57 were passed. The final fight was won in the same way before
  ("Weapon blows, the final fight and its end").

Places that kill an ordinary party at once turned out to be puzzles that work as
the data says, not faults:

- Map 8: the fireballs circling the turning squares come from four wall sockets.
  Take off each cover plate and the Techeye behind it, two from the room in the
  north, two through the false wall at 5,20. A thing thrown on the plate at
  7,12 opens the door at 5,15 for a moment.
- Map 2: the shooters in the long corridor fire every ten ticks. With Aura of
  Speed one gets through behind a salvo; the lever at 5,8 turns them off.
- Map 9: the pit at 11,10 opens and closes while somebody stands on the plate at
  11,8, and Aura of Speed gets one across.
- Map 4: blinking teleporters throw one into pits; step on them just after they
  go out.
- Map 38: platforms move one square every other tick; one rides them.

## Magic maps and creatures without room (2027-01)

List 21 of the comparison with the DOS program, items 157 to 168. The same code
agreed with every earlier recording and 49 new ones, eight of them with magic
maps and about 40 with creatures that arrive where somebody stands.

- An open magic map costs a point of mana every 25 ticks, more often with its
  runes lit, and goes dark without mana (`c_gui_draw.cpp:5233-5276`,
  `5670-5690`). Only the first point was taken. The New Game playthrough test
  opens Torham's map in all four editions.
- The map remembers the creature it has summoned (`c_engage.cpp:796-805`), and
  commands 45 and 46, which always failed, change that creature's kind or create
  it (`c_engage.cpp:578-613`). Command 47 looks for room where the champion
  looks. Without room there is a harmless cloud, half the wait and a quarter of
  the practice (`c_engage.cpp:806-824`).
- A missile that hits a champion also hits a minion on the party's square
  (`c_move.cpp:1455-1520`). Not done for a party that walks into a missile.
- A creature without room notes the square it waits for in its orders and sets
  bit 0 of byte 6. Pits and teleporters come before the question of room, and
  the timer is 0x3d after a loud teleporter, otherwise 0x3c
  (`c_moverec.cpp:365-385`, `760-1005`).
- A creature that falls on the party or is pushed into it pushes it on. It used
  to end up on top of the party, or stay above the pit.
- One that walks through a pit or teleporter with somebody at the far end pushes
  or waits in the same way. This is read from `c_creature.cpp:1698`, not seen.
- A creature nothing can hurt still spends the blow (`c_ai.cpp:5681-5689`).

## Champions from the cells, flashes and summoners (2026-12)

List 20 of the comparison with the DOS program. The diagnostic version agreed
with more than 400 recordings to the last tick, 15 of them with champions taken
out of cells; it is the code used here, apart from the third item below.

- A champion taken out of a cell had ten times too much health, stamina and
  mana, so a new game was far too easy. SKULLWIN `c_hero.cpp:1008` says `* 10`,
  the DOS machine code copies the words as they are. The words are the same in
  the Macintosh, Amiga and FM Towns files (Torham has 83 health); the code of
  those programs has not been read.
- The levels in the four classes were sums over all classes; each is the sum of
  its own four skills (`c_hero.cpp:1036-1046`).
- Three weapons of type 3 (DB5 records 6, 27 and 259) show their third command.
  Its text names two skills and the original reads them as skill 186. There each
  use also changes a letter in the next champion's name, which is not copied:
  the experience goes to the first skill named. Not recorded.
- A flash brightens maps with fixed light, such as the Hall of Champions
  (`c_light.cpp:188-196`).
- A creature pushed or pulled against the party hurts it (`c_move.cpp:726-737`).
- The cell one picks a champion from sends its message (`c_events.cpp:3637`).
- The time creatures stand still counts down after the tick's timers
  (`startend.cpp:884-889`); a weapon's charge is spent after the blow's own
  costs (`c_events.cpp:2840-2870`).
- Three of the four summoning commands have their own strength
  (`c_engage.cpp:663-683`), and a summoned creature with orders forgets the door
  it was sent to when it moves (`c_moverec.cpp:312-353`).
- Missiles that land on a staircase going down end up below it
  (`c_move.cpp:2735-2785`).

## Dodging, shoves, clouds and castle fights (2026-12)

67 more fights of the DOS program, 40 of them on the castle's levels 25 to 37,
were recorded and compared tick by tick. They showed eight faults; with them
corrected a diagnostic version agreed in every usable recording. This version is
written from the same findings and has not been measured side by side yet.

- A champion nimble enough to get out of the way was always hit. Three times of
  four the blow misses, and else luck is tried (`c_creature.cpp:727-745`).
  Every fight was harder than in the original.
- Worn things count towards an ability (`c_hero.cpp:81-98`), and the load limit
  asks for the strength once more in a blow or throw (`c_querydb.cpp:2266`).
- A shove moves the party at once (`c_move.cpp:726-790`), and the thing on the
  pointer counts in the load of the party (`c_hero.cpp:197`, source only).
- Creatures that do not care about the dark walk without asking for darkness or
  invisibility (`c_1c9a.cpp:6615-6625`, and the bytes behind `table1d6290`).
- The hardest blow a champion took is remembered between attacks
  (`c_creature.cpp:1237`).
- A cloud spares a creature that nothing can strike (`c_cloud.cpp:662`).
- After a cast only the first rune and the count are cleared
  (`c_events.cpp:2775`), which shows in saved games.

## Rain compared with the original (2026-12)

Pictures of the DOS program with known random numbers showed three faults in how
rain is drawn:

- Rain from the left and from the right leaned the same way. Only one side is
  mirrored (`c_gui_vp.cpp:1038`, `2032`).
- Rain in an opening with an odd width started at the wrong place; its length is
  reckoned with the width as it is (`c_gui_vp.cpp:1052`).
- While a step waits, the rain is cut to the part of the view that is shown, so
  its streaks fall apart into dots (`c_rect.cpp:126`, `c_xrect.cpp:441`).

Eight pictures of openings (18 at 1,6 and 11 at 3,9) are now equal point by
point. For rain outside and in two half-way pictures on maps 15 and 17 the
random numbers were not recorded; with the best of all possible ones nothing but
the lightning differs. One picture was torn in the lower fifth and one had other
clouds and puddles, since the storm was set up at another time; the rain itself
is equal there too.

## Weapon blows, the final fight and its end (2026-12)

Measured against the running DOS program by a tick-by-tick comparison, then
written anew here. A diagnostic version with the same rules agreed with the DOS
game in every recorded case of the final fight on level 38: the party standing
still, fighting, casting, dying, and five deaths of Dragoth, where the game ends
in the same tick. The committed version has not been measured side by side yet.

Weapon blows:

- 0 to 15 points are drawn and added to the strength before the weight of the
  weapon counts (`c_querydb.cpp:2254-2262`); every blow was too weak.
- The skill level is the champion's level of that skill, not one raw entry.
- Darkness makes blows miss. `v1e0286` in `CALC_PLAYER_ATTACK_DAMAGE`
  (`c_hero.cpp:291`) is how dark the party sees it (`c_light.cpp:140-180`), not
  the strength of the party.
- Luck compares without a sign (`jbe`, `seta` at 0x1c97a5 and 0x1c97cb).
- Creatures whose picture says so cannot be struck (`c_hero.cpp:254-272`), and
  such a blow draws no numbers for luck or strength.
- Half of the blows turn a creature round and nine of ten are noticed, whatever
  the weapon (`c_hero.cpp:460`).
- A hit with a poisoned weapon costs the stamina of a hit.

Order inside a tick:

- Repeated hand commands run after the tick counter moves on
  (`startend.cpp:878`, `950-963`), hands rest at its end (`871`), and a repeat
  no longer arms itself again (`c_engage.cpp:842`).
- A spell that pushes or pulls a party in the middle of a step shoves it from
  the square it is leaving (`c_moverec.cpp:295`, `c_move.cpp:1955-1968`).

Creatures, missiles and light:

- Creatures strike the party through a gate (`c_creature.cpp:1072-1086`), and a
  missile that a gate sends back to its own square flies on
  (`c_tim_proc.cpp:760-890`).
- Level 38 has light and rain of its own; maps without word 0x68 had none. The
  light follows a glowing thing that moves (`c_moverec.cpp:497-516`), the weather
  of the new level on arrival, and light commands of items, also in saves.
- Abilities above 127 are no longer negative.
- The party can walk and strike until the final film. Firestaff locked it out
  for 160 ticks after the last blow; the DOS program counts that lock down in
  its waiting loop, in less than a millisecond (`c_creature.cpp:232`).

The final fight was won twice without endless health, by an automatic player
that clicks the real buttons. It is not a whole honest game: the party came from
an original DOS save, was placed on level 38 by a tool, and about every 18 ticks
the player kept the best of many tries, as if saving and loading again. Dragoth
(2200 health) fell after 272 and 311 rounds with all four champions alive, and
the game went on to the final film.

## Rain seen through an opening (2026-12)

When it rains, the DOS program fills the opening of some floor pictures with
rain before it draws their frame (`c_gui_vp.cpp:993-1053`, `4735-4767`; word 99
of the picture). These are the cave mouths and arches on maps 11, 18, 19, 22,
23, 24, 28, 31, 32, 34 and 43, so rain is now seen from inside them. The two
random numbers this takes are drawn in the order of the DOS program (machine
code at 0x1d1a8a). Modern mode does not show it.

## Three last differences in how creatures think (2026-12)

- A creature that faces north turns to west when its blow asks for a left turn
  (`c_ai.cpp:5437-5478`); it stayed north.
- A creature checks its remembered target without counting steps, mode 2 of
  the way search (`c_1c9a.cpp:9808`), and so forgets it when the DOS game does.
- The question "is there a way to an errand" counts only walls as obstacles,
  mode 3 (`c_ai.cpp:1596`).

The first two were found by, and now agree with, recordings of the running DOS
program. The third was read in the source only. With them a diagnostic version
agreed tick by tick in 227 of 239 recordings; the other twelve were faulty
recordings. The committed version has not been measured side by side yet.

## The view of a waiting step (2026-12)

A step forward or back waits half the walk delay. Until then the original draws
the middle 182 by 110 points of the scene over the whole view
(`c_gfx_main.cpp:254-281`), and so does Firestaff now in the Original picture.
Modern mode keeps the whole view, because it glides by itself.

- A step back is seen from the square behind (`c_move.cpp:301`).
- Pictures are lit by the distances of a half step (`c_querydb.cpp:2447-2473`).
- The far scene of an outside map does not come nearer
  (`c_gui_vp.cpp:414-443`).
- The door the party stands in is not drawn (`c_gui_vp.cpp:3131-3147`).

Twelve such pictures of the running DOS program were compared point by point.
Seven are equal, one more differs only at the edge of a creature, and in the
other four only moving creatures differ. Not compared: rain, thrown things, and
the light in a dark room. The PC, Macintosh, Amiga and FM Towns editions share
this code; only DOS was compared.

## Auras on the champion figures (2026-12)

- Under an Aura of Speed the champion figures tremble (`c_gui_draw.cpp:761-775`,
  `5104-5118`). The source draws the shifts from the game's random numbers,
  Firestaff from its own, so the game itself runs on unchanged.
- The figure above a hand's command list shows the champion's aura
  (`c_gui_draw.cpp:785-797`). The formation figures already did.

Seen on DOS screenshots of Firestaff only, not compared with the original.

## Items seen through a gate (2026-12)

Things on the floor behind a gate are drawn in its hole
(`c_gui_vp.cpp:4683-4725`, `3893-4050`). Three pictures of the DOS program that
differed (map 22 at 3,2 and map 24 at 6,1 and 7,1) are now equal point by point,
and no other picture on the seven maps with such gates changed for the worse.

## Bare hands, woken creatures and shop tables (2026-12)

Differences 100-105 and 107-111 of the comparison with the DOS program. A
diagnostic version matched 210 of 226 recordings; the lists explain the others.

- A champion with an empty hand can punch, kick and shout. The commands come
  from the champion's own entry, class 0x16.
- A creature without a command wakes when it is struck: the source's index is
  signed (`c_ai.cpp:5949`, `c_creature.cpp:566-635`).
- Goods that a shopkeeper lays on a table reach the floor plates under it, and
  goods taken away leave them (`c_creature.cpp:2411-2590`). This starts the
  machine on map 8 that charges things. No recording shows the taking.
- A struck creature turns towards the party (`c_creature.cpp:449`), also while
  a save is loaded.
- The puff of a dying creature is made before its next timer
  (`c_ai.cpp:5487-5528`).
- A creature stops a missile only near the middle of its square, and one
  leaning in from the next square counts (`c_1c9a.cpp:23-150`).
- A push spell makes the creature think again and feel it, and some creatures
  can be pushed onto the party (`c_move.cpp:614-735`).
- Moving a thing follows the live links of its square.
- A flying fireball lights the room, also one from a launcher in a wall
  (`c_item.cpp:1115-1121`, `c_tim_proc.cpp:770-778`).
- A machine that moves an item and changes its charge reads two bits for the
  kind of change (`c_item.cpp:583-585`), and the item generator on map 9 makes
  its item with full charge.
- Three tests of the item pile on map 24 follow the present rules again. The
  Macintosh one was only tried without its opening movie.

## Item icons, small things on the floor and explosions (2026-12)

Item icons (`c_gui_draw.cpp:1307-1510`), read from the source and not compared
picture by picture with the original program:

- Waterskins, charged weapons and worn shields show their level in the sheet,
  in the hands beside the portraits and in chests. The callbacks for charge and
  fit were missing, so they always had their first picture.
- Only the thing in the hand whose commands are shown is drawn as active, and a
  worn thing leaves its first picture. Glowing things keep moving with the clock.
- The command panel always shows the first picture (`skguidrw.cpp:265`).

Differences 95-99 of the comparison with the DOS program. A diagnostic version
matched the recordings:

- A creature standing across the party's way stops the step without a blow,
  unless it is halfway into the square (`c_move.cpp:32-61`).
- A thing taken from the floor no longer keeps its corner in the hand
  (`c_item.cpp:1185`). Five tests expected the old number.
- Small things can be clicked in at least 14 by 11 pixels, and between their
  pixels too (`c_gui_vp.cpp:3816-3892`, `c_events.cpp:962-965`).
- A creature on its target's own square attacks only when it has no way out
  (`c_1c9a.cpp`, m_1C651).
- Explosions light up the room while they last (`c_cloud.cpp:434`, 759).

## Blows, summoning, doors, shops and traps (2026-12)

Differences 78-94 of the comparison with the DOS program, found by firing all
1,700 actuators of the original and by mixed walks from about 45 places. This
version was measured against about 190 recordings and agrees in all points
except 95-99 above.

- A creature's blow falls on the square it chose. A party that has left is not
  hit; a door or another creature there is (`c_creature.cpp:905-1306`). Two
  creatures striking each other come from the source: no recording shows it.
- A creature summons on its own level, not only on the party's
  (`c_1c9a.cpp:5961`).
- A creature in front of a door chooses between opening and other ways as the
  original does (`c_1c9a.cpp:2085-2110`).
- A step into a pit hurts and brings the cries before the new level's weather,
  and a waited step that changes the level runs the timers once more
  (`startend.cpp:783-838`).
- The shop's picture can be clicked on a side wall, and anywhere straight
  ahead; other pictures on side walls only on their solid points (v4
  `skguidrw.cpp:4008-4031`).
- Walking into a heavy creature hurts the party first (`c_move.cpp:509-542`).
- Shooters of type 0x0a send two missiles, those of type 9 real items
  (`c_tim_proc.cpp:1610-1772`).
- An item teleporter moves every item on the square. With its once-only bit,
  it and the item generator fill a container that stands there
  (`c_moverec.cpp:1185-1225`).
- Animated ornaments stop again (timer 0x59), and use the list of their own
  level. Mode 2 floor texts and gates react to messages as in the original.
- A creature that dies on another level gets no extra delay.
- The champion sheet's text shadow lies one row down (`c_gfx_str.cpp:141-161`).
- A held item can be laid down on a quiver (`c_events.cpp:880`).
- Eleven tests that named chests and coins by fixed record numbers now look
  them up, since a load numbers the records anew.

## Gates between levels, invisibility and missiles (2026-12)

Differences 68-77 of the comparison with the DOS program. A diagnostic version
matched 88 recordings by doors, buttons, gates and plates on 25 levels, and so
does this version.

- Invisibility ends. The timer (type 0x47) always lowers the count and asks
  for the champion whose sheet is open (`c_tim_proc.cpp:4110-4123`).
- The 33 pairs of gates between levels take the party through on the first
  step, on a sidestep and on a turn (`c_move.cpp:561-577`, v4
  `skgame.cpp:424-432`). Played with key presses in all four editions.
- Creatures on the level behind a gate see the party where the gate puts it
  (`c_move.cpp:947-1045`, `c_1c9a.cpp:5160-5195`).
- A missile strikes a champion who steps out of or into its square (v4
  `skcore.cpp:12613-12671`).
- A timer that moves the party to another level lets the level load and the
  timers run once more before the weather; a step that waited and ends on
  another level brings the weather twice (`startend.cpp:783-838`).
- Every living champion cries out after a fall (`c_move.cpp:2814-2852`).
- A creature killer plate works when the creature survives the blow.
- A moving door sets bit 10 and leaves bit 12 alone. The v4 text is wrong there.
- A creature that had to wait for room keeps its picture when it arrives.

## Chests, food and creature memory (2026-12)

- An open chest in the hand can be used without the champion sheet. The slots
  belong to the hand that holds the chest (`c_events.cpp:45-65`); Firestaff
  took clicks there only while the sheet was open.
- A chest on the floor opens at its lid lock only (picture 0x48), and the rest
  of it is picked up. On an open chest the inside (0x44) gives or takes a
  thing, and the rest closes the lid (`c_events.cpp:816-917`). Before, a click
  anywhere opened it, so a chest on the floor could never be lifted or closed.
  Played with pointer clicks in the PC, Macintosh, Amiga and FM Towns editions:
  open, put in, take out, close, lift. The coin box was filled and emptied in
  the PC and FM Towns editions.
- Differences 65-67 of the comparison with the DOS program: a champion's place
  relative to the party rounds down (`_2c1d_0300`), the bonus of eaten food is
  taken back by its own timer (type 0x0e), and a creature's found path is stored
  once per round of thinking. A diagnostic version matched 65 recordings;
  this version itself has not been measured side by side.
- `dm2_v1_runtime_set_position` turns the champions with the party.
- Tests that expected older behaviour or fixed record numbers were corrected:
  door button, reflector, saved fireball, wall ornament phases, potion aura,
  lethal defeat, item cache, consumables and the DOS floor chests.
- A scripted search that triggers everything within reach, with endless health,
  gets to Dragoth's level (map 38) in the PC and FM Towns editions. It shows
  that no puzzle blocks the way. It is not ordinary play.

## Spells and throws at creatures (2026-12)

Differences 60-64 of the comparison with the DOS program. A diagnostic version
matched 114 casts and 111 throws beside creatures; this version itself has not
been measured side by side.

- A rune spell flies the way the caster faces, which a blow may have turned
  from the party's direction (`c_hero.cpp:688-721`). As after a throw, the
  party cannot walk into its own missile for four ticks.
- Each spell level the caster lacks draws a number first and asks for wizardry
  after it (`c_events.cpp:2338-2358`). The query draws as well under an aura.
- A throw has 0 to 15 points of luck (`c_querydb.cpp:2257-2262`).
- The throw zones beside a door are as wide as elsewhere: the original tests for
  0x11 where the click stores a tile type (`_121e_0351`). Read in the binary,
  not recorded.
- A shove is taken in before the party's pace is counted down
  (`startend.cpp:831-837`).

## Walking pace and light spells (2026-12)

Differences 52-59 of the comparison with the DOS program, which matched ten
walks and 27 rune spells with a diagnostic version. Measured side by side
afterwards, this version matches the ten walks, the first spell recording, the
five fights and 34 of 35 quiet recordings; the last one needed the shove fix
below.

- A step forward or back waits half the walk delay before the party leaves its
  square (`c_move.cpp:264-300`). An unladen party walks one square every other
  tick; it used to walk one every tick, twice as fast as the original.
- A party carrying more than 5/8 of its limit is slowed
  (`c_querydb.cpp:2175-2235`).
- A step or turn that comes too early is kept, three at most, and tried again
  on the next tick. A step that is stopped empties the queue.
- The weather of a frame comes before the waiting step, the sounds and the
  damage, and the edge of the map is a wall that one can bump into.
- Spell Reflector works on a square without things and keeps its strength in
  the cloud record (`c_cloud.cpp:204-208`). The saved light word follows light
  and darkness spells.

The playthrough test checks the pace in all four editions.

## Fights by the player, and what every edition does (2026-12)

Differences 45-51, from five fights where the DOS program and Firestaff got
the same clicks. Coded here after a diagnostic version matched the program to
the end; this version itself has not been measured side by side.

- What the player does between two ticks is dated with the tick to come, and
  the champions' health, stamina, mana and food come last in the tick
  (`startend.cpp`, DM2_GAME_LOOP).
- An aura of strength, wisdom, dexterity or vitality works until it runs out.
  It used to work for one query (`c_hero.cpp:82-99`).
- A champion strikes where the champion faces, not where the party faces
  (`c_engage.cpp:133-145`). A blow at something fixed that cannot be hurt
  counts as a hit with half the experience and no damage roll.
- The step of a cast missile uses maximum mana, as SKULL.EXE does at 0x1ca84a;
  the SKULLWIN text says current mana.

Checked in every edition:

- Every floor plate and clickable wall face of the 43 levels was triggered
  with the party put in front of it and, where one is asked for, the item put
  in its hand. Macintosh and Amiga change the same tiles, hand and party place
  as PC, apart from things that depend on the moment (moving pits,
  teleporters and random pits) and a few plates that only PC has. FM Towns has
  different puzzles on several levels, which PC cannot vouch for.
- A game saved on any level loads again (part of the playthrough test).
- Dragoth was beaten and the ending followed in PC, Macintosh, Amiga and FM
  Towns. This was no fair play: the party was put on map 38, made very strong,
  and Dragoth was weakened after some rounds.

## Combat, missiles and sound against the DOS source (2026-12)

Differences 12-44 of the side by side comparison with the DOS program, read
against SKULLWIN and corrected. Checked with the DM2 unit tests, the village
playthrough test in all four editions, and 3,000 idle ticks on maps 0, 5, 9,
25 and 38. Side by side with the DOS program, saves 0, 2 and 3 are identical
for 401 ticks and all 32 other quiet recordings to their end.

- Damage to champions: ability shift, 16-bit luck, vitality in the wound
  defense, wounded body parts and poison follow the source, and the random
  numbers are drawn in its order.
- Every type 2 sound row of the GDAT is registered. A sound reaches as far as
  the source lets it, with its delay and volume (`c_sfx.cpp`).
- Creatures cry out when they are wounded.
- Floor texts with use 0x13 and 0x16 bring a dead creature back after a random
  time and use 0x17 makes a noise (`c_tim_proc.cpp`). The timer holds the
  creature's kind in the high byte of its value, as in the four original DOS
  saves, which hold such timers. They were ignored before.
- A new creature on an occupied square hurts the one standing there and pushes
  it aside, party included, is put beside a heavy fixture, or tries again every
  five ticks (`c_moverec.cpp:760-1005`, timer 0x3C).
- A full record pool takes a record from the world
  (`c_record.cpp:544-1074`), so weapon generators and drops go on working in a
  long game. The original DOS saves 0, 2 and 3 have no free weapon record.
  Taking an item from a key hole no longer removes one from another level while
  free records exist.
- Damage wakes a resting creature, lying in wait follows bit 0x20 of the
  level's graphics set the right way round and can end, and a creature that
  changes kind changes its place in the timer order.
- Fixtures such as fountains and altars run their first animation step when a
  message reaches them, on any level.
- Wall texts with use 6 and 7 mark ladders in every edition. A text without a
  GDAT word marks a ladder down.
- Floating is read from bit 2 of AI word 10. Such creatures and flying items
  do not trigger floor plates. An item removed from play releases the plate it
  lay on, and plates left behind act before plates stepped on.
- Missiles lose energy before the door and wall checks. Their damage uses the
  high half of the energy byte and the final maximum of `c_move.cpp:2072-2084`;
  poison bolts poison with full energy.
- Area spells hurt the second creature on a square by half and work on other
  levels than the party's.
- Creatures that may enter the party's square do, and pushing a creature uses
  the strength of all living champions against its weight.

## Creature rules measured against the DOS original (2026-12)

The DOS program and Firestaff were run side by side from one saved game with
the same seed, and every record, creature slot, timer and random draw was
compared per tick while the party stood still. Eleven differences came out of
that and are corrected here. The corrected version has been through the village
playthrough test in all four editions and the DOS creature, timer and save
tests; the side by side measurement has not been repeated with it yet.

- Creatures on other levels than the party's think at a quarter of the speed
  (`c_1c9a.cpp:5597-5623`). They acted at full speed.
- A creature that is hit does not become faster in a long session. Creature
  slots keep a 16-bit timer index, so occupied indexes are not reused and the
  counter wraps (`c_timer.cpp:235-257`).
- A dead creature gives its slot back (`c_moverec.cpp:690-698`).
- A creature that falls or jumps to a level whose creature list lacks its
  kind is removed after dropping its things (`c_moverec.cpp:520-540`), which
  also starts the timer for its successor. Generated creatures follow the same
  list, so tests that change a creature's type have to add the kind to the
  level (`tests/dm2_test_allow_kind.h`).
- Generated creatures start with word 8 at 0xffff during the move and 0 after
  it, and with only the direction in word 0x0e (`c_dballoc.cpp:1187-1242`).
- Readiness is drawn once per think, a turn step always succeeds, and events
  sent by actuators carry their actor (`c_tim_proc.cpp:4332`).
- Creature slots made while loading draw from the saved seed.
- A save that already counts the reserved missile and cloud records does not
  grow by the same reserve on each load.
- With the party standing still for 6,000 ticks on maps 0, 5 and 20, and until
  it died on maps 25 and 38, every creature with a slot kept a think timer,
  except the shopkeeper and the display tables, which wait for a
  message as in the source (v1e0570).

## The Macintosh, Amiga and FM Towns editions (2026-12)

`test_dm2_v1_dos_new_game_playthrough_real_media` runs against all four
editions: New Game, a champion recruited, the key and the door, fights, the
walk to the village, buying and selling, with ordinary clicks, steps and
health. Everything after the village is untried there. Every square of every
map was also drawn in four directions without a refused frame (about 17,400
views per edition). Saving, restarting and loading was tried by hand-written
clicks in each edition.

- All editions use the PC interface route. Their rectangles and mouse tables
  are the same. The world is converted to PC word order when it is loaded;
  Macintosh and Amiga GDAT data stays big-endian.
- FM Towns (GDAT version 4) keeps one shared creature animation item in
  INTERFACE_GENERAL/0 instead of one per creature. It is laid out as the
  version 5 entries when the file is opened (`v0/dme.h:1893`,
  `v4/skcrture.cpp:1354-1366`, `1619`). Creatures there used to stand still
  and took no damage.
- Picture offsets: x -32 means the offset is in the image offset entry, or 0
  without one, and y -32 is 0. About 800 pictures per edition were placed
  twice as far off, or 32 pixels off.
- Japanese text uses the letters in GDAT category 0x1C (`skgdat.cpp:546`,
  `sktext.cpp:458`): commands, item names, signs, shops, scrolls, messages and
  the save dialogs.
- The load dialog over the Amiga and FM Towns title screen uses the interface
  palette.
- Eating and drinking at the mouth on the champion sheet did nothing in any
  edition, PC included, unless a hand's command list was open. It now feeds
  the champion whose sheet is open (SKULLWIN `c_hero.cpp:3053`, v1e0976), and
  health and stamina stop at their maximum afterwards (`c_hero.cpp:3319-3331`).
  Potion types 0-31 were given with the pointer in all four editions with the
  same result; the playthrough test drinks from the first waterskin.
- The closing animations play after the credits picture: ENDA on Amiga and END
  on FM Towns, then the start menu. They were started by a debug command, not
  reached by playing. Macintosh plays Ending.MooV when it is installed; no
  copy was available, so that is untested.
- The Macintosh song clock restarts when New Game enters the dungeon.

## Viewport compared with the original program (PC DOS, 2026-12)

3,077 views on 44 maps, party standing still on SKSAVE0, captured from the
original program in DOSBox and compared pixel by pixel with Firestaff at the
closest time of day. Views on a creature's own tile were left out. At first
943 were identical. The following was corrected from `SKULLWIN` and the count
rose to 2,289. What is left in the views looked at by eye is nearly all
creatures that had moved and pictures caught in another animation step. The
captures hold original art and are not in the repository.

- Mirrored walls use the mirrored cell's picture, and door jambs swap sides
  together with the walls (`c_gui_vp.cpp:666-684`, `2390-2445`).
- Stretched and clipped pictures sample the same source columns and rows as
  the original, and a clipped door panel is cut instead of squeezed.
- Pits, pit roofs and stairs use the picture's own offset. Stairs and the
  second layer of wall ornaments follow the light.
- Solid rock outside the map (tile class 7) draws nothing.
- A closed trick wall stops torchlight and sight only when its bit 2 is clear.
- Walls, hedges and trees behind nearer walls are left out as in the source
  mask at `c_gui_vp.cpp:1705-1846`.
- Wall ornaments, creatures and trees are drawn four squares away.
- Doorways seen from the side, doors with a button beside the middle lane or
  three squares away, and the light and button size of distant doors.
- Gates between maps: the direction bits 10-11 of the teleporter, the picture
  mirrored twice, solid rock beside a gate drawn as wall, and gates whose
  second type 0x27 record carries a number from the other map's list.
- Text boards on walls (four in the game: the pump, the reflector practice,
  the boiler and the furnace), which were missing altogether.
- Windows show what is behind them, and side ornaments in the outer lanes get
  the width the picture asks for (words 0x14 and 0x15).
- The shop's glass, coin row and signs; goods on the floor of a shop square
  stay hidden. A door's strength, sound and look follow its map word 0x0e.
- Daylight after loading a save follows the time of day at once.

Thrown and shot items are drawn in flight (`c_gui_vp.cpp:3458`
DM2_DRAW_FLYING_ITEM). Seen in play after throwing a shield, a sword, an axe
and a rope from SKSAVE0; not compared with pictures from the original program.

## From New Game to the ending (PC DOS English, 2026-12)

A scripted player clicked the original interface and took real steps through
the original dungeon, checked against SKProject source (`SKWINSPX/src/v4`;
`SKULLWIN` decides where they differ).

Played with ordinary health:

- New Game, Torham, recruiting three champions, the village, buying and
  selling, fights, spells, the sun and moon gates, maps 14, 15, 27, 33, 39.
- Saving in the character sheet and loading again. Every champion dying, and
  the restart menu.

Played with health, stamina, food and water refilled each step:

- The castle from map 9 up to map 3: valves, levers, bellows, the machine, the
  crystal, the Zo gate, the moving platforms of the void (map 38) and Dragoth,
  beaten in melee over 41 saved and reloaded rounds. His death runs actuator
  0x12, the closing movie and the credits picture.

Started from a placed party or a debug command only:

- Bones laid on the altar in map 22 bring the champion back (cloud, rising
  bones, then the champion). The bones were picked up by clicking, but the
  party was moved to the altar.
- Saving and loading once on each of 43 maps.
- The closing movie of the French and JewelCase editions.

Faults found and fixed on the way include: tiles and plates that never fired,
the arrival and departure sensors (0x21) of 20 maps, death messages sent to a
masked-off tile (so the ending never came), saves with more than 120 timers or
made in the void that would not load, ground-stack slots that leaked until
items and creatures could no longer move, custom door buttons painted over by
the door frame, a command panel left open by loading, and a JewelCase edition
that took no mouse input. Fireballs and clouds did too little damage, a
potion rule that is not in the source was removed, a blow struck right after
loading did nothing, and a champion now dies correctly when no slot is left
for the bones.

## Other editions looked at (2026-12)

- Macintosh: 8-bit pictures with header row 31 are decoded, which left many
  maps black before, and the view and status panel use the right colours.
- Amiga: the quiver has no container picture, so a click picks it up.

## 2026-12 gameplay audit

These follow SKProject source (`SKWINSPX/src/v4`, checked against `SKULLWIN`
and `SKWINDOS` where they differ). `TODO-dm2.md` lists what remains.

Items marked (DOS) have also run in the original DOS English dungeon, loaded
from its SKSAVE0-3 saves. The creature checks changed the type of one saved
creature and watched the party's health and position; the trap checks fired
each wall shooter with the party in front of it. Everything else was compared
with source only. Nothing was compared with the original executable.

- Party movement uses `IS_TILE_BLOCKED` for doors, trick walls and pits.
  Running into walls, doors and heavy creatures hurts, and doors can break.
- Spells use the source mana cost, failure and power rules.
- Item teleporters and capture actuators read the actuator's own tile.
- Creatures keep thinking when no action fits, turn step by step, obey their
  own tile mask, attack at range, cast, steal, press door buttons and bash
  doors. They regenerate or decay by AIDefinition byte@3.
- (DOS) Creatures choose goals and carry them out with the state machines of
  the PC DOS version (`SKULLWIN/c_ai.cpp`, `c_1c9a.cpp`, tables from
  `mdata.c`): they look for a way around obstacles, keep their distance, go
  back to their post, flee from missiles, steal, pick things up, use walls and
  ladders, trade, transform and summon. All 88 creature types ran for 1,200
  ticks on four saved maps, which used 25 of the commands. Covered by
  `test_dm2_v1_dos_creature_behaviour_real_media`: walking on after a tile
  whose record chain is shared, stealing, and dying.
- (DOS) A creature whose wounds are fatal dies through its own death command.
  Before this it could stay at one hit point.
- (DOS) Creature melee hurts and pushes the party. Creature spells and thrown
  items travel by tile quarters, hit champions, doors and walls, and explode
  or drop there. Attack counts and the push rule follow `skcrture.cpp`.
  Covered by `dm2_v1_dos_creature_attacks_party_real_media`.
- (DOS) Wall shooters send their missiles away from the wall. Before this the
  missiles got the wrong direction and timer link and never moved. Covered by
  `dm2_v1_g1_record_graph_diagnostic_real_media`.
- (DOS) Champions can die on a tile that holds an explosion, and creatures can
  enter a tile whose last item has been removed.
- Torches burn down, champions die on every platform, and food and drink work
  on all recognised editions except Mega CD.
- Pits and teleporters that open under the party, creatures or items move
  them, with fall damage.
- Actuators: percentage relay, item generator, creature direction, ladder
  text pair, single-start tick generator, and The End.

## Undistorted Modern output at 4K, 21:9 and 32:9

DM2 Modern keeps the original 8:5 proportions at every selected size, from
the title page to the game screen. On 21:9 and 32:9 the 3D dungeon goes on
beside the page, with its creatures, items, doors and wall pictures.

## Modern dungeon view in 3D

DM2 Modern draws walls, floors, ceilings, stairs, pits and alcoves as geometry
with one torch, and places the pictures of the V1 renderer at the depth of
their square. Masonry, caves, hedges with grass and the battlements have
their own look. Light and color follow the game. Pillars, furniture, trees,
machines, the gateways between maps and nearly all of the wall pictures are built as geometry. Every living creature is a moving 3D body: six use the
DM1 and CSB models, the others models of their own. All items but one are 3D, lying
and thrown: DM1's models, models of DM2's own, and 77 that are built from code. Covered by `dm2_modern_gl`
and `dm2_modern_original_unchanged_real_media`. Original frames with the
recorder off and on were the same on every open square and direction of 44
maps of the DOS English edition, except for the random teleporter sparks.
Steps and turns glide for 180 ms while the game itself has moved at once.
Alcoves beside the party are openings, not black pictures. The capture tool
starts Amiga, FM Towns and French DOS too, and their 3D views were compared.
The Macintosh edition was drawn on all 44 maps. Ten kinds of still figures are
sculpted models. The still parts of a view are kept between frames.
380 views from all 44 maps were compared with Original by eye and the most
visible differences corrected.

See [DM2 Modern dungeon view](docs/dm2/dm2_modern_view.md).

## Experimental world-space DM2 doors

The opt-in `FIRESTAFF_DM2_V2_GPU_WORLD_DOORS=1` path binds complete
mounted panel textures to depth-tested world leaves. It checks the accepted
frame and source identities before drawing, and retains V1 when binding
fails. Split panels require complementary source halves. The source-binding
test passes through CMake/CTest. GPU depth and
DOS New Game motion checks passed with in-memory door states 1–4.
Matched DOS perspective, lighting, continuous motion and physical frames
remain unverified. The default preview is unchanged.

## Aura of Speed command

The CMDSTR action 9 dispatcher now updates the same capped source speed
byte used by spell casting and movement. Retail commands can omit WHERE
and damage type. A DOS saved-session test invokes the command directly,
checks the minimum increment, saturation and tick decay, and fails on
the previous runtime. Natural hand-slot selection remains unverified.

## Pending movement during sleep

The source keeps the pending push/pull countdown in the awake branch
(SKWINDOS/dm2byf.cpp:6209-6236). The runtime now leaves it unchanged
while sleeping and resumes it after waking. A DOS New Game regression
uses the mounted creature and tile chains with a seeded countdown.
It passes with the guard and fails without it. The fixture bypasses
pointer selection and lifting, so it does not prove that route.

## Modern door record word order

The live scene reads DB0 door flags through the mounted dungeon's
source-word reader. The previous direct little-endian read could assign
incorrect door types, opening directions and buttons on big-endian editions.
The source compiles with strict warnings and the DOS live door capture
remains valid. Matched big-endian live-door rendering still needs verification.

## Source item-type helper

The SKProject compatibility setter now also replaces item-type bits in
source word order. Its focused helper test covers both byte orders for
DB5, DB6, DB8, DB9 and DB10. The previous helper fails the new checks.

## Item type replacement

The shared record-pool setter now replaces the type bits in source word order
for weapons, clothing, potions, containers and miscellaneous items.
The regression exercises nonzero old types in both byte orders. Spring flask
conversion now uses this setter and synchronizes the dungeon record mirror.
The DOS spring media test exercises flask conversion. A big-endian spring
interaction still needs an original-media integration check.

## DOS sound dialog background

The sound dialog now draws the retail GDAT dialogue picture before its
controls, following SKWINDOS/dm2byg.cpp:4492-4507. The DOS media fixture
compares the rendered background against decoded source pixels while
allowing for the overlaid controls and text. It also checks the label area
against the source picture. Matched executable captures remain open.
Enter now closes the dialog through the source 0xDB action. The fixture
checks both Enter and the existing Back adaptation.
The source dialogue bitmap is 224×136. Rendering and hit testing now
translate between that bitmap and the screen viewport. The fixture also
checks that the status area remains unchanged when the dialog opens.

## DOS sound dialog control count

The sound dialog draws eight controls per bank, following the predecrement
loops in SKWINDOS/dm2byh.cpp:4678-4700. The retail-media option fixture
checks that the following label area retains its underlying pixels.
The previous nine-control loop fails this check with zero unchanged pixels.
Matched DOS executable captures of the complete dialog remain open.

## DOS redraw queue rotation

The event interpreter now requests the source queue update after a successful
opcode-6 rotation, following SKWINDOS/dm2bya.cpp:6850-6879. A full queue
retains the opcode without requesting the update. The focused input test
checks both the blocked and resumed paths. Live input still needs to own
the event clock and queue lifecycle.

## New-game pending damage reset

The new-dungeon reset clears the previous party's pending v1e0bb0
damage and character-sheet option bits alongside the injury masks.
The DOS wound fixture now seeds all four pending slots and verifies
the reset clears them before another session is loaded.

## DOS event image color keys

Opcode 7 now passes the signed transparent-color operand to the image
callback, preserving -1 for an unkeyed blit. The focused test exercises
the negative key and source GDAT argument order.

## DOS hand-panel event ownership

Opcode 9 now consumes its mask without drawing when no source hero
owns the hand panel, following SKWINDOS/dm2bya.cpp:6909-6935.
The callback receives the resolved hero index. The focused test covers
both an owned hand and an absent owner.

## DOS option scripts and original pictures

The DOS resume fixture now advances the source option scripts through
the event clock and applies opcode 13 to the selected runtime hero.
It checks each resulting mask against retail GDAT option pixels in
both sound modes and checks the six-unit delay. Terminal UI and queue
callbacks are not bound to live input by this fixture.

## DOS option event script selection

SKW_TRANSMIT_UI_EVENT maps 0x0B/0x93, 0x8E and 0x8C to
table1d3efd offsets B1, B6 and BB. The compatibility resolver retains
the source option masks, six-unit delays and terminal queue/UI opcodes.
The focused test checks all four event IDs and rejects unrelated IDs.
Live dispatch still requires the source click queue and flag lifecycle.

## DOS event clock gate

The compatibility event clock now follows SKW_1031_111e
(SKWINDOS/dm2bya.cpp:6804-6821). It subtracts elapsed time before
checking mouse and event blockers and resumes the retained cursor when
the delay expires. The focused test covers partial and excess elapsed
time, each blocker, and terminal execution. The live input loop still
needs to own the clock and its source flag lifecycle.

## DOS character-sheet option mask owner

The runtime now owns v1e100c option bits, admits opcode-13 updates only
for a selected sheet, and clears the bits when selecting a champion,
following SKWINDOS/dm2byf.cpp:4533-4537. The existing full-frame renderer
combines these bits with the sound-mode bit. A DOS original-media fixture
checks both sound modes, all four option bits, retail pressed-picture pixels,
and the selection reset. The fixture injects the mask directly. Live source
script scheduling and v1e101c incremental redraw ownership remain open.

## DOS event interpreter character-sheet options

SKWINDOS/dm2bya.cpp:6968-6990 assigns opcode 13 to an option-bit
update and selected-hero refresh, opcode 14 to the guide, and opcodes
15/16 to three dialogue parameters. Opcodes 2 and 3 set flags without
consuming operands. Queue, UI, image, squad, hand, spell and command
opcodes 4–12 now use their source operand sizes and callbacks. The
compatibility interpreter now
consumes their source-sized operands and dispatches the corresponding
callbacks. The focused input test checks chained operations and the
no-selected-hero case. Live event-script ownership and matched DOS
character-sheet presentation remain open.

The interpreter now executes terminal opcodes before clearing its cursor.
A retained cursor advances across source instruction slices and retries
a blocked queue or UI instruction. Tests exercise the DOS guide sequence
at table1d3efd + 0xc0 and the option sequence at +0xb6, including the
six-tick delay operand. The caller must own scheduling and delay state.

## Experimental DM2 world door leaves

The scene adapter now derives provisional unit-cell leaves for horizontal
splits and vertical lifts from source-bound door states. The GPU panel pass
accepts their world centers and normalized image crops and tests against
scene depth. The offscreen depth fixture checks both opening directions,
front/rear occlusion and keyed pixels. A mounted DOS door identity is also
checked with state overrides. The live preview still uses its source-projected
door compositor. World dimensions, source image reprojection and continuous
motion need matched original-executable evidence before live adoption.

## Experimental DM2 door panel volume

The opt-in GPU preview can render partially open and closed door panels as beveled, extruded
meshes with source-selected face textures and PBR lighting. The panel retains
the V1 visibility mask and source projection. Frames, buttons and destroyed doors still use the indexed display pass. Enable
`FIRESTAFF_DM2_V2_GPU_DOOR_VOLUME=1` alongside the experimental GPU preview.
A DOS map-7 GPU readback exercises both modes and a creature in the same frame.
A DOS map-2 fixture checks states 1 through 4 with source-batch readback and
separate isolated panel lighting readback. Mesh tests check bounds, UVs and
normals. World-space placement, physical frames and continuous opening motion
remain unverified.

## Experimental DM2 door display pass

The opt-in GPU preview can now draw source-bound door panels, frames and
buttons for eligible indoor frames. It clips source texels against the accepted
V1 frame to preserve nearer scenery. The mounted DOS door fixture exercises
GPU readback and checks the visible door pixels against V1. This is a
screen-space source display pass. A DOS map-7 fixture also verifies combined GPU door and creature passes
with readback before and after the creature draw. Physical door meshes and
matched original-executable captures remain open.

## DOS fatal menu source layout

The DOS party-wipe menu now draws into the source viewport using GDAT palette,
font and expanded rectangles, including the no-picture background path in
SKWINDOS/dm2byg.cpp:4409-4540. Pointer choices use the source text rectangles.
The authentic DOS SKSAVE in-memory lethal fixture checks background and glyph
pixels and the Quit pointer route. Natural lethal gameplay, hover and fade
behavior, and a matched original-executable frame remain unverified.
The same fixture checks that clicking outside the menu is ignored and that
Restart without a selected save exits without advancing the dead party.

## Pending wounds on defeated heroes

The read-only source hero receipt now exposes pending damage separately from
the displayed wound. An in-memory DOS SKSAVE fixture seeds a defeated hero
with a pending wound and a living companion. The next live tick clears the
pending wound and preserves the displayed wound without a party wipe.
This verifies the clear-before-HP-check order in SKWINDOS/dm2bya.cpp:3037-3041.
Natural revival and matched executable timing remain unverified.

## HMP subtrack end boundary

The HMP inspector now stops at each end-of-track meta event, ignoring
remaining chunk bytes. WildMidi's src/f_hmp.c end-of-chunk handling provides
an independent format reference. A synthetic padded subtrack regression and
the local DOS GDAT inspection pass. This does not enable music playback.
A diagnostic pass over the retail corpus found nonstandard controller values
in all 30 streams. Their device and branch semantics remain unresolved.

## DM2 DOS sound option output levels

SKWINDOS R_5BFB and SKULLWIN DM2_SOUND3 assign separate SFX and music levels.
Restoring a session and changing the DOS dialog now update the runtime SFX
queue level and the music backend gain. Host music volume remains independent.
The authentic DOS M11 regression clicks both controls and checks composed
music gain at two host volumes. The SFX backend now applies the source level using SKULLWIN/c_sfx.cpp's
gain formula after spatial attenuation. The regression checks gain arithmetic.
Audible output and source music stop/restart behavior remain unverified.

## DM2 DOS restored character-sheet mode icon

SKProject `c_savegame.cpp:859-860` unpacks `w_28` into option modes
`v1d26a0/2`; `dm2bye.cpp:955-1015` presses the first CHARSHEET option when
both modes are zero. Firestaff now carries those two modes through the
GAME_LOAD candidate and runtime and selects GDAT image `0x12` or `0x11`
accordingly. An authentic DOS SKSAVE1 in-memory fixture verifies the saved
mode decode and compares normal and pressed retail icon pixels after separate
candidate commits. It does not prove a natural mode change, opcode-13 option
flags, or a matched original-executable frame.

## DM2 DOS New Game wall-ornament phase parity at map 0 (1,3,N)

The DOS WALL_GFX selector now advances four image fields per animation frame,
matching `SKWINDOS/dm2byf.cpp:3690-3783`'s summary high-byte and side/front
field offsets. Firestaff previously selected a full cyan machine front image
for a cave side wall every four ticks. A matched local DOS executable capture
at map 0 `(1,3,N)` stayed stable over 20 idle seconds apart from three pixels;
the pre-fix Firestaff frame changed 13,066 viewport pixels in one tick. The
new authentic-media four-phase regression passes with nine differing pixels
total across phases 1–3. The existing wall-ornament material gate and full
DOS New Game gate pass. This verifies the reported pose and phase sequence,
not every wall graphic or later dungeon scene.

A follow-up original-media regression walks five normal forward inputs from
New Game `(1,8,N)` to `(1,3,N)`, checks all five accepted viewport frames,
then samples four idle phases. Both the walked and direct-pose paths change
only nine viewport RGB pixels total across those phases. This closes the
movement-route gap for this exact pose; it does not identify the later
photographed foreground fragments or establish all-pose visual parity.

The authenticated FM Towns New Game path also walks the five normal inputs
from `(1,8,N)` to `(1,3,N)` and samples four indexed viewport phases. Its
largest phase difference is 113 of 30,464 pixels, below the focused test's
512-pixel large-flash gate. This covers the installed FM Towns edition's
early corridor in Firestaff, not an aligned original-executable comparison
or palette changes outside the indexed viewport.

## DM2 physical Escape stays in the tested dungeons

The physical Escape key no longer invokes Firestaff's Return to Launcher
action during active DM2 gameplay. An open character sheet still receives
Back, and the explicit host Back command still returns to the launcher. An
authentic DOS New Game CLI regression proves Escape followed by a forward
step remains in the same live session; the DOS return-to-menu rescan passes
with explicit Back. A separate normal SDL event-loop regression sends the
same key sequence after the DOS intro and verifies the party reaches
`(1,7,N)` while DM2 stays active. The DOS source's exact Escape event
mapping remains unverified.

The normal SDL regression also clicks the authenticated DOS portrait
rectangle at `(1,1)` to open CHARSHEET, presses Escape to close it, moves
forward to `(1,7,N)`, and then presses Escape again in the dungeon in the
same session. This covers the two adjacent physical-key contexts in one
original-media run, not the original executable's precise key mapping.

The bare `--game dm2` AUTO route selects the authenticated FM Towns media
from this machine's complete local corpus. Its normal SDL loop now also
checks Escape followed by a forward step after the source title and New Game;
the party remains active at `(1,7,N)`. This covers the reported direct CLI
launch shape; Amiga and Macintosh Escape routes remain unverified.

## DM2 DOS already defeated hero wound consumption

The live pending-damage pass now clears a queued wound for a hero whose HP
is already zero. This follows `SKWINDOS/dm2bya.cpp:3037-3041`, which clears
`v1e0bb0` before reading the hero HP. The original-media startup damage gate
passes after the change; it exercises surviving heroes, so a direct dead-hero
runtime fixture remains open in TODO-dm2.md. Lethal defeat itself is still
unimplemented.

## DM2 V2 viewport destination and presentation hook

The opt-in live GPU renderer now retains one owned CPU wall batch across
accepted DM2 frames. A V1 same-frame identity query validates current panel
pixels and local palettes without copying them; the cache also compares the
map token, plan, selected crop/geometry, full RGB8 palette and color key.
The DOS New Game fixture proves that 11 wall snapshot allocations are reused
on the next accepted frame, and that RGB palette and color-key changes rebuild
the batch while a stale frame is rejected. The default-off build and focused
GPU CLI test pass, as does the full DM2 New Game original-media gate. The X11
tick-100 New Game screenshot is byte-identical to the prior uncached capture
(64,000/64,000 RGB pixels). Full frame-time improvement
has not been measured, and the 11 GPU panel draw passes remain.
The optional `--v2-live-wall-batch-bench-only` authentic-DOS diagnostic repeats
the same accepted wall frame 200 times. Four local runs took 23.54–24.11 ms
uncached and 7.11–7.13 ms with the owned CPU batch reused. This measures the
CPU capture transaction
only; it excludes GPU texture comparison, draw passes and full-frame timing.

The offscreen GPU M11 viewport regression now recreates the SDL renderer
after a presented preview frame, then queues and presents a new scene on the
new renderer. It checks an unchanged pixel outside RECT_7 and a wall pixel
inside it. This verifies preview resource reinitialization in that offscreen
path; a renderer restart during live gameplay and gameplay parity remain open.
The same synthetic recreation test passed with `SDL_VIDEODRIVER=x11` and the
GPU renderer. An authentic DOS New Game X11 launch reached map 0 `(1,8,N)`
at tick 100, logged an active opt-in preview and wrote a 320x200 renderer
capture; the existing real-media GPU CLI regression also passed. These checks
do not include an in-game renderer recreation or matched DOS executable frame.

The accepted DOS New Game wall frame can now copy each consumed wall panel
into a V2-owned buffer. The same-frame API checks frame generation, map token,
palette, wall-plan identity, selected source cell, bounded decoded pixels and
the source crop/destination receipt. An original-media test copied all 11
consumed panels and rejected a tampered or stale frame receipt. Each panel
can also expand into owned RGBA pixels using the current indexed RGB palette,
local IMG3 palette and raw source color key. The same DOS test checks every
expanded pixel. This proves the panel material handoff, not a 3D face
projection. The optional SDL GPU path now uploads an owned wall RGBA snapshot
to an sRGB sampled texture through the same bounded transfer as door images.
An accepted DOS New Game wall test frees its V1 command copy before upload,
then downloads the GPU texture and compares every byte with the owned
snapshot. The existing authentic and synthetic door upload tests, the live
GPU preview, and full New Game regression pass locally. An opt-in wall-panel
pass now uses integer texel fetch for the accepted crop, destination rectangle
and mirror flags. A DOS New Game test renders all 11 accepted panels
individually, downloads each 224x136 target and compares every pixel with the
source crop/mirror formula, including transparent pixels and the clear region.
The first panel is also rendered after freeing its V1 copy. A second DOS
New Game test retains all 11 owned snapshots, frees the V1 copy and draws
them in SKProject's far-to-near wall order. Its GPU readback matches an
independent CPU wall-only composite at every pixel, including overlapping
panels with different colors. This verifies screen-space wall sampling and
wall-only composition. Binding the material to a projected 3D wall face,
the interleaved object/nearer-wall redraw order, depth,
normal/roughness maps and matched original-executable frames remain open.
The V2 live wall-batch API can now capture all accepted panels into one owned,
source-ordered transaction. A DOS New Game test verifies its 11-panel mask,
frame identity, increasing SKProject draw passes, unchanged RGBA content after
the next V1 frame, and rejection of a tampered or stale receipt. A separate
offscreen test hands that production batch to the GPU wall-only compositor
after the V1 frame advances and matches the CPU pixel oracle. The batch is
not yet consumed by the live preview renderer; it does not change gameplay
or resolve the photographed dungeon artifacts.
The normal `FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE=OFF` DM2 V2 library also
builds locally with the packaged dependencies; the GPU uploader remains in
the opt-in library.

An experimental M11 route now embeds the prototype scene shaders, captures
the read-only live scene after an accepted DM2 V1 frame and submits its mesh
through the retained GPU owner before normal indexed presentation. An explicit
environment flag and V2.1 mode gate this development preview. The normal
path retains V1 gameplay, dungeon pixels and HUD; unsupported renderers fall
back to it. The offscreen GPU test exercises the embedded shader queue and
one-frame composition; the DOS New Game original-media regression still
passes. A software-renderer fallback check and a separate experimental-option-off
build and viewport test also pass.
An original-media DOS CLI probe now reaches the first accepted New Game runtime
frame at map 0 (1,8,N) and confirms the GPU preview became active; the same
probe on SDL software reaches runtime without activating it. A real-window
capture and visual parity are not established. The on-demand screenshot path
now reads SDL's presented output for this preview. A local paired DOS New
Game capture differed in 30,085 of 30,464 viewport pixels between GPU and
software while retaining the source HUD, and the CLI regression requires at
least 1,000 viewport pixel differences. This verifies the overlay reaches
captured output, not that its geometry matches DOS.
The optional GPU scene now clears uncovered pixels to transparent and its
same-device wrapper alpha-blends over the accepted indexed V1 frame. The
offscreen test checks a retained V1 pixel inside RECT_7 while a 3D cube is
drawn. A subsequent DOS New Game paired capture retained 6,685 of 30,464
viewport pixels exactly and changed 23,779; a local visual inspection shows
source cave art around the provisional 3D cubes. This proves composition,
not geometric or material parity.
The optional mesh draw now omits the camera cell and cells behind it; the
camera-cell cube had crossed the near plane and covered the left cave wall
with a large flat face. A fresh same-command DOS New Game pair retained 14,947 of
30,464 V1 viewport pixels exactly, up from 6,685 before the draw change;
pixels outside RECT_7 were identical. The offscreen GPU test checks that a
camera-cell cube leaves the indexed view visible while a forward cube still
draws. This removes one provisional geometry artifact, not the remaining
flat cubes or the user's later photographed dungeon fragments.

An opt-in GPU-renderer test now draws the existing 3D scene on M11's own
SDL GPU device, wraps its color target without CPU readback and presents it
once through the dungeon rectangle. The offscreen run exercised the GPU
renderer rather than taking its skip path; boundary, HUD and one-shot checks
passed. The optional frame owner retains the scene, sampler-capable target
and wrapper on that device and releases them before renderer shutdown. This
proves same-device texture interoperability and resource ordering in the
test path.

The optional live scene captures the mounted `RECT_7` identity and hash without
retaining its borrowed pixel pointer. A DOS New Game original-media check
matches its 224x136 rectangle at (0,40) and the mounted receipt hashes. M11
can present a same-renderer SDL texture over that rectangle for one frame;
an offscreen test confirms viewport pixels, HUD exclusion, unchanged indexed
framebuffer and one-shot consumption. The full DOS M11 New Game test and
mounted DOS GPU door material/render tests pass locally. This establishes a
composition boundary, not a playable V2 GPU dungeon.

## FM Towns sleeping-squad live frame verification

The FM Towns M11 New Game original-media test passes its live sleep/wake
overlay check with the local retail archive. It verifies source-mask pixels,
preserved pixels and an admitted runtime frame. The first unconfigured run
skipped; the configured original-media run passed. This does not establish
an aligned original-executable frame match.

## Macintosh inventory and held-chest icons

The inventory and held-chest paths now use the shared source icon blitter
with Macintosh C4 local and C8 direct color indices. Focused source-slice
raster and data-free tests passed. Full original-media M11 integration and
normal Macintosh item-survey parity remain open.

## Macintosh high-bit inventory handle

The retail Mac map-24 pickup has record handle `0xa01d`, whose upper bits
encode orientation. The runtime previously treated its signed 16-bit value
as an empty inventory slot, breaking the public slot swap and item picture.
Only `0xffff` is now treated as empty by the source inventory getter,
snapshot copy and icon lookup. The original-media M11 test moves the retail
item into slot 4 and back through pointer clicks, verifies the session
snapshot, and compares 90 opaque icon pixels with the authenticated Mac
GDAT image and palette. This proves that C4 case and transaction, not the
other slot/item variants or a matched original-executable frame.

The generic source click-slot adapter previously rejected the same valid
handle because its signed `i16` representation is negative. SKProject
`SKULLWIN/c_events.cpp:45-120` compares item links with `0xffff`; the
adapter now does likewise in item-fit, take-object and equip callbacks.
Using the original Mac item-fit table, the M11 test admits slot 13, places
`0xa01d` through the source helper, and takes it back with no lost handle.
This verifies the helper transaction, not the Macintosh UI route or a
matched original-executable input trace.

## DOS potion fixture owner correction

The corrected SKSAVE2.BAK decode places the original empty-flask record
`0x2000` in hero 0's hand slot 0, not hero 1's slot 9. Twelve private
candidate potion tests now verify that owner before moving the unchanged
retail record into the cursor. All twelve focused DOS original-media tests
pass, covering ability, HP/injury, stamina/mana, aura, water, antidote,
empty-flask rejection, item fit and M11 mouth routing. The fixture edits
do not establish natural potion acquisition or original-executable timing.

## DOS oriented empty-flask spell

SKProject `SKWINSPX/v5/skgdtqdb.cpp:1511-1535` finds an empty DB8 flask
through the orientation-masked record handle; `skevents.cpp:2371-2402`
turns that record into a potion. The runtime class-2 callback previously
passed a null receipt to a query that requires one, so spell casting could
not identify even an ordinary empty flask. It now supplies the receipt and
checks its validity. Potion admission and transformation treat only `0xffff`
as an empty hand, preserving oriented handles.

A private candidate derived from retail DOS SKSAVE2.BAK boosts spell resources
in memory. The test casts YA YA BRO with both the original `0x2000` possession
handle and an oriented `0xa000` handle in separate candidates. Both casts
spend mana and RNG, clear runes, retain their handles in inventory and the
session snapshot, and change the original DB8 record's class-2 value and
bytes. The source `DM2_REMOVE_POSSESSION` / `DM2_EQUIP_ITEM_TO_HAND` sequence
also runs before and after the record change. The retail flask weighs 1 and
the source-encoded potion weighs 3; both fixture cases recompute the hero's
equipped load from the authenticated inventory and update it from 232 to 194.
SKProject `skevents.cpp:2393-2396` narrows the power byte and ORs it into
the DB8 word after setting the item type. The original DOS record becomes
`1e 0c` at bytes 2–3. A separate private candidate sets the record's high
flag and verifies that the cast retains it as `1e 8c`. The old overwrite
lost both the potion class and the flag.
The private fixture clears the saved cursor item, and the original saved load
does not equal the equipped-record sum. This is a source-weight-walk
postcondition, not a 1-point saved-load delta.
The existing no-flask failure, DOS spell flow, DOS New Game, and Mac
inventory original-media tests also pass. This does not prove a natural
campaign cast, Macintosh spell behavior, or original-executable parity.

## DOS character-sheet option pictures

The inventory panel now draws the five source GDAT option pictures in
their normal state and suppresses the three source-hidden options while
a recruit is pending. Original DOS image and rectangle checks passed.
The current linked DOS M11 New Game original-media test passes its five
normal-option pixel checks. Recruit-pending suppression, pressed-state
transitions and an original-executable matched frame remain open.

## DOS character-sheet Sleep and Wake pointer route

The source DOS inventory rectangle `0x8234` now dispatches Sleep, closes
CHARSHEET and sets the runtime sleeping state. The source sleep-view
rectangle `0x0007` wakes the party on a left viewport click; its full-screen
right-button row also wakes from outside the viewport. The sleep input owner
now runs before ordinary status and panel controls.
SKWINSPX v4 `skuievnt.cpp:900-923` defines the transition and v5
`uiinput.cpp:459-485` guards Sleep during recruitment. The linked DOS New
Game original-media test opens CHARSHEET, clicks Sleep, draws an admitted
sleeping frame, checks left and right Wake clicks, and draws admitted awake
frames. It passes
locally. Other option modes and an original-executable same-scene comparison
remain open in TODO-dm2.md.
The same authentic DOS New Game test now samples both spell and leader icon
RAW4 rectangles in awake and sleeping frames. Outside the full squad overlay,
each icon has more than five visible colored pixels changed to source black
at the group-11 gray-checker phase and more than five colored pixels preserved
at the opposite phase. Later right-panel passes repaint some pixels inside
those rectangles, so this is a bounded visible-state check, not a complete
icon or original-executable frame match.

## DOS inventory champion name

The selected champion's full name is drawn after the inventory panel
using RECT_553 and the source event-hero and pending-recruit color state.
The new original-media M11 test checks the glyph and shadow pixels.
The changed translation units passed syntax checks on trv2, and the
event-state accessor passed a focused test. The complete original-media
frame test remains to be run with a current linked runtime.

## Selected hero stat text raster

The local-stat pass now draws the six source glyph rows at their native
baseline while retaining the five-pixel query height. A focused test with
the original DOS font passed and reproduced the old pixel offset before
the fix. The complete original-save frame test remains to be verified
against a current linked runtime.

## DOS normal HUD champion portrait gate (2026-12-21)

SKProject `SKWIN/SkWinCore.cpp::REFRESH_PLAYER_STAT_DISP` (14588, 14661)
draws `DRAW_CHAMPION_PICTURE` only for the selected inventory hero. The DOS
source-native command plan and renderer now use the live V1E0976 selection;
normal gameplay with no inventory hero selected does not paint generic
CHAMPIONS fallback faces. The authentic DOS-English SKSAVE1 M12 Quick Resume
capture changed from 1,092 bright-green pixels to zero in the other-hero
top HUD region. The focused real-media presented-frame test, SKSAVE1
runtime state test, source HUD plan test, and DOS M11 New Game test passed
locally. The original executable capture confirms
the no-portrait condition, but full top HUD/right-panel pixel parity and
the reported New Game dungeon artifacts remain open.

## Native pit roofs

The runtime now locates the preceding level at each source coordinate,
checks its open-pit bit and binds the source roof raster pass. The focused
trv2 tests cover overlapping levels, active teleporter rejection and all
nine roof rectangles. A DOS original-data census found 18 qualifying
positions across seven maps. Original executable pixel comparison and
full live door replay remain unverified.

## Native pit blit mode

The pit renderer now uses the scene colorkey for transparency and the
source BLITMODE for horizontal mirroring. An asymmetric trv2 painter
fixture passed after the correction and failed against the previous code.
Original-pixel parity remains open.

## Native pit state selection

DRAW_PIT_TILE now selects ca0 or cb0 from the source tile's bit 2 and
applies the distant-cell cutoff only for the ca0 branch. A focused trv2
painter test covers both states, occlusion and material failure. Original
Amiga GRAPHICSSET fields were checked in memory. Pixel parity remains open.

## Native open pit rendering

Towns and Amiga G1 terrain now binds open pits and renders source-table
rectangles before static objects with nearer wall and door protection.
A focused synthetic painter test passed on trv2. Original-pixel comparison
and a complete fresh build remain pending.

## FM Towns stair door occlusion

The Towns stair pass now replays nearer opaque door pixels captured
from the actual door raster pass. Focused trv2 tests cover transparency,
flips and overlap. Original-media pixel parity remains unverified.

## FM Towns stair rendering

The Towns Japanese runtime now binds the raw stair tile in visible source cells 1–15 and
renders source-selected images at the corresponding painter passes.
SKProject skguivwp.cpp provides the tile bits and image selection.
A focused synthetic test passed on trv2. Original-media pixel parity,
fallback materials remain unverified. Nearby doors block
this path until their source-pass replay is available.

## Amiga P41A resource ownership

The boot profile retains all ten original P41A modules after checking their
individual sizes and MD5 hashes. CD.DAT resolves each map to a borrowed
module until boot cleanup. The original-media test covers routing and
rejects a modified module. The P41A decoder matches the reference output
for all ten tracks. The SDL transport renders the selected module through
libxmp-lite, preserving playback across repeated map receipts and handling
pause, volume and shutdown. Original-device listening parity remains unverified.

## FM Towns selected hero statistics (2026-12-21)

SKProject skguidr5.cpp:4534–4559 draws the selected living hero's local
statistics after the character-sheet background. The Japanese Towns path
now retains that pass. An original-media test checks the source font
foreground pixels at RECT_550–552. The baseline failed the glyph check,
and the corrected probe passed. The focused HUD test passed on trv2.
Full HUD pixel parity remains open.

## FM Towns command-slot button (2026-12-21)

SKProject skguidr5.cpp:282–287 draws INTERFACE_GENERAL/4/14 before the
selected champion name. The Towns renderer now places the authentic 17×9
image at the source rectangle before drawing the name. An original-media
test checks the button pixels and name region. The focused test passed on
trv2 and with the local Towns media. The preceding /4/20 image was absent
from the checked corpus. Complete HUD pixel parity remains open.

## DM2 native teleporter field presentation (2026-12-20)

The source-owned viewport now resolves the SKProject per-cell RAW4 rectangle,
loads TELEPORTERS/0/0x14 haze and the optional native mask, and composites the
wrapping texture with the source mask flip after that cell's static objects.
Missing source material still fails closed. A focused synthetic regression
covers geometry, mask flipping, texture wrapping and the missing-profile gate
on trv2. Local DOS and FM Towns graphics probes decoded the haze at 32×32
and all six mask images at their expected source dimensions. All 16 RAW4
queries in each edition resolved with source crop (0,0) and the expected
width and height. This is resource and geometry evidence. Original
framebuffer pixel parity and interactive teleporter visibility remain unverified.

The live G1 tile bridge now respects both visibility and active bits. The
packed source blitter applies to unmasked view cells independently of the
party's map and pose. A local retail DOS native-render probe produced a
consumed teleporter receipt from map 26 `(2,4,N)` and no receipt for the
invisible tile at map 41 `(6,23,N)`. The M11 original-media regression covers
both poses. Masked cells retain their previous rendering path, and complete
original-frame pixel parity remains open.

The DOS source-effect tile now remaps its image-local PAL16 with the
authenticated viewport `c_light` level before the packed teleporter blit,
matching SKProject `SKWINDOS/dm2bya.cpp:3476-3491,3720-3724`. A focused
New Game original-media regression mounts the retail effect image and dt07
action table, then draws the same texture with controlled light levels zero
and five. Every changed destination index matches the source palette remap;
the test fails against the previous renderer. This verifies the nonzero-light
palette path, not an original-executable frame or the reported cyan artifact.

An authentic DOS New Game map-41 `(6,23,N)` outdoor frame now passes the M11
presentation gate. Its source sky and ground GDAT planes, HUD and zero
fallbacks were already present, but the shared full-frame gate incorrectly
required the indoor floor/ceiling local-palette consumption counter. The
focused map-41 real-media test asserts the outdoor plane receipts and
accepted frame; it fails against the previous gate. This does not verify
the later map-24 floor-pile click or outdoor original-frame pixels.

## DM2 DOS eye skill and ability labels (2026-12-18)

The empty-hand eye view draws source GDAT labels, class names, levels and
abilities using native rectangle anchors and font data. A focused original-GDAT
probe checked 99 label pixels with injected values. Full framebuffer parity,
transient skill highlighting, random enchantment bonuses and item survey remain
open.

## DM2 DOS inventory eye control (2026-12-18)

The eye control follows the source press/release lifetime and uses the
original CHARSHEET images at the decoded RAW4 placement. A focused public
input probe used original DOS graphics with synthetic state. Separate
original-media probes checked both images and their placement. The retail
M11 path now releases the held eye before the generic squad recompute, which
otherwise consumed the mouse-up. The authentic eye press/release and active
image checks, clipped CHARSHEET frame comparison and close route pass in the
broader DOS-English real-media test. The frame oracle masks foreground pixels
from skill and ability text overlays; a complete pixel oracle for every
dynamic status value remains open.

## DM2 DOS spell-mode hand sentinel (2026-12-18)

SKWIN spell mode uses `curactmode == 2`, so no physical action hand is
selected while the source spell champion and rune tail are active. M11 now
passes that `-1` sentinel through the native cast owner; the runtime admits it
only for the selected hero in source spell mode. The same guard accepts the
sentinel when reopening the panel after a rejected cast. Authentic DOS tests
verify event 101/108 rejection clears a lone rune with failure class `0x20`,
and a rejected Fireball can reopen spell mode without inventing a hand.
References: SKProject `SKWINSPX/src/v5/skhero.cpp:2973-2997` and
`SKWINSPX/src/v5/skevents.cpp:2738-2786`.

## DM2 spell selection mode (2026-12-17)

Spell selection now publishes the source mode in both runtime and party state.
A DOS-save regression checks that the active physical hand is cleared.

## DM2 rune removal redraw (2026-12-17)

Removing a rune now requests a panel redraw as in SKProject. A DOS-media runtime regression covers the change.

## DM2 sleep selection guard (2026-12-17)

Sleep is deferred while champion selection is pending. A DOS-save regression covers both selection states.

## DM2 health and ability recovery (2026-12-17)

The native stat tick now updates health and ability recovery using the DOS source bounds. DOS-save regressions cover recovery cadence and ability adjustment.

## DM2 stamina and nutrition ticks (2026-12-17)

The native stat cadence now updates stamina, food and water using the saved last-champion timestamp. DOS-save regressions cover near-full stamina and the recovery cap. Health and ability recovery remain open.

## DM2 mana recovery ticks (2026-12-17)

The native tick now runs the source mana-recovery branch on its 64-tick cadence, or 16 ticks while sleeping. A DOS-save regression checks recovery timing. Stamina, food, water, health and ability recovery remain separate work.

## DM2 hand-action experience width (2026-12-17)

Hand-action skill queries now retain the full 32-bit experience value. A DOS-save regression exercises public item activation with 65,536 XP.

## DM2 spell skill lookup (2026-12-17)

Casting now queries the skill indexed by SPELL_DEF byte 5 using the full 32-bit experience values. A DOS original-save regression covers high experience. The source random cast loop remains unverified.

## DM2 spell HUD hand overlay (2026-12-17)

The active-hand HUD overlay no longer draws during spell selection. A DOS original-media regression compares frames reached from different physical hands without advancing the game. The focused run used refreshed runtime, boot and renderer objects with other libraries reused.

## DM2 DOS magic-map fixture (2026-12-17)

The original-media moneybox test now sets the source map subtype for the stored-destination scout case. With fresh runtime, boot and renderer objects the full test passes against the local DOS English archive. Other linked libraries were reused for this focused check.

## DM2 spell selection and hand highlighting (2026-12-17)

Spell selection now publishes the source spell sentinel before refreshing the right panel. Hand highlighting uses that selection rather than the physical casting hand, following SKProject SKWINDOS/dm2byb.cpp and SKWINSPX/skguidrw.cpp. A focused original DOS save check covers the transition. Full HUD raster verification remains open.

- 2026-12-15: Zero-scale DOS HUD bars now retain the original status-pane
  pixels when SCALE_RECT returns no rectangle. Retail tests compare those
  pixels against the GDAT pane.

- 2026-12-15: DOS retail HUD tests now compare champion-name glyphs,
  shadows and colors with the original six-row font and interface palette,
  before and after leader selection.

- 2026-12-15: DOS startup CLI tests now compare every presented SKULL
  pixel in RGB against the authenticated TITLE/0/4 image and interface
  palette. English and French captures matched. The HUD retail test also
  compares generic portrait pixels against their source crops.

- 2026-12-15: DOS HUD portraits now resolve the original generic GDAT image
  when a champion image is absent, and preserve the source crop instead of
  stopping HUD composition. Retail English and French tests check rendered
  health, stamina and mana bar pixels before and after a leader switch.

- 2026-12-15: DOS scout-map destination clicks now search live
  ladder roots and check open-pit landings for upward fallback. A root
  override test covers saved ownership, and English and French retail
  fixtures cover the pit landing.

- 2026-12-15: DOS scout-map clicks on the current destination can
  resolve the next level through stairs and open pits. English and French
  retail-media fixtures verify the destination record against a linked map.

- 2026-12-15: DOS magic maps resolve live teleporter destinations for
  minion creature markers. The map summary follows the saved tile's record
  chain to the first drawable record. English and French retail-media tests
  verify the destination marker against GDAT using an in-memory linked pair.

- 2026-12-15: DOS magic maps use the minion-square flag for creature
  fallback markers. Retail tests compare rune icons with decoded GDAT
  pixels outside the overlaid labels.

- 2026-12-15: DOS magic-map rune controls draw their original GDAT
  labels and switch icon states. English and French retail-media tests
  compare the six-row glyphs against the interface font.

- 2026-12-15: DOS magic maps draw missile and cloud chips in source order.
  Directional missiles use their live timer, and clouds use the animated
  frames and flip sequence. English and French retail-media fixtures verify
  rendered source pixels for a temporary missile and cloud.

- 2026-12-15: DOS magic maps draw static and mobile creature map chips using
  the DOS directional frame rules. English and French retail-media fixtures
  compare rendered pixels with the source chips, including carried objects
  for eligible static creatures. Missing creature chips use the map-item
  marker where the source permits it.

- 2026-12-15: DOS magic maps draw floor objects with source-owned GDAT map
  chips when the object rune is enabled. Saved-map roots and floor ornament
  selectors feed the map summary. English and French retail-media tests
  compare a temporarily placed weapon with the rune off and on. The source
  save is unchanged.

- 2026-12-15: DOS magic maps draw living champion, minion and ordinary
  destination markers from the selected map's GDAT atlas. In-memory scout
  fixtures on English and French retail media verify a destination click and
  the changed marker. Exact ladder-marker override conditions, cache release
  and invisibility markers remain unverified.

- 2026-12-15: DOS magic-map panel rendering now uses GDAT terrain chips and
  panel artwork. English and French retail-data tests with an in-memory map
  verify opening, mana debit, visible pixels and rune toggling. Full map parity
  and scout movement remain unverified. The GUI chip tests pass 70/70.

- 2026-12-15: The DOS retail backup verifies leader switching with an object held, preserving the object and updating HUD leader flags while retaining slot stat colors.

- 2026-12-15: The French DOS original-media M11 test now follows title
  Enter into the dungeon, admits the map-zero frame and checks physical
  spell-panel clicks for mana debit and recanting. It also checks the
  rejected single-rune cast when mana remains.

- 2026-12-15: Amiga native squad commands now provide raw and decoded
  HUD evidence without treating formation elements as portraits.
  The original-media title test passes. The Mac retail M11 regression
  also passes with the original disc, including status panes and the
  post-move music route. A loose Mac copy without the application
  resource fork cannot supply that music route.

- 2026-12-15: FM Towns native squad commands now supply their own raw and
  decoded HUD evidence. Formation icons no longer count as CHAMPIONS
  portraits during frame admission. The original-media M11 test passes
  through startup, viewport, status bars and map transitions.

- 2026-12-15: DOS champion portraits select and close the source status
  pane. The dungeon input route excludes the conditional return rectangle
  that previously masked portrait and hand clicks. The original-media M11
  test verifies selection, the GDAT selected-pane image and closing. This
  covers the DOS pointer path and top status image, not all HUD interactions.

- 2026-12-15: French DOS title Enter now dispatches the original New Game
  event independently of the host's selected save row. Both English and
  French retail executables contain the complete SKProject
  `SKULLWIN/v1d39bc.dat` keyboard table. The original-media M11 regression
  passed for French Enter and English mouse New Game and Resume. The French
  DOS intro now uses an independently authenticated French IBMIOP manifest.
  The French stream decodes at its native 432x320 size and is resampled to
  the 320x200 presentation surface. Real-media tests verify all 217 intro
  frames, 600 END display ticks with 12 holds, and native final-frame hashes.
  The SDL dummy-driver M11 test passed through French intro and Enter.

- 2026-12-15: Keep Macintosh credits input owned by Credits.MooV
  throughout idle ticks, until the movie ends or the user dismisses it.
  The original-media runtime regression passed for idle, Return, audio
  cancellation and natural EOF. The Macintosh native CLI test now compares
  the presented SKULL screen against the source RGB digest and checks the
  host-specific AUTO platform priority. The complete Linux run passed.

- 2026-12-15: Restore the image-local palette mapping for packed DM2
  startup screens. Raw 64000-byte screens and 8-bit images retain their
  physical indices. Original DOS, Macintosh and Amiga startup smoke runs
  passed with SDL's dummy drivers. This does not verify physical display
  or interactive input. The original DOS startup/profile gate also passed
  after correcting HUD evidence ownership for the source portrait fallback.
  The HUD command plan remains alive until the frame evidence is recorded.

- 2026-12-02: Fixed DM2 Amiga and FM Towns native Quit in the application
  loop. Their source end animations complete on idle ticks, so the loop now
  dispatches the final return-to-menu result through the same cleanup and
  rescan path as pointer and keyboard returns. Original-media CTests select
  each platform's Quit rectangle from its mounted interface RAW4 table,
  verify the return scan starts after the original end stream, and check that
  the source archive remains unchanged. Both passed on the current macOS build
  with SDL's dummy video driver. FM Towns uses a longer test duration so its
  420-frame HME-242 TITLE's final source hold and native END stream can finish.
  These tests verify scripted launcher handoff; physical display and input
  parity remain open.

- 2026-12-02: The current-main authentic three-game M12 selector suite also
  passed DM2 no-game handoffs for DOS English, DOS German Jewel Case, Amiga,
  Macintosh English, and FM Towns Japanese. The DM2-only FM Towns menu test
  separately reached its original first runtime and passed Escape/reselect;
  the earlier DOS native CLI test verified the DOS first runtime and input
  matrix. Original archives were hash-checked by the tests. The focused CLI
  unsupported-platform matrix rejected unavailable DM1/CSB/DM2 platform pairs
  and removed PC-9821 aliases before data scanning on both direct and menu
  routes. These automated checks do not prove physical input, native display,
  or complete gameplay parity.

- 2026-12-02: Rebuilt from current `main` (`e5b73977`) and passed the
  authentic DM2 DOS native CLI startup and the DM2-only FM Towns M12 menu
  route. DOS checks verified the INTRO palette digest, a visible startup menu,
  a visible first dungeon/HUD frame, direct `--game dm2`, AUTO discovery, and
  the New Game input matrix. The FM Towns check used only the original Japanese
  archive and verified no-game scanning, launch to the original first runtime,
  and backing out of platform selection before selecting DM2 again. The tests
  verified original archive integrity. These automated dummy-display checks
  do not prove physical display/input parity or complete cross-platform
  gameplay parity; see `TODO-dm2.md`.

- 2026-12-02: Corrected DM2 original-media test paths and edition claims.
  The available Mac EN files are read from `.firestaff/data/dm2/mac-en`; the
  French-labelled SIT is not counted as a separate platform because it matches
  the English data. DOS English, Mac English, and FM Towns Japanese authentic
  `DUNGEON.DAT` inputs declare 44 maps, and tests now compare parser output with
  that source header instead of asserting an incorrect 28. The real-media
  dungeon, GDAT, and Macintosh music-map checks pass. Missing optional Amiga
  loose files and Mega CD extracted media report CTest skips rather than false
  passes. This records loader-test coverage only; it does not prove complete
  cross-platform gameplay or Macintosh French support.

- 2026-12-02: Restricted the title-screen numbered SKSave picker to DOS PC
  profiles. FM Towns and Amiga title Resume now ignore DOS saves, matching the
  launcher policy and preventing a shared/configured DOS save root from being
  loaded through another platform's owner. `dm2_v1_dos_m11_new_game_real_media`
  passed with authentic DOS, FM Towns and Amiga archives: DOS slots 0 and 3
  restored, and the same DOS save corpus was rejected by the FM Towns and
  Amiga title Resume routes. `dm2_v1_startup_menu_action_contract`,
  `dm2_v1_m11_startup_profile_gate`, and
  `dm2_v1_startup_pointer_hit_contract` also passed. Native Amiga/FMTowns
  Resume remains unimplemented; see `TODO-dm2.md`.

- 2026-12-01: Rebuilt the macOS executable and revalidated the authentic DOS
  startup and Resume routes against the installed original DOS-English ZIP.
  `dm2_v1_dos_m11_new_game_real_media` passed the INTRO.MVE-to-SKULL handoff,
  New Game, and title RESUME restoration for source slots 0 and 3.
  `dm2_v1_dos_sksave_archive_menu_resume` passed direct CLI and M12 Quick
  Resume, and `dm2_v1_dos_sksave_archive_menu_resume_matrix` passed the full
  primary/backup slot matrix in 100.46 seconds. The media archive remained
  outside Git and was read in place. GitHub Actions for source commit
  `76c0973e` passed on Linux, macOS and Windows. These checks cover the tested
  DOS startup/save routes only; other DM2 editions, native display/input and
  complete save-game parity remain open in `TODO-dm2.md`.

- The DOS title RESUME pointer now opens the numbered SKProject-style save
  picker. Authentic DOS archives exercise slots 0 and 3, including page
  navigation, header-derived labels, and restoration of each saved map and
  party pose. Primary slots remain visible based on valid source headers, and
  the matching `.BAK` is tried when its primary cannot be opened. The test
  reads the archive in memory and keeps original game data outside Git.
  References: `SKWIN/SkWinCore.cpp:32016-32020`,
  `SKWINSPX/src/v5/sksvgame.cpp:1429-1465`, and
  `SKWINSPX/src/v5/uidialog.cpp:315-347` in the SKProject source tree.
  Macintosh routes through its existing native open dialog. This verifies
  the DOS route and Mac dispatch only; other DM2 editions, native display and
  input behavior, and full save parity remain open in `TODO-dm2.md`.

- 2026-11-03: Corrected four SKProject helper-test fixtures to match source
  semantics for magical-map vector order, XACT82's required transfer context,
  the consuming temporary-cache-hash counter, lift RNG outcomes, and SPX v4
  diagonal coordinates. The complete `dm2_v1_skproject_core` CTest now passes.
  This validates the tested helper behavior; active source inventory rows and
  production/platform gameplay routes remain incomplete.

- 2026-11-02: Fixed DM2 post-load inventory-weight handling for signed empty
  item handles and retained-state-only owners without materialized item data.
  The post-load global-effects executable passed; authentic DOS New Game,
  lighting and DOS/Amiga/FM Towns pit runtime checks also passed. The broader
  SKProject helper executable still reports two unrelated pre-existing
  failures (temporary cache allocation and SPX v4 diagonal spell mapping).

- 2026-11-02: Rebuilt the current release candidate and passed the authentic
  DM2 New Game selection tests for DOS, Amiga, FM Towns and Macintosh (4/4).
  These cover the DOS GDAT mirror selection and the corresponding platform
  startup routes; they do not establish full viewport, HUD, audio or native
  display parity. An isolated partial install containing only authentic DOS
  PC-English `GRAPHICS.DAT` also verified the incomplete-data diagnostic:
  `--menu --debug --verbose` identified `pc-en`, reported `DUNGEON.DAT`
  missing, and kept DM2 unavailable. This is not a gameplay-start result.

- 2026-10-30: The complete `dm2_v1_fmtowns_native_cli_boot` CTest passed on
  the current M4 build in 286.31 seconds against the installed original
  Japanese FM Towns archive. It covered the bare `--game dm2` AUTO route,
  isolated and mixed-media M12 selection, direct title/New Game startup, and
  the first runtime frame. This confirms the tested launcher and CLI paths;
  it does not establish physical display/input parity or full DM2 platform
  parity.

- 2026-10-30: Added an authentic-media M12 pointer regression for selecting
  DM2 Amiga while the deferred startup scan is running. The first platform
  click is recorded as safely deferred in `--debug`; after scan publication,
  retrying the same card reaches the original Amiga launch handoff. The test
  verifies the source archive is unchanged. This verifies a bounded menu
  route, not automatic click resumption or complete DM2 parity.

- 2026-10-29: The authentic DM2 FM Towns no-game menu regression now waits for
  the runtime's title-finished receipt before sending New Game clicks. A fixed
  main-loop-frame delay was host-speed-dependent and intermittently delivered
  those clicks before title completion. The direct card-selection and
  Escape/reselect routes both passed against the original FM Towns archive on
  TRV2; the test also verified that the archive stayed unchanged. DM1 and CSB
  no-game menu-to-runtime tests passed after the shared script-wait change.
  This verifies the tested M12 startup routes, not physical input or full
  platform parity.

- 2026-10-27: Extracted authentic DM2 Amiga installs now bind their adjacent
  `SWSH.DAT`, `TITL.DAT`, and `ENDA.DAT` streams to the M11 title owner. Each
  stream must match the original installer MD5, fit the bounded read, and
  pass the shared AN parser before the Amiga startup receipt is published.
  The real-media M11 title test passed on macOS against the extracted original
  install and on trv2 against the original ZIP installer; it asserts all three
  source streams reach M11 and the startup menu is presented. No game data was
  added to Git. This verifies the tested startup routes, not full Amiga
  gameplay or display/audio parity.

- 2026-10-26: The macOS DM2 DOS startup build now excludes the portable
  software SHA-256 implementation when CommonCrypto is selected. This removes
  the unused-init/final compiler warnings and avoids compiling the fallback
  implementation on that platform; the software implementation remains
  unchanged for other platforms. The full macOS `firestaff` target built, and
  the subsequent DM2 object rebuild and application relink completed without
  warnings. An isolated `--scan-data` against the installed original-media
  collection reported DM1, CSB, DM2, Nexus and Theron READY in 26.7 seconds.
  This verifies media discovery and compilation, not full runtime playability.

- 2026-10-25: Reproduced the FM Towns pointer-only menu regression stopping
  after its second click at the three-second test deadline. With the same
  authentic archive and click coordinates, waiting for scan completion and
  allowing thirty seconds reaches the expected FM Towns game handoff. The
  regression now uses that bounded wait and prints its captured log on failure.
  This verifies the launcher handoff, not full gameplay or visual parity.

  The corrected regression subsequently completed on Linux with authentic
  FM Towns media. Both bare CLI and M12 routes reached the first champion in
  the normal runtime loop. The New Game menu RGB digest matched `TITLE/0/4`
  (`367b54aa92b46d6e`); the 320x200 runtime screenshot passed its viewport and
  HUD-region coverage checks. Those coverage checks are not pixel parity.
  The mixed DOS/Amiga/Mac/FM Towns collection subtest was skipped because
  the build host lacked the Mac archive; that combination remains unverified
  by this run.

- 2026-10-25: Extracted the DM2 RECT_7 receipt/copy/screen-owned presentation
  pass into a private runtime helper while keeping the same receipt alive for
  later click-target placement. The product target rebuilt with `-j1`; the
  authentic FM Towns CLI/menu/runtime test and Macintosh and Amiga native CLI
  tests passed. The checks include screenshot/viewport-region assertions but
  not exact before/after pixel hashes or complete visual parity.

- 2026-10-24: Rebuilt the current-source DM2 launcher and ran the authentic
  DOS PC34 direct-start action probes against the original English ZIP. All
  seven source-state checks passed: up/down/left/right, both strafes and
  action. They verify the expected map-0 party pose, accepted real-asset
  runtime frame without core fallbacks, and the debug capability receipts for
  player attack, monster damage/movement and world state. This covers the
  tested input and startup route, not actual damage results, complete combat
  parity or viewport pixel parity.

- 2026-10-24: Launcher media discovery now counts only versions with a runtime
  launch route when publishing per-game availability. Recognized PC-9801
  preservation media remains visible as a matched catalogue entry but cannot
  enable the DM2 start-menu card or redirect the runtime data directory. The
  `M12_AssetStatus_GameAvailable` boundary also cross-checks matched editions,
  so a stale availability flag cannot enable a card for preservation-only
  media. The macOS arm64 `firestaff_m12` target and unsigned app compiled, the
  boot-readiness regression passed with an unsupported-only DM2 match, and the
  app's recursive scan of installed authentic media still reports DM1, CSB,
  DM2, Nexus and Theron ready. No authentic PC-9801 demo was present for a
  direct scan regression. This verifies menu availability and supported-media
  discovery, not PC-9801 recognition or gameplay parity.

- 2026-10-21: Verified the authentic DOS EN fresh-game weather path. The
  private GAME_LOAD owner applies the source cold-weather transition before
  dungeon arrangement, carries one LCG through weather and the original 28
  `RANDDIR` arrangement draws, and transfers the resulting state into the
  runtime session. The M11 real-media gate passed with the original DOS ZIP,
  including 32 owned `0x54` timer dispatches; it now also asserts that loading
  the entrance map's local graphics binds its authentic weather zone 2.
  `dm2_v1_arrange_rng_receipt_real_data` independently passed on the same
  original archive and verified unchanged source dungeon bytes. This proof is
  specific to DOS EN; other DM2 editions and full outdoor-weather play remain
  open in TODO.

- 2026-10-18: Strengthen the authentic Japanese Macintosh media gate. It now
  verifies the catalogued Japanese `GRAPHICS.DAT` MD5 and the actual HFS
  resource boundary: four movie resources are present, while the application
  forks, `md.dat` music map and Mac sound resources are absent. This confirms
  the Japanese disc cannot enter the current English application-backed Mac
  startup path by graphics hash alone. The original archive passes the focused
  real-media test; playable Japanese Mac support remains open.

- 2026-10-18: Re-ran the authentic DM2 native CLI/start-menu boot gates on
  the current source for DOS English, Macintosh English and Amiga English;
  all three passed. The authentic FM Towns Japanese full CLI/menu route also
  passed on this source during the same work session, including bare
  `--game dm2` AUTO selection from a mixed original-media collection, the
  native New Game menu and first-party runtime. These SDL dummy-driver checks
  establish the tested startup/runtime routes and original-media binding; they
  do not establish native window/input behavior or visual parity.

- 2026-10-15: Discover a complete later loose installation when the first
  graphics copy with the same hash lacks its dungeon. The native boot owner
  and M12 use one shared same-parent pair finder. The common ordinary-file
  collector enumerates repeated hashes with heap buffers, sorts paths, and
  uses a 257th sentinel to reject more than 256 matching graphics paths
  without publishing an arbitrary partial result. Allocation failures remain
  distinct for this API, while legacy batch-finder return behavior is retained.
  Exact selected graphics remain terminal: an incomplete selected copy cannot
  borrow a complete sibling. FM Towns AUTO priority is retained.
  Authentic two-copy baselines failed on all four platforms at c7f719851;
  the production finder established actual encounter order before the later
  copy received its original dungeon. The extended original-media matrix now
  passes 49 positive routes, 20 rejection routes and four 257-copy capacity
  checks in 185.01 seconds on macOS, including a canonical original ZIP
  beside each selected orphan for CLI and scoped/unscoped menu rejection.
  Original ZIP hashes remain unchanged;
  the additional copies are byte-identical originals in ignored test scratch.
  The reused staging probe and shell matrix add no runtime extraction or new
  executable target. This verifies ownership/startup admission, not visual or
  audio parity or Windows/Linux execution. The existing 15-route original ZIP
  regression also passes in 67.97 seconds after the candidate-discovery changes.

- 2026-10-15: Repair retail loose-pair startup for DOS, Macintosh, FM Towns
  and Amiga. The old native scanner selected only the DOS dungeon identity;
  Towns depended on an uppercase filename fallback, while Macintosh M12
  required the wrong dungeon hash. Bind the selected graphics identity to its
  authenticated dungeon in the same directory, without relying on either
  filename. Pin explicitly selected graphics in scoped/unscoped M12 inventory
  and retain exact same-final-member-directory ownership for generic ZIP
  discovery. Validate returned parents even when a lookup requested depth zero.
  Ordinary-file hash scans now bypass the container inventory shortcut, whose
  entries do not retain traversal depth; bounded enumeration still uses the
  physical-file MD5 cache. Original-media staging is test-only and copies only
  the four exact retail pairs from production native readers after hash/size
  admission. Original archives remain unchanged and runtime writes no game
  payloads. The source boundary follows pinned SKProject SKULLWIN
  c_gdatfile.cpp:21-24,368-377 and c_savegame.cpp:616-634. The subsequent
  same-hash orphan-first recovery is recorded above.
  Final macOS original-media checks pass: the loose matrix covers 37 positive
  routes (directory/selected-file CLI and scoped/unscoped M12, four child-cache
  recovery cases, mixed four-platform AUTO defaulting to Towns, selected Mac
  and Amiga owners) plus eight cross-directory rejection cases in 65.49 seconds.
  Existing renamed-ZIP 15-route ownership/runtime regression passes in 68.11
  seconds against the same final app. The combined run takes 68.17 seconds at
  two test processes; strict native/staging syntax checks and incremental app
  plus probe builds pass. This proves startup ownership and CLI runtime
  admission, not visual/audio parity or native Windows/Linux execution.

- 2026-10-15: Poll cancellation inside DM2 ZIP directory enumeration.
  Shared cancel flags are checked for each non-dot entry; progress callbacks
  occur every 32 entries so synchronous scan presentation does not repaint
  for every file. Cancellation rolls back the directory's candidate additions
  and propagates separately from I/O/path/limit failures. Overlong non-ZIP
  names cannot invalidate otherwise admissible ZIP candidates merely because
  a progress path does not fit. The production-linked original DOS regression
  authenticates the native graphics/dungeon pair, cancels during enumeration
  in scoped and unscoped scans, verifies no matched versions are published,
  and preserves the original archive MD5. It passes in 0.88 seconds on macOS;
  the target build and strict C11 syntax check pass. Windows enumeration uses
  the same polling policy but has not been executed here.

- 2026-10-15: Discover renamed ZIP media in directory scans by complete
  native profile identity, across immediate search roots and dm2 children.
  Inventory is bounded to 256 ZIP candidates and sorted; the final version
  priority selects its exact runtime owner. The original-media matrix passes
  15 routes in 66.68 seconds: DOS/Mac/Towns/Amiga isolated CLI runtime plus
  scoped/unscoped M12 handoffs, then mixed AUTO routes selecting FM Towns.
  Original SHA-256s and renamed alias ownership remain unchanged. Earlier
  explicit-file ownership regression passes in 101.24 seconds. Selected and
  removed archive return tests pass in 55.60/55.83 seconds after this change.
  Directory I/O/limit/allocation errors now report incomplete discovery and
  preserve other games; failed directory contributions are rolled back.
  An actual denied DM2 child preserves authenticated Atari DM1 READY status;
  actual callback cancellation still yields rc=0, cancelled=1, complete=0,
  available=0 in a production-linked probe. UI phase labels reuse existing
  translations. Native Windows/Linux, further layouts/languages and visual
  or audio parity are not established by these Mac dummy-driver checks.

- 2026-10-15: Recover the collection root even when the selected ZIP alias
  disappears during gameplay. Previously admitted virtual-member provenance
  identifies the missing outer archive without guessing from its extension.
  The original DOS runtime regression removes only its staged selection link
  after dungeon loading, then verifies DM1/CSB/DM2 rediscovery and the exact
  lexical collection root. Existing and removed selection tests both pass
  together in 55.93 seconds with SDL dummy drivers. Originals remain untouched;
  native display/audio and broader gameplay parity remain unproven.

- 2026-10-15: Fixed return-to-launcher inventory after a menu-started ZIP
  session. M12 derives the selected outer file's lexical parent before the
  existing common game-root promotion; it does not follow a symlink into a
  different collection. The original DOS session reaches loaded runtime,
  returns through its confirmation and rediscovers DM1/CSB/DM2 in the staged
  collection. The selected-file regression requires that exact collection
  root and a finished inactive launcher. It passes in 55.58 seconds with SDL
  dummy drivers. Debug measurement windows now reset on active/source/session
  changes, avoiding the observed unsigned reset that reported 857 million
  ticks/second after return; inactive windows must report zero gameplay ticks.
  Same-session 32-bit counter wrapping remains supported. This does not
  establish native presentation/audio or full gameplay parity.

- 2026-10-15: Unified explicit ZIP ownership across DOS, Macintosh, FM
  Towns and Amiga. Native readers authenticate original paired identities,
  release rejected partial profiles, and never replace an explicit selection
  with a neighboring archive. Towns/Amiga accept renamed ZIPs; Towns publishes
  real virtual DAT locators instead of diagnostic pseudo-paths. M12 reuses
  one exact-profile admission path, including the menu without --game, and
  retains only versions belonging to the selected outer archive. The shared
  original-media CTest passed in 100.55 seconds: canonical names and renamed
  aliases for all four platforms, CLI to loaded runtime, game-scoped and
  unscoped menu handoffs, unchanged source SHA-256s, and rejection of unrelated
  DM1/unsupported PC-9821 originals beside a genuine Towns package. Production
  callback cancellation was separately verified against the original DOS ZIP
  (nested=1, rc=0, cancelled=1, complete=0, available=0). These are SDL-dummy
  functional checks on one Mac, not native display/audio or pixel parity.

- 2026-10-15: Fixed DOS/Macintosh ZIP transport checks that used a
  case-sensitive substring instead of the scanner's case-insensitive suffix
  policy. Original canonical-name ZIP aliases ending in .ZIP now retain the
  selected media through startup. Production app probes reached loaded
  one-champion runtime in DOS (1,8,0) and Macintosh (1,7,0 after movement),
  with authenticated graphics identities and zero fallback draws. Existing
  CLI regressions now include those unchanged original-media aliases with
  isolated configuration. This is SDL-dummy functional evidence on one Mac,
  not native display/audio or visual parity verification.

- 2026-10-15: Enabled complete dungeon arrangement in default private New
  Game preparation after source cold weather and before derived receipts.
  Synchronized raw/pools and shared RNG remain owned across CAII, candidate
  cloning and runtime commit. Added private candidate 0x54 dispatch, authored
  map-load weather-zone refresh and globalb[0] transfer. Live hero food/water
  draws from the same stream exactly once per new hero; duplicate selection
  leaves it unchanged. DOS EN startup/profile gate and original DOS M11,
  Towns M11, Mac and Amiga New Game tests pass; all four assert bound runtime
  weather. Corrected a test confusing DB4's CAII index with CAII's timer index,
  and retained the real weather timer before targeted creature/tile events.
  Admission receipts use the arranged owned bytes; mounted originals remain
  unchanged. Binary state equivalence and untested host/edition paths remain
  open. No visual parity claim or release is implied.

- 2026-10-15: Added private cold-weather bootstrap and type-0x54 timer
  ownership, including ordinary requeue, forced transition, exact globalb[0]
  write and rollback of weather/RNG/heap state. The original DOS gate exercises
  32 generated timer steps and malformed-zone rejection. Weather table bounds
  now derive from its 132-byte span (last valid 4*z+0x70 selector is 4, not 31).
  Runtime weather/gameplay now share one RNG and lazy creature binding no longer
  resets it. Bound weather timers continue indoors; unavailable handlers defer
  their exact source event and stop the pass rather than consume or spin.
  Dispatcher/weather regressions and original DOS/Towns/Mac/Amiga New Game
  checks pass. Bootstrap remains explicit: default preparation/arrangement,
  fresh-candidate weather transfer and map-load zone binding remain open.

- 2026-10-15: DYN4 and post-preparation champion/transaction queries now use
  a borrowed profile view of the owned dungeon. Mounted media remains unchanged
  and no local view pointer is retained. The original DOS startup/profile gate
  passes with the mounted dungeon pointer temporarily removed during incremental
  selection, proving queries use their owner. Focused DOS M11, FM Towns M11,
  Macintosh and Amiga original-media New Game tests pass. The authored GDAT
  start hour/day word is now checked by the arrangement regression (DOS EN).
  No full arranger or fresh-weather runtime integration is enabled yet.

- 2026-10-15: Added transactional arrangement serialization/reload. A private
  raw dungeon receives validated pool/extension spans and map columns, then
  the existing loader regenerates caches. Exact pool/tile comparison and
  bounded full tile-chain traversal precede publication, including LE editions
  whose generic loader admission only checks roots. Original DOS EN, FM Towns,
  Mac and Amiga tests pass; truncated tiles, forged spans, cyclic chains and
  occupied outputs reject without changing callers. The test also checks the
  active SKULLWIN cold-weather final seed 0x11cfaefd, zero queue delay, wind 3
  and cloud timer 6. This remains outside the production archive.

- 2026-10-15: Loose-media arrangement tests now require a supported original
  graphics/dungeon hash pair, matching archive admission. DOS EN and FM Towns
  checks pass and report both source hashes.

- 2026-10-15: Active SKULLWIN cold direct New Game source audit establishes
  zero RNG state before the first weather bootstrap. At pinned SKProject
  2c59a2c5a7978923ff5c822c15c3479e4d448493, main.cpp:177 initializes RNG;
  startend.cpp:288 selects menu mode zero; its v1d338c.dat list contains
  events 215/216/217/224/218. New Game 215/216 uses c_input.cpp:229's 0x86
  program and only assigns flags at 495-501. GAME_LOAD:1429 skips restore
  and reaches LOAD_NEW_DUNGEON:1541, then c_savegame.cpp:546 weather without
  an intervening RNG consumer. Timer callback ints.cpp:14-34 only ticks.
  This is a scoped static source result, not an original binary trace,
  arbitrary menu-history proof, or cross-edition equivalence claim.

- 2026-10-13: After the shared M11 frame-pacing change, the authentic FM Towns

- 2026-10-15: Fixed record-pool clones losing words_big_endian. Original
  Macintosh/Amiga arrangement failed before the fix because BE next links
  were decoded as LE. The test now admits native archives through the
  production hash scanner in RAM and checks byte-order metadata, full caller
  preservation and candidate replay. Mac/Amiga/DOS/FM Towns arrangement
  regressions pass; existing Mac M11 and Amiga New Game tests also pass.
  The cyclic-input test now accepts rejection at graph admission as well as
  traversal; both correctly reject the cycle. No game media was extracted.

- 2026-10-15: Removed the unused direction-only arrangement mutation API,
  implementation and duplicate replay tests (325 net code lines). The
  all-branch candidate now owns mutation; the unchanged-graph census remains
  read-only. Source DB4 identity is checked before creature writes. DOS EN
  and FM Towns original-data regressions pass replay, observed draw counts,
  private-pool mutation and source-mismatch rollback. No production caller
  was removed; live session publication remains open.

- 2026-10-15: Added an isolated all-branch arrangement candidate with cloned
  record pools, tiles and RNG. Source review covers teleporter aliases,
  dynamic link traversal, DB2/DB3 mutations, creature initialization and pit
  flags. Original DOS EN and FM Towns tests pass candidate construction,
  deterministic replay, caller-byte preservation and unavailable-query
  rollback. The owner is compiled only by the focused original-data test;
  complete live New Game support remains open in TODO-dm2.md.

- 2026-10-15: Fixed a NULL output dereference in the partial arrangement
  admission guard. Missing output now returns failure without advancing
  session RNG. The original-data regression passes with DOS EN and FM Towns
  sources. This does not enable the incomplete arranger during GAME_LOAD.

- 2026-10-15: Extended append rejection rollback to invalid parent chains
  and invalid tile destinations. Original DOS and FM Towns dungeon tests
  reproduce both failures before the change and now verify byte-for-byte
  preservation for missing parents, invalid chains and invalid tiles.
  Column-index writes are checked before ground-root insertion so a later
  bounds rejection cannot leave a moved table. The existing loader gate
  continues to pass all 125 checks.

- 2026-10-15: Fixed rejected parent-link append mutating dungeon records.
  `dm2_v1_skproject_append_record_to` now checks a missing parent pointer
  before replacing the appended record's next link with END_MARKER.
  An original-data regression failed before the fix and passes with DOS EN
  and FM Towns data afterward. The loader gate passes all 125 checks after
  correcting its existing 0x05 expectation for a fixture that writes 0x15
  into the six-bit map-level field. This does not complete fresh-game
  arrangement; the teleporter/session-order gap remains in TODO-dm2.md.

- 2026-10-15: Reverified direct `--game` exit on source `8939e58fe` with
  authentic FM Towns media and an isolated configuration. DM1, CSB and DM2
  each reached runtime and exited after Return to Menu without reopening
  the launcher. The shared-library M12 session also launched DM1, rescanned,
  launched CSB, returned and rescanned again; both scans rediscovered DM1,
  CSB and DM2. These SDL dummy-driver checks verify launch/exit/rescan
  behavior on the Mac host, not native display, audio or visual parity.
  startup test `dm2_v1_fmtowns_native_cli_boot` passed on the Mac mini M4 in
  347.39 seconds with multiple DM2 editions installed. Bare `--game dm2`
  selected the FM Towns default, the
  original title flow reached New Game, and a presented frame matched the
  original disc's `TITLE/0/4` RGB source. This headless check does not verify
  physical display output.

- 2026-10-11: Fixed the FM Towns active-hero HUD route. The squad and selected
  hand-action plan remains active for valid `curacthero` values; M11 also crops
  the selected hero's exact facing frame from `INTERFACE_GENERAL/6/<hero>` and
  draws it through authenticated RECT `0x5e` (17x17 at `(265,108)`). The frame
  selector follows SKProject's facing and `savegames1.b_02` sheet variant. The
  original-media M11 regression renders after activating a champion hand and
  confirms the selected-icon command is consumed with no fallback or blocked
  material. The selected-hero aura and remaining panel state are still open in
  `TODO-dm2.md`.

- 2026-10-11: Rebuilt the current macOS source and passed the complete
  `test_dm2_v1_fmtowns_native_cli_boot.sh` regression against authentic FM
  Towns data with the other DM2 editions installed. Bare `--game dm2` selected
  FM Towns despite the saved PC preference; CLI reached the first original
  party state; AUTO M12 reached the New Game menu after the original 225-frame
  title; the source `TITLE/0/4` RGB digest matched; and New Game reached the
  first champion in the normal loop. The presented 320x200 runtime frame
  contained authentic Towns assets. SDL dummy video does not establish Retina
  presentation, physical M5 input, or full visual parity.

# Firestaff DONE — DM2

- 2026-12-16: Fixed the DOS M11 inventory panel's CHARSHEET admission. The
  retail DOS-English `INTERFACE_CHARSHEET/0/1` image is a local-palette
  16-colour IMG3/U4 source frame, clipped through `RECT_1EE`; treating it as a
  255-colour panel rejected it. M11 now uses the authenticated source palette
  and RAW4 placement, and the DOS New Game real-media regression compares
  every displayed panel pixel to the retail GDAT image and checks the close
  route. Item names/icons, selection, detail subpanels and original-frame
  palette comparison remain open; this is panel-base parity only.

- 2026-12-16: Ran `dm2_v1_dos_m11_new_game_real_media` against the local
  source-locked DOS-English ZIP after compiling its M11 integration target.
  The original title Resume route opened the ten-row source chooser, navigated
  populated slots, selected SKSAVE3 through `RECT_451`, and restored the party
  to map 8 at (8,21), facing north. This closes the previous syntax-only test
  gap for that route. `dm2_v1_dos_sksave_archive_menu_resume` also passed its
  direct CLI, M12 Quick Resume, and V2.2 save-load checks. The ZIP hash stayed
  at `d9ef03aff70dfe432cfc9906397bd992cb5cb6e23407d51fbc7f5b3b6ba7f929`.
  Empty slots, other DOS locales, non-PC saves, and native visual/input parity
  remain open; this is not complete save or campaign parity.

- 2026-10-12: Extended the authentic FM Towns startup regression to keep
  original DOS, Amiga, Mac and FM Towns archives together while a normal M12
  route selected Towns, played the full title, started New Game and reached
  the first champion. The test asserted the selected original `GRAPHICS.DAT`
  source and first-party runtime receipt; the complete Towns CLI/menu startup
  script passed against local authentic media. This is SDL dummy-video evidence,
  not native M5 Retina or physical-input validation.

- 2026-10-10: Built and ran `dm2_v1_four_platform_catalog_real_media` against
  the shared installed data root. The test passed and confirmed that M12
  recognizes DOS, Amiga, FM Towns and Mac at once, and resolves each edition
  to its own original archive instead of the scan's first match. PC-9821 is
  not included in the supported set.

- 2026-10-10: Re-ran `dm2_v1_amiga_native_cli_boot` against the installed
  authentic Amiga ZIP. It passed the M12 New Game route, required an accepted
  runtime frame with real assets and zero fallbacks, checked the presented
  320x200 screenshot, and exercised the native input matrix. This supersedes
  the stale note below that said the initial frame was rejected. Dummy-video
  evidence does not verify physical M5 rendering or visual parity.

- 2026-10-08: Rebuilt the current launcher and reran
  `dm2_v1_fmtowns_native_cli_boot`; it passed in 189.50 seconds against the
  authentic FM Towns ZIP. With DOS English/French, Macintosh and Amiga editions
  also installed, bare `--game dm2` selected FM Towns through AUTO; the test
  completed the 225-frame title, M12 New Game and first-champion route, then
  captured one accepted real-asset runtime frame with no core fallbacks. The
  presented source frame is 320x200 under SDL's dummy video driver, so this
  does not verify the reported M5 Retina viewport or input. The shared
  `m11_display_aspect_present_rect` HiDPI transform test also passed; it
  verifies geometry and mouse mapping helpers, not native SDL presentation on
  the M5.

- 2026-10-08: With the current launcher freshly linked,
  `dm2_v1_mac_native_cli_boot` passed in 138.40 seconds against the authentic
  Macintosh retail ZIP. With no `TMPDIR` set, the script keeps its temporary
  menu root, runtime probe and capture under an isolated `.codex-scratch`
  directory instead of `/tmp` or beside the executable. The test verifies the
  normal Macintosh title, New Game, mirror and movement routes under SDL's
  dummy video driver; it does not verify physical M5 Retina display or input
  behavior.

- 2026-10-07: All five installed authentic DM2 CLI-start CTests passed in the
  multi-edition startup matrix, covering DOS English/French, Macintosh, Amiga
  and FM Towns.
  A native Cocoa run of the v3.0.368 binary with bare `--game dm2` selected the
  original FM Towns ZIP from five installed editions and completed its 225-frame
  title into `dm2-startup-menu` in 26.2 seconds. This host reported a 1900x998
  window and equal-sized drawable, so it does not verify Retina behavior or the
  MacBook Pro M5 report.

- 2026-10-07: Rebuilt and re-ran `dm2_fmtowns_m11_gameplay_real_media` with
  the authenticated FM Towns ZIP; it passed in 2.99 seconds. The assertions
  cover the source squad fill, three-command HUD plan, authentic spell/status
  image fields, transparent index handling, first GAME_LOAD frame and zero
  core fallback draws. This verifies data-bound gameplay presentation, not
  exact original-frame parity or physical M5 HiDPI behavior.

- 2026-10-07: `dm2_v1_dos_native_cli_boot` passed in 75.87 seconds against
  the installed original DOS English ZIP, exercising the native CLI startup
  route. The test result covers startup behavior and does not establish
  physical M5 presentation or dungeon visual parity.

- 2026-10-07: Restored the source-owned FM Towns squad backdrop from
  `GRAPHICSSET/<map style>/0xF5` at expanded RAW4 rectangle 47 and bound each
  live hero's hand/status materials to the original `INTERFACE_GENERAL/4`
  images and rectangles. The native CLI regression now captures the normal
  M12 → New Game → first-champion runtime at 320x200 and requires visible
  dungeon and right-panel pixels, an accepted authentic-asset frame, and zero
  core fallbacks. `dm2_v1_fmtowns_native_cli_boot`, the real-media Towns M11
  gameplay/title checks, and all 12 selected startup, data-directory and
  viewport tests pass. This proves source-owned runtime content is present;
  exact original-frame parity and physical MacBook Pro M5 HiDPI/input behavior
  remain open in `TODO-dm2.md`.

- 2026-10-06: The direct `--debug` regression now checks the normal bare
  `--game dm2` FM Towns route against all 225 source title records: it traces
  every timed frame, rejects any title-media failure, and records completion
  at about 26 seconds. The independent M11 original-media test confirms TITLE
  frame 0 has zero Timer-A ticks. This uses SDL dummy output and does not prove
  physical Mac M5 HiDPI presentation.

- 2026-10-06: Re-ran the original FM Towns startup matrix against the
  authenticated Japanese ZIP. The bare direct `--game dm2` route reaches the
  225-frame New Game menu within 40 seconds, validates its presented source
  pixels, and reaches the original first party on map 0 at (8,0); the M12
  route and 1920x1080 launcher input path also pass. SDL dummy video/audio
  does not verify physical Mac M5 HiDPI viewport/HUD output or audible playback.

- 2026-10-04: A source 0x3c timer now relocates an authenticated FM Towns DB4
  between maps without changing the player's GAME_LOAD map, outdoor state or
  viewport light-map identity. The original-media regression moves the live
  CAII-bound creature from map 1 (2,6) to map 3 (8,4) while the party stays
  on map 0 (2,8). With the prior runtime map write restored temporarily, the
  same test fails after the record move because the party map becomes 3.
  This verifies the timer/record transaction, not creature path selection.

- 2026-10-03: Bare `--game dm2` with a persisted collection root now scans
  its DM2 leaf directly and still retains the collection root for reopening
  the game menu. An original-media test verifies the authenticated FM Towns
  edition, and a native macOS capture shows New, Resume and Quit after the
  title sequence. The local capture is not a physical MacBook Pro M5 test.

- 2026-10-03: The opt-in FM Towns native CLI test now captures the presented
  320x200 menu after bare `--game dm2` and compares every RGB channel with
  TITLE/0/4 and its palette from the authenticated retail ZIP. The full
  original-media script passes on the macOS Actions-built binary, including
  New Game, the first champion and normal-loop runtime. An isolated default
  config makes the source-pixel check independent of saved brightness. The
  published v3.0.358 binary also presents the menu with no platform or data
  directory CLI arguments under SDL dummy video. Physical M5 HiDPI window
  output and native mouse input remain unverified.

- 2026-10-03: The original-media FM Towns CLI regression now checks the
  unqualified `--menu --game dm2` route as well as direct `--game dm2`.
  The published macOS arm64 v3.0.355 binary selected `fmtowns-ja`, completed
  the source title, opened New Game, and reached the first champion in the
  normal runtime loop. The complete ZIP startup script passed. Physical M5
  HiDPI presentation remains unverified.

- 2026-10-02: Re-admitted the authentic Macintosh retail dungeon's declared
  12,603-byte map-data span. The map starts at byte 26,806; the previous
  descriptor-maximum calculation started it nine bytes late and shifted tile
  flags, column prefixes and linked records. All 724 comparable column
  prefixes now match the original data. Earlier diagnostic coordinates and
  close-wall claims based on the late map start are superseded below.

- 2026-10-02: The current DM2 AUTO policy prefers authenticated FM Towns
  media when installed, regardless of host. The older macOS Mac-preference
  section below records the previous policy and is superseded. Use
  `--platform mac` for Mac-specific regression work.

- 2026-10-02: Corrected original-media receipts now verify DB8 `0xa037`
  on map 17 (3,8) and DB9 `0x240e` on map 14 (6,13): both render,
  accept opaque pickup, leave the source tile, and survive placement,
  repick and replacement. These use diagnostic source poses; normal
  gameplay access remains open. DB7 `0x5c01` lies on a wall at map 7
  (20,8), with no DB7 record on an authenticated floor tile, so its old
  pickup receipt remains invalid.

- 2026-10-02: Corrected original-media tests verify DB5 weapon `0xd407`
  at map 11 (10,3), visible from (11,3) facing west. The diagnostic
  pointer path picks it up, removes it from its source tile, places it,
  repicks it and replaces it. The formerly described reachable DB6 map-0
  corridor was phantom floor; its earlier pickup receipt remains invalid.

- 2026-10-02: Corrected original-media tests verify the five-record linked
  DB10 chain at map 10 (4,9). From an authenticated floor pose at (4,8)
  facing south, an opaque click takes tail `0xe813`, preserves head
  `0xe80f` and splices predecessor `0xa812` to the end marker. Placement
  and a normal New Game route to this tile remain open.

- 2026-10-02: The Mac outdoor viewport has a source-admitted DB10
  ground-layer pass following SKProject's outdoor tile/static-object pass.
  Corrected original-media tests draw both linked records `0x2848` and
  `0x6849` at map 15 (10,6) from (10,7) facing north. Other outdoor
  item categories remain open.

- 2026-10-02: The indoor Mac viewport walks DB10 tile chains and carries
  each record's source draw slot into placement. Corrected original-media
  capture draws all five DB10 records on map 10 (4,9) from (3,9) east;
  the tail `0xe813` uses slot 1, ordinal 5. Linked DB5–DB9 rendering
  remains open.

- 2026-10-02: The original Mac retail File_header record graph now follows
  big-endian `w0` links. Real-media tests confirm DB10 chains on map 10
  (4,9) and map 15 (10,6). The source mirror gate also compares links in
  the dungeon's byte order.

- 2026-10-02: Corrected original-media tests verify DB10 `0x2831` at
  map 9 (1,6), one step ahead of diagnostic pose (1,7,N). Its drawn opaque
  pixels admit pickup; a transparent click leaves it untouched. Placement
  through the source rectangle, redraw and repick also pass. Normal New
  Game access to map 9 remains open.

- 2026-10-02: The Mac DB10 static-object render path resolves `0x2831`
  to category `0x15`, type `0x2c`, and its original 34x13 image. A
  corrected original-media capture at map 9 (1,7,N) verifies its scene
  placement.

- 2026-10-02: Viewport item and projectile virtual image addresses no longer
  overlap. The authentic Mac DB10 `0x2831` on map 9 selects category `0x15`,
  type `0x2c`, image field 0; a real-media red/green test now fetches its
  original 34x13 IMG9 image through the production viewport provider. This
  proves image address resolution, not DB10 scene placement or pickup.

- 2026-10-02: Macintosh wall-control list rotation now writes record links
  in the authenticated dungeon's byte order. The rotation callback previously
  wrote little-endian bytes even for Mac big-endian records. The existing
  source-order writer is reused; no reachable local-action switch was found
  in the supplied Mac retail actuator census, so a live rotation remains
  unverified.

- 2026-10-02: Viewport click rectangles now follow the same authenticated
  RECT_7 placement as the rendered 224x136 scene. A Mac retail map-5
  diagnostic pose proved that a wall target had remained 40 pixels above its
  visible location; the original-media hit test now resolves the displayed
  target and rejects a click above it. Live switch action and a normal route
  to that map remain unverified.

- 2026-10-02: Mac wall-control fallback now reads DB3 actuator words in the
  source byte order. Retail record `0x8c72` has BE word `0x1888` and subtype
  `0x08`; a PC-order read would misclassify it as switch subtype `0x18`.
  The original-media census and New Game mirror rejection pass. A live
  pointer transaction at that later-map record remains unverified.
- 2026-10-02: Macintosh CHARSHEET pointer dispatch now reads retail view-8
  object records and masked RAW4 rectangles for champion slots 4–29.
  CODE(8) event dispatch and CODE(10) slot conversion determine the mapping;
  F1–F4 selection now binds the source CHARSHEET champion owner. The retail
  test verifies empty slot 4 selection with and without an owner and a click
  outside the source rectangles. Pickup and placement of an original item by
  pointer remain unverified.
- 2026-10-02: Macintosh Title.MooV now hands off its authentic Midi(1000)
  menu cue after the final movie PCM drain. SKProject calls
  `DM2_PLAY_MUSIC(0, true)` before `SHOW_MENU_SCREEN`; the Mac retail resource
  parses to 4,328 scheduled MIDI events. The original-media M12/M11 movie
  regression completed all 210 title frames, required a due menu MIDI event,
  then passed Credits cancellation and New Game. SDL dummy audio verified
  source scheduling only; no native MIDI backend or audible output is
  available on this host.
- 2026-10-02: The Macintosh held-key sampler now includes the retail
  J/K/L/M/comma/period movement keys. SDL key repeats are discarded at the
  input boundary, so these keys must be sampled while held for another
  source-tick command. CLI scripts now accept `key:j`, `key:k`, `key:l`,
  `key:m`, `key:comma`, and `key:period`. The source-table test covers all six
  mappings. An authenticated Mac retail run of `--script key:k` completed
  Title.MooV, New Game and mirror selection, then moved the party from (1,8)
  to (1,7) with two champions and no core fallback draws. The first run before
  the CLI parser fix reached runtime but stayed at (1,8). Build and PO update/
  check passed. Scripted keydown verifies the CLI path; physical held-key
  repetition remains unverified on this host.
- 2026-10-01: DM2 GDAT effects and DOS MVE audio now use the same macOS
  playback preparation as the shared DM1/CSB SDL path. MVE startup no longer
  takes an additional SDL audio subsystem reference on every opening. The
  shared-owner lifecycle check and authentic DOS GRAPHICS.DAT/MVE PCM tests
  pass with an SDL dummy device. Physical CoreAudio output remains unverified.
- 2026-10-01: The authentic-media CLI startup matrix passed for all five
  registered DM2 editions: DOS English, DOS French, Macintosh retail, Amiga,
  and FM Towns. The four non-Mac tests passed in 442.74 seconds total; the Mac
  normal CLI/M12 route passed separately in 190.37 seconds. These cover each
  edition's own title/start path and scripted movement. They do not establish
  complete platform parity or the reported M5's physical input, Retina output,
  or audible playback.
- 2026-10-01: Re-ran the authenticated Macintosh retail regressions from the
  current checkout. `dm2_v1_mac_native_cli_boot` passed in 190.37 seconds and
  `test_dm2_v1_mac_m11_new_game_real_media` passed in 2.38 seconds. These
  verify source startup, simulated keyboard/menu input, movement, real-media
  viewport receipt and basic visible-pixel gates. SDL dummy presentation does
  not prove that the reported M5 shows a usable view, receives physical input,
  presents correctly on Retina, or plays audible audio.
- The M11 runtime diagnostic now records SDL logical-window and physical
  drawable dimensions separately. The Mac dummy-video regression requires
  valid, nonzero values for both, making presentation geometry available for
  a paired hardware report; dummy output is not Retina evidence.
- 2026-10-01: Re-ran the authenticated Macintosh retail startup checks on the
  macOS host. The direct M11 New Game route reached active runtime, moved, and
  reported no living creature adjacent to the initial party pose; the native
  CLI suite passed title-loop movement, scaled M12 menu movement, AUTO Mac
  selection, and post-launch movement. Tests used SDL dummy presentation, so
  physical Retina rendering and native-device audio remain unverified.

## 2026-10-01 — Reject DM2 Resume on the incomplete Mac load path

- The launcher no longer offers a DOS SKSave as Quick Resume when the
  selected DM2 edition is Macintosh. Explicit `--save` requests are rejected
  on that path with a clear CLI error instead of failing later as a generic
  launch error. Selecting DOS still retains authentic Resume.
- A real-media M12 regression checks the DOS-versus-Mac platform gate using
  the original DOS save corpus. A separate Mac+DOS media regression verifies
  the explicit CLI rejection. Full Macintosh `DM2_GAME_LOAD` reconstruction
  remains open in TODO-dm2.md; no synthetic save was added.

## 2026-09-29 — Prefer authentic Macintosh DM2 media on macOS AUTO launch

- A normal `--game dm2` launch on macOS now selects the authenticated
  Macintosh retail edition before DOS when both are installed; DOS remains
  the fallback when Mac retail is absent. Other hosts keep the existing
  PC-first policy, and explicit platform selection is unchanged.
- The focused AUTO policy test passes on macOS for Mac preference and PC
  fallback. A CLI boot probe using the installed mixed media root selects
  the retail Mac asset hash (`5cab25f6b975957eae4a203174e7f2a6`); before the
  change the same command selected DOS (`25247ede4dabb6a71e5dabdfbcd5907d`).
- The plain `--game dm2` probe then completes the Mac title/menu, New Game,
  mirror selection and first dungeon step. Its receipt confirms two
  champions, the Mac asset hash, `dm2RealAssets=1`, and zero fallback draws.
  SDL dummy output proves selection and the source startup route, not native
  Retina viewport placement or visual quality.

## 2026-09-29 — Verify the complete Mac title film on its source clock

- The authentic retail Mac `Title.MooV` runtime regression now keeps its
  original QuickTime clock through all 210 video samples and requires the
  startup menu to be ready at the natural movie/audio handoff. The expected
  duration is computed from the original per-sample timing table, so the test
  detects premature playback, a stalled frame sequence and a late menu.
- The focused test passes against the supplied retail ZIP. It checks source
  timing and menu state with SDL dummy output, not native-window presentation,
  audible playback or Retina interaction.

## 2026-09-29 — Remove PC-9821 support

- Removed the PC-9821 edition from runtime admission, launcher selection and
  CLI platform aliases at the user’s request. Its dedicated archive reader,
  audio/startup branches and positive support tests are removed.
- Historical source references do not grant runtime support. DOS, Amiga,
  Macintosh and FM Towns remain in scope.
- The explicit-alias/archive rejection, supported-catalog, music-route,
  fingerprint integrity and DOS HUD regressions pass. Original-media
  Macintosh, Amiga and FM Towns normal startup routes pass, and the shared launcher
  handoff checks pass with DM1 (332 assertions), CSB Amiga (55) and DM2 DOS
  (60). SDL dummy runs do not prove physical audio or Retina behavior.

## 2026-09-29 — Amiga startup regression rerun

- After rebuilding the application with the latest launcher input and music
  changes, the authentic Amiga ZIP passes keyboard Back/reselect and pointer
  launch routes. The normal loop completes SWSH/TITL, accepts New Game and
  presents an original-asset runtime frame with no core fallback draws.
  Separate CLI probes pass forward/backward, turns, strafes and action with
  the expected party poses, and the archive hash remains unchanged. These
  SDL dummy checks do not prove physical sound or original visual parity.

## 2026-09-29 — FM Towns startup regression rerun

- The authentic Japanese ZIP passes M12 keyboard and platform-card pointer
  routes, CLI New Game/mirror input, and the uninterrupted normal-loop route
  through all 225 TWANIM startup frames to the first champion. The runtime
  receipt requires map 0 at (1,8,0), one champion, completed title animation,
  an empty script queue and an accepted original-asset frame without core
  fallback draws. The archive hash remains unchanged. SDL dummy output does
  not establish audible playback or original-emulator visual parity.

## 2026-09-29 — Retain Amiga selection after presentation Back

- Verified the menu Back/reselect sequence with the authentic DM2 Amiga
  archive and the existing menu launch gate checks. Added the sequence
  to the original-media startup script. This verifies launcher navigation;
  it does not establish complete game parity.

## 2026-09-29 — Macintosh title movie advances in the normal loop

- The ordinary M11 idle loop now continues requesting presentation while the
  authentic Mac `Title.MooV` owns startup. Without those redraw requests the
  decoder presented its first frame once, then stopped before the source menu
  could accept New Game. A new authentic-media CTest exercises the normal
  `--game dm2 --platform mac` loop through movie completion, New Game and the
  selected mirror into loaded runtime. It now also starts at M12, uses pointer
  input at 1920x1080 to select the Mac platform, and continues through the
  movie and mirror into a presented runtime frame with an empty input queue
  and no core fallbacks. The authentic Mac CLI CTest passes in 160.94 seconds;
  the focused M11 movie-runtime test passes in 2.30 seconds with the supplied
  retail ZIP. SDL dummy output verifies source state and a visible 320x200
  frame, not native macOS video, Retina backing-scale input or audible playback.

## 2026-09-28 — Mac retail archive selection in native CLI test

- The supplied data root contains two files named as DM2 Macintosh English
  archives; the smaller “First Chapter” BIN does not contain admitted retail
  game data, while the second ZIP contains the complete authentic HFS retail
  image. The Mac CLI regression now probes candidate archives through the
  production boot scanner and selects only the one matching the retail
  `GRAPHICS.DAT` hash. The full title/movie, mirror selection, start-menu and
  gameplay input matrix passes with that authentic archive and also checks
  discovery from the shared data root.

## 2026-09-28 — DM2 AUTO start-menu route

- The ordinary DM2 start-menu AUTO route discovers the authentic DOS edition
  from the installed data root without a `--platform` override, follows the
  retail MVE → SKULL → New Game sequence, and reaches the first loaded runtime
  frame at map 0, position (1,8), facing south, with one champion. The local
  receipt and visible 320x200 presentation were verified from the supplied
  retail data. The DOS integration script now preserves this as an explicit
  regression; its full long-running suite still requires verification on the
  dedicated test host.

## 2026-09-27 — Macintosh retail discovery from the shared data root

- Fixed DM2 Macintosh retail admission for the documented
  `~/.firestaff/data/dm2/` layout. The explicit HFS archive check now searches
  the `dm2/` child of the shared data root and checks the common downloader
  duplicate name `Dungeon-Master-II-Skullkeep_Mac_EN (1).zip`; the DM2 boot
  scanner still verifies the original retail contents before admitting it.
- The authentic four-platform catalog test now scans the shared
  `~/.firestaff/data/` root and passes for DOS, Amiga, FM Towns and Macintosh.
  The normal no-`--data-dir` Mac CLI route also reached map-zero runtime and
  consumed its first UP input from the supplied original archive. This closes
  a source-discovery gap only; visual parity remains open.

## 2026-09-26 — Native CLI/start-menu matrix revalidation

- Re-ran all five authenticated native CLI routes against the installed
  original DOS English, DOS French, Macintosh, Amiga and FM Towns media. All
  five passed; the normal M12/startup checks remain distinct from the direct
  CLI probes. The all-games M12→M11 launch-preparation gate also passed
  (207 passed, 0 failed, 3 skipped). This revalidates the exercised launch
  paths and does not close the original-frame or full-gameplay gaps below.

## 2026-09-26 — DOS map-zero ownership and M12/M11 launch coverage

- Corrected the authenticated DOS New-Game regression: SKProject's
  `IS_MAP_INSIDE` derives scene ownership from the active GRAPHICSSET flags;
  the initial map-zero Skullkeep cave is indoor (graphics set 2, flags
  `0x000b`). The stale expectation that it must use T600 outdoor rendering
  was wrong. The corrected test passes against the supplied DOS ZIP and admits
  the map-zero runtime frame with real assets and zero core fallback draws.
- Re-ran the M12→M11 direct-launch boundary with an isolated data root that
  exposed only the authentic DM2 media. Its DM2 route passed, retaining the
  hash-matched data owner and the source startup-menu boundary; other games
  were unavailable and skipped. The overall boundary reported 86 passed,
  zero failed, and five skipped. Repeated it with an Amiga-only data root; M12
  selected the verified Amiga archive hash and the M11 handoff passed with the
  source startup menu active.
- The authentic Amiga M11 route passed SWSH/TITL, selected the original
  New-Game rectangle, started its source party and opened the native inventory
  panel. FM Towns and Macintosh M11 New-Game routes also passed through their
  source-owned mirror selections into map-zero runtime. The Mac test used the
  full Mac archive, not the similarly named Mega CD ZIP.

- 2026-09-25: Re-ran the authentic-media native launch matrix against the
  supplied DOS English, DOS French, Macintosh, Amiga and FM Towns archives.
  All five CTest routes passed. The DOS and Amiga start-menu tests reached a
  presented runtime frame; the Macintosh, French DOS and FM Towns tests
  passed their existing CLI and launcher route checks. This verifies the
  bounded start paths exercised by those tests, not the open original-frame
  parity or full gameplay items in `TODO-dm2.md`.

## 2026-09-25 — French DOS runtime regression timeout

- Increased the French DOS CTest allowance to cover both fresh sessions in the
  regression: the M12 source-menu runtime handoff and the direct CLI movement
  probe. With the original French ZIP supplied, the menu reaches the native
  runtime receipt and the CLI reaches `party=1,7,0`; the shell regression
  passes when allowed to finish. The previous 45-second CTest cap expired
  before that second result, despite no functional failure. The Amiga
  ZIP-to-ADF CLI/menu matrix also passes on authentic media; its observed
  102-second parallel run motivated a larger CTest margin.

## 2026-09-24 — Original DOS save Quick Resume

- Fixed the explicit `--menu --game dm2 --save <path>` route: the M12 row now
  selects Quick Resume rather than consuming Enter as a fresh-game selection
  and dropping the supplied save. The real DOS archive regression passes both
  direct `--boot-probe` resume and ordinary M12 Quick Resume for all eight
  `SKSAVE0–3` primary/backup files, checking each saved map and party pose.
  The archive remains unchanged; full save/write ownership remains open.

## 2026-09-24 — DOS start-menu runtime handoff

- The authentic DOS English ZIP now has a normal M12→M11 regression through
  the source MVE intro and New-Game event. It checks the first source-owned
  runtime receipt for the retail initial party and requires a visible 320×200
  presented frame. The wait keeps the source menu keys from being consumed by
  the movie owner. Direct `--boot-probe` coverage remains a separate path.
  The French DOS route is recorded below; remaining DM2 editions/platforms
  still need equivalent first-runtime evidence.

## 2026-09-24 — French DOS start-menu runtime

- The authentic French DOS ZIP now follows the ordinary M12 → M11 path through
  the retail MVE and New-Game inputs to the native runtime receipt at the
  original party pose `(map=0,x=1,y=8,direction=0,count=1)`. The focused test
  keeps direct boot-probe movement separate and confirms the French GDAT
  identity there. This extends the DOS startup evidence only; it does not
  claim French DOS presentation parity.

## 2026-09-24 — Amiga start-menu runtime handoff

- The authentic Amiga CLI regression now advances the original SWSH.DAT and
  TITL.DAT streams through their 1,345 source-owned 50 Hz ticks, then clicks
  the original GDAT New Game rectangle through the normal SDL input mapper.
  It checks the loaded retail party at `(map=0,x=1,y=8,direction=0,count=1)`
  and requires a visible 320×200 runtime capture. The direct boot-probe input
  matrix remains a separate check. The Amiga big-endian RAW4 decoding fix
  restores source wall-rectangle geometry for GDAT v5, allowing the initial
  indoor frame and authentic movement matrix to use real assets without
  fallback draws. Same-state comparison with the original Amiga renderer and
  broader gameplay/render parity remain open in `TODO-dm2.md`.

## 2026-10-02 — Original DB1 teleporter map-edge input

- Unified live party movement and future cross-map path traversal on one
  source-record DB1 transition decoder. It reads the enabled square's first
  original record, applies the existing scope and bounds gate, and exposes
  destination and rotation without inferring reverse edges. A focused test
  against the original FM Towns DUNGEON.DAT proves map 3 (13,11) → map 38
  (6,6) and map 38 (6,4) → map 3 (13,9). This is a pathfinding input, not a
  completed `DM2_FIND_WALK_PATH` mode 8 implementation.

## 2026-09-16 — FM Towns New Game real-media revalidation

- Rebuilt and ran the full M11 FM Towns real-media gameplay regression against
  the admitted HME-242 ZIP. It reaches the source SKULL menu after the title,
  dispatches New Game through the decoded source rectangle, confirms the
  prepared champion through the source mirror route, and commits the runtime
  session without a PC-English companion archive. The same run verifies
  authentic pit, stairs and DB1 transitions plus the real DB4/F9 creature
  timer path. FM Towns does not borrow the DOS Enter shortcut at this title;
  its source-owned New Game pointer route is required. All game data remains
  archive-backed and in memory.

## 2026-09-25 — FM Towns title-to-map CLI regression

- Added an M11 regression against the authentic HME-242 ZIP that advances the
  source Timer-A title sequence to SKULL, selects New Game from the decoded
  GDAT rectangle, then commits the preselected mirror into the map-0 runtime.
  It requires a real-asset frame with zero core fallback draws.
- Extended `dm2_v1_fmtowns_native_cli_boot` to cover the direct CLI route with
  the same source-coordinate New Game and mirror clicks at 320×200. The
  regression requires a loaded map-0 party and a receipt showing real assets
  with zero fallback draws. The registered CTest passed with the installed
  original media. This proves the CLI start path, not original-renderer pixel
  parity.

## 2026-09-08 — FM Towns IMG2/IMG6 palette binding

- Corrected the FM Towns HME-242 image-palette route. Its `0x8004` GDAT
  stores variable-length IMG2/IMG6 C4 streams, not PC IMG3 records with a
  trailing `QUERY_GDAT_IMAGE_LOCALPAL` table. The old generic decoder used
  the final compressed bytes as palette values and emitted invalid physical
  indices such as 179 and 181 into the 16-colour dungeon framebuffer. FM
  Towns image pixels now keep their source-owned direct `0..15` physical
  indices; the active GRAPHICSSET palette remains the RGB owner. The genuine
  zipped HME-242 New-Game regression verifies a fully admitted source frame
  contains no index above 15. No game media is extracted, generated, or
  substituted.
- Corrected the matching FM Towns CHARSHEET admission and presentation
  gates. They had required the PC 255-colour summary even though the selected
  original panel is an IMG2/IMG6 four-bit surface. The live source route now
  opens, draws, accepts authenticated pointer contexts, and closes the real
  inventory page after New Game.

## 2026-09-03 — Real-media startup regression audit

- Re-ran the native real-media startup matrix for DOS English and French,
  Macintosh, Amiga and FM Towns. Every archived DOS `SKSAVE` primary and
  backup slot resumed through direct CLI and the start menu in RAM; all four
  platform owners selected their own retail source rather than a fallback.

Reviewed 2026-08-29. Completed work only.

- FM Towns and Amiga startup menu/credits palettes now preserve the exact
  eight-bit RGB components in their authenticated GDAT `dtPalIRGB` rows.
  The DOS-only `DM2_CONVERT_DRIVERPALETTE` six-bit VGA conversion is no
  longer applied to those platform routes. Real-media tests compare all 256
  presented entries against each selected ZIP's raw palette and prove the
  old conversion changed at least one source component.

- Macintosh retail `Cmd-O` now reaches a native **Open Game** owner rather
  than being dropped or treated as Back/quickload. The modal lists only
  complete original `SKSave` candidates, two per page, from the configured
  original-save source. Before display and again before loading it performs a
  read-only ordered corpus census; the selected candidate's source path,
  byte order, payload and state hashes must still match before the runtime
  imports it. The chosen member stays in RAM and enters the existing
  source-owned `GAME_LOAD` import path. A missing, incomplete or changed
  corpus fails closed; no default slot, generated save, extraction or fallback
  candidate is used.

- The DOS, Amiga, FM Towns, and Macintosh retail start-menu routes each now
  create a fresh native New-Game session for every observed input command:
  forward/backward movement, left/right turn, both strafes and action.  Every
  path retains its original archive in RAM and checks the resulting party
  pose, accepted real GDAT frame and zero core fallback draws.  FM Towns and
  Macintosh keep their source-specific title and mirror-confirmation order.

- The packed PC-DOS `SKSAVE1` M11 spell regression now uses the retail ZIP
  directly in RAM. It proves that an authentic rejected `YA FUL IR` Fireball
  is consumed with the original rune-tail rule and that a source-admitted
  spell can then commit through M11. Read-only hero mana/wizardry receipts
  select the real cast; no save bytes, stats, or runes are fabricated.

- The supplied DOS and Amiga retail ZIPs are now injected into the native
  CTest title, asset and New-Game receipts. The Amiga six-disk receipt walks
  ZIP→ADF→`dm2_arcsplit1`…`6`→LZX entirely in RAM; the Amiga M11/M12 title
  and New-Game paths and DOS M11 New-Game path cannot silently skip because
  their archive environment was unset.
- The supplied DOS retail ZIP now also drives the SKSAVE corpus regression:
  all four primary and four backup members retain virtual archive provenance,
  pass the original-state census, and are reread through receipt-bound RAM
  APIs rather than an extracted save directory.
- The supplied Macintosh retail BIN/CUE ZIP is now injected into the existing
  real-media CTest suite. It exercises native in-memory HFS forks, MooV
  resources and in-memory container admission, sound resources, pointer input,
  New-Game flow and wall-source census rather than silently skipping because
  the archive environment was unset.
- The Macintosh SDL bridge now preserves Return's source-owned modal action:
  `NEW_GAME` at the entrance and `CLOSE_CREDITS` in credits both reach the
  existing M11 Accept owner, while gameplay Return remains `WAKE`. This fixes
  a dropped keyboard route without inventing a selection or save; the retail
  movie, New-Game/runtime and Macintosh input-table regressions cover it.
- The native Macintosh QuickTime reader now validates the original rebased
  `moov`/`mdat` sample tables in RAM for every retail MooV: `Title.MooV`
  (Cinepak/`twos`), `Swoosh.MooV` (QuickTime Animation/`raw `), and
  `Credits.MooV`/`Ending.MooV` (Cinepak/`raw `). It derives every admitted
  sample span from original `stsc`/`stsz`/`stco` tables, with no extraction,
  placeholder frames, or host codec involved.
- `Swoosh.MooV` now has a dependency-free native playback lane: the original
  16-bit QuickTime Animation (`rle `) samples and `raw ` PCM packets are read
  directly from the admitted sample spans. Twelve authentic consecutive frames
  and their timing/audio handoff pass from the packed retail ZIP in RAM.
- All four supplied retail Macintosh movies now decode natively in memory:
  the 24-bit Cinepak (`cvid`) vector/codebook stream and signed `twos` PCM
  used by `Title.MooV`, the 16-bit Animation RLE/`raw ` lane in `Swoosh.MooV`,
  and Cinepak/`raw ` for `Credits.MooV` and `Ending.MooV`. The full authentic
  four-movie regression advances twelve frames from every stream with source
  timing and audio; the old FFmpeg configuration is no longer part of the
  Firestaff build or runtime.
- The M11 real-media route now drives the verified native Title film to its
  source completion, opens and closes Credits through its authentic input
  event, then enters the retained GAME_LOAD candidate. It must click the
  original 224×136 mirror viewport before the source DB3 mirror selection
  publishes the New Game STARTEND session; this preserves the two-stage
  source sequence instead of treating Enter as a synthetic champion choice.
- The real DOS English/French, Amiga, FM Towns, and Macintosh startup tests now
  each exercise the ordinary start-menu handoff separately from boot-probe
  mode. `FIRESTAFF_FAIL_IF_NO_LAUNCH` and `FIRESTAFF_EXIT_AFTER_LAUNCH` make a
  missing menu launch fail before the existing source-owned GDAT and movement
  assertions run.

- Native FM Towns ZIP/CUE/IMG intake reads original media in RAM, verifies the
  source-owned graphics/dungeon pair and preserves virtual source ownership.
- Real FM Towns M12/M11 startup, title and gameplay corpus checks pass with
  the authentic FM Towns archive and English DOS companion.
- The authentic Amiga installer archive now reaches title, original New Game,
  runtime and a visible native CHARSHEET inventory frame. Its 121×72 RAW4
  source is clipped to the original 119×70 destination using verified GDAT
  pixels and palette, rather than a substitute surface.
- The authentic PC-DOS ZIP now starts through both CLI and the start menu.
  M12 retains its verified `data/GRAPHICS.DAT` and `data/DUNGEON.DAT` virtual
  paths and the native DM2 boot owner reads them only in RAM.
- Generic ZIP hash discoveries remain diagnostic-only: they cannot claim a
  DM2 runtime route or redirect data into a cache. Only a supported,
  edition-specific archive owner may publish a native in-memory launch path.
- The authentic PC-DOS ZIP SKSAVE corpus is now also read directly in memory.
  The source scanner recognises all four `data/sksaveN.dat` primaries and four
  backups, records virtual archive paths and complete-file hashes, and can
  reread each receipt-bound payload without extracting a game-data member.
  The public slot scan, validity, and bounded-read APIs use the same virtual
  paths, so start-menu resume discovery does not require an unpacked save.
- The authentic Amiga installer now binds its native big-endian, 16-colour
  `INTERFACE_GENERAL/0` PalIRGB field 0 rather than PC field `0xfe`/PAL16.
  Its runtime HUD uses the source palette's physical-index receipt, matching
  the original 4-bit Amiga images without a fabricated local palette. The ZIP
  remains memory-owned through the native installer path. The current
  `dm2_v1_amiga_native_cli_boot` regression verifies the M12 New Game route,
  an accepted first frame with authentic assets and zero fallbacks, its
  presented screenshot, and the native input matrix. Physical M5 rendering
  and exact visual parity remain unverified.
- The authentic Macintosh retail ZIP now keeps its normal 256-row
  `PalIRGB`/`dtPalette16` pair rather than being mistaken for the Amiga
  16-colour palette layout solely because both formats are big-endian. Its
  start-menu/title/New Game/movement route produces an accepted M11 frame with
  real assets and zero fallback draws, directly from the original ZIP in RAM.
- The authentic Macintosh *First Chapter* demo is explicitly fail-closed in
  the CLI regression suite.  An explicit demo archive is isolated from all
  sibling media and must never become a retail DM2 runtime owner.
- The DOS archive save matrix now verifies every supplied primary and backup
  `SKSAVE` through the native, read-only start-menu resume handoff. It treats
  frame acceptance as a separate presentation boundary, so a valid source
  load is not rejected merely because its initial saved pose has not yet
  supplied a renderable viewport transaction.
- DM2 Macintosh real-media tests now select retail and First Chapter archives
  by their locked SHA-256 identities across the original and duplicate-suffixed
  filenames. This keeps retail boot coverage on the full archive and the
  negative admission test on the demo when both share a basename.
- 2026-10-24: DM2 startup now keeps elapsed scheduler ticks across delayed
  host presents for its source-timed MVE, QuickTime, FM Towns, and Amiga
  animation paths. Overdue source steps can be consumed in order before the
  next host present, so low display refresh does not stretch the intro timeline.
  The 16 ms and 20 ms source scheduler intervals remain independent of game
  speed and host refresh. The DOS MVE presenter regression now simulates a
  delayed host with five overdue frames and checks source frame and audio order.
  Native-display 30/60/120 Hz capture remains pending.
- 2026-10-24: Fixed the PC-DOS MVE intro flashing black between its 12 Hz
  source frames. The shared M11 framebuffer is no longer cleared while the
  last decoded IBMIOP page remains the active source surface; a failed decode
  still clears to the fail-closed black frame. The real-media launcher test
  now checks that a redraw before the next MVE deadline preserves the complete
  displayed source page. It passes with the authentic DOS installation under
  SDL's dummy display; native-display playback and refresh-rate captures remain
  unverified. The startup ownership follows
  `SKWINSPX/src/v5/startend.cpp::DM2_INIT` and its `SHOW_MENU_SCREEN` loop.
- 2026-10-24: On an M4 Mac, the authentic DM2 DOS, Amiga, and FM Towns CLI and
  M12 start-menu runtime tests all passed against the installed original
  archives. DOS reached New Game and the first runtime through the ordinary
  menu, with the source HUD and dungeon aperture present. Amiga reached its
  first runtime through the normal 50 Hz startup and passed its input matrix.
  FM Towns AUTO selected the authentic edition with DOS, Amiga, and Mac media
  also installed, then reached the first runtime through the normal loop. These
  SDL dummy-display checks do not establish native-display refresh parity.
- 2026-11-02: corrected DM2 champion status-pane placement to use the full
  authentic RAW4 rectangle (`77x37`) on PC/Mac, FM Towns and Amiga. Retail
  DOS, Macintosh, FM Towns and Amiga real-media M11 tests pass; the DOS test
  checks the consumed runtime trace against `RECT_0xA1`, Mac checks all four
  pane plans against RAW4, and FM Towns checks its full source rectangle.
  This closes the panel half-size error only. PC French, Mac French, PC
  JewelCase, native-display parity and the remaining HUD elements remain open
  in `TODO-dm2.md`.
- 2026-11-02: corrected dynamic DM2 RAW4 health, stamina and mana fill geometry
  to scale along the vertical axis for the authenticated 5x26 source bars;
  horizontal fallback bars retain width scaling. The focused HUD render gate
  passes both geometries. Per-platform original-media visual verification
  remains open in `TODO-dm2.md`.
- 2026-12-15: Preserve the original 10,000-unit champion stat ratios through
  the HUD and resolve status-bar rectangles through the mounted RAW4 table.
  The focused bridge test and the Amiga original-media half-health rendering
  check passed. A scripted DOS runtime capture also reached the dungeon.
  This verifies the status-bar route and launch sample, with full visual and
  campaign parity still open.
  References include SKProject `skguidrw.cpp:168-235` and `skxrect.cpp:493-525`,
  [DMWeb maps](http://dmweb.free.fr/games/dungeon-master-ii/solutions/), and
  [Greatstone's map format](http://greatstone.free.fr/dm/d_mapfile.html).

- 2026-12-15: Resolve champion portraits from decoded image dimensions and
  RAW4 anchors, and draw champion names with the source six-pixel advance and
  shadow. The Amiga original-media regression checks portrait dimensions and
  name placement using a controlled font. Full platform visual parity remains open.

- 2026-12-15: Match the source dead-champion HUD path by retaining the dead
  pane and name while omitting portrait and stat fills. Render the leader name
  with SKProject's orange palette index. DOS command-plan and Amiga rendering
  regressions passed with original media.
- 2026-12-15: Route DOS HUD leader selection through the source formation
  position and event-queue owner. The original-media M11 check verifies
  current-leader and invalid-position rejection after a formation move,
  and changes the rendered HUD leader by clicking the source triangle in
  a retail save with multiple living champions. Held-object behavior still
  needs broader interaction coverage.

## 2026-12-15 — Projectile draw-slot direction

The viewport now derives its provisional projectile draw-slot key from
the object direction, independently of movement direction. This follows
SKProject `SKWINSPX/src/v5/skgdtqdb.cpp::DM2_QUERY_OBJECT_5x5_POS`, which
reads the ObjectID direction bits. A focused Rect14 plan test checks
different movement and object directions and passes 13/13 checks.
The runtime still supplies a provisional object direction, so the key
remains unverified for actual carried ObjectIDs and does not establish
complete projectile painter ordering.

## 2026-12-15 — DOS spell panel input

The PC spell panel now resolves its source controls before overlapping
dungeon controls. Rune entry, removal and cast dispatch follow SKProject
`SKWINSPX/src/v5/uiinput.cpp` events 101–108. DM2 pointer input also stays
outside the DM1 movement hit zones. An English DOS original-media M11
test verifies movement arrows, portraits, formation, rune mana debit,
recant without refund and rejection of an incomplete cast. French DOS
and other platforms were not exercised in this test run.

## 2026-12-15 — DOS floor item transfers

DOS PC-English floor items can now be picked up and placed through the
viewport's source rectangles and record chains. The shared transfer also
clears the source moneybox-open bit for classified moneyboxes, following
SKProject `SKW_121e_013a`. The placement rectangles are decoded from
the edition's compressed RAW4 data using its word order.

The original-media DOS test passes a DB10 pickup and placement at a
test-selected pose. The retained Macintosh pickup/place/pickup test also
passes. French DOS passes the same transfer test. Moneybox-specific
transfers and other platforms need separate original-media verification.

## 2026-12-15 — Door frames and physical buttons

Count the source GRAPHICSSET door jambs after their validated blits, so
the complete door material plan can be admitted to M11. Physical door
buttons now enqueue the source toggle message and release timer, with the
pressed state read from the live record pool. The DOS retail test checks
the presented button and the subsequent door movement. English and French
DOS both pass the same test.

French DOS also passes the source New Game, turn-arrow, portrait,
formation, status-pane and input-matrix checks. The French input test
ends before the save-slot checks because the retail archive lacks the
English save fixture used by the full resume test.

## 2026-12-15 — DOS moneybox ownership

Read the selected hand from the loaded source party and decode the GDAT
container-order text before parsing it. A retail English backup verifies the
six denomination positions and rejection of a held non-currency object
without changing the cursor. A separate in-memory fixture derived from
the backup changes one contained record to a two-coin stack and verifies
withdrawal and return, including preservation of the held coin when
switching the HUD leader. This synthetic case does not establish an authentic
retail coin transfer. French DOS also passes the same checks using the
English backup as a cross-edition fixture.
An original-media DOS-English M11 pointer fixture now uses the saved DB9
moneybox and DB10 child with a one-coin denomination adjustment made only
in memory. Event 233 withdraws and redeposits through the live pointer route;
the cursor and coin counts pass both postconditions. This does not prove an
unmodified original-executable moneybox transaction.
The retail DOS HUD pixel assertion now checks the source status pane under
the unfilled bar and the one-pixel black shadow. The magic-map fixtures select
indoor locations from the saved dungeon metadata and use saved map origins for
vertical destinations. The saved-map local scan now bounds record visits by
the mutable pool capacity, since a saved graph may contain more records than
the original File_header count. The full DOS moneybox real-media regression,
including all seven magic-map panel variants and six object overlays, passes
locally with the English original archive and in-memory fixture changes. The
vertical destination oracle shares the source LOCATE_OTHER_LEVEL helper with
the runtime, so this test verifies routing and saved geometry, not an
independent implementation of that locator.

## 2026-12-15 — New-game spell controls

English and French DOS original-media M11 tests now enter a rune,
verify the mana debit, recant without a refund, and dispatch an incomplete
cast when sufficient mana remains. The full English resume regression also
passes. This covers the tested control path, including the French graphics
owner, and does not establish all spell effects.

## 2026-12-15 — Directed moneybox references

Moneybox transfers now accept ObjectIDs whose direction bits set the sign
bit. The in-memory DOS fixtures exercise directed container and coin references
through withdrawal and return for English and French GDAT.

## 2026-12-15 — DOS champion facing

Route active right-panel turn buttons before overlapping squad-hand rows,
then rotate the selected champion's absolute direction as in SKProject v5
uiinput.cpp:350-359. The party direction and formation position remain
unchanged. English DOS SKSave exercises both physical pointer events in M11;
English and French GDAT tests check source route selection.

2026-12-15: DOS floor and ceiling planes now clip native source rows at
wall boundaries without rescaling the image. Retail English and French
tests compare clipped framebuffer pixels with the source planes.

2026-12-15: Native DOS floor and ceiling geometry remains stationary
during movement for the verified zero-offset GDAT rows. Retail tests compare
both frames and check the category and image offsets.

2026-12-15: Timer 0x57 clears the wall actuator's active status, matching
SKWINSPX v4 skevent.cpp:2784-2787 and the Actuator layout. Tests distinguish
the wall bit from the door button bit cleared by 0x58.

2026-12-15: DOS pointer input now operates source-facing wall buttons and
two-state switches. Retail EN/FR tests press and release a wall button and
toggle a two-state switch. Sealed buttons use the same timed press path after
checking the addressed door's seal.


2026-12-15: Wall key holes accept the matching held item and return an
existing wall item. The source-facing actuator state, linked records, hand,
charges and outgoing messages are updated together. DOS EN/FR tests exercise
a placement and retrieval round trip using a retail item as a test fixture.


2026-12-16: An occupied wall key hole without a materialized key now
uses the source record recycler or a free slot, mirrors changed records,
and retrieves the key. DOS EN/FR tests use a retail dungeon with a
controlled recyclable item and verify that its original tile loses ownership.


2026-12-16: DB2 and DB3 wall alcoves accept and return held items through
the live record chain. DOS EN/FR fixture tests exercise both directions.

2026-12-16: Front-facing DB2/DB3 alcoves bind contained DB5..DB10 records to
their GDAT image, local palette, source offsets, wall-rectangle clip, and
stack displacement. The source DOS EN/FR fixture confirms a viewport pixel
change when an item is inserted and retains both interaction directions.

2026-12-16: Treat a valid alcove item fully outside its parent clip as
non-rendered instead of marking the entire alcove chain incomplete. This keeps
unrelated offscreen stack members from suppressing visible wall controls.
Authentic DOS EN/FR door-button tests pass; native Mac, Amiga, and FM Towns
new-game real-media routes also pass. These platform boot checks do not prove
alcove pixel parity outside DOS.

2026-12-16: DOS command execution now resolves the compacted CMDSTR action
list after the source location, action, charge, and skill filters. The
magical-map panel draws those selected actions' container-GDAT icons in the
source command-slot rectangles. The English DOS map-panel regression and the
authentic SKSave1 WIELD regression pass. Unimplemented command types remain
fail-closed, and other platform variants remain open.

## Creature direction on the magic map (2026-12-17)

The map and scout centering now read DB4 direction from the source word in the edition's byte order. The record-pool regression covers all four directions in both byte orders. Original frame comparison remains open.

## DOS magic-map production rendering (2026-12-18)

`dm2_runtime_draw_magic_map` is the production PC-DOS M11 panel renderer and
is called from `dm2_v1_runtime_render_frame`. It draws the live container
panel, eligible hand-action icons and rune controls, then uses the retained
SKSave/dungeon owners and GDAT atlases to render the bounded visible map grid,
destination/teleporter markers, tile records, creatures, missiles and clouds.
`dm2_v1_runtime_click_magic_map` applies the matching DOS scout destination
transaction. This is separate from the callback-only
`dm2_v1_draw_majic_map` helper, whose map-grid completion receipt remains
unbound.

The retail DOS real-media regression passed with seven map-panel/scout cases
and six map-overlay cases. It checks opened-vs-closed frame changes, source
label glyph pixels, marker pixels against the authentic container GDAT atlas,
destination clicks, and overlay changes. It exercises an in-memory fixture
derived from the supplied original archive/save; it is not an unmodified
same-pose comparison against an original-executable screenshot.

Remaining work: add and verify native map-panel owners for Mac, Amiga and FM
Towns/other supported editions; finish and source-test record-bearing tile
summary/material branches; compare corresponding frames from the original
game where available. DOS success does not establish those routes or full
map-chip parity.

## DOS inventory poison status HUD (2026-12-18)

Corrected the poison-status owner to match PC-DOS `SKW_DRAW_FOOD_WATER_POISON_PANEL`
and SKProject SPX-v5 `DRAW_FOOD_WATER_POISON_PANEL`: the hero's `poisoned`
timer count gates both the poison label and bar, while `poison` supplies the
amount. The bar uses RAW4 rectangle `0x1f3`, palette index 8, floor 0 and
maximum `0x0c00`. The runtime hero receipt now exposes the source counter.

The registered `dm2_v1_dos_m11_poison_hud_real_media` test passes against the
retail DOS-English archive. It starts two independent resume sessions and
mutates only their in-memory SKSAVE candidates. The zero-count case checks
that the poison label remains at the panel underlay; the active case checks
the GDAT label pixels and transparency plus the scaled RAW4 bar pixels. The
test also fails if rect `0x1f3` is absent. Original save bytes are not written.

## DM2 DOS item survey stat bars and charge word (2026-12-18)

The DOS item survey now resolves charge bars for chargeable DB5/6/10 items and
strength/power bars for DB5/6/8 from source record fields. The M11 renderer
uses the original stat-bar draw helper with source RAW4 scaling and font/palette
callbacks. Its real-media regression requires bars on the selected held item
and compares filled, remainder and background pixels against the scaled source
rectangles while masking glyph overlays. The DOS-English test passes.

The same audit corrected item W2 handling to byte offset 2 for four-byte DB
records. Hand action admission, charge consumption/query, inventory animation,
and keyhole retrieval now use this word while preserving following link fields.
Optional DBSPEC/CMDSTR fields default to zero as in DOS, and a failed action
postcondition leaves charge and repeat state unchanged. French DOS and other
platforms, plus full class-by-class bar coverage, remain open. Source references:
SKProject `SKWINDOS/dm2byf.cpp:716-812`, `dm2byb.cpp:883-898`, and
`c_rect.cpp:640-682`.

## DOS New Game push/pull body transaction (2026-12-22)

A DOS New Game original-media test mounts an existing DB4 type-22 body at
map 11 `(8,10)`, changes only the party pose in memory to `(7,10,E)`, and
finds an opaque center-zone C080 hit. The retail arrow-5 pointer and click
move the body to `(8,9)` and the party into `(8,10)` after one runtime tick.
The test checks reduced hero stamina, complete decoded/raw source and
destination tile-chain mirrors, and conservation of all handles across the
two cells. In the same pose, arrows 0–4 are blocked at preview without moving
the party or body or changing hero-0 stamina. It passed against the local DOS
English ZIP.
This verifies the tested live transaction, not a natural campaign route,
original-executable timing, other arrows or full push/pull parity.

A separate DOS New Game fixture uses mounted DB4 `0x1113` at map 3 `(19,7)`.
From an in-memory party pose `(18,7,E)`, an opaque center click and retail
arrow 2 execute SKProject's command-4 pull path
(`SKWINSPX/src/v5/skevents.cpp::DM2_PUSH_PULL_RIGID_BODY`, 467–581).
After one runtime tick the body occupies the party's old cell `(18,7)` and
the party stands at `(18,8)`. Hero-0 stamina decreases; both decoded/raw
tile chains agree and the set of handles in the two cells is conserved.
The focused local DOS English original-media test passed. This does not
establish a natural campaign route or original-executable timing.

A third New Game fixture uses mounted type-7 DB4 `0x1080` (source AI weight
95) on map 20 `(8,4)`. It moves only the party pose to `(8,5,N)` and leaves
the retail hero stats and RNG seed unchanged. The opaque center click and
arrow 2 fail the lift immediately: the body and party stay in place, hero-0
stamina falls by five, the source RNG advances, and the two tile chains retain
all their handles. The focused DOS English original-media test passed.
This verifies the tested natural-stat failure outcome, not the DOS
executable's exact RNG value or audible failed-lift sound.

## Historical DOS push/pull fixture (invalidated 2026-12-22)

The corrected DOS SKSAVE0 decoder has an end marker at map 11 `(7,10)`;
there is no DB4 body there. The push/pull assertions below came from the
earlier invalid save decode and are **not current verification evidence**.
The related original-media CTests now skip when that body is absent. A new
fixture must use an authenticated present creature and a center-zone
viewport click before its remaining paths can be called verified again.

An authentic DOS SKSAVE0 fixture with an in-memory party pose exercises the
retail C080 creature hit and GDAT arrow click. Arrow 1 moves the party and DB4
body on exactly the eighth runtime tick, with no partial earlier move, and
reduces eligible heroes' stamina. Five other arrow previews are blocked in
this map pose without moving the party or
body or changing stamina. A separate pending transaction is cancelled when
the party pose changes before reentry; the DB4 body remains in place after 16
ticks. Eleven authentic-media tests and the data-free pending-state test pass.
The pointer positions for bottom sectors were corrected from offscreen y=200
to onscreen y=160. A second in-memory party pose beside the same authentic
DB4 body verifies pull arrows 3 and 4: each moves the body into the party's
old tile, steps the party to the source direction, and lowers eligible hero
stamina after eight ticks. The fixture does not establish a campaign route,
command-4 pull success, other countdown branches, RNG parity or complete
record-chain integrity.
An additional authentic-save test selects pull arrow 2 in that pose. After
16 ticks, the blocked party step has left party position, facing and both
body cells unchanged, while eligible heroes have paid lift stamina. This
matches SKProject `skevents.cpp:552-581` and `skmove.cpp:303-342,805-905`.
Another isolated SKSAVE0 fixture lowers hero stamina in memory and fixes the
test RNG seed to 4. The arrow-1 lift fails immediately, leaving party pose
and DB4 cells unchanged and charging the source five-point stamina cost to
each eligible living hero, clamped to zero. The unchanged-save baseline test
still verifies the successful arrow-1 move. This fixture does not establish
an unchanged-retail-seed failure rate or full RNG parity.

## Historical DOS push/pull two-cell chain checks (invalidated 2026-12-22)

The authentic SKSAVE0 push arrow 1 and pull arrows 3 and 4 check the source
and destination tile chains before and after their eight-tick moves. Starting
from each dungeon
tile root, the live decoded-pool and raw-dungeon next links agree when their
terminal NULL and END markers are interpreted as exhausted links. The fixture
contains both terminal forms. The DB4 handle leaves the source and enters the
destination, and the complete set of handles in those two cells is conserved.
An in-memory nonterminal link mismatch is rejected, and the original bytes
are restored before the click.
The three arrow tests passed historically with their expanded chain checks.
This does not prove other cells, save/reload persistence or a successful
source command 4 pull (arrow 2).

## Historical DOS push/pull Aura of Speed fixture (invalidated 2026-12-22)

An isolated authentic SKSAVE0 fixture raises one hero's spell skill and mana
only in memory, then casts Aura of Speed through the committed runtime spell
path. Arrow 1 moves the party and DB4 body on the click with zero runtime
ticks, while the two affected tile chains conserve their record handles.
The unchanged-save baseline still completes after exactly eight ticks. This
checks the source Aura of Speed walk-delay branch in this pose; it does not
establish natural spell availability or other immediate movement branches.

## DM2 DOS WIELD positive-hit fixture (2026-12-19)

A corrected-mask SKSAVE1 test keeps the original archive unchanged. It uses
already-active DB4 `0x1000` at map 3 `(8,11)` and moves only the party to the
adjacent floor in memory. The strengthened variant raises hero 0's combat
statistics. WIELD applies two damage to CAII; a source-scheduled think tick
transfers it to DB4 HP (10261 to 10259). Aggregate skill 0 and learned skill
5 gain 20 XP each. This verifies bounded pending damage, HP and XP for the
fixture. It does not verify natural campaign input, level-up behavior or
the combat UI.

## DM2 DOS WIELD retail-stat positive hit (2026-12-20)

The same SKSAVE1 target also yields a hit with hero 0's saved abilities,
skills, stamina, equipment and RNG seed unchanged. Only the adjacent party
pose changes in memory. The WIELD calculation hits for two damage, which
becomes DB4 HP 10261 to 10259 on the scheduled think tick. Aggregate skill 0
and learned skill 5 each gain 20 XP. This proves one retail-stat hit under
the stated fixture conditions, not continuous campaign input or complete
combat parity.

## DM2 DOS public-route retail WIELD hit (2026-12-22)

An authentic SKSAVE1.dat Resume test starts at map 11 `(15,10,2)` with the
saved hero stats, equipment, RNG and party pose unchanged. Public movement
goes north once and west ten times to `(5,9)`, then turns south to face the
saved DB4 `0x1003` at `(5,10)`. Hero 0's WIELD command hits for two pending
damage; aggregate skill 0 XP rises from 21728 to 21730. The creature has
160 HP before the hit. DOS `SKW_ATTACK_CREATURE` passes the creature cell to
CAII allocation, which queues its first think timer. The runtime WIELD
bridge had passed the party cell instead, leaving the new CAII slot without
a timer. After correcting that handoff, one natural think tick changes HP
to 158 and clears pending damage, with no test-only timer scheduling. All
four DOS WIELD original-media tests pass locally. This proves the continuous
saved-party route and its damage/XP postconditions; original-executable
input timing and full combat parity remain open.

## DM2 source timer due-tick refresh (2026-12-22)

The bounded DM2 timer queue can now refresh a live ticket's map and due tick
and reinsert it in source comparison order without changing its ticket or
source slot. SKProject `SKWINSPX/src/v5/sktimer.cpp::DM2_timer_3a15_05f7`
(284–290) re-heaps the changed timer after the hero-damage extension. The
focused timeline test verifies both later and earlier due ticks, stable
identity, dispatch order and fail-closed invalid inputs. This is queue
infrastructure; it does not yet apply pending hero damage or draw its HUD
indicator.

## DM2 DOS wall creature generator (2026-12-19)

DOS `SKWINDOS/dm2bya.cpp:5925-5943` dispatches wall DB3 type `0x2e` to
`SKW_ALLOC_NEW_CREATURE`; the floor branch with the same type instead moves
the party. The live DOS wall-mecha transaction now uses the existing DB4,
CAII, timer, RNG and sound owners. An authentic SKSAVE0 session fixture selects
map 1 in memory and activates its original actuator at `(14,7)` through a
source `0x04` timer. A nonzero action leaves `(8,6)` empty; action zero creates
a type-42 DB4 there, with HP in the DOS source range, a CAII slot, and W8 set
to the actuator's animation override. The retail save and dungeon data remain
unchanged. This does not prove natural activation or floor-branch parity.

The original map-1 relay at `(12,13)` targets the tick generator at `(14,10)`,
which targets the wall generator. A source `0x04` timer injected at that relay
now propagates through the original DB3 records and creates the same live
DB4/CAII creature. The integration first exposed an incorrect W4 bit extract
in `dm2_v1_continue_tick_generator`: C integer promotion retained higher
bits after a left shift, whereas DOS `SKWINDOS/dm2bya.cpp:5606-5633`
extracts from a 16-bit word. Explicit right-shift masks correct the action
and continuation fields. The authenticated SKSAVE0 fixture checks the relay
and tick-generator records before dispatch; original data is untouched.
On the current authenticated DOS archive, the live map-1 control words are
`0x03a4` for the wall generator and `0x0084` for both the relay and tick
generator. The original-media test previously required versions with bit 2
cleared, so it stopped before dispatch. After correcting those exact record
checks, the relay-to-creature timer-chain test passes again.
The player's natural trigger remains unverified.

## DM2 DOS floor party-move actuator (2026-12-19)

DOS `SKWINDOS/dm2bya.cpp:6187-6211` decodes floor DB3 type `0x2e` to
`R_3BF83`, using the timer tile or W6 coordinates and an absolute or
party-relative W4 facing. Firestaff now separates this floor dispatch from
wall `0x2e` creature generation. A source-shaped in-memory change to the
single-DB3 floor tile on original DOS map 22 `(3,3)` verifies a forced
type-`0x04` timer moves the party within the map, sets its facing and rotates
one source hero's formation position and absolute direction. A second timer
with an out-of-bounds destination is rejected without changing that pose or
formation. The unit test covers both coordinate and facing decode branches.
The archive is unchanged. Mixed-actuator order, natural activation and other
editions remain unverified.

The same session then puts the party on original map 9 and sends the floor
timer to map 22. An out-of-bounds destination rejects without changing map,
pose or the observed hero formation. A valid W6 destination moves the party
to map 22, sets facing and rotates that hero. The next frame is runtime-owned
and has a GDAT provider. Its material-valid result matches direct selection
of the same map-22 pose; both are currently false. This narrows the observed
invalid frame to that pose rather than the cross-map transition, but does
not prove visual parity or all `LOAD_NEWMAP` side effects. The cross-map
fixture also exposed that rejected timer rollback replaces the live record
pool; the test reacquires its DB3 pointer before the next timer.

## DM2 DB8 and DB9 class bitfields (2026-12-19)

`SKULLWIN/c_record.cpp:253-259` truncates the doubled DB8 word to 16 bits
before shifting out its class. Firestaff retained the high flag as class bit
`0x80`. The original DOS DUNGEON.DAT contains 83 DB8 records with that flag;
the real-media graph test now checks each against the source class field.
For example, original DB8 `0x2000` has W2=`0x830f`: its source class is 3,
whereas the old promoted expression returned 131. DOS M11, DOS moneybox,
Macintosh floor pickup and the focused core test pass after the correction.

`SKULLWIN/c_record.cpp:263-271` masks a shifted DB9 W4 to 16 bits before
extracting the class high field. Firestaff's promoted C expression had let
other low W4 flags contribute to that field. The production
`dm2_v1_skproject_query_cls2_from_record` now extracts only W4 bits 1-2.
A source-shaped DB9 record with W4=`0x4011` distinguishes the old and new
results and passes the focused test. The DOS English and French moneybox
fixtures, wider M11 new-game test, and Macintosh new-game and floor-pickup
original-media tests pass after the change. The surveyed DOS
save's DB9 records did not expose a differing class value, so this is source
parity with regression coverage, not an observed retail visual correction.

## DM2 DOS cursor-owned food and water (2026-12-19)

DOS mouth event 70 reads food and charged water from the cursor. Firestaff's
food transaction now clears only that cursor before deallocation; charged
water retains it and spends one charge. Both accept a cursor object distinct
from the active hero's equipped hand. Separate original `sksave2.bak`
in-memory candidates move an existing inventory food or charged-water item
to the cursor, then check the meter, record state, cursor, unchanged equipped
slot and snapshot inventory mirror. DOS viewport floor pickup now places its
detached item only in the cursor; the authenticated map-16 New Game food test
checks the equipped slot remains unchanged after pickup and mouth consumption.
That test sets its pose to the source square; campaign navigation remains open.

## DM2 DOS water item mouth action (2026-12-19)

DOS `SKW_IS_MISCITEM_DRINK_WATER` (`SKWINDOS/dm2byb.cpp:935-948`)
checks DBSPEC field 0 bit 0 and positive item charge, spends one charge,
and retains the object in the hand. `SKW_PLAYER_CONSUME_OBJECT`
(`dm2byf.cpp:7198-7208`) then adds `0x320` water up to `0x800`.
The PC M11 event-70 route now commits those source-owned record and hero
updates for a charged DB5, DB6 or DB10 object, including New Game sessions.
The DOS-English original-media M11 test cuts a charged map-0 DB10 record
from its original wall-square chain into the in-memory hand and verifies the
square no longer owns it. The test checks that the original food and water
fixture cells are non-passable walls. It then verifies the retail mouth
hitbox, water gain, hand retention, each charge decrement, and rejection
after charge exhaustion. The registered French DOS New Game input test also
passes this path with the local French archive. These tests do not prove a
natural floor-pickup route, French Resume or non-DOS editions.

## DM2 DOS potion kind bitfield correction (2026-12-19)

SKWINDOS `ulrshift(W2, 1, 9) - 6` extracts DB8 W2 bits 8–14; SPX v5
uses the same 16-bit shift. Firestaff previously read bits 9–15. The
authentic `sksave2.bak` DB8 `0x2000` has W2 `0x1400`, class-2 value 20,
and is an empty flask. Previous tests treated it as kind 4 because of the
incorrect decoder; those results did not prove retail antidote consumption.
The DOS runtime now uses the source bitfield. The positive kind tests encode
W2 as `((kind + 6) << 8) | power` only in private candidates; the saved
archive and baseline spell and menu tests are unchanged. The antidote test
also sets W2 bit 15 in a poisoned candidate and verifies that the kind is
unchanged. Natural pickup and
retail consumption of any particular potion still need separate evidence.
An independent DOS M11 original-media test moves that unmodified W2
`0x1400` record to the cursor in private SKSAVE2 candidate memory, then
clicks the retail event-70 mouth rectangle. The click is ignored and the
cursor, hero state, session hero/snapshot, DB8 pool record and raw dungeon
record retain their separate pre-click values. This proves rejection at the
M11 pointer route; natural acquisition remains open.

## DM2 DOS antidote mouth action (2026-12-19)

The DOS event-70 M11 path now accepts cursor-held DB8 potion kind 4 for a living
hero, applies `SKW_2c1d_1bb5` poison-timer cure in source-slot order, consumes
the potion and returns a newly allocated empty DB8 flask type `0x14` to the
cursor. The equipped hero hand slot is separate. Record
pools, hero, timer queue, raw dungeon mirror and hand selection roll back on
transaction failure. The original `sksave2.bak` contains empty DB8 `0x2000`
in a dead hero's inventory; positive tests re-encode its W2 as source kind 4
only in candidate memory and move it to a living cursor. The original-media
M11 test clicks the retail mouth hitbox and checks
the flask. A separate poisoned in-memory fixture starts with two timers worth
3 and 7 in opposite tick/source-slot order and verifies cure amount 8 leaves
poison 2 and the second source timer worth 2. The original source-invalid
kind-14 empty-flask fixture
checks unchanged hand, hero, records and timers. The original archive is not
modified. Later sections cover the other kinds in bounded DOS candidate
tests; natural acquisition, save/reload and non-DOS routes remain open.

## DM2 DOS cursor-owned potion event 70 (2026-12-19)

`SKW_PLAYER_CONSUME_OBJECT` with the mouth event's slot `-1` takes the potion
from `savegamewpc.w0` and returns the new empty flask through
`SKW_TAKE_OBJECT`; it does not replace the selected hero's inventory hand.
Firestaff's DOS potion transaction now uses its cursor-only setter and keeps
`hero.item[hand]` and the inventory mirror unchanged. An independent M11 test
removes original empty `sksave2.bak` DB8 `0x2000` from dead hero 1's slot 9
only in candidate memory, re-encodes its kind there, sets it as the candidate
cursor object, and clicks the
retail mouth hitbox. It checks kind-4 cure, cursor/snapshot flask type `0x14`,
and the living hero's unchanged hand slot. All ten focused DOS potion CTests
passed against local original media. This constructed handoff does not prove
natural pickup, save/reload, or inventory-slot command consumption.
The nine earlier potion fixtures now use the same cursor-only candidate owner
and assert that the equipped hero slot is unchanged after consumption; where
they already read the session snapshot, they also check its inventory mirror.

## DM2 DOS water potion mouth action (2026-12-19)

The DOS event-70 potion transaction also accepts DB8 kind 9 and applies
`SKW_PLAYER_CONSUME_OBJECT` water gain `min(water + 0x640, 0x800)` before
replacing the potion with the same empty flask. A separate original-media
test changes only the in-memory `sksave2.bak` DB8 `0x2000` class-2 value from
empty-flask 20 to potion-kind-9 value 15.
It checks water gains at initial values 0 and 700, including saturation at
2048, the source hero and session snapshot, and pool/raw flask agreement.
The original archive remains unchanged. This establishes only the DOS
kind-9 transaction for that constructed state; natural potion acquisition,
save/reload, other potion kinds and other editions remain open.

## DM2 DOS ability potions (2026-12-19)

The DOS potion transaction now handles kinds 0–3 through the existing
`dm2_v1_hero_2c1d_0300` ability adjustment: dexterity, strength, wizardry,
and vitality respectively. Kinds 0, 2, and 3 use `power / 25 + 8`; kind 1
uses `power / 35 + 5`. A separate original-media test changes only the
in-memory `sksave2.bak` DB8 `0x2000` kind and power. It checks each kind at
powers 0 and 255, including the 220 ability cap, unchanged neighboring hero
fields, empty flask type, source snapshot and pool/raw mirror. This verifies
constructed DOS states only; natural acquisition, save/reload and other
editions remain open.

## DM2 DOS stamina and mana potions (2026-12-19)

The DOS potion transaction now handles kind 5 stamina and kind 7 mana using
`SKW_PLAYER_CONSUME_OBJECT`'s signed integer formulas. SKProject computes the
shared `wordrg6` divisor before the kind switch; for power 35 its denominator
is zero. Firestaff rejects that encoded power before mutating any kind. The
kind-5 test checks power 0, 34 and 36, including the source's negative gain
at 36 under DOS/x86 arithmetic shift semantics. Kind 7 checks normal gain,
over-max damping and the 900 intermediate cap. Both reject power 35 without
changing the hand, hero or DB8 record. The original-media fixture modifies
only an in-memory copy of `sksave2.bak` DB8 `0x2000`; successful cases check
the empty flask, session snapshot and pool/raw mirror. This is bounded DOS
evidence, not a claim about natural acquisition, save/reload or other editions.

## DM2 DOS HP and injury potion (2026-12-19)

The DOS potion transaction handles kind 8 with source `curHP +=
maxHP / wordrg6` and the injury-mask RNG loop. The first pass consumes
`max(1, power / 42)` draws; later passes consume one, up to ten passes.
The live session RNG is copied into the transaction backup and restored on
rollback. A narrow read-only getter exposes its live seed for postconditions;
the session snapshot's legacy seed does not track this stream. The separate
original-media test changes only an in-memory copy of `sksave2.bak` DB8
`0x2000`. With maxHP 160, it checks HP 100 to 120 and 155 to 175 without
an HP cap. Seed 0 clears injury bit 1 in one draw, including a power-84 case
where the first pass consumes both required draws. Seed `0x4cb08541` keeps
injury bit 2 for ten draws, leaving live seed `0xd13da3cb`; the eleventh
would clear it. The test checks the source hero snapshot, empty flask and
pool/raw mirror. The archive is unchanged. Natural acquisition, save/reload,
post-RNG transaction failure and other editions remain unverified.

## DM2 DOS timed aura potion (2026-12-19)

DOS potion kind 6 now applies `SKW_2c1d_0009`'s aura-2 path to the living
drinker. At power 0, `wordrg22=8`, aura power is 12 and a type-0x48 timer
expires after 144 ticks. A changed aura clears the prior power and strips
the drinker's bit from overlapping enchantment timers. If any of the four
hero slots retains power above 50, the new power is quartered while the
timer duration remains based on the original value. The DOS hero's power
uses 16-bit accumulation, unlike the existing SPX spell path's byte cast.

The original-media test changes only an in-memory copy of `sksave2.bak`
DB8 `0x2000`. It checks a new timer's mask, value and due tick; stripping
one bit from a shared existing timer; power 250 to 253 without byte wrap;
the empty flask and hero snapshot; and unchanged hand, hero, DB8 bytes and
enchantment timers when a full queue rejects the new timer. The archive is
unchanged. Equal-tick source-slot ordering, multiple overlaps, timer expiry
through live gameplay, natural acquisition and other editions remain open.

An independent M11 pointer test clicks the retail DOS event-70 inventory
mouth hitbox with the same original DB8 changed to kind 6 only in candidate
memory. It verifies the pointer returns REDRAW, creates the empty flask,
sets hero aura 2/power 12 and redraw flags, publishes a type-0x48 timer for
actor 1 with value 12 due after 144 ticks, and mirrors the hero into the
session snapshot. The existing kind-4 M11 pointer test still passes. Other
potion kinds have direct runtime tests but no M11 pointer test.

A separate original-media in-memory kind-6 fixture leaves the saved timer
queue intact and drives the live runtime clock. At tick 143 after drinking,
the actor-1 type-0x48 timer and hero power 12 remain. On tick 144, the
timer is removed, the live hero's power reaches zero while aura type 2
remains, and the timer dispatcher reports one successful type-0x48 dispatch.
The 144 ticks may also advance other saved timers, mana and environment;
this test isolates its assertions, not the whole game state. It does not
exercise M11's presentation clock or prove save/reload behavior.

## Wake-up viewport callback, 2026-12-19

The SKW_38c8_0060 compatibility handler now requests restoration of the
inventory viewport after drawing wake-up text, matching SKProject
SKWINDOS/dm2bya.cpp:3873-3884. The focused callback test checks the order
and the false argument. This verifies the isolated handler contract.

## Cryocell viewport receipt, 2026-12-19

SKProject SKWINDOS/dm2byb.cpp:917-932 restores the inventory viewport
for the active lever. The compatibility receipt now records that request
instead of a drawings-completed request. The focused test covers the
receipt; a production consumer remains to be connected.

## HUD source address validation, 2026-12-19

Unknown HUD fields are rejected before resolving GDAT addresses. The focused
check validates admission and the M11 command family against original DOS
GRAPHICS.DAT. This does not establish full viewport parity.

## DM2 DOS New Game floor food to mouth (2026-12-19)

The original DOS map-16 floor square `(4,3)` carries DB10 `0x2878`, whose
retail GDAT food delta is 250. The former fixture at passable `(4,4)` facing
north drew the item but could not publish a click target: its relative
direction zero is blocked by the source-cell-3 gate. The revised fixture
selects the item's passable square `(4,3)` and uses the same-square click.
The original-media regression clicks that target, verifies that its square
chain releases ownership and the leader hand receives the record, then clicks
the retail inventory mouth event 70. The hand clears and food rises from
1592 to 1842. This proves the bounded New Game pickup-to-mouth route. Natural
navigation from the starting map, food sound/animation and other editions
remain open.

## DM2 DOS mouth status redraw flags (2026-12-19)

SKProject `SKWINDOS/dm2byf.cpp:7240` sets the source hero's status redraw
bits after consuming an item. The DOS food and charged-water mouth routes
now set `0x3800` in the hero flag before copying the snapshot. The existing
original-media New Game test checks the flags after both routes. It does not
verify audible consumption sound or complete HUD frame timing.

## HUD number formatting, 2026-12-19

SKProject uses space-padded current/max fields and unpadded result text.
Focused tests cover both widths, result values and missing coin tables.

## DM2 DOS mouth sound request (2026-12-19)

SKProject `SKWINDOS/dm2byf.cpp:7239` requests the hero-type consumption
sound after both food and water. The DOS mouth transactions now route the
same class, fallback hero type, party position, priority, volume and immediate
mode through the owned GEN2 sound queue, then invoke its immediate playback
path when the source sample resolves. The original-media New Game test checks
one request per successful food or charged-water event. It does not prove
queue acceptance, audible playback or that every edition binds this sound.

SKProject `SKWINDOS/src/c_sfx.cpp:345-373` passes GEN1/GEN2 sound
arguments as category, field, index when searching the source sound table.
Firestaff stores GDAT rows as category, index, field, so the GEN adapters now
swap the final two values at lookup. The focused queue test covers both GEN
paths; the original DOS GDAT test resolves the retail food/water fallback
`(0x16, 0xfe, 0x83)` through GEN2. A live New Game diagnostic observed a
mouth request reaching the playback backend on maps 8, 11 and 24, with one
voice accepted and no backend-unavailable flag. This is not a recorded
speaker-output comparison or cross-platform proof.
The original-media SDL dummy-driver regression now carries that retail
fallback through source-order GEN2, queue playback and SDL voice start in
one process. It proves backend admission for this sample, not acoustic output.

## DM2 push/pull failed-lift sound timing (2026-12-19)

SKProject `SKWINSPX/src/v5/skevents.cpp:614` requests the living hero's
failed-lift sound with a one-tick delay, priority `0x69` and volume `0xc8`.
The runtime now passes those values in the compatibility queue's parameter
order. The previous DOS push/pull fixture is invalidated as described above;
the separate New Game map-20 fixture now verifies its party, creature and
stamina failure outcome from an in-memory pose.
The focused sound-argument test does not prove audible playback.

## DM2 wall and thrown-item sound arguments (2026-12-19)

SKProject `SKWINDOS/dm2byf.cpp:1621-1638` and `dm2byh.cpp:453` pass
delay, priority and volume to GEN2. The fixed-delay runtime wall and ordinary
thrown-item callers now translate those arguments to the compatibility wrapper's
priority, volume and delay order. Existing wall and projectile tests cover
nearby gameplay paths; they do not prove this sound is queued or audible.

## DM2 DOS large floor pile diagnostic (2026-12-19)

An isolated read-only census of original DOS square chains found 42 DB5..DB10
items on map 19 `(2,4)`, including charged water `0x2835` and `0xe83e`, and
a maximum of 89 items on map 24 `(2,1)`. Both map-19 adjacent passable poses
rendered eight other items but published neither water handle as a click
target. The current viewport budget is eight items; this establishes a
bounded pickup gap, not a working large-pile or natural water route. The
diagnostic used a temporary test copy under `/dev/shm` and did not change
original media.

## DM2 DOS ornate animator sound request (2026-12-19)

SKProject `SKWINDOS/dm2bya.cpp:4402` requests the type-0x32 ornament
sound with GDAT field `0x88` plus one as delay, priority `0x8c` and volume
`0x80`. The runtime now passes those values in the compatibility queue's
argument order and handles its delayed timer or immediate playback request.
An original DOS SKSAVE0 fixture injects a source type-0x04 timer into the
map-22 `(7,5)` ornament. It verifies activation and the sound request's
category, decoration, delay, priority and volume. The saved audible-map
owner rejects this test pose, so this test does not prove queue acceptance,
timer execution or audible playback.
The three ornate call sites now pass SKProject's class tuple to the queue
wrapper in the correct order. The focused real-media map-gate test and
sound-queue unit test pass; neither verifies audible sample playback.

## DM2 DOS unnamed save item rendering (2026-12-19)

The original DOS SKSAVE0 has occupied champion slots with empty legacy name
fields. The legacy editor validator rejected that snapshot, yielding a zero
viewport session identity and suppressing all static-item materials. The
presentation identity now accepts source-owned champion records when the
other session fields meet the same structural bounds. An original DOS map-19
fixture verifies a consumed material plan, item blits and opaque floor
click pixels from the saved item chain; the initial run drew eight items. A unit
regression verifies that unnamed original slots are accepted while
out-of-range coordinates remain rejected. At this stage the charged water
deeper in the 42-item pile remained unreachable through the eight-item
budget; the following entry records the larger-pile pickup route.
The former map-19 assertion mixed New Game handles with SKSAVE0's mutable
record chain and failed on the current archive. The corrected test uses the
saved map-3 root at `(19,7)` and confirms a floor-item receipt for `0x1411`,
one material blit, and an owned viewport session after Resume. The adjacent
source cell-3 view correctly has no click pixels for direction-0 `0x1411`.
The same-square view admits a click. The test stows SKSAVE0's held `0x280c`
in an originally empty backpack slot using M11 CHARSHEET pointer input,
closes the panel, then verifies that C080 moves `0x1411` from the saved tile
chain into the hand and session snapshot while the stowed item remains in
inventory. It selects the party pose in memory and does not prove a
continuous natural-navigation route or original-executable pixel parity.

## DM2 DOS large floor pile pickup (2026-12-19)

SKProject `SKULLWIN/c_gui_vp.cpp:3816-3890,3935-4066` unions drawn item
rectangles into click zones and walks floor records with placement wrapping
at 16. `c_events.cpp:734-970,1404-1664` tests a zone and chooses the last
opaque hit in its direction group. The viewport now admits up to 256 visible
item materials and keeps opaque floor pixel owners per view slot and record
direction, separately from the 13 source click zones. The existing pickup
transaction still requires raw and decoded record-chain agreement.

An original DOS NEW GAME fixture selects a passable pose east of map-19
`(2,4)`, renders at least 42 item blits, clicks charged water `0x2835`
through M11, and verifies hand ownership, removal from the original square
chain, retention of the other water item and invalidation of the old click
surface. This proves that test-selected pose and item, not the campaign's
natural navigation route or every large pile and platform. The global 256
item bound and exact source zone admission across all view cells remain open.

## DM2 map-24 item-cache lifetime (2026-12-20)

The original map-24 `(2,1)` pile contains 89 objects. Its 86 presented
item materials exceeded the boot GDAT cache's 16 reusable image slots.
The runtime retained borrowed pixel pointers while fetching the whole list,
so cache eviction changed earlier pixels before viewport validation. All 86
materials were blocked and M11 rejected the frame. The binder now keeps
bounded, frame-owned copies of authenticated item pixels through synchronous
rendering and releases them on normal and early-return paths.

An original DOS NEW GAME test selects a passable map-41 pose, enters the
original party teleporter to map 24, then walks west through normal runtime
movement. At `(5,1)`, `(4,1)` and `(3,1)`, M11 accepts frames with 86 item
materials and no blocked draws. The crowd of visible objects hides the target
from `(3,1,W)`; one further west step and two turns reach `(2,1,E)`, where
an M11 pointer click picks up original DB8 `0x201e` into the cursor. This
proves that test-selected
navigation and pickup path. The test selects hero 0's action hand through its
source-positioned M11 pointer event, opens the inventory panel through M11
input, and uses the original M11 mouth event to consume that source-kind-8
potion: HP rises from 830 to 893, while mana, stamina and equipped hand slots
stay unchanged. The same DB8 becomes an empty flask (`W2=0x1400`) in the
cursor and remains detached from the floor chain. This does not prove natural
campaign arrival at map 41, allocation-failure behavior, or other potion kinds.

A separate original Macintosh NEW GAME test takes the same map-41 party
teleporter and walks to map-24 `(5,1)`. M11 accepts a frame with 85 item
materials, 85 item traces and no blocked draws. From `(3,1)`, a source-admitted
M11 click picks up original DB8 `0xa01d` (class 19/14, `W2=0x8e0f`) into the
cursor and removes it from the floor chain. After a test-side action-hand
selection, the original Mac F1 inventory route opens CHARSHEET and its
CODE(8) view-8 event 70 at RAW4 rectangle `0x221` consumes the kind-8 potion.
The cursor receives a new empty DB8 flask (class 19/20, big-endian
`W2=0x1400`) whose pool and raw records agree; the equipped hand and floor
chain stay unchanged. SKProject clamps Mac HP after consumption. The tested
hero starts at full HP and remains there, so the numerical gain and clamp
cannot be separated by this test. Mac injury RNG, other potion kinds, food,
water, action-hand pointer selection and other Mac editions remain open.
An untracked, temporary private candidate fixture changed only hero 0's
pre-commit HP from 830 to 730. The same original DB8 and M11 pickup/mouth
route raised HP to 793 (`730 + 830 / 13`) and kept the empty-flask checks.
This verifies positive healing in the private candidate; the committed
baseline still tests the unmodified full-HP pose. The fixture does not prove
a naturally injured Mac pose or isolate the full-HP clamp.
Original Amiga and FM Towns NEW GAME tests also take the map-41 party
teleporter and reach map-24 `(5,1)`. Each accepts an M11 frame with 86
item material commands and traces and no blocked draws. The Amiga test then
walks to `(3,1)`, confirms the original DB8 `0x601e` viewport target at
`(115,125)` and picks it up through M11. The cursor and session snapshot own
that handle and the original floor chain no longer contains it. This proves
the Amiga pickup path at this test-selected pose; Amiga potion consumption,
other floor cells and Amiga placement remain unverified. The original FM Towns
test takes the same pose and picks up DB8 `0x601e` at `(115,125)` through the
authenticated event-80 Rect 7 route. Its cursor and session snapshot own the
handle and the floor chain no longer contains it. This verifies FM Towns
pickup for this pose only. An original event-118 click at `(282,45)` selects
hero 0/hand 0 from formation-relative position 1. After the M11 CHARSHEET
toggle, authenticated SKULL.EXP event 70 at Rect `0x8221` consumes
that original kind-8 DB8. Hero 0 starts at full HP and gains `maxHP / 13`
without a Mac-specific clamp. The cursor receives a new empty DB8 flask
(class 19/20, little-endian `W2=0x1400`) whose pool and raw records agree;
the equipped hand and floor chain remain unchanged. Other Towns input
rectangles, floor cells, hand positions, injury RNG and potion kinds remain
unverified.

## DM2 DOS current-square floor pickup (2026-12-19)

SKProject `SKULLWIN/c_gui_vp.cpp:5403-5416` calls `DRAW_STATIC_OBJECT` for
source cell 0 after the twenty `table1d7029` cells; its display order admits
the first fifteen 5x5 positions. Firestaff now carries the current square
through the static material census, source pass 20, item draw order and
opaque floor click route. Generic map-sprite projection remains unchanged.

An original DOS NEW GAME fixture selects map 9 `(1,6)` facing north, checks
that the tile is floor and that DB10 `0x2831` is the original first record,
then verifies a GDAT item blit, an accepted same-square click, transfer to
the leader hand, removal from the original chain and stale-click rejection.
This establishes that selected pose and item. Source `skip00967` admission,
creature occupancy, other orientations and editions remain unverified.

## DM2 DOS and Macintosh front-floor click direction (2026-12-19)

SKProject `SKULLWIN/c_gui_vp.cpp:4315-4333,3943-4002` draws each ordinary
static item whose relative record direction matches the selected 5x5 slot,
but admits a source-cell-3 click zone only for directions 2 and 3. Firestaff
now applies that gate after rendering, leaving the opaque pixels and source
material path intact. Creature-associated items use a separate AI mask and
are outside this static-item gate.

Original DOS and Macintosh map-9 fixtures verify that DB10 `0x2831` cannot
be clicked from `(1,7)` facing north, then pick it up from its own square.
They retain hand and original-chain postconditions; placement is exercised
from the original adjacent pose. The Macintosh linked-chain fixture verifies
that the old map-10 `(4,8)` facing-south click cannot reach tail `0xe813`,
then picks it from passable `(3,9)` facing east and checks the middle-chain
cut. The DOS large-pile water fixture now asserts that its clicked original
item is non-head, and verifies that the predecessor bypasses it while the
tile head stays unchanged and the detached item ends its chain. This passes
from the admitted east pose. These tests do not establish the creature occupancy gate, every pile
pixel overlap, natural navigation or all editions.

## DM2 DOS floor-item creature admission (2026-12-19)

The original DOS map-20 `(16,4)` chain supplies a second same-square
creature/item check: DB4 `0x1129` precedes DB8 `0xa051` and `0xa052`. Both
items have drawn material traces, the source creature query reports a block,
and the M11 viewport has no accepted floor-item click target on that square.
The real-media regression passes alongside the original map-20 `(5,5)` case.
This verifies click admission for these two poses, not their pixel parity or
the other mixed squares.

Original DOS map 40 `(11,9)` adds DB4 `0x1122` before item `0x54a7`.
The item has a material trace, the source creature query blocks a cell-0
click, and the M11 viewport exposes no accepted target on that square.
The same real-media regression passes; other poses and later ticks remain
open.

Original DOS map 39 `(21,8)` DB10 `0x2855` and map 42 `(12,3)` DB6
`0x1884` remain on floor tiles, but from facing east both resolve to 5×5
position 16. SKProject `DRAW_STATIC_OBJECT` visits only the first 15
center-cell display slots, excluding that position. The M11 real-media
regression confirms both records remain in their chains and produce no
item material trace from the east-facing poses, while the creature query
blocks a floor click. Rotating the same test poses north draws both original
items, confirming the image material is available. Other facings and
original executable pixels remain open.

Macintosh regression correction: SKProject's five-position query advances
`table1d62b0` after a scan even for source directions 2/3, although the
declared table has only eight rows. Firestaff now distinguishes this step-row
bounds receipt from other invalid query receipts and admits a Macintosh floor
click when no blocking creature was found. Other invalid receipts still
reject, and DOS behavior is unchanged. The original Mac floor round-trip and
linked-pile fixtures exercise direction 2 and 3 clicks; the DOS map-7 grounded
creature fixture still rejects its click. The source out-of-bounds read has
undefined behavior, so this safe admission rule does not prove binary parity.
The Macintosh original archive also has map-7 `(14,11)` chain
`0x0fe7 -> DB9 0x2402 -> DB4 0x1023`; its creature is type 84 with AI
W10 `0x0002` and W30 `0x0000`. The Mac floor test now requires blocked=1
for directions 2 and 3 and no DB9 click zone after an M11 draw, then restores
its map-9 pose for the existing pickup round trip. Mac and DOS blocker tests
both pass; other Mac creature/item combinations remain untested.

SKProject `SKULLWIN/c_gui_vp.cpp:3943-4002` publishes an ordinary floor
item click zone when its five-position creature search finds no creature,
finds a floating creature, or finds AI W30 high-byte bit 0x20. Firestaff now
runs the existing source spatial query against live dungeon records, CAII,
AI definitions and GDAT when admitting source-cell-0 and -3 item targets.
The 5x5 position lookup retains its source timer-word update; missing owners
are distinguished from a completed empty search. The source-cell-3
direction gate still runs before this creature test.

The original DOS New Game map-7 `(14,11)` fixture retains DB9 `0x2402` in
its original chain and confirms its GDAT draw trace, then sees no floor-item
click target while grounded DB4 `0x1023` occupies the square. A temporary
private-candidate query with the item's absolute direction found `0x1023`
on its first step; AI type 84 had W10 `0x0002`, W30 `0x0000`, and CAII slot
5 bytes 0x1a/0x1f both zero. The same test draws DB5 `0x1495` on map-26
`(3,7)` and retains an opaque floor click target under DB4 `0x10dd`, whose
AI W10 `0x6606` includes the floating bit. Its earlier map-9 same-square
pickup and hand/chain postconditions still pass. The DOS, French DOS and
Macintosh floor pickup fixtures and DOS large-pile fixture also pass.

Both sites also have passable adjacent floor poses that put the item in
source cell 3 with an admitted record direction. From map 7 `(14,10)` facing
south, the test finds a draw trace for `0x2402` but no click target on its
square. From map 26 `(2,7)` facing east, it finds a draw trace and an opaque
click target for `0x1495`. This extends the two creature cases across the
front-square projection without proving arbitrary front-square overlaps.
Drawing each adjacent pose again without advancing the tick keeps the exact
item trace and blocked/allowed opaque click result, with the held item
unchanged. CAII timer-word identity is not exposed by this test.

This verifies two test-selected original DOS poses and the cited source
rule. It does not establish natural traversal, every AI exception or
platform, or complete viewport interaction parity.

## DM2 startup timer verification (2026-12-19)

The DOS original-media M11 startup-profile gate now runs on Linux's default
stack: its two large view instances use static test storage. Four compound
timer assertions previously treated `handler_rejected_count` as if it
belonged to the timer under test, although that field counts all rejected
handlers in the same source tick. `DM2_V1_ProceedTimersReceipt` now records
dispatched and rejected counts by timer type. The altar chain-cut and
ENCH_POWER hero postconditions remain in place; tick-generator and LIGHT
must each show their own successful dispatch. The source-shaped tick
generator fixture now uses DB3 index 2 because the ornate animator fixture
rewrites index 0 before its tick. A mixed door-rejection/LIGHT-dispatch unit
case verifies that the per-type counters separate outcomes.

The startup-profile, proceed-timers and timer-dispatch-wiring tests pass
locally with the original DOS archive where applicable. These corrections
strengthen the test evidence; they do not prove every timer variant or
natural gameplay activation.

## DM2 DOS chest source fixture (2026-12-19)

The original `data/sksave2.bak` contains a DB9 chest (`0x2400`) in hero 1
inventory slot 21. It has one linked child (`0x1400`), chest-compatible flags,
CLS2 3 and no moneybox list in original GDAT. The new
`dm2_v1_dos_chest_census_real_media` test verifies the owner, record chain and
classification without changing original media. This supplies a reproducible
fixture for future eye-panel and slot-transaction work; no live chest UI or
click parity is claimed.

## DM2 DOS eye-held chest read path (2026-12-19)

The live runtime now classifies a held DB9 chest with original GDAT, reads up
to eight linked children without mutation, and selects their icons through
the source `DRAW_ITEM_ICON` path. The DOS M11 eye-held panel blits these icons
into RAW4 rectangles 0x219–0x220. The original-media chest test checks the
one-child slot receipt, its GDAT image material and moneybox rejection. Local
build and focused CTest pass. A second original-media M11 test holds the eye
over the same saved chest and compares its first child's displayed icon pixels
at RAW4 0x219 with original GDAT. This proves that icon's rendered pixels in
one DOS fixture; full panel equivalence, chest click transfers, record-chain
persistence and other editions remain unverified.

## DM2 DOS no-flask spell failure (2026-12-19)

A separate original-media SKSAVE1 test strengthens only a private in-memory
candidate's hero-0 mana and skill, clears both equipped hands and the cursor,
then casts source-table potion runes YA–YA–BRO (`0x00667000`, class 1). The
live runtime returns valid failure class `0x30`, retains all three runes,
leaves the DB8 pool and hands unchanged, and resolves the authentic
INTERFACE_GENERAL/5 image field `0x0b` at RAW4 rect `0x5c` into a no-draw
receipt. The ordinary SKSAVE1 spell test remains unchanged. This establishes
the bounded failure transaction; M11 pixel presentation and source panel
lifetime remain open.

## DM2 DOS no-flask spell image in M11 (2026-12-20)

The M11 caster now consumes the runtime's class-0x30 failure image and
source-computed panel window. Its accepted DM2 frame draws the original
INTERFACE_GENERAL/5 field `0x0b` with the GDAT palette at RAW4 rect `0x5c`,
without a synthetic failure status string. A new authentic SKSAVE1 fixture
casts YA–YA–BRO through M11, matches every visible image pixel to the local
original media, and confirms the image disappears at window expiry. The
existing runtime no-flask test and DOS M11 spell/new-game tests pass. Exact
source right-panel refresh cadence and other platforms remain unverified.

## DM2 DOS cursor ownership correction (2026-12-19)

The DOS EN SKSAVE2 empty-flask regression now clicks the selected hero's
body slot 2 through the DOS inventory input event 30. The source fit gate
rejects the placement with ignored input; cursor, equipment, hero snapshot
and raw/pool DB8 bytes remain unchanged. The fixture moves the original
saved flask into the cursor in memory before the click. The same pointer
fixture opens the modal inventory through the portrait and closes it through
the overlapping source event-11 return rectangle; both transitions follow
the runtime's selected hero.

The DOS EN broad New Game and saved-media test now covers the SPX v4
`skcore.cpp:2252-2258` selected-owner predicate for hand zones. Occupied
other-hero hand items transfer out and back through authenticated input
rectangles; a selected owner's occupied hand click returns to the viewport
without changing the item or cursor. The fixture restores the inventory
owner and completes the remaining saved-media interactions.

The saved-media fixture now clicks another living hero's narrow portrait
zone while the DOS inventory is modal, then clicks the original hero's zone.
The selected inventory owner changes in both directions without closing the
panel or changing the cursor or the two checked hand slots. This follows the
same SPX v4 selected-owner predicate; other portrait states remain untested.

Viewport floor pickup now places the detached object in the cursor for all
editions, using the same source `TAKE_OBJECT` ownership as DOS. Its snapshot
cursor field follows that object. The Mac original-media floor and linked
fixtures verify pickup, placement, repick and cursor ownership. Their New
Game session has no active champion (`active_champion_index=-1`), so they do
not prove preservation of an occupied equipped hand. That needs a separate
authentic Mac save fixture.

DOS floor placement now clears only the cursor after appending the held
record to the floor chain. The original-media New Game pickup and placement
test checks the resulting floor record, empty cursor, and an occupied,
different active hand slot in both the runtime and session snapshot. This
covers the tested placement path. The same test now finds an original map-9
floor/wall boundary and rejects a front-floor placement into the wall. Both
DOS EN and FR media preserve the detached cursor item, target tile head,
occupied action hand and session snapshot. This exercises pre-mutation
rejection; rollback after a partially applied append remains unverified.

DOS alcove and keyhole item transfers likewise change only the cursor. The
original-media wall test places and retrieves an alcove item through M11 and
checks a distinct occupied action-hand slot in the runtime and snapshot after
each click. The same test seeds an original key into the cursor in memory,
then places and retrieves it through its matching keyhole, checking the same
occupied-slot invariant after both clicks. Natural key acquisition is not
proved.
Failed wall-transaction rollback remains unverified by this assertion.

SKWINDOS `CLICK_ITEM_SLOT` uses the cursor object in `savegamewpc.w0` and
the hero inventory in `warrc3` as separate owners. The live click callbacks
also apply the source equipment-fit gate before transferring either owner.
A DOS SKSAVE2 private-candidate test moves the original empty DB8 flask
`0x2000` into the cursor, selects living hero 0 through the source portrait
event, and invokes runtime slot 10 (hero body slot 2). Original GDAT flags
`0x0020` reject that slot while admitting backpack slot 13. The rejected
runtime click leaves the cursor, hero, slot, session snapshot, DB8 pool and
raw record unchanged. M11 pointer admission for this body-slot case remains
unverified.
The callbacks also preserve the active hero's equipped hand when moving an unrelated item
into the cursor. The original-media test verifies an occupied inventory
pickup while the active hand item stays unchanged. The public hand setter
retains its fixture synchronization behavior. A source audit corrected the
chest owner model: `v1e0b74` selects a hero, `v1e0b76` that hero's action
hand, and the right panel detaches up to eight children from its equipped
chest. The eye-held cursor survey is only a preview. The short-lived
eye-selected DB9 owner approximation has been removed. No DB9 child transfer,
chest hitbox or save/reload parity is claimed.

The inventory-slot swap now writes the selected hero slot and the cursor as
separate owners. Its rollback also restores the cursor without rewriting the
active action hand. An original DOS SKSAVE1 test exchanges a saved slot and
the cursor while preserving an unrelated hand, then reverses the exchange.
The corrected-save WIELD calculation fixture proves a hit calculation without
applied HP; separate retail-stat and strengthened fixtures prove HP/XP on an
already-active saved creature after moving only the party pose in memory.
These tests establish the bounded slot transactions, not full inventory UI
or save/reload parity.

## DM2 DOS action-hand chest owner receipt (2026-12-19)

The runtime reads a DB9 chest from the selected hero's equipped action hand,
separately from the cursor preview. An original DOS backup test moves the
known chest to an action hand in memory, activates it and checks the owner,
one child and moneybox rejection. The original archive is unchanged. This
proves owner selection and a read-only chain receipt. Explicit runtime
open/close APIs now detach at most eight children into slots and reattach
them after any retained DB9 tail, with record-pool rollback on failure. The
authentic one-child chain and a nine-child in-memory extension of the DOS
save pass focused tests; the original archive stays unchanged. The accepted
PC DOS runtime frame now opens/closes that selected chest and renders its
right-panel background and detached child icons. The original-media test
compares background and first-child pixels with GDAT at RAW4 0x5c and 0xe5.
The viewport receipt requires consumed chest materials before accepting a
frame. The existing original-media moneybox regression also passes after the
shared blitter change. Source slot indices 38..45 now map to PC DOS chest
hitboxes and detached slots; the original-media fixture withdraws and replaces
its child via slot 38, and rejects index 46 without changing that slot or the
cursor. A separate DOS-English original-media M11 pointer test transfers
that child through all eight source input zones 58..65 and checks the closed chain.
The earlier M11 test used a RAW4 drawing rectangle as a hitbox; its point
was an inventory pouch. The corrected test also verifies that the pouch
click does not withdraw the chest child.
A French-DOS M11 cross-edition fixture uses original French graphics and an
English SKSAVE2.BAK imported in memory. It verifies the matching 17,588-byte
GDAT rectangle-pool hash and transfers the saved child through all eight
chest input zones. This tests Firestaff's French route, not the original
French executable's event tree or a native French save.
The original DOS CLS2=3 overlay GDAT field 0x12 is also pixel checked at
RAW4 0xe3, and a failed overlay draw invalidates the chest render receipt.
The original-media slot-0 region changes on withdrawal and returns
pixel-identically after replacement. The emptied pixels inside the panel
background are compared with an independent GDAT background/overlay composite.
The cross-edition French DOS fixture passes the same GDAT pixel, slot-click,
close-chain and overfull-tail assertions using the local English save in
memory. Full panel equivalence, save/reload, non-DOS editions and byte-for-byte
record-pool equivalence remain unverified.
The DOS EN and French-fixture lifecycle test switches to an alternate
activable hand while the chest is open; the next accepted frame closes it
and restores the original child chain. Pre-render transition equivalence
remains partial: DOS hand activation now closes the old chest before returning,
and the EN/FR tests check that state before rendering. Activating a chest hand
also opens it before returning; the two tests check its detached owner and
slot 0 before rendering. The transition snapshots the record pool and hand
selection for rollback if opening fails. Other right-panel timing paths remain
unverified.
## FM Towns SHOP_GLASS navigation (2026-12-19)

The authenticated FM Towns map-24 wall panel `0x4c6e` uses WALL_GFX 114.
Its ordinary front image field 1 is absent, while the shop overlay and
navigation image are present. SKProject `SKWINSPX/src/v4/skguidrw.cpp`
`DRAW_WALL_ORNATE` (lines 3604-3940) continues through `SHOP_GLASS` after
the empty base draw; Firestaff now publishes the shop plan without inventing
a base image. The accepted M11 frame presents the navigation hit target.
The original-media New Game test reaches map 24 through its source
teleporter, positions the party beside that retail panel in memory, and
uses the authenticated Towns viewport event 80. Upper and lower M11 clicks
move the live floor-actuator stock `129 -> 157 -> 129` after source ticks.
The retail archive is read-only. The test also checks an empty cursor after
the click sequence. Focused wall-ornament and shop tests, plus DOS, Mac and
Amiga original-media regressions, pass. This first check proves navigation
for the map-24 Towns panel.

The same original-media test now verifies the other seven retail panels on
maps 18, 19, 28, 31, 32, and 34. It uses each DB3 wall handle's facing and
an adjacent floor tile to establish an in-memory pose, then requires an
accepted Towns frame and both rendered event-80 click directions. Each panel
changes its live DB3 floor-actuator stock after the upper click and returns
to the original item after the lower click. The test checks that the hand
remains empty. All eight panels pass without modifying the retail archive.
Natural campaign travel, merchant handoff, purchase, and sale remain open.

## Amiga action-hand pointer (2026-12-19)

SKProject `SKWINSPX/src/v4/skguidrw.cpp::DRAW_HAND_ACTION_ICONS`
(lines 335-365) names decimal `RECTZONE_070..077`; these are RAW4 indices
`0x46..0x4d`, not hexadecimal `0x70..0x77`. The source uses a champion's
formation position relative to party direction. Firestaff's renderer already
places the original 21x21 Amiga hand image via `QUERY_BLIT_RECT`; M11 now
uses the same placement for pointer admission. The Amiga map-24 original-media
test preserves its pickup assertions, then clicks RAW4 `0x4b` (screen rect
`277,106,21,21`) and verifies the sole hero becomes the active action hero.
It also retains the original DB8 pickup and floor-chain postconditions.
The Amiga title original-media test now resolves the edition-specific RAW4
blit rectangles for every actionable hand in its source party, verifies
both hands have candidates, and selects each through M11 after establishing
an alternate live hand selection. Mac's separate RAW4 input zones retain
their passing original-media regression. SPX v4 `skuievnt.cpp:810-821`
dispatches inventory events `0x07..0x0a` through `INTERFACE_CHAMPION`,
whose `skchamp.cpp:754-810` implementation stores the one-based owner and
toggles the same hero closed. M11 now routes Amiga F1 to the corresponding
runtime status-owner transaction. The original-media map-24 fixture opens
and closes the CHARSHEET with F1 and Back and checks the owner after each
command; Mac's
separate F1 route still passes its original-media tests. SPX v4
`kskval1.h::_4976_0d9e[58]` maps mouth event `0x46` to input rectangle
`0x8221` with left-button flag 2; `skuievnt.cpp:854-855` dispatches it
to `CHAMPION_CONSUME_OBJECT`. Authentic Amiga GRAPHICS.DAT expands RAW4
`0x221` to `(112,32,16,16)` and places the painted mouth at
`(56,16,16,16)`. The map-24 original-media fixture clicks that screen
rectangle after F1, verifies HP remains at its original maximum and
an empty flask appears in the cursor, and compares its record-pool and
raw-dungeon bytes. Adjacent and right-button clicks leave the potion
untouched. The test does not measure positive healing because the original
hero begins at full HP.
SPX v4 `kskval1.h::_4976_0d9e` maps events `0x1c..0x39` to RAW4
`0x1fb..0x218`; `skuievnt.cpp:765-769` sends event minus `0x14` to
`CLICK_ITEM_SLOT`. M11 now resolves those Amiga inventory rectangles and
uses the source slot transaction. Authentic RAW4 slot 0 expands to
`(12,112,16,16)` and blits at `(6,56,16,16)`; it starts empty in the
map-24 fixture. Clicking the screen rectangle places the original potion
from the cursor, and a second click retrieves the same object. The source
item-icon renderer now accepts Amiga GDAT and RAW4 blit placement. The
original-media frame changes pixels inside hand slot 0 when the potion is
placed and restores the empty pixels after retrieval. Backpack slot 13
expands to `(132,72,16,16)` and blits
at `(66,36,16,16)`. All 16 original empty backpack slots pass the same
round trip before the mouth transaction. The other 13 slots and other
Amiga item icon classes are not covered by this fixture.
SPX v4 `skuievnt.cpp:823-827` sends leader-inventory event `0x52` to
`INTERFACE_CHAMPION(glbChampionLeader)`. Firestaff now reads the guarded
source event-hero leader rather than the snapshot fallback, then toggles
the native CHARSHEET owner. The original-media fixture opens and closes
the sole hero's inventory with that command and checks the owner after
each step. The general host inventory toggle remains rejected on Amiga.

## DM2 Amiga floor placement at map 24 (2026-12-19)

Original Amiga RAW4 FC0D rectangles 760-763 now expand through the source
xrect engine. Rect 760 is `(24,115,88,21)` in the local viewport; Rect 7
places that viewport at `(0,40,224,136)`. After the original map-24 potion
is consumed, an M11 click at unclaimed painted `(64,155)` appends its empty
flask to the party tile, clears the cursor and its session snapshot, and
preserves the expected cell orientation and pool/raw record agreement. The
original-media fixture also rejects a point outside the rectangle without
changing the cursor or chain. A second fixture starts independent original
Amiga New Game sessions for cells 1, 2 and 3, picks up the original potion,
and verifies each M11 placement destination, orientation, cursor/snapshot and
pool/raw record. Cell 2 also verifies a placement through the opaque source
click zone of original DB9 map container `0x6405` (type 1). The source chest
guard recognizes authentic DB9 `0x2402`; interaction with that specific chest
remains unverified.
Mac and DOS floor pickup/placement regressions pass after the shared path
change.

## DM2 DOS floor chest transaction (2026-12-21)

SKWINDOS `dm2byh.cpp::SKW_1c9a_03cf` scans five creature positions relative
to the input tile. Its direction-3 walk crosses the eight-row
`table1d62b0` into the adjacent `table1d62d0` data, and the final scan
step has no useful next-position read. Firestaff's bounded helper previously
stopped at that table boundary and also accumulated offsets from the prior
step. A focused core regression now checks the full no-creature walk and a
creature at the input-relative overflow position.

The original DOS EN and FR map-22 floor chest `0xe404` becomes clickable
from `(3,6,west)` after that correction. M11 opens the closed chest, takes
its original tail child into the cursor, and reinserts it on the next held
click. The test verifies the unchanged tile root, child/predecessor links,
pool/raw mirror and cursor snapshot. DOS chest admission checks the source
class-specific loadable GDAT image `0x48` before using the shared chest
transaction. The original-media large-pile and DOS floor-pickup tests pass
alongside the new chest fixture. This covers one original DOS chest and
the tested transfer sequence, not every chest, rollback path or pixel parity.

## DM2 Amiga floor chest opening and withdrawal (2026-12-19)

The original Amiga New Game DB9 chest `0x240e` on map 14 at `(6,13)` has an
opaque source viewport target from party pose `(5,13,1)`. An empty-hand M11
click at `(94,129)` opens its record bit 0 without taking the chest or moving
its child list. A second rendered click takes the last child from that list
into the cursor. The original-media test checks the raw dungeon chain, the
cursor snapshot and pooled/raw chest agreement. Mac and DOS floor pickup
tests, plus the Amiga floor-cell test, pass after the shared dispatch change.
The same original-media test withdraws the last child, then clicks the open
chest while holding that child. It verifies the original chain and empty
cursor/snapshot after insertion. Empty chests, full-chest rejection, rollback
failures, other Amiga chests and save/reload
behavior remain unverified.

A separate original-media session picks up potion `0x601e` on map 24, then
clicks the closed map-14 chest while holding it. Following SPX v4
`skcore.cpp:3475-3490,3624-3653`, the click places the potion on the chest
tile `(6,13)` instead of inserting it. The fixture checks the chest open bit
and child head remain unchanged, the cursor/snapshot clear, the party tile
remains empty of that item, and the pooled/raw item and chest records agree.

A separate original-media fixture opens the same chest with its eight original
children. It withdraws the last child repeatedly and places each child on
the chest tile through a non-chest floor pixel `(180,130)`. The final cut
leaves the chest head at END in the raw and pooled records; a further click
on the empty open chest leaves the cursor empty. Each transfer checks the
floor chain, cursor and snapshot. This proves the single-child and empty
cases for this chest, not all chest subtypes or save/reload behavior.

A further independent original-media session opens this chest with all eight
children intact, picks up the original map-24 potion `0x601e`, and clicks the
full chest while holding it. The source full-chest path leaves the eight-child
head and open state unchanged, then places the potion on the chest tile
`(6,13)`. The test checks the cursor/snapshot and pooled/raw chest and potion
records. Other chest subtypes and save/reload behavior remain unverified.

## DOS saved Fireball impact fixture, 2026-12-21

Correcting the DOS hero save mask invalidated the earlier SKSAVE1 target
`0x1106`: that creature is absent from the decoded map. The replacement
original-media fixture uses SKSAVE3.bak's nonabsorbing DB4 `0x1003` at map 34
`(5,4)`. It moves the party to the adjacent floor in memory and strengthens
hero 3's spell skill and mana. YA-FUL-IR creates a DB14 missile; its timer
hits the creature, queues five CAII damage and consumes the missile. A later
creature tick reduces HP from 16 to 11. The source save remains read-only.
This verifies the strengthened cast-to-impact-to-HP path, not an unmodified
retail cast or a presented missile frame.

The saved runtime has separate decoded and raw DB14 records. Spell creation
now mirrors the new pool payload to the raw record, so STEP_MISSILE sees the
same source timer backlink in both views. The previous stale raw backlink
caused a timer-handler rejection before collision.

The former SKSAVE1 viewport-plan extension used the invalidated save decode;
its center-tile current-slot and presented-pixel claims need a new
original-media fixture.

## Amiga original potion healing and clamp fixture, 2026-12-20

A separate New Game original-media fixture uses the authentic map-24 kind-8
DB8 `0x601e` and hero 0. It changes only the hero's pre-commit HP and
transfers the original potion from the floor chain to the leader hand in
memory, keeping the candidate pool and both candidate/live raw record links
consistent. Direct source-runtime consumption raises HP from 430 to 548 at
power 15; a second fresh session clamps 829 to the original maximum 830.
Both cases keep the no-injury RNG seed and unrelated hero stats unchanged,
update the session snapshot, and produce an empty flask with pool/raw
agreement. Two further fresh original-media candidate sessions give hero 0 an
in-memory injury before consuming that same power-15 potion. Seed 0 clears the
injury after one draw; seed 227 retains it after nine draws and ends at
`0xf527037a`. The latter checks the SPX v4 zero-draw first pass and ten-pass
limit: an extra first draw would clear that injury. The existing M11
original-media test separately proves the full-HP mouth click. A naturally
injured M11 route and other Amiga potion powers remain open.

## DOS intro held-frame palette, 2026-12-20

The local `--game dm2` ten-second capture reproduced a bright yellow/blue
palette on the moving INTRO film. A direct decoder capture of the same original
MVE stream retained its dark source colors. M11 reset the indexed palette to
SKULL's interface table at the start of every draw, then skipped the movie
palette setter when the MVE presentation index had not advanced. The held-page
path now restores the MVE DAC palette without recopying its pixels. The
authentic DOS M12-to-M11 regression verifies that a second draw at the same
source presentation index preserves both the indexed page and all 256 RGB6
palette entries. A local ten-second `--game dm2` capture after the fix shows
the expected dark film colors. This verifies the held-frame palette bug, not
pixel parity for every film frame or the separate dungeon artwork report.

## DOS moving-film sampled pixel parity (2026-12-21)

Four timed 320×200 DOSBox-X captures of the original executable's moving
INTRO film align with source MVE presentation indices 34, 60, 86 and 112.
Each original RGB frame matches both Firestaff's direct MVE decoder and its
M11 presented frame byte for byte. The authenticated DOS English native CLI
regression now pins the four original-frame RGB digests using the local
retail archive; no game art or emulator dependency is committed. This proves
the sampled film pixels and palettes across the decoder and presentation
path. Other frames, playback timing, audio and other editions remain open.

## DOS start-corridor wall/object occlusion, 2026-12-20

At authentic map 0 `(1,7,north)`, a temporary read-only diagnostic of the
renderer plans found 13 source-keyed object events at tile passes 11–13 and
nearer wall panels at passes 15, 18 and 19. Firestaff had drawn every wall
before every object, letting the distant blue artwork cover the cave wall in
the user's screenshot. SKProject `skguivwp.cpp::DM2_DRAW_DUNGEON_TILES` walks
the tile passes in source order. The indoor renderer now retains each admitted
wall panel's material for the current frame. After each source-keyed object
group, opaque pixels of panels at or after that pass restore the composited
pre-object frame. This retains existing door and ornament art under those
panels without counting an additional wall material or light receipt. The
original-media M11 capture at `(1,7,north)` removed the large blue overdraw
and still
reported an accepted frame with zero fallback draws. A focused presented-RGB
crop regression protects that exact pose; the existing wall, item, creature
and M11 real-media tests pass. The result establishes the wall/object order
for this pose, not complete per-tile ordering of doors, ornaments, missiles
or pixel parity with an original DOS executable capture.

## DOS start-corridor wall ornament occlusion, 2026-12-20

The accepted authentic DOS start frame at map 0 `(1,8,north)` still showed a
large blue distant wall ornament over the nearer cave wall. A temporary
diagnostic without wall ornaments isolated that pass; it was removed. Source
wall ornaments now follow their SKProject tile pass order, and nearer opaque
wall pixels are restored after each ornament using the pre-ornament frame.
The legacy path without a source wall replay retains its previous square
order. Presented RGB crops at `(1,8,north)` and `(1,7,north)` pass with zero
fallback draws, as do the DOS M11 and source wall/scene-plan tests. A local
original DOSBox-X entry capture corroborates the cave layout, but the original
coordinate was not instrumented, so exact pixel parity remains unproven.

The authentic DOS presented-screen regression now also hashes the complete
224×136 dungeon viewport at both `(1,8,north)` and `(1,7,north)`, beyond its
original left-wall crops. Fresh local full-screen captures show the large
blue overdraw absent at both poses, and the expanded regression passes. These
are Firestaff stability baselines; an aligned original-executable frame is
still needed to establish pixel parity.

## DOS wall-tile floor item exclusion, 2026-12-21

The original DOS map-0 New Game pose `(1,8,north)` and one step forward
`(1,7,north)` previously drew 13 item material traces from wall tiles
`(0,5)`, `(2,5)` and `(3,5)`. Each is source type 0. SKProject
`SKWINSPX/src/v5/skguivwp.cpp:6932-7163` calls `DM2_DRAW_WALL_TILE`
for type-0 cells without calling `DM2_DRAW_STATIC_OBJECT`. The runtime
material builder now excludes these wall records from floor item admission.
An authentic DOS New Game test verifies the records remain in their original
chains but yield zero item material traces at the start pose. The start and
forward presented RGB viewport regressions pass with the smaller objects
absent, accepted frames and no fallback draws. This verifies the wall-tile
floor-art route in these poses; a grey wall ornament and complete original
pixel parity remain open.

## DOS side-wall ornament scale, 2026-12-21

SKProject `DM2_DRAW_WALL_TILE` passes the face value from `table1d6afe` to
`DM2_guivp_32cb_15b8`. For source cells 7 and 12 on the left wall, that
value is -1 even though their view depth is D2 or D3. Firestaff had used
screen-lane values -2/-3 in its ornament plan, selecting the source's wide
outer-lane stretch. Correcting D2/D3 side faces to +/-1 reduced the grey
WALL_GFX 91 entry extent from x=78..93 to x=79..86 and the one-step-forward
extent from x=63..82 to x=63..72, closer to the local original DOS crops
(x=79..84 and x=63..72). Both authentic DOS frames are accepted with zero
fallback draws; updated full-viewport RGB regressions, M11 New Game, and
focused wall-ornament tests pass. Exact original-coordinate and full-frame
pixel parity remain unverified.

## DOS outer-lane ornament source fixture (2026-12-21)

An original-media query of the unmodified map-0 wall `(2,5)` returns
WALL_GFX 91, image field 1 for relative side 0. The floor party pose
`(4,8,north)` projects this wall into cell 14. A corrected source trace
shows that `DRAW_WALL_TILE` calls lateral 0 and -2, which
`DRAW_WALL_ORNATE` maps to summary slots 5 and 4 (relative sides 2 and 1)
of the same cell. The focused DOS fixture verifies neither selected slot
contains image 91. The earlier claim that this pose draws image 91, and the
claim that lateral -2 aliases the preceding cell, were incorrect. This
fixture now prevents using its unselected side-0 decoration as evidence of
outer-lane pixels. The same floor pose projects wall `(6,6)` to source cell
10; its selected relative side 3 contains WALL_GFX 91 field 1. The authentic
fixture verifies this source call and that its source-selected right image
(field 2 when loadable, otherwise mirrored field 0) has a material receipt.
Its placement and rendered pixels were still open at this fixture stage.

## DOS outer-lane wall ornaments (2026-12-21)

The indoor renderer now retains six separate SKProject wall-ornament calls
for source cells 9, 10, 14 and 15 while leaving the twelve normal view
squares unchanged. Cells 14/15 keep front-before-side order; the material
plan and required/consumed masks cover all eighteen possible calls.
Wholly clipped ordinary outer ornaments contribute no pixels without
blocking the frame, matching the source blit result. The authentic DOS
fixture verifies the selected right-side WALL_GFX 91 call at map-0 wall
`(6,2)` from floor pose `(4,5,north)`. That frame consumes outer call 17
without a blocked material and its indexed dungeon viewport hashes to
`0xbed10f6f`; temporarily removing outer calls changes the hash to
`0x0a09f95b`. The similar cell-10 call at `(4,8,north)` is consumed but
has no final pixel difference because nearer walls cover it. Focused DOS
New Game, corridor occlusion, wall-ornament and Mac New Game tests pass.
The DOS door-button suite also fails at the committed baseline, with the
same failure when outer drawing is isolated; it does not verify this change.
Original-executable pixels at these exact poses and other platform views
remain unverified.

## DOS New Game right-wall machine (2026-12-21)

A local DOSBox-X capture of the original executable and a walked M11 New Game
capture agree on map-0 poses `(1,8)` through `(1,1)` facing north. At `(1,5)`
and `(1,4)`, the original shows a blue machine on the right wall while
Firestaff omitted it. SKProject `SKWIN/SkWinCore.cpp:47482-47503` and
`SKWIN/skval1.h:78` show that type-3 source cells 4, 5, 7, 8, 12 and 13
draw their front ornament before their side ornament. Firestaff previously
queried only the latter; the wall's DB3 root `0x8c01` selects its front
face at cells 13 and 8 along this walk. Six separate front-face calls now
supply source rectangles and materials before their side calls. At `(1,5)`,
the original capture has 69 blue pixels in the right-wall crop and the
corrected Firestaff capture has 123; at `(1,4)`, the counts are 242 and 202.
Both Firestaff crops had zero such pixels before this correction. The walked
authentic-media corridor regression verifies accepted frames, zero fallback
draws, and the blue graphic at both poses. The four focused corridor, M11
New Game and wall-ornament tests pass. The captures support this specific
machine's presence and pose; they do not prove full-frame pixel parity,
every type-3 face, or the larger objects in the user's separate photos.

## DOS live Fireball source pixels, 2026-12-20

SKProject `DM2_DRAW_FLYING_ITEM` selects a GDAT missile field from the
timer direction, 5x5 position and available animation fields, masks its
flip with GDAT word field 1, scales by missile energy, and applies the
`QUERY_TEMP_PICST` placement adjustment before drawing. The renderer now
uses those source inputs for the bounded center-cell current-slot case.
It loads and verifies the selected GDAT image and palette, scales and flips
the indexed pixels, and records the source material separately from legacy
map-chip projectiles. Frame class 3 and 1 core receipts are now valid.

The former SKSAVE1 in-memory Fireball pixel fixture was based on the
incorrectly decoded save and is no longer a valid verification of field 10,
flip, placement or presented pixels. The PICST implementation still has
focused plan coverage; a new saved-game frame comparison is needed.

## DOS non-center live Fireball pixels, 2026-12-20

SKProject `DM2_DRAW_STATIC_OBJECT` (`SKWINSPX/src/v5/skguivwp.cpp:4365-4418`)
draws the current DB14 missile at its source 5x5 slot. Firestaff now merges
authenticated current-slot live missile draws with indoor item and creature
events by source pass and display index, before that pass's teleporter field.
The former SKSAVE1 non-center pixel fixture also used the invalid save
decode and has been retired. The implementation and indoor order tests remain;
new original-media coverage must establish the non-center presented pixels.

## DOS visible teleporter D1C effect, 2026-12-20

SKProject `DM2_DRAW_TELEPORTER_TILE` (`SKWINSPX/src/v5/skguivwp.cpp:824-967`)
uses `table1d6ce0`, RAW4 rectangle geometry, TELEPORTERS image field 20,
and source `DM2_RAND`/`DM2_RANDBIT` inputs to the packed-4bpp special-effects
blitter. Firestaff now follows that path for the one visible source-cell-3
field, with the original field material and local palette. The blitter's odd
source pixel offset also follows `SKULLWIN/c_gfx_blit.cpp`.

The original DOS map-26 pose `(2,4,north)` viewing `(2,3)` exercises an
active, visible tile-class-5 teleporter. Its fixture verifies the source table row,
RAW4 rectangle `0x2c1`, field material identity, a 32x32 indexed source image,
an accepted frame, one reported source-material effect blit and the exact
two-draw source RNG postcondition. Unit checks
cover the source table, tile-class mapping and odd source pixel offset. This
does not establish pixel parity with an original executable capture, palette
transform parity, painter order, or support for other source cells and masks.

## DOS maskless teleporter cells, 2026-12-20

The packed source effect now handles maskless cells 0, 3, 6 and 11 in the
original 224x136 backbuffer. The authentic DOS RAW4/GDAT profile resolves all
four plans with the same field-20 material. The active map-26 `(2,4,north)`
fixture renders cell 3, verifies an accepted frame with one source effect
receipt, and checks two shared source RNG draws. Cells 0, 6 and 11 have plan
evidence but no original-media frame assertion. At map 2 `(2,7,south)`, the
class-5 records are inactive and the fixture verifies zero effect draws and
no source RNG consumption. Masked-cell work is summarized below; the source
palette transform and original-executable pixel parity remain open.

## DOS packed teleporter masks, 2026-12-20

The source special-effects blitter now accepts packed PICST masks at its
`MK_EVEN(width+1)` row pitch, including `BLITMODE1` horizontal mirrors and
the source's one-column crop for odd mirrored widths. The original DOS GDAT
profile verifies all twelve mask fields have the destination dimensions,
zero crop offsets and 4-bit pixels. The active map-26 poses `(1,4,north)`,
`(3,4,north)` and `(1,3,north)` verify cells 5, 4 and 2, respectively: each
frame has one source effect draw, two shared RNG draws and no blocked
material. Cell 2 exercises the odd-width mirrored crop. Map-2 class-5 poses
are inactive and produce zero effects. A focused blitter test covers
padded even and odd mask rows. Original executable pixel parity, the source
light palette transform and other editions remain unverified.

## PC selected champion status (2026-12-20)

The PC English and French HUD now skips the selected three-stat text for a
dead champion, matching SKProject skguidr5.cpp:4500-4559. A focused render
test checks the dead and living branches. Full HUD pixel parity remains open.

## FM Towns dead champion status (2026-12-21)

The Towns HUD skips health, stamina and mana strips for dead champions,
matching SKProject SkWinCore.cpp:14684-14692. A focused raster test covers
living and dead slots. Full original-frame parity remains open.

## DOS map-43 center-cell floor item (2026-12-21)

The original-media map-43 `(7,8)` fixture retains DB10 `0xe80d` ahead of
DB4 `0x1030`. Across all four party facings, its item material trace follows
the source 15-slot center-cell orientation gate: absent north/east, present
south/west. The creature blocks center-cell pickup in every facing. This
verifies record retention and draw eligibility, not original-frame pixels.

## HUD stat-fill shadow (2026-12-21)

The PC and FM Towns HUD draws the scaled stat rectangle's black offset shadow
and colored fill, leaving the remaining source pane visible as in SKProject
skguidrw.cpp:218-228. A focused raster test covers partial fill and shadow.
Full original-frame parity remains open.

## FM Towns squad wells (2026-12-21)

SKProject DRAW_SQUAD_SPELL_AND_LEADER_ICON clears RECT_4F plus the slot index before drawing the champion icon. An original-media raster check verifies 30/30 exposed well pixels and preserves 33/33 overlapping opaque icon pixels. The dead-slot check covers all 108 pixels. Full frame parity remains unverified.

## FM Towns champion names (2026-12-21)

The Towns HUD now draws the first champion name after the squad plan, following SKProject REFRESH_PLAYER_STAT_DISP. The local original-media comparison found 47/47 expected foreground pixels after the change, versus 0/47 before. Full-frame parity remains open.

## FM Towns event hero selection (2026-12-21)

The Towns HUD uses the source event hero for selection before the last-drawn hero state catches up. The focused test covers both directions and invalid indices. A separate runtime comparison passed on trv2.

## FM Towns champion selection color (2026-12-21)

The source selection state suppresses the orange leader-name color while choosing the next champion. A local original-media comparison verifies 47/47 expected white glyph pixels after the fix.

## FM Towns disabled HUD overlay (2026-12-21)

The overlay checker phase now uses the source button-group anchor. A local original-media comparison verifies 54/54 expected pixels for the sampled icon. Full-frame parity remains open.

## FM Towns active HUD arrows (2026-12-21)

The Towns HUD command plan retains its native layout receipt after adding arrow commands. Original-media checks verify the active source fields and 655 changed pixels in the selected arrow. Full-frame parity remains open.

## DOS alcove item placement (2026-12-21)

SKProject `SKWIN/SkWinCore.cpp:23846-23970` applies each alcove slot's
horizontal and vertical displacement twice before stretching the item image.
The displacement pairs come from `SKWIN/skval1.h:25-28`. Firestaff now uses
those pairs for slots 2 through 13. At authentic DOS map 7 party pose
`(21,8,west)`, the indexed dungeon viewport hash changes from `1593cddf` to
`be143762`; a focused real-media regression locks the new output. The DOS
start-corridor occlusion and wall-ornament tests pass. The hash proves a
Firestaff rendering change at an authentic pose, not original DOS pixel
parity. The photographed later dungeon artifact remains unlocalized.

The DOS EN and FR door/alcove real-media tests now pass after separating
alcove click and inventory assertions from viewport pixels. Their first
candidate can be source-clipped, so the map-7 test owns the positive visual
regression. This restores transaction coverage without claiming that every
placed alcove item is visible.

## Four-champion HUD command capacity (2026-12-21)

The HUD command plan can hold all four champions, a selection and aura, and six arrows. A local original-media check consumed 25/25 commands for a four-living-champion scenario.

## Macintosh linked floor pickup frame admission (2026-12-21)

SKProject `SKWIN/SkWinCore.cpp:44934-44951` marks each map-local wall
ornament type for dynamic loading; it does not require an F9 image for an
unused type. The Firestaff frame plan required F9 evidence for every local
entry whenever any wall ornament was drawn. Macintosh map 10 includes an
unused entry without F9, so its frame was rejected despite drawing the
linked DB5 item. The plan now keeps the local list in its identity hash and
accepts absent F9 for an unused entry. The viewport still blocks a visible
ornament without its exact image and palette. The authentic Macintosh
linked-floor-pickup test passes, as do the wall ornament receipt/material
gate and DOS M11 new-game real-media tests. This is frame and interaction
evidence, not a Macintosh pixel comparison or full dungeon parity.

## DOS saved creature moverec timer (2026-12-21)

SKProject `SKULLWIN/c_moverec.cpp:965-984` permits an inactive DB4 with CAII
byte `0xff` to move, then allocates CAII if its AI flags permit it. Firestaff's
`0x3c` timer handler rejected that sentinel before calling `MOVE_RECORD_TO`.
The handler now admits the record and leaves the subsequent source move and
activation gates in place. The former SKSAVE1 `0x1106` allocation fixture
was invalidated by the corrected DOS save mask. The revised original-media
test injects one source `0x3c` timer in memory for already-active DB4 `0x1000`
on map 3, moves it from `(8,11)` to empty floor `(8,10)`, and verifies the
movement receipt, empty source cell, unchanged HP and session RNG seed, and
retained CAII slot. This verifies the active-creature timer consumer, not
new CAII allocation or a naturally queued campaign timer.

## FM Towns command-slot name

The normal F31 command panel now draws the selected champion name at
RECT_61 using the source font. A focused original-media test passes
with the fix and fails before it. Other command-panel states and full
pixel parity remain open.

## DOS chest without loadable overlay (2026-12-21)

SKProject `SKWINDOS/dm2byf.cpp:4196-4208` gives a floor chest its open
overlay only when the class-specific GDAT image `0x14/1/0x48/CLS2` is
loadable. Original map-18 DB9 `0x240f` is a closed type-0 chest with empty
children, but its class 3 has no such image. The M11 click therefore picks
up the whole chest through the ordinary floor-item route. New DOS EN/FR
original-media tests verify the click target, image admission failure,
cursor and session snapshot, source tile-chain cut, unchanged closed/empty
chest fields and raw/pool record mirror. The map-22 loadable chest tests
still pass. That test did not verify opening a loadable empty chest or DOS
executable pixel parity.

## DOS saved dungeon record mirror (2026-12-21)

SKProject `SKWINSPX/src/v5/sksvgame.cpp:1476-1528` restores the saved
`File_header`, map roots and DB records together. Firestaff now rebuilds
the DOS saved dungeon after post-load CAII from the authenticated SKSAVE
prefix and mutable map/record owners, including expanded record counts,
then validates it before publishing the runtime candidate. Commit binds
that dungeon to the live profile. Static creature map-chip animation cursor
writes keep its raw and pooled DB4 records aligned.

The original DOS EN archive's eight SKSAVE slots each resume and turn with
every declared DB record matching between the live pool and raw dungeon,
both before and after the turn. A separate `SKSAVE2.BAK` M11 test verifies
that saved DB9 `0x2403` at map 15 `(20,6)` is a visible, loadable empty floor
chest: the first click opens it, and the next click leaves its child list,
tile root and cursor unchanged. Existing DOS chest and saved consumable
tests pass. The DOS M11 New Game regression also passes after asserting
that mouth consumption clears the cursor while preserving an unrelated
action-hand slot. This proves these in-memory paths, not full saved-game
or DOS pixel parity.

## DOS hero save mask (2026-12-21)

SKProject `SKWINDOS/src/dm2data.cpp:201` supplies the 263-byte DOS hero
suppression mask. Four Firestaff bytes at offsets 171–174 were zero instead
of `E0 FF FF 1F`. The corrected bytes make the local authentic SKSAVE1
candidate decode TORHAM, BANE, SERI and EQUUS, while preserving the map-11
`(15,10,dir2)` party pose. A focused mask test compares those bytes, and
the original-media archive test checks all four names. The revised DOS M11
New Game/Resume, WIELD, moverec and Fireball tests pass. This does not
establish full saved-game parity or fix the photographed New Game artifacts.

## DOS squad-position backdrop (2026-12-21)

SKProject `SKWIN/SkWinCore.cpp:7816-7845` draws
`GRAPHICSSET/<glbSquadInterfaceMapGfxSet>/F5` at RECT_47 before dynamic
formation icons. The DOS source-native HUD now draws that local asset at the
authenticated 43×43 rectangle, accepting the original IMG9 and IMG3 forms.
The original-media M11 test compares nonzero pixels against the GDAT image
and local palette: all 1,818 match in map-0 New Game (style 2), and all 1,833
match in map-11 SKSAVE0 Resume (style 3). The DOS M11 regression, SKSAVE1 CLI
portrait check and Amiga M12 runtime test pass. This proves the unoccluded
backdrop material and placement; the separately verified formation figures
are recorded below. It does not prove an aligned DOS-executable full frame
or resolve the photographed later dungeon scene.

## DOS squad formation figures (2026-12-21)

SKProject `SKWIN/SkWinCore.cpp:7820-7899,38434-38461` selects each living
hero's `INTERFACE_GENERAL/6/hero` strip frame from party-relative facing,
adds four frames for invisibility, and blits at `RECT_53+relative` with
transparent index 12. The DOS runtime now binds source formation position,
facing and invisibility, and the renderer draws those original GDAT pixels
at the source rectangles. The local DOS-English original-media M11 test
matches all 194 nontransparent pixels for the one-hero New Game view and all
776 for the four-hero SKSAVE0 Resume view. The Amiga boot test also passes.
The New Game formation-click regression verifies that the held figure leaves
its source rectangle during a drag, using the source's one-based drag slot.
This verifies the source assets and these two runtime frames; the separately
sampled spell/leader icons are recorded below. An aligned full-frame retail
comparison, other DOS editions, and the
photographed New Game dungeon scene remain unverified.

## DOS squad spell and leader icons (2026-12-21)

SKWINDOS `dm2byh.cpp:1048-1109` clears `RECT_4F–52`, then draws
`INTERFACE_GENERAL/4` fields 6–9 for spell state at `RECT_57–5A` and fields
10–13 for leader state at `RECT_53–56`, mirroring the right-hand positions.
The DOS runtime now binds source spell selection, sleeping and spell cooldown
and draws these original local-palette IMG3 assets before the F5/figure pass.
A scratch-only original-media probe confirmed all eight fields, the four
24×19 well rectangles, and their blit rectangles. The DOS-English M11
regression matches unoccluded GDAT pixels in New Game (54 spell, 3 leader),
SKSAVE0 Resume (216 spell, 12 leader), and a selected-spell New Game state
(54 spell, 3 leader). The New Game/Resume regression passes. These sampled
pixels do not establish full HUD frame parity; a live cooldown/sleeping gray
overlay and complete original-executable frame remain unverified.

## DOS New Game empty-hand icons (2026-12-21)

SKWINDOS `dm2byf.cpp::SKW_REVIVE_PLAYER` clears Torham's inventory, while
`dm2byh.cpp::SKW_DRAW_ITEM_ON_WOOD_PANEL` uses `INTERFACE_GENERAL/2` fields
7 and 8 for activable empty hands. Firestaff's packed item asset lookup
previously admitted only item categories 0x10 and above, so both source
interface images were omitted. The lookup now admits the interface category
through the same cached image and local-palette path. The authentic DOS New
Game test checks Torham's empty, activable hands and matches every visible
GDAT icon pixel in the presented frame: 117/117 and 116/116. A fresh local
CLI capture now shows the right-hand icon visible in the original executable
capture. This verifies the two empty-hand images in the tested New Game
state; complete right-panel parity and the photographed cave artifacts remain
open.

## DOS empty alcove wall chain (2026-12-21)

The authentic map-0 wall at `(6,4)` has DB2 `0xc863` followed by the record
end marker. SKProject `SkWinCore.cpp::SUMMARIZE_STONE_ROOM` stores that marker
as the post-actuator root, and `DRAW_ALCOVE_ITEMS` returns without drawing.
Firestaff's root query previously marked this valid empty chain as a failed
lookup. The wall-ornament renderer then blocked seven east-facing cave
frames, including party pose `(3,4,1)`. It now admits the end marker as a
complete root while preserving rejection of malformed chains. The authentic
DOS alcove regression checks the DB2 chain, a fully admitted frame at that
pose, and zero blocked materials or fallbacks. A scratch scan of all 132
map-0 square-type-1 direct poses now admits all 132 with zero fallback item
and creature draws. This fixes those direct poses; it does not identify the
machine or floor objects in the user's later photos.

## PC scene palette lighting

Opaque floor and ceiling planes now apply the source lighting transform to
all 256 indices for IMG9/U8 and directly to the local C4 palette. The
direct dungeon-graphic path bypasses the temporary-picture dt07 translation.
Original DOS media verified the source oracle over light levels 0–50, and
the focused renderer probe verified scene-map consumption. A full integrated
build and matched original-frame comparison remain open.

## FM Towns formation auras

The formation pass now draws each enchanted hero's aura after its figure,
separately from the selected-hero aura. A focused original-media probe
compared the source frame, transparency and background pixels. The probe
used an incremental link. Full interactive comparison remains open.

## FM Towns selected-hero aura

The selected-hero aura now uses source color key 12 as specified by
SKWINSPX v5, independently of formation aura transparency. A focused
original-media probe checked the source pixels and background using an
incremental link. Full interactive comparison remains open.

## FM Towns dragged formation position

The Towns squad pass now omits the dragged relative position's figure and
aura as in SKWINSPX v5. An original-media probe passed for all four positions.
The trv2 syntax checks passed. Full interactive comparison remains open.

## Event-hero HUD ownership

The HUD highlight now follows the source event hero rather than the last
drawn hero, as in SKWINSPX v5. An original DOS save probe passed with the
change and failed against the previous behavior. The probe used incremental
local linking. Full platform and interactive comparisons remain open.

## DOS selected-hero status indicators

The indoor status panel now draws the source food, water, poison and ability
indicators from the selected hero. A focused original SKSAVE3 probe passed
for healthy and depleted states and failed before the change. The trv2
syntax checks passed. Other platform presentation remains to be verified.

## DOS squad formation auras

The DOS squad pass now draws each enchanted hero's source aura immediately
after the figure, using the live direction and game tick. Original EN and
FR media probes verified the aura materials and clipped rectangles. The
focused checks do not establish full live-frame raster parity.

## JewelCase selected-status ownership

JewelCase now uses the DOS selected-hero text, indicator and inventory
portrait gates shared with the English and French PC editions. A focused
test passed on trv2. Native HUD plan activation and matched-frame raster
parity remain unverified for JewelCase.

## DOS formation aura raster probe

An isolated production-renderer probe compared all seven original DOS EN
and FR aura sheets across four positions, directions and tick frames.
All 448 cases per edition matched the source crop, palette and transparent
pixels. The probe does not establish full live-frame composition parity.

## JewelCase native HUD plan

JewelCase now uses the DOS source-native HUD plan. The original-media HUD
command test passed for DOS EN, FR and German JewelCase using an incremental
local link. The test now binds the source scene-control receipt required by
the live backdrop. Full interactive JewelCase frame parity remains open.

## DOS command-slot presentation and formation regression

The normal DOS command panel now draws its two source button images and the
active hero's name. Original-media tests passed for EN, FR and JewelCase.
A public HUD compositor regression checks 28 aura combinations against the
original sheet and palette, including transparent pixels. The special-panel
refresh transaction and complete interactive frame parity remain open.

## DOS command-slot refresh timing

The DOS HUD now retains the last painted command-slot name and event-hero
color across special panels. A source-tick refresh models the formation cache,
dirty latch and redraw countdown. Focused transaction tests and original-media
HUD tests passed for DOS EN, FR and JewelCase. Full dirty-source coverage and
matched interactive frames remain open.

## Scroll text source selection

The live scroll path now resolves DB7 direct GDAT messages or the referenced
DB2 text record using the SKProject mode and index fields. Focused selector
tests cover direct and indirect boundaries and invalid modes. A DOS English
original-media probe checked nine direct scroll records and exposed the GDAT
argument order; five resolved successfully and four had no decodable GDAT
text. Full M11 presentation verification remains open.

## DOS scroll text formatting

The scroll path now expands the source-owned DOS drive and path strings and
empty substitutions before rendering. Focused tests cover these tokens and
rejected or truncated inputs. A DOS English media probe passed for five
decodable scrolls; none contained substitutions. Dynamic substitutions
still need their live source owners.

## Item weight formatting

The DOS item survey now shares the SKSTR formatter for the source-owned
weight substitutions 10 and 11. The focused test covers the original
weight template, zero, invalid inputs and capacity. The trv2 test passed.

## Native inventory eye and mouth glyphs

The inventory panel now draws the edition-owned CHARSHEET eye and mouth
pictures on Amiga, FM Towns and Mac as well as DOS, following SKProject's
shared sheet pass. Macintosh C8 metadata now retains direct color indices.
Original-media probes of the source glyph compositor passed on Mac EN/FR,
Amiga EN, Towns EN/JA and DOS EN. Full M11 Amiga and Mac pixel regressions
are present but remain unverified in a complete original-media run.

## DOS New Game emulator recapture (2026-12-22)

A focused DOS English New Game original-media regression compares complete
320×200 frames drawn into a reused host framebuffer with the same frames
drawn into a cleared framebuffer, without advancing source ticks. It checks
map-0 corridor machine poses `(1,5,N)` to `(1,4,N)`, then map-3 `(18,7,E)`
and map-20 `(8,5,N)` creature scenes. All three next frames match byte for
byte. This excludes retained host framebuffer pixels in these transitions;
it does not identify or fix the photographed later cave artifacts.

A local DOSBox-X 2026.08.02 run on an isolated X display followed the
recorded New Game route from the authenticated DOS English archive. Four
cursor-free host captures passed the scaffold's raw-frame health check; the
first live cave frame reproduced the earlier local original-executable PNG
byte for byte (SHA-256 `0286e5b35b8a44ce4487075bafbcc1e6d4a55faa57075ee9e86b97eb31a1ee76`).
The SKULLWIN source-lock gate passed when given the local source tree.
A current-build Firestaff scratch walk from map 0 `(1,8,N)` to `(1,1,N)`
and the original capture have the same apparent starting corridor shape.
Their first 224x136 viewport crops share 14,041 exact RGB pixels and have
97.5% overlap in nonblack pixel masks. The original host capture is scaled
from an SDL window, and the original executable pose and tick were not
instrumented; these numbers are a visual diagnostic, not pixel parity.
Neither starting crop contains the photographed large cyan machine.

The local pcrecomp LE frontend parsed that same staged `SKULL.EXE` without
changing it: two objects, 105 pages, 11,010 applied fixups and 483
fixup-derived code pointers. Its x86-32 disassembler recovered 3,976
candidate functions and 97.9% of the executable code range. The rewrapped
PE, function catalog and capture frames stayed in task-local scratch. This
proves analysis-tool coverage, not the identity or behavior of any specific
viewport draw routine.

## DOS Spell Reflector cloud lifecycle

The retail DOS SKSAVE1 hero casts Spell Reflector (`YA ZO BRO ROS`), creating
DB15 subtype `0x0e` at the party tile and a type `0x19` expiry timer at
`max(2, cast_power)/2` ticks. The original-media test verifies creation,
mana debit, survival before expiry, timer dispatch and removal at expiry.
`SKWINDOS/dm2bye.cpp:4291,618-629` supplies the creation and sound arguments;
`SKWINDOS/dm2byf.cpp:5059+` supplies the one-shot expiry. The test exposed
two shared ownership defects: a restored CAII index could cancel an unrelated
new timer ticket, and a dynamic DB15 slot could be confused with a stale raw
archive record at the same index. The adjacent CAII and cloud unit tests pass.
This establishes one DOS saved-session lifecycle, not parity on other editions.

## DOS new missile first movement

`SKWINDOS/dm2bye.cpp:3652-3695` handles timer `0x1d` as a first movement:
it skips launch-cell collision and energy depletion, changes the continuation
to `0x1e`, and moves the missile. Firestaff now applies the same first-step
condition. The authentic DOS `SKSAVE3.bak` world with an in-memory DB14
missile appended to the original creature's map 34 `(5,4)` tile passes the
focused test: the first tick leaves that DB4 creature's HP and pending damage
unchanged, moves the missile to `(5,5)` and retains both energy bytes at 9;
the next tick moves it to `(5,6)` with both bytes reduced to 1. The reflector
and saved Fireball regressions also pass. A second run starts at energy 8,
equal to the step cost: it survives `0x1d` at `(5,5)` with energy unchanged,
then the `0x1e` tick removes its timer and leaves an end marker in that tile.
This proves these constructed DOS-world paths, not a naturally
fired missile or executable-level parity. pcrecomp's function catalog has
not identified a corresponding original executable routine.

## DOS Spell Reflector missile bounce

`SKWINDOS/dm2bye.cpp:3712-3773` checks the next tile's DB15 subtype
`0x0e` before moving a DB14 missile. It reverses the timer's travel
direction, keeps the missile on its source tile, rotates its ObjectID and
queues the next step. The live owner now follows this path and admits signed
ObjectIDs and an empty destination root. It also retains the forward-step
coordinates and source ObjectID rotation for the following ordinary move.
The authentic DOS SKSAVE3.bak fixture casts a reflector at map 34 `(5,4)`
and a Fireball from `(5,5)`. It verifies the reversal, record-chain handle,
energy survival, unchanged creature HP/pending damage, the next step to
`(5,6)` and its pool/raw tile-chain mirror. The fixture strengthens one
hero's stats and repositions the party in memory; it is not a matched
original-executable trace or cross-platform parity proof.

## DOS GEN2 sound caller argument audit

`SKWINDOS/src/c_sfx.cpp:337-343` fixes class2 and conditionally selects
class3. It passes the trailing GEN2 words to GEN1 as delay mode, priority,
volume; the wrapper and GAME_LOAD adapter now follow that order. A caller
audit against `dm2bya.cpp:4402,5549`, `dm2bye.cpp:628,3489`,
`dm2byf.cpp:1621,5121,5232,7239` and `dm2byc.cpp:491` corrected the
class/subtype and trailing argument order for reflector and ordinary cloud,
ornate, wall, failed-lift hero, shooter, merchant and consumption requests.
The focused sound-wrapper test, DOS ornate queue test, retail Spell
Reflector cloud test, GAME_LOAD startup gate and M11 New Game test pass
locally. DOS cursor food, cursor water and potion water original-media tests
also pass. These checks cover
request construction and selected gates; they do not prove audible playback
or every caller in a live source state.

The DOS-English SKSAVE0 map-22 ornate animator regression now places the
party in memory at the authentic animator tile `(7,5)`. The source-ordered
request has delay one, reaches the positional queue, and is not rejected by
the audible-map gate. The fixture does not establish backend playback or a
natural route to that pose.
## DOS party transition sound-map ownership

`SKWINDOS/src/c_sfx.cpp:161-164` admits delayed sound only on the source
audible map or its alternate teleporter map. `SKWINSPX/src/v5/skmap.cpp::
DM2_CHANGE_CURRENT_MAP_TO` (366-384) refreshes the audible map from the party
map. The runtime previously retained its New Game sound maps after a party
transition. Party-map changes now refresh the current and audible sound maps;
timer handlers that temporarily select another record map do not use that
path. The authentic DOS New Game pit/stairs test passes and asserts both maps
equal the destination after each committed transition. The alternate
teleporter map, delayed queue admission and actual playback require separate
verification.

2026-12-22 DM2 DOS New Game wall-ornament IMG9 palette lighting: At the
walked map-0 `(2,4,north)` pose, the front and right machine displays are
WALL_GFX/91 ornaments. SKProject `SKWINDOS/dm2byf.cpp:3798-3806` feeds the
distance to `SKW_QUERY_TEMP_PICST`; `dm2bya.cpp:3494-3520` selects
`R_B073` when GRAPHICSSET/type-7 distance data is unavailable. The
authenticated DOS field-1 image is 8-bit IMG9 and graphics-set 1 has no
loadable type-7 distance-1 entry. The renderer now translates all 256 image
indexes with the source darkness formula, preserving the colorkey. A DOS
original-media regression draws that image at controlled scene light 0 and
1 and checks actual framebuffer pixels against the authenticated action
table. A rebuilt Firestaff route changed 7,929 of 30,464 viewport RGB
pixels at this pose; a rough host RGB comparison with the saved original DOS
capture reduced mean absolute channel error from 12.39 to 5.57. The
original capture has unaligned ticks and no indexed-pixel dump, so this
does not establish pixel-perfect parity or identify the user's later
photographed cave pose.

2026-12-22 DM2 DOS wall/object screenshot regression on high-DPI SDL:
The boot-probe screenshot now arrives as an exact nearest-neighbor 640x400
BMP on this machine. The test verifies every 2x block before reducing it to
the 320x200 source coordinates; it still accepts native 320x200 captures.
The start and forward viewport hashes were updated for the source-lit wall
ornaments, and the blue-face threshold admits their darker original-media
pixels. The four-pose original-media presentation check passes. This guards
the current Firestaff draw path, not pixel parity with the DOS executable.

2026-12-22 DM2 DOS custom wall-ornament light table: SKProject
`SKWINDOS/dm2byc.cpp:590-624` translates an image's local palette through
the loadable GRAPHICSSET/type-7 256-byte table (`R_B012`) before `R_B073`
applies the scene-light darkness. The authenticated DOS archive has these
tables for GRAPHICSSET 5, distances 1-4. The renderer now uses that branch
for DOS wall ornaments. The original-media test binds the authenticated
WALL_GFX/91 IMG9 and WALL_GFX/5 IMG3 images at distances 1-4 under both
GRAPHICSSET 1 (fallback) and 5 (custom table), draws at controlled light
0 and 1, and checks the framebuffer palette pairs against the archive's
local palettes, raw7 and action tables.
This verifies the two material transactions; it does not establish a
same-pose original-executable pixel match for GRAPHICSSET 5.

2026-12-22 DM2 DOS selected loose-language ownership isolation: The DOS
English/French menu-selection scenario has a separate CTest entry.
With both original DOS archives staged only in test scratch, it verifies the
French graphics handoff, French runtime hash, and first-level load while the
English file is present beside it. This is a startup ownership check under
SDL dummy, not a native display or input parity result.

2026-12-22 DM2 loose-owner Macintosh fixture correction: The four-platform
matrix initially skipped because the named Mac ZIP contains only a BIN/CUE
disc image. The authenticated extracted Macintosh `DMFiles/Graphics.dat` and
`Dungeon.dat` already available locally match the matrix's expected MD5s.
The staging probe accepts that pair and the full four-platform original-media
CTest passes in 206.41 s, including directory and file ownership routes on
DOS, Macintosh, FM Towns and Amiga. Original inputs were hash-checked before
and after staging. This verifies selected-media startup ownership and the
tested first-level CLI/menu paths under SDL dummy, not native presentation or
full gameplay parity.

2026-12-22 DM2 source timer-slot allocation precursor: SKProject
`SKULLWIN/c_timer.cpp:98-121,216-257` rebuilds free timerarray slots in
ascending order after load and pushes deleted slots at the head. The bounded
source queue now offers an explicit allocator with that slot choice, separate
from its monotonic session tickets. A focused C11 regression passes imported
gaps, last-freed-first reuse, duplicate imported indices, due-timer release,
and explicit slot reclamation. The local game rebuild, DOS New Game test and
retail public-route WIELD test pass. No runtime damage path uses this new API
yet, so it does not establish hero HP, defeat or damage-indicator parity.

2026-12-22 DM2 DOS delayed sound class order: SKProject
`SKWINDOS/src/c_sfx.cpp:303-327` stores delayed sound fields as category,
index and field; `SKWINDOS/src/c_sound.cpp:551-566` passes them to GEN1 in
category, field and index order. Both the live 0x15 timer handler and the
GAME_LOAD candidate now use that replay order. The original-media private
PROCESS_SOUND gate, DOS New Game, DOS ornate sound and sound-queue tests pass
locally. These checks do not prove audible playback or an original-executable
same-scene capture.

2026-12-22 DM2 delayed sound reservation follow-up: The GEN1 delayed
queue now stores class bytes in the DOS source slot order, category, index,
field (`SKWINDOS/src/c_sfx.cpp:303-327`). A focused source-order regression
checks the stored bytes and replays them through GEN1, resolving the same
sample. The sound-queue unit test, original-media PROCESS_SOUND gate, DOS
ornate sound and DOS New Game tests pass after the change. Live audible
output and a matched original-executable sound trace remain open.

2026-12-22 DM2 DOS nonlethal pending damage: SKProject
`SKWINDOS/dm2bya.cpp:3019-3060` separates pending wounds from the displayed
`c_hero::damagesuffered` value. The live CCM, cloud and poison callbacks now
accumulate a separate pending amount; source tick processing subtracts HP,
sets the displayed wound and creates or refreshes a five-tick 0x0C timer
using `c_hero::timeridx` as its source slot. Door/cloud/poison rollback
restores pending amounts with the party. The authenticated DOS New Game
fixture passes two poison wounds, stable source-slot refresh and expiry;
DOS New Game, poison HUD, antidote, reflector cloud, public WIELD, cloud
unit and timer-dispatch tests also pass locally. The poison HUD fixture now
uses the portrait event's already-open character sheet instead of toggling
it closed. This does not verify natural combat damage, lethal defeat,
damage-number raster or other platforms.

2026-12-22 optional DM2 V2 GPU foundation: the isolated SDL3 GPU scene target
builds locally with `-Werror`. Its GLSL shaders compile to SPIR-V with local
glslangValidator 16.4.0; a headless Vulkan render to a 64x64 color target and
GPU readback yielded 1024 pixels differing from the clear color. This proves
the depth-tested, direct-lit cube path runs on the local Vulkan backend. It is
not connected to the playable viewport and does not prove scene parity or
the requested full rendering effects.

2026-12-22 DM2 V2 cell input boundary: an isolated read-only adapter captures
nine camera-relative raw tiles and square types from an authenticated DOS
`Dungeon.dat` with explicit invalid edge cells. Its original-media test passes
for the New Game pose, rotation, repeatability and bounds. It is not a live
renderer: the caller must supply the authoritative current map and live
dungeon owner, and dynamic records are not yet represented.

2026-12-22 DM2 V2 live pose boundary: `dm2_v1_runtime_get_party_pose` returns
the game-state map, x/y and direction together after checking that the
runtime map owner agrees and the tile is valid. An authentic DOS New Game
test passes after placing the party on map 20 in four directions. The receipt
does not yet connect the cell adapter to the active renderer.

2026-12-22 DM2 V2 geometry boundary: a bounded adapter turns source wall and
floor square types into at most nine camera-relative mesh instances while
preserving each tile's coordinate and raw value. A standalone original DOS
media test passes and confirms that special square types remain unresolved.
Map edges and all record overlays are marked explicitly. This is topology
input only; no material, GPU draw or gameplay integration is claimed.

2026-12-22 DM2 V2 door-state boundary: a bounded read-only adapter joins
source type-4 cells to caller-supplied live door states 0..5 and the source
openness mapping. An authentic DOS dungeon supplies the center door tile in
the standalone test; the states are injected through a callback, and missing
or invalid states stay unresolved. This does not verify a live door animation
or door geometry in the GPU viewport.

2026-12-22 DM2 V2 offscreen geometry draw: the optional GPU path now accepts
the bounded source wall/floor mesh. Its updated vertex shader transforms each
instance with a separate model matrix inside one depth-tested render pass.
Using the authenticated DOS map-0 New Game cell window, a local offscreen
Vulkan render and readback reported 2,144 pixels different from the clear
color. This verifies the partial mesh reaches the GPU; the test does not
establish viewport composition, textures or visual parity.

2026-12-22 DM2 V2 SDL presentation bridge: an optional helper now verifies
that `SDL_Renderer` uses the GPU backend and the same device as the scene,
then wraps an RGBA8 GPU color target as an `SDL_Texture`. A local offscreen
Vulkan test rendered the authenticated map-0 partial mesh, wrapped the color
target and presented it through the GPU renderer without a presentation
readback. This is a standalone bridge test, not the playable M11 viewport.

2026-12-22 DM2 V2 live scene snapshot: a presentation-only owner now joins
the coherent V1 pose, the same boot profile's dungeon, bounded cell
window, wall/floor geometry and runtime door-state receipts atomically. The
authentic DOS New Game test passes after positioning the party on map 20 in
four directions. The snapshot is partial and is not yet consumed by the GPU
pass during play.

# DM2 V2 live door state receipt

The V2 live scene's type-4 door callback reads the committed DM2 runtime
through `dm2_v1_runtime_get_door_state`. The focused
`dm2_v2_live_door_dos_real_media` test passed using the local retail DOS
archive: it found a mounted door, captured a read-only V2 scene at that cell,
and matched the receipt's state and center-cell index to the runtime query.
This establishes the live state bridge only. Door geometry, materials,
animation and visible GPU composition remain open in `TODO-dm2.md`.

## DOS live damage indicator raster

The DOS M11 HUD now binds `c_hero::timeridx`, `heroflag` and
`damagesuffered` from the committed source party. For an alive hero with
flag `0x800` and an active timer, it draws GDAT interface icon `1/2/3`
through the local palette and `ALPHA_A`, then places the unshadowed RAW7
damage number at source button `0xB1 + hero`. The authentic DOS New Game
startup fixture seeds a live poison wound, verifies every visible icon
pixel outside the number against the mounted GDAT image, verifies the
single-digit glyph shape, and confirms that the icon disappears when the
source `0x0C` timer expires. The startup gate, DOS New Game M11 test and
SKProject core test pass locally. The fixture mutates an in-memory party;
a natural hit and matched original-executable frame remain open.

## DM2 V2 mounted door record metadata

The read-only live scene now follows the mounted dungeon's DB0 record chain
for each admitted type-4 door. It carries the record handle and raw `w2`
alongside the source door type, opening direction, ornament and button bits,
and marks a missing or short record unresolved. The focused DOS New Game
original-media test passes after comparing one live scene door's fields with
the mounted record. No 3D panel geometry or material selection is claimed.

## DM2 V2 mounted door graphics slot

The live door receipt now selects the mounted map's door graphics slot 0 or
1 using the DB0 DoorType bit, matching SKProject's
`glbMapDoorType[DoorType()]` panel lookup. A missing slot is marked unresolved.
The DOS New Game real-media test independently checks the selected slot for
one live door, then disables that slot in memory and checks the unresolved
marker. This binds the panel identity only; the GDAT image, source
placement rectangles, animation frames and GPU panel remain open.

## DM2 V2 mounted door panel image identity

The V2 live door receipt now queries the mounted GDAT `DOORS/dtImage` entry
selected by the map graphics slot. It carries the selected field and entry
receipt hash, and marks a closed panel unresolved when its image is absent.
The DOS New Game real-media test matches field 0 and its receipt hash to an
independent loader query, then substitutes an absent image index in memory
and verifies that the panel becomes unresolved. Decoded pixels and visible
GPU rendering remain unverified.

## DM2 V2 depth-three source window

The read-only scene window now captures three columns at forward depths -1
through 3, preserving the original first nine indices and center index 4.
The wall/floor mesh, door receipts, unresolved masks and optional GPU mesh
bound accept all 15 cells. Local DOS media checks pass for every cell's raw
tile identity, edge omission and mesh admission. The mounted New Game live
door test reaches non-open doors at distances 2 and 3 and independently
matches their source `DOORS/dtImage` fields 1 and 2. Both selected images
are present in this corpus, so field-zero fallback is still unverified.
An additional loadability scan of all 256 door graphic indices found no
entry with image 0 present but image 1 or 2 absent in this DOS archive.
This does not add panel geometry, record overlays or a playable GPU viewport.

## DM2 V2 door image RGBA intake

A bounded, read-only converter now expands a V1 GDAT door command to RGBA8
using an explicit scene RGB8 palette snapshot. It validates the decoded image
and local palette hashes and the source crop before writing. Its alpha test
uses the raw indexed pixel before the local 16-color translation, as V1 does.
The original-media DOS door-plan test checks every converted pixel and rejects
a corrupted hash or short buffer; a separate raw-key fixture distinguishes
color-key comparison before and after palette translation. The test uses an
explicit diagnostic RGB palette, not a live M11 frame. Visible panel placement
remains unverified.

## DM2 V2 door image GPU upload

The optional SDL GPU module can transfer the validated RGBA8 door image to an
sRGB sampled texture at load time. A local offscreen Vulkan test uploads a
synthetic two-by-two command, downloads the texture and matches all 16 bytes.
The transfer waits for a fence before staging memory is released. The
synthetic test proves byte transfer on that local backend; it does not prove a
sampled panel, live palette snapshot or full platform coverage.

An opt-in DOS original-media offscreen test also loads the mounted
`DOORS/0/dtImage/0` image and its local palette and color key in memory,
loads the mounted DOS interface RGB6 palette and applies M11's VGA expansion,
uploads the decoded 96x88 image to the sRGB texture, and matches every
downloaded RGBA byte with the CPU expansion. This proves authentic source
image byte transfer on the local Vulkan backend. The test constructs the
command from those entries; it does not use a same-frame V1 door plan or
verify the final panel placement and shading.

## DM2 V2 door material lifetime

The V2 material intake can now make a bounded, owned RGBA snapshot of a V1
door command. It retains the source crop, destination rectangle and receipt
hashes without borrowing decoded pixels from the V1 runtime. The DOS GDAT
door-plan test checks those fields and the entire copy against a source
command. The offscreen DOS GPU test releases its decoded source image before
uploading the snapshot and still matches every downloaded byte. This proves
the material copy survives source release; the live M11 frame and active
palette are joined for one mounted DOS near-door pose below.

## DM2 DOS same-frame door material bridge

An accepted M11 DOS door frame can now be matched to the current V1 door
material plan and copied into owned pixel storage. The copy rejects a stale
plan hash, checks the decoded image and local palette hashes, and drops the
borrowed GDAT source pointer. A mounted New Game near-door fixture at map 2,
(19,11), facing north matches the live V2 DB0 door's graphic slot 2, field 0,
view square and state, then creates a V2 RGBA snapshot with the active M11
RGB8 palette. The snapshot survives a subsequent V1 draw. This verifies the
CPU material handoff for that pose; it does not draw the panel in the V2
viewport or prove all map and platform variants.

That fixture exposed a V1 DOS selector error: a valid type-zero DB0 door had
been treated as an unrecorded square panel because the selector required a
G1-only direct-root flag. The selector now uses the admitted map door graphic.
The canonical DOS GDAT door-plan test and full DOS New Game test pass locally.
The M11 receipt now includes a monotonic frame generation. A second accepted
draw at the same pose retains the door-plan and palette hashes, while the
copy API rejects the prior frame's receipt. The previously owned V2 material
snapshot remains valid after that draw.

## DM2 V2 sampled door panel prototype

The opt-in SDL3 GPU module now samples an owned sRGB door texture on a
camera-facing quad. A shader compiler is needed only to build the opt-in
SPIR-V render tests. Local offscreen Vulkan readback compared every rendered
RGB pixel for a cropped synthetic 2x2 image and an authentic DOS 96x88
`DOORS/0/dtImage/0` image, including color-key transparency against a black
target. The comparison allows one channel value of sRGB round-trip error.
An opt-in mounted DOS New Game check now takes the accepted map-2 slot-2
panel and active M11 palette through the same GPU upload and sampled pass.
It compares every rendered RGB pixel with the owned snapshot after V1 has
advanced and released its source command. The full DOS New Game test and the
separate original-media GPU image test pass locally.
The door's RAW4 rectangle remains metadata; neither source-depth placement
nor the playable V2 viewport is established by this pass.

## DM2 V2 GPU depth composition prototype

The optional V2 mesh now derives exposed wall faces from adjacent known floor
tiles in the captured DOS New Game window and submits only those faces to the
GPU; floors submit their top face. The authentic Dungeon.dat mesh gate pins
15 source instances and two wall face masks. The GPU viewport, door-depth and
live DOS CLI tests pass locally. This establishes bounded face selection and
draw submission, not visual parity or a complete playable V2 dungeon.
The V2 scene adapter now maps SKProject D0-D3 center/left/right wall panel
identities to captured map tiles, rejecting floor tiles and uncaptured side
cells. The authentic DOS New Game mesh gate pins two resulting map coordinates.
Projected panel pixels still lack a proven 3D face and UV mapping.
The accepted New Game wall batch check also pins six panels to captured source
tiles and five panels to explicit unresolved side cells; no wall panel silently
claims a missing geometry tile.
SKProject's full 23-cell coordinate table now supplies a bounded direct wall
tile lookup outside the 3x5 capture. The DOS New Game dungeon test pins two
additional side panels to real tiles and rejects three out-of-map boundary
panels, keeping their source rendering separate from invented map geometry.
The V2 lookup now distinguishes actual map walls, source `0xe0` boundary
sentinels and non-wall tiles. The authentic DOS New Game test checks all three
kinds and pins the three out-of-map panel coordinates to `0xe0`. No sentinel
is promoted to solid map geometry.
An authentic DOS New Game M11 input test now routes the source PC action-hand
rectangle `(239,50)` to event 116, activates Torham's hand, verifies a right
panel redraw and checks that the dungeon viewport pixels remain unchanged.
This establishes input-to-redraw behavior, not right-panel visual parity.

The opt-in scene shader now mixes its direct GGX result with distance
extinction before tone mapping. An offscreen GPU readback confirms a pixel
changes when density changes; the live DOS New Game GPU preview and software
fallback tests pass. This is a presentation effect, not original visual parity.

The opt-in scene pipeline now declares its D32 depth target and stores the
depth attachment for a later pass. The opt-in door panel can load that depth
attachment and test and write depth while retaining its depth-free sampled
image path. A synthetic offscreen GPU readback places the door behind and in
front of a scene cube: the cube occludes the rear panel, and the front panel
occludes the cube. A keyed transparent corner keeps the cube visible in both
placements. This proves pass ordering and alpha-cutout depth composition for this
fixture. The live cell placement described below and playable DM2 V2 viewport
integration are separate stages.

## DM2 V2 closed door cell placement

The optional scene now converts a fully sourced, closed DB0 door receipt to
the same camera-relative unit-cell X/Z center used by its wall and floor mesh.
It rejects moving doors, absent source identities and out-of-window cells.
The synthetic offscreen depth test uses this placement for a rear and front
panel, while the mounted DOS New Game map-2 door at (19,10) from (19,11)
confirms the live closed panel center (0,0,1). The unit width and height are
provisional 3D geometry; original screen footprint, opening motion, other
editions and playable viewport composition remain unverified.

## DM2 V2 recorded door texture upload

The optional GPU material module can now record its bounded sRGB door texture
upload into a caller-owned command buffer without submitting or waiting for
a fence. The offscreen depth test records upload, scene geometry and panel
sampling in one submission and checks the resulting front, rear and keyed
pixels. The existing load-time helper uses the same upload path and still
passes synthetic and mounted DOS image readback. The mounted DOS live-frame
GPU check and full New Game regression also pass locally. A bounded eight-entry
cache now reuses textures only for exactly matching expanded RGBA bytes and
returns failure at capacity. The offscreen test exercises reuse, distinct
palette pixels and the capacity boundary. Active-frame integration still
needs a frame owner and a cache lifetime policy across map/palette changes.

## Optional DM2 V2 scene tone mapping

The opt-in SDL GPU dungeon scene shader now applies an ACES-inspired fitted
display curve after direct-light shading and distance fog. The indexed V1 HUD
is composited outside that pass. Local SPIR-V compilation and the offscreen GPU
viewport and software-fallback tests pass. This does not establish HDRI,
texture maps, shadows, bloom, temporal filtering, or visual parity.

## Optional DM2 V2 live wall panel composition

The opt-in DOS New Game GPU preview now captures the accepted wall batch,
uploads all source RGBA panels, and draws them in SKProject pass order over its
provisional mesh. A failed batch capture leaves the indexed V1 presentation
in place. The wall shader encodes sRGB samples when the live target is UNORM;
its stand-alone sRGB-target path remains unchanged. Local shader compilation,
an offscreen midtone pixel check, the source-panel GPU readback, the original
DOS batch check, and the live DOS New Game GPU CLI check pass. This establishes
the screen-space panel path, not physical wall UVs, PBR surface maps, or
original-executable visual parity.
An exact-pixel GPU material cache retains up to 20 panel textures and 32 MiB
per renderer, evicts only images unused in the current draw, and releases all
entries with the renderer. The offscreen test confirms that a repeated frame
reuses its texture without a second upload. It also checks that a rejected
batch leaves the cache unchanged and a cancelled command removes its new
texture and restores hit recency. Live frame timing remains unmeasured.

## Optional DM2 V2 source wall face binding

The accepted wall batch now records the runtime map and party pose. A bounded
adapter relates its SKProject D0–D3 center/left/right wall cells to exposed
front or inner side faces in the same captured 3D mesh, rejecting a different
pose. The original DOS EN New Game batch resolves six faces; its test rejects
a changed pose. The opt-in GPU scene samples each bound panel's source crop on
that face. These already lit pixels use a source-display path that converts
the sRGB sampler output back to display RGB in the UNORM preview target,
without a second GGX light, fog, exposure, or tone curve. A synthetic GPU
readback holds a 128/64/32 source texel within one level under zero light,
zero exposure, and dense fog; the DOS live GPU launch,
door depth test, and default-off local build pass. Because the source image is
already perspective-projected and palette-lit, this is a provisional material
mapping and does not establish physical UVs or visual parity.
An offscreen GPU check with the live perspective projection shows the plain
floor slab changes a viewport pixel in standalone mesh rendering, while the
accepted wall-material composition now preserves that source viewport pixel.
This limits the opt-in preview's flat floor obstruction; it does not supply
a 3D floor texture or establish original-executable pixel parity.

## Optional DM2 V2 PBR map input

The GPU scene now distinguishes already lit source-display wall panels from
unlit PBR albedo. Its PBR path samples sRGB albedo plus separate linear UNORM
normal and roughness maps with a face tangent basis; mirrored UVs also invert
the corresponding tangent directions. Neutral one-pixel maps preserve the
flat-material fallback. An offscreen GPU test changes the same face's RGB
independently with a tilted normal and a roughness map, while the source wall
midtone stays unchanged under zero light, exposure and dense fog. The shader
encodes linear output for a UNORM target and leaves sRGB-target encoding to
the GPU. Local SPIR-V compilation, GPU readback, door depth and live DOS
launch pass. No authenticated unlit DM2 material maps are yet bound to the
live scene, so this is renderer capability rather than a claim of AAA visual
quality or original-executable parity.

## Optional DM2 V2 PBR texture filtering

The opt-in GPU scene now selects a linear sampler for unlit PBR albedo,
normal and roughness textures while keeping source-display wall panels on
nearest sampling. The offscreen viewport test compares the same two-by-two
PBR texture through both samplers and observes a different pixel, while its
source-display midtone check remains within one RGB level. The GPU viewport
and door-depth tests pass. No authenticated unlit PBR map is bound to the live
DOS scene, so this does not change current source artwork or prove parity.

## Optional DM2 V2 unresolved wall fallback

The live wall-material pass now omits mesh faces without an admitted source
texture, leaving their accepted indexed V1 pixels visible under the alpha
composite. The standalone mesh renderer still draws its flat geometry. An
offscreen GPU readback checks an unbound wall face stays at the underlying
white source pixel while an out-of-window accepted panel still draws in its
source screen position; a bound face retains its source-color pixel check.
This removes provisional flat coverage, not the need to reconstruct verified
3D geometry, depth and original-executable matched pixels.
# DOS lethal defeat transaction

The live pending-damage pass now consumes a lethal wound through the source
defeat route. An authentic `sksave2.bak` in-memory fixture verifies the
source-ordered equipment drops, linked floor records, DB10 death record,
zero HP, cleared inventory, surviving leader selection, and rollback when
DB10 allocation is unavailable. A separate all-dead fixture verifies the
frozen runtime tick. The provisional host wait does not reproduce the DOS
exit/restart handoff. Original media is read-only.

## DM2 V2.2 offline cavern material study

Three original generated source images provide ochre cave wall, ochre floor
and blue-gray metal color studies under
`assets-v2/environment/dm2-cavern-pbr-v1`. The tracked manifest verifies
their 1254x1254 RGB dimensions and SHA-256 hashes. The local generator
rebuilds 2048x2048 base-color, OpenGL normal, ORM and height maps outside
Git. Checksums pass for all three materials; exact tiled-border checks pass
for the repeating wall and floor maps.
The 2K maps resample the source images and infer surface response from
color. No DM2 runtime renderer consumes them yet.
## DM2 all-dead host exit

Back returns to the launcher from the provisional all-dead screen. The DOS
lethal-defeat fixture verifies this input and confirms movement remains
ignored. The original DOS event 0xEF and restart sequence remain unverified.

The DOS idle path now returns to the host launcher on a party wipe. The
original-media lethal fixture checks this handoff. SKProject prepares exit
before the nonfatal static-picture wait. The numbered-save restart route
is covered below.

## DOS party-wipe restart

The DOS menu now reads the two GDAT 0x10 labels and source codes. Restart
reuses the selected numbered slot, restores the dungeon owner, and commits
the original save in memory. The lethal fixture exercises quit and a restart
from an authenticated backup with a seeded prior slot. The host menu box is
provisional. Last-session save handling and matched DOS visuals remain open.
## DM2 DOS pending wounds across GAME_LOAD ownership

Private poison and cloud callbacks now accumulate source pending wounds
separately from the displayed damage field, following SKWINDOS
`dm2bya.cpp:3019-3041`. The pending values transfer to the live owner on
commit and are restored on callback rollback. The DOS startup gate verifies
both callback paths and the lethal-defeat regression verifies processing
after a seeded pending-wound transfer. These are in-memory fixtures.
## DM2 DOS sound settings controls

The DOS CHARSHEET sound icon opens a blocking settings dialog. Its two
independent mode values drive the selected GDAT pictures and the CHARSHEET
mode bit, following `SKWINDOS/dm2byh.cpp:4659-4719` and
`dm2byc.cpp:186-199`. The authentic DOS M11 regression clicks both banks,
checks the selected source picture and closes the dialog. Matched original
presentation, keyboard input and audible output remain unverified.

## Modern creature volume preparation

A bounded source-GDAT frame adapter builds rounded front/back surfaces and
silhouette sides using the shared creature mesh builder. The original DOS
archive test verified 30 admitted dynamic creature images, including mirrored
frames and out-of-bounds rejection. This verifies mesh preparation only.
The live DM2 Modern viewport does not yet consume these meshes.

## Creature attack callback handoff

The live CCM attack resolver now binds source dexterity, luck, armor skill,
poison, sound and wake callbacks. The attack's map difficulty comes from the
authenticated map descriptor, and its defense modifier uses the derived light
level. The focused resolver test exercises dodge, hit and wake paths with
controlled callbacks. The DOS M11 original-media regression also passes.
These checks do not prove an observed live creature hit. Body-part armor
absorption, poison timing and full wake presentation still need matched
original-executable combat evidence.

## DOS effects-level confirmation request

The sound dialog now follows SKProject `SKWINDOS/dm2byc.cpp:186-199`:
effects-level selection requests the 3/8b/6c sample before applying the
level. Music-level selection does not request that sample. The original-media
DOS regression verifies the level change and the source queue rejection for
the restored map where that sample is not registered. This does not establish
audible playback. The dialog currently uses the party location for the
source interaction coordinates.

## High-resolution GPU preview

The opt-in DM2 GPU preview now renders scene geometry at 672×408 for the
224×136 logical viewport. Wall panel destinations scale with the render
target while source rectangles and gameplay coordinates remain unchanged.
The offscreen Vulkan regression verifies target dimensions, wall submission
and viewport composition. This does not establish a fully 3D Modern scene.
Source-display panels still contain original-resolution artwork, and normal
play does not yet select this experimental renderer.

## Armor scaling arithmetic

Corrected the high-byte multiplier selector and multiplication order in the SKProject
`DM2_hero_2c1d_132c` compatibility helper. The party regression checks
all 65,536 encoded words with scaling enabled and disabled. This proves
the helper arithmetic only. Live body-part armor processing is recorded below.

## DM2 Tree Gorgon Modern art candidate

The DOS creature type 18 / AI row 29 reference guided the local Tree Gorgon
export. The reviewed static GLB and Cycles preview are in
`assets-v2/creatures/dm2/treant`. GLB inspection verified 29,982 triangles,
base-color and tangent-normal textures, and a roughness factor of 0.78.
Bob reported three components and 47 non-manifold edges. This is offline
art preparation only. Runtime binding, animation, occlusion and performance
remain open.

## DOS source wound resolution

Creature, cloud and door wounds now share the source body-part defense,
resistance, hand-defense and injury calculation from
`SKWINDOS/dm2byf.cpp:880-1024`. The runtime supplies equipment and skill
queries, source RNG and the per-slot defense calculation from
`SKWINDOS/dm2bya.cpp:2961-3004`. Injury bits are deferred until
`PROCESS_PLAYERS_DAMAGE`; door and cloud rollback preserve them.

The focused unit and runtime fixtures verify damage, injury deferral,
waking, and the type-zero bypass. A locally compiled oracle extracts
`SKW_WOUND_PLAYER` from the supplied SKProject tree and compares 20,000
cases, including RNG state. Run it with
`python3 tools/check_dm2_wound_source_oracle.py --skproject /path/to/skproject --build-dir .codex-scratch/wound-oracle`.
The oracle substitutes controlled defense, ability and skill callbacks.
The runtime fixture also checks deferred HP and injury state, waking, and
timer creation. An authentic DOS save regression resolves a wound against
an equipped slot with a nonzero GDAT armor word and checks the live HP and
injury handoff. The authentic DOS lethal-defeat regression passed with the
modified runtime linked against existing local build libraries. It seeds
pending damage and does not prove a natural encounter or matched equipped
DOS frames.

## DOS poison and deferred damage

Allow the normal zero recruitment sentinel in the live poison handler,
following `SKWINDOS/dm2byh.cpp:816-843`. Allocate a continuation slot
instead of forcing slot zero. Deferred damage now resolves the unique
hero-owned 0x0C ticket when unrelated queue entries share its slot number.

The authentic DOS save regression seeds poison and verifies one HP of
damage after timer dispatch while an equipped wound timer is active.
This does not prove natural poison acquisition or full timer queue
ownership parity.

## DOS creature and message timer slots

Creature scheduling, invocation messages and delayed creature movement now
allocate free source timer slots rather than assigning slot zero. This follows
the free-slot allocation in `SKWINDOS/dm2bya.cpp:4171-4189`. Focused tests
check simultaneous creature and message timer identities. An authentic DOS
save regression checks poison damage with an active wound timer and live
creature processing. Other timer producers still require an ownership audit.

The actuator event producers also allocate free slots for messages, releases
and continuations. The actuator unit test now checks two simultaneous
messages for distinct source slots.

## Greatstone DM2 catalogue comparison

The [HTTP game index](http://greatstone.free.fr/dm/g_dm2.html) links
platform-specific GRAPHICS.DAT catalogues. Comparing the catalogue legends
for [DOS](http://greatstone.free.fr/dm/db_data/dm2_pc10_en/graphics.dat/graphics.dat.html)
and [Amiga](http://greatstone.free.fr/dm/db_data/dm2_amiga_10_enfrge/graphics.dat/graphics.dat.html)
found 3,116 unique exact shared labels, of which 16 have the same index.
For example, Tree Gorgon front standing is DOS 5429, Amiga 4482 and
[Mac](http://greatstone.free.fr/dm/db_data/dm2_mac_en/graphics.dat/graphics.dat.html)
4736. Thorn Demon front standing is DOS 5345, Amiga 4452 and Mac 4652.
The comparison uses catalogue labels only. Pixel identity, palettes and
pose equivalence still require checks against locally available originals.

`python3 tools/compare_greatstone_dm2.py dos amiga --label "Thorn Demon"`
reproduces the catalogue comparison using HTTP HTML legends only. The tool
excludes ambiguous labels and never downloads image or audio files. A separate
DOS/Mac comparison found 2,994 unique shared labels and 5 shared indices.
The offline parser test covers entity decoding and duplicate labels.
Add `--json` to export candidate index mappings for local asset review.
The report explicitly marks identity as unverified. It contains catalogue
metadata only and does not download the referenced pictures.

The bounded spell timer handler also allocates a free slot for each light
continuation. Its focused source-lock test keeps a damage timer live while
requeuing light and verifies distinct slots.

The spell cast timer admission path now allocates free source slots as well.
The source-lock fixture checks simultaneous casts and light continuation
ownership. The test-only cast build passed 178 checks.

Live spell missiles now store the allocated source slot in DB14::w6.
The authentic DOS reflector regression verifies a Fireball with a nonzero
slot while another spell timer is active, then checks the reflected path.
The DOS saved-target Fireball damage regression also passed. Both tests
use seeded poses and do not establish natural encounter parity.

Live DM2 light, cloud, hero enchantment, potion aura and attack timer
admission now allocates free source slots. DOS save regressions passed
for reflector expiry and bounce, Fireball damage, timed potion aura,
aura expiry, antidote, wounds and lethal defeat. These checks use seeded
save states. Natural combat and poison acquisition remain unverified.

Door and wall button release timers also allocate free source slots.
The authentic DOS door/button and shop navigation regression passed with
the updated runtime. Individual natural button sequences remain to be
compared with the original executable.

Creature-fired missiles now use the same source-slot and DB14 backlink
publication as spell missiles, including the dungeon-record mirror.
Tick-generator messages, continuations and ornate animation timers also
allocate free slots. DOS Fireball and reflector tests exercise the shared
missile publication path. A natural creature-fired projectile remains
unverified.

The viewport retains each accepted creature blit in material draw order,
with an overflow flag. The Modern volume adapter accepts the selected
frame and horizontal mirror directly. The canonical DB4 viewport test and
30 local creature volume checks passed. GPU composition remains open.

Accepted DM2 runtime frames now publish owned creature blit copies with
pose and frame generation. The DOS New Game wall-batch test verifies the
scene snapshot matches the accepted frame. A live creature encounter and
GPU composition still need verification.
The optional GPU preview now retains V1 presentation when creatures are
visible, until the GPU can compose them. The DOS batch test covers the guard.
The creature adapter also expands source frames to RGBA with local palette,
raw transparency and mirroring. Both orientations passed for 30 local
creature images, including buffer-bound checks.
## Experimental GPU creature composition

The optional Modern GPU viewport draws eligible source-derived creature
volumes after the wall pass. It binds the accepted frame's source rectangle,
palette and mirror state and caches up to 32 frame meshes and textures.
Intersecting foreground wall panels are replayed after each creature using
the V1 traversal pass. Unproven rows retain the scheduler's after-walls
fallback order. Unsupported overlays retain the V1 presentation.

The focused GPU test passed projection and depth readback and exercised
the real-media cache. DOS New Game tests admitted an authentic creature
frame and submitted it to the offscreen GPU. These checks do not establish
matched DOS visual parity, full occlusion coverage or frame-time targets.
A controlled keyed wall panel over a DOS creature passed GPU pixel readback.

## Greatstone cross-platform catalogue comparison

The HTTP catalogue at http://greatstone.free.fr/dm/g_dm2.html links
platform-specific graphics indexes. On 2026-12-27 the label comparison
found 3,116 unique exact DOS/Amiga label matches and 2,994 DOS/Mac matches.
Only 16 and 5 respectively also share an index. Duplicate labels are
excluded from these matches. These counts establish candidate identities,
not pixel equality or permission to redistribute graphics. Use
`python3 tools/compare_greatstone_dm2.py dos amiga` or replace `amiga`
with `mac` to repeat the comparison. Verify decoded local media, palette,
dimensions and pose before reusing a model or texture. No remote images
were downloaded.

For repeatable offline comparisons, pass `--catalogue-dir DIRECTORY`
containing the saved HTML indexes `dm2_pc10_en.html`,
`dm2_amiga_10_enfrge.html` and/or `dm2_mac_en.html` for the selected
platforms. These snapshots are metadata only.

The comparison also accepts the indexed Japanese Mac, FM Towns, PC-98,
PC-9821, Mega CD, Sega CD, IBM PSV, PC-09, French DOS and German DOS
catalogues. All 13 configured HTTP indexes returned parseable legends in
the 2026-12-27 check. DOS/FM Towns and DOS/PC-98 yielded 910 and 916
unique shared labels respectively. These counts describe catalogue labels
only. Reuse still requires local checks of decoded pixels, palettes,
dimensions and pose.

## DOS character-sheet bitmap composition

The DOS character sheet now starts with the authenticated CHARSHEET/0/0
background in a 224×136 bitmap. The selected panel, icons and text are
composed in bitmap coordinates before copying to the viewport. The sound
and eye pointer routes now translate screen coordinates to that bitmap.
SKWINDOS/dm2bye.cpp:985 and SKWINDOS/dm2byc.cpp:752 establish the
background draw and bitmap destination.

The DOS `--dos-options-only` retail-media fixture passes with the new
background, option pixels and sound controls. The same fixture fails on
the previous compositor. The full DOS test currently stops at the
squad-drag pixel assertion on both the previous and new builds. The
portrait test now checks the selected inventory owner instead of an obsolete
compatibility HUD trace. Matched original-executable inventory captures and the remaining DOS
inventory interactions still need verification.

## Door and shooter timer ownership

Door actions and delayed collision/shooter sounds now allocate a free
source timer slot. Door continuations also allocate after sounds, since
SKULLWIN/c_sfx.cpp:326-330 queues an independent timer and can reuse the
just-freed triggering slot. SKULLWIN/c_timer.cpp:235-256 owns allocation.

The DOS real-media pit/door runtime test passed, including the new check
that a door action adds a previously unused source slot. Reverting just
the door-action allocation in a temporary build made the check fail.
This does not establish matched sound timing or every timer producer.

## Poison cure source-slot recycling

The potion cure now cancels the exact queued timer through the source timer
owner, returning its source slot to the free list as in
SKULLWIN/c_hero.cpp::DM2_CURE_POISON and c_timer.cpp::DM2_DELETE_TIMER.
The DOS original-media antidote fixture verifies a surviving poison timer
and immediate reuse of the deleted slot. A temporary build with the prior
direct queue compaction fails the reuse check. Natural poison acquisition
and matched original-executable timing remain unverified.

## Poison across map transitions

SKULLWIN/c_tim_proc.cpp:3998-4007 processes each timer on its stored
map and restores the party map after the batch. Poison is a party effect.
The live poison handler now accepts a valid earlier map and schedules
its continuation on the party's current map, as in c_hero.cpp:3444-3447.
A DOS save-derived fixture verifies one HP of damage, remaining poison
and the continuation map after an off-map timer fires. The prior handler
fails this fixture. Natural transitions and original-executable timing
remain to be compared.

## Global hero enchantment countdown across map transitions

SKULLWIN/c_tim_proc.cpp:4110-4121 processes the type-0x47 countdown
against the global hero state regardless of the stored timer map. The
runtime now accepts valid timers from another map. The DOS save fixture
injects a countdown and target after loading and checks the countdown and
poison postconditions on the next tick. Restoring the previous map guard
makes the focused test fail. This is a source comparison and a local
DOS-media test with a strengthened in-memory fixture, not an executable
capture or proof of complete enchantment parity.

## Global light timers across map transitions

SKULLWIN/c_tim_proc.cpp:4098-4103 switches to the party map before
processing type 0x46, and line 956 queues its continuation on that map.
The runtime now follows that map choice even if the original timer was
queued on another map. The DOS save fixture checks the light delta and
continuation map alongside the poison and enchantment postconditions.
Restoring the old map guard fails the fixture. The timer is injected into
the in-memory session, so this does not establish a matched DOS executable
capture or complete lighting parity.

## Global enchantment power timers across map transitions

SKULLWIN/c_tim_proc.cpp:4126-4153 applies type 0x48 to the party's
hero records without restricting it to the stored timer map. The runtime
now accepts the valid off-map timer. The DOS save fixture seeds a hero's
power and checks its decrement alongside the other global timer effects.
Restoring the old map guard fails the fixture. The injected timer does
not establish a naturally cast spell or full spell parity.

## Damage indicator timers preserve the party pose

Type 0x0C in SKULLWIN/c_tim_proc.cpp:25-31 only changes the hero timer
index and flag. Although the source scheduler temporarily selects the
timer map, it restores the party map after processing. The runtime no longer
changes its persistent party map for this hero-only handler. The DOS save
fixture injects an off-map indicator and checks the second hero's flag and
unchanged party coordinates and direction. Restoring the previous handler
fails the fixture. The injected timer does not prove a natural combat hit.

## Resurrection timers preserve the party pose

The source uses the timer map explicitly for altar and cloud records and
restores the party map after processing (SKULLWIN/c_tim_proc.cpp:39-125,
3995-4008). The runtime no longer overwrites the persistent party location
while handling a resurrection timer. The DOS save fixture seeds a defeated
second hero and checks phase-zero HP and the unchanged party pose. Restoring
the previous handler fails the fixture. Natural altar interaction and
off-map phase-one and phase-two record effects remain unverified.

## Revival formation placement

SKULLWIN/c_hero.cpp:873-914 temporarily excludes the reviving hero from
position queries. An occupied or unassigned position is replaced with the
first free position starting at the party facing, and the hero's facing
is reset. The runtime now follows this placement before restoring HP.
The DOS save fixture seeds a defeated hero on an occupied position with a
different facing and checks the resulting position, facing and HP. The
previous implementation fails the focused test. This covers phase-zero
revival in a strengthened fixture. Natural altar interaction remains open.

Revival now also clears the inventory projection and updates the session
snapshot from the live hero. The DOS fixture seeds an in-memory possession
on the defeated hero and checks both live and snapshot slots after revival.
The previous handler leaves the snapshot stale and fails this check.

## Source light word synchronization

SKULLWIN/c_tim_proc.cpp:949 updates savegames1.w_00 when processing
a light timer. The runtime now synchronizes that word's canonical bytes
with the live light value on load, timer updates, item bonuses and rollback.
The DOS save fixture checks the word after an injected light timer. Removing
the byte synchronization fails the test. This verifies state consistency,
with matched rendered lighting still requiring separate evidence.

## Dynamic scene lighting after a light timer

SKULLWIN/c_tim_proc.cpp:4098-4103 recalculates light after processing
type 0x46. The live runtime now updates the dynamic c_light receipt after
the timer changes the source light value, and invalidates the receipt if
recalculation cannot be proved. The DOS New Game media fixture selects a
map with an authenticated dynamic light receipt and checks that the
injected timer changes its source-state hash. The previous handler fails
this test. The test verifies receipt refresh, with matched DOS pixel
brightness and natural spell expiration still open.

## Projectile continuation slot ownership

SKULLWIN/c_tim_proc.cpp:895-899 writes the slot returned by
DM2_QUEUE_TIMER into DB14 word 6 after a projectile step. The runtime
now allocates the continuation slot and updates the pool record and any
raw mirror. The DOS reflector fixture keeps the old slot occupied in
a strengthened queue and verifies the new slot, unique ownership and
record word. The old implementation fails this fixture. Natural nested
timer allocation during a projectile move remains to be verified.

## Overdue cloud continuation

SKULLWIN/c_cloud.cpp:753-755 increments the timer's original due time
before queueing its continuation. The runtime now follows that timestamp
and allocates a source slot for each continuation. This permits overdue
clouds to catch up during the current timer pass.

The DOS SKSAVE1 Spell Reflector test still verifies the normal expiry.
A separate invocation seeds an in-memory subtype 0x28 cloud on the
retail-allocated DB15 record and verifies three dispatches in one pass.
The previous implementation fails this strengthened fixture. Natural
overdue clouds and matching emulator frames remain unverified.

## Resurrection phase continuations

SKULLWIN/c_tim_proc.cpp:100-124 queues phase zero one source tick after
consuming matching bones. Phase two creates a cloud, advances its original
timer by five ticks and queues phase one. The runtime now owns both
continuations, including allocation and phase-two rollback of the timer queue.
A valid tile without matching bones is a consumed no-op as in the source.

The DOS startup gate checks that an overdue bone timer triggers phase-zero
HP changes in the same pass. The focused assertion fails with the previous
runtime. A separate DOS save fixture checks the phase-two continuation's
original due time and the cloud's independently scheduled expiry. Natural
altar use and matched executable presentation remain unverified.

The DOS startup gate passed after rebuilding the current viewport and boot
objects for the local link. With the same objects the baseline runtime fails
the new revival assertion. The gate reports its existing optional item-root
fixture as skipped for the selected party.

## Resurrection bones classification

The source checks DB10 class 2 through c_record.cpp:245-249, then
compares the charge from word bits 14-15 with the hero index. The runtime
now checks the record's low seven bits instead of its pool index. The DOS
startup fixture uses a nonzero DB10 index and passes the complete gate.
The previous runtime fails both the bone removal and revival assertions.
The fixture is source-shaped and does not establish a natural altar route.

## Revival clouds on actuator tiles

SKULLWIN/c_cloud.cpp::DM2_CREATE_CLOUD appends the new DB15 record to
the tile chain. The resurrection handler no longer rejects a DB3
predecessor. A DOS save fixture selects an existing actuator tile,
checks the original head and tail, the appended cloud, its raw tail
mirror and its scheduled continuation. The old guard fails this test.
The complete DOS startup gate and the normal cloud timing tests pass.
Natural altar interaction and other platform routes remain unverified.

## Resurrection record links and word order

The resurrection handler now treats directional record handles with bit 15
set as valid and checks only the null and end sentinels. SKULLWIN
c_record.cpp:56-79 describes the linked-record representation. Bone class
and charge and mirrored chain words use the dungeon's word order.

A separate temporary DOS startup fixture sets direction bit 15 on the
altar bone handle. The complete gate passes with this change and fails
the bone-cut and revival assertions with the preceding runtime. A focused
word-access check covers both byte orders. A full big-endian resurrection
transaction and natural altar interaction remain unverified.

## DOS water springs

The wall click path now resolves the source ornament's GDAT water flag
(field 0x0b) and fills living champions to 0x800 when the hand is empty.
Held items follow the source charge or water-flask branch, with both
record owners updated. SKWINDOS/dm2byf.cpp:1650-1674 establishes the
interaction. The separate movement test in dm2bye.cpp uses field 0x0c.

The DOS retail test clicks the map-2 spring through the viewport, checks
all living champions, and checks a held container's charge and raw mirror.
Its hand is cleared and then populated in memory for the fixture. The old
runtime fails the test. The complete DOS startup gate also passes, with
its existing optional item-root skip. Other platform spring behavior and
natural rebirth-altar use remain unverified.

## HEAL_SELF command

The command now follows SKULLWIN/c_engage.cpp:513-544 and 839-870
for skill-sized healing chunks, mana clamping and command skill XP.
The hand-command dispatcher accepts action 36 and awards the computed XP.
The SKWINDOS decompilation differs in one healing assignment, so exact
DOS behavior for partial final chunks remains unverified.

Focused command unit tests and the local DOS saved-session runtime test
pass. The latter seeds a wound and directly invokes the runtime command,
checking HP, mana and the hero update flag. Natural hand selection and
live skill XP awards remain unverified.

## MANA_GAIN command

The hand dispatcher now admits source action 11. The runtime updates
savegames1.b_03 using the command delay, caps it at 200, and consumes
one unit per source tick, following SKULLWIN/c_engage.cpp:390-396 and
startend.cpp:884-889. This byte influences creature AI.

The local DOS saved-session test passes for increment, saturation and
tick decay using a constructed command. Natural hand selection, skill
XP and the full creature response remain unverified.

## Indoor missile replay after creatures

SKWINDOS/dm2byf.cpp:1980-1993 replays earlier flying-item slots
after a successful creature draw. The live renderer now repeats the
PICST selection and draw at that point, with the existing wall replay.
The unsigned source subtraction skips lookback for slots 0–6, and the
first eligible slot is 7. The focused scheduler checks cover both edges.

The scheduler tests, DOS startup gate and seeded authentic-GDAT raster
test pass. The raster test exercises the private replay helper using a
controlled DB14 event and compares framebuffer output at the lookback
boundaries. A matched overlapping creature and missile frame is still
needed to verify pixel ordering through the complete live viewport.

Retail DOS CMDSTR inspection also confirmed that all three Mana Gain
rows omit WHERE. The dispatcher now accepts that optional field as zero.
The media test checks those rows and their source delays.

## CONFUSE_CREATURE hand command

The command now follows SKULLWIN/c_engage.cpp:315-328 and
c_creature.cpp:1308-1339. It uses true skill 14, the source creature
resistance nibble and session RNG, then dispatches the source CAII attack
with zero HP damage. Ordinary misses award one quarter of field 9 XP.
The hand dispatcher accepts the optional CMDSTR fields omitted by retail
rows. CAII's source providers are bound before a hand command can run,
including before the first creature think timer.

Focused command tests and a seeded DOS saved-session target/empty-tile
test pass. The latter checks source RNG advancement and the miss receipt.
The command is constructed in that fixture. Natural hand selection,
live XP awards and matched DOS presentation remain unverified.

## Projectile map-chip mirror direction

SKWIN/SkWinCore.cpp:10720-10725 selects the map-chip mirror from
ObjectID direction relative to the party. The timer direction still
selects the frame class. A focused render-plan test passes with distinct
object and timer directions. The legacy projectile drain does not retain
an independent ObjectID direction, so live map-chip parity remains
unverified. The separate DB14 flying-item path retains its own source
geometry and mirror rules.

## STEP_FORWARD and floor sensors

SKULLWIN/c_engage.cpp:354-384 keeps a blocked step successful while
clearing its hand cooldown. The command now binds the party movement
owner and source creature flags. For ordinary floor transitions, the
bounded c_moverec.cpp:1790-1973 sensor planner handles DB3 types 1 and 2
and queues source-ordered actuator messages. Unsupported sensors, required
sound effects and special-square transitions reject before movement.

Focused command and sensor tests pass. A DOS saved-session fixture
checks floor movement, blocked walls, seeded sensor arrival and departure
timers, and unchanged state on an unsupported sensor. Natural hand
selection, sound effects, other sensor types, and matched DOS behavior
remain unverified.

## CONSUME food and charged water

The PC command now binds the active hero's selected hand to the
SKULLWIN/c_hero.cpp consumption path. Food applies the item bonus and
removes the record from the hand. Charged water decrements its charge
and retains the item. The owner clamps HP and stamina and refreshes
inventory weight and presentation flags. The command distinguishes a
source no-op from an unavailable owner.

Focused command tests and a seeded retail DOS hand test pass for food
and water. Natural hand-menu selection, potion effects, and matched
original-executable timing remain unverified.

## Nearer door pixel replay

The source-material viewport captures opaque door pixels even when no
stairs are visible. After a proven object pass, strictly nearer doors
are replayed with wall occlusion respected. The focused pixel test
checks transparent walls, nearer and farther doors, and foreground
objects. Same-pass ordering and matched DOS overlap captures remain open.

## Bounded stamina potion

The PC CONSUME owner now admits DB8 kind 5 stamina potions with
powers 0–34, following the SKULLWIN integer arithmetic. It replaces
the consumed potion with an empty flask and refreshes the selected hand
and weight. Allocation or synchronization failure rolls back the
transaction. The focused arithmetic test and seeded DOS hand test pass.
Other potion kinds and out-of-range powers remain unavailable.

## DOS inventory input precedence

The PC inventory click table now takes precedence over the optional
host sound dialog. The RAW4 sound icon overlaps the source return
control, so its drawing rectangle cannot serve as the entire hit
region. The host dialog remains accessible from unclaimed icon pixels.
The focused DOS options test passes with the updated click selection.

## Ability and water potions

The shared PC flask transaction now admits potion kinds 0–3 and 9.
The ability effects use SKULLWIN's source ability indices and
diminishing returns. Water adds 0x640 up to 0x800. The seeded DOS
hand test verifies all six supported kinds, including stamina, and
checks the replacement flask. Focused effect tests pass.

## Bounded mana potion

Kind 7 now uses the shared flask transaction. The source-shaped
candidate is capped at 900 before excess mana is reduced. The focused
test covers normal and over-maximum mana and the cap. The seeded DOS
hand test passes for all seven supported kinds. Abnormal mana values
and a zero source divisor remain rejected.

## Bounded healing potion

Kind 8 applies the source HP gain for heroes with no body injuries,
with the source quotient and maximum-HP clamp. The seeded DOS hand
test checks healing and flask replacement. Injured heroes and powers
outside the bounded range remain unavailable until the injury and RNG
path is bound.

## DOS inventory raster and input regression

The DOS inventory now gives nonselected portrait selection precedence
over the broad return region. Source-order food/water bars and labels,
and the eye/status ordering, follow SKWINDOS. The DOS M11 regression
now translates viewport-local GDAT coordinates to screen coordinates
when checking status, portraits, CHARSHEET, icons and survey text.

The focused authentic DOS new-game/resume regression exits successfully
with freshly compiled M11 and test objects and reused local libraries.
It covers portrait switching, inventory transfer/restore and the
available retail art. Some media and an edible hand candidate were
unavailable. This incremental run is not a full clean build.

## Empty-hand EQUIP and natural command fields

The PC hand menu now resolves source hero-class commands for an empty
hand. EQUIP transfers the selected pouch/scabbard possession using
source slot priority and removal/equip bonuses. The transaction rolls
back on unsupported bonus or weight ownership. Occupied destinations
and unowned light effects remain closed.

Retail DOS CMDSTR scans found 32 EQUIP and 24 CONSUME rows without
field 9. Missing source-zero fields are now accepted for these commands.
Seeded DOS tests exercise both actual compacted menus and hand transfers.
A naturally encountered selection and light-bearing equipment remain
unverified.

## Self-enchantment hand commands

PC hand actions 12–15 now bind the source aura mapping and timer
transaction. Replacing an aura returns removed timer slots to the
source allocator. The seeded DOS test checks each aura, power,
duration, replacement of the prior timer and rollback on queue
exhaustion. All four commands also execute through the compacted
retail hand menu with seeded items. Naturally encountered selection
remains unverified.

## CREATE_CLOUD hand command

The PC hand action now uses the shared DB15 Spell Reflector cloud
owner for subtype 0xff8e. Hand power retains its source word duration.
A rejected owner restores hand state, flags and RNG before costs or
charges are applied. The seeded DOS test exercises the retail compacted
menu, expiry, the 256-power boundary and full-queue rollback.

## HERO_ACT hand commands

PC actions 33–35 bind source auras 1, 0 and 2. Zero mana skips the
effect, partial mana drains the remainder and halves the duration,
and full cost spends four mana. Partial and zero-mana commands
quarter the source skill experience. The seeded DOS test exercises
all three retail menus, MP 0/1/3/4, timer values and queue rejection.
The bounded adapter rejects delays above 10922.

## Optional GPU renderer compilation

The opt-in SDL renderer translation unit compiles with
FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE enabled after generating the
embedded shader headers locally. All seven DM2 shader modules pass
SPIR-V validation, and the live door-leaf material test passes.
This checks compilation and shader validity. It does not establish
live GPU presentation or visual parity.

## LOAD_GDAT_INTERFACE hand command

PC action 54 binds the subtype-16 command marker to the first active
subtype-15 text record in source map/x/y order. The bounded owner
supports plain-floor moves on the current map. Missing matches update
the source feedback counter and countdown. The seeded DOS test exercises
the retail compacted menu, no-match countdown boundaries and a same-map
destination. The test changes only in-memory session records.

## SET_MINION_DESTINATION bounds and hand transaction

PC action 44 now distinguishes an out-of-bounds destination from an
unbound runtime owner. Source failure retains the hand flag, sets a
one-tick cooldown and awards no skill experience. Adapter rejection
restores the pre-dispatch state. The seeded DOS test checks bounds,
destination word preservation, hand flags, successful XP and rollback.
The nonzero XP field is supplied by the test fixture.

## Live hand skill experience

The live PC hand dispatcher now awards source field-9 skill experience
for cloud, light, party healing, self-enchantment and interface commands.
Seeded DOS menu tests verify skill changes and enchantment/light queue
rollback. The light test covers retail actions 6 and 38. Action 39 lacks
a discovered retail DOS hand row. Test-only field-9 overrides provide
nonzero XP where retail rows omit it.

## Same-pass door and static-object ordering

The source scheduler now places the player-cell door after the dungeon
tile passes and carries the raw tile-head handle into the viewport.
Same-pass static objects replay the captured door surface for source
pre-door slots. Focused pixel and door scene-control tests pass in the
local build. Source side-frame masks and missile-only ordering remain
incomplete.

## Missile-only door occlusion

The indoor missile path now applies the source door slot mask and
nearer wall/door replay even when no item or creature owns the slot.
The focused door pixel regression and local executable build pass.
Matched DOS scene captures remain outstanding.

## Interface target flag clearing

The DOS hand-action subtype-15 path now follows SKWINDOS
`dm2bye.cpp` R_3D93B type 4 by clearing the active bit on DB2 subtype-15
records in marked squares. The traversal validates chains before mutation.
The seeded original-media test covers a second map, inactive and unrelated
records, a corrupt cycle and the no-movement result. Resumed mutable-map
ownership and natural play remain unverified.

## DOS injured-hero healing potion

The PC hand transaction now applies the source injury-clearing loop after
healing. Its random stream is committed only after flask replacement and
weight accounting succeed. The seeded DOS original-media test verifies a
four-draw recovery and the resulting RNG state. Natural use and the other
platforms remain unverified.

## DOS cross-map interface floors

The subtype-16 hand command now loads the destination map for floors
containing only interface markers or inert records, following SKWINDOS `dm2bya.cpp` R_3BF83 and
`dm2bye.cpp` R_3D93B. A seeded original-media DOS test verifies the map
change and retained facing. Other actuator-bearing squares, resumed mutable-map
ownership and natural command discovery remain unverified.

## Interface transition sound selection

The DOS interface transition now passes the fixed 0x88 sound class and the
record selector in the order used by SKWINDOS/dm2byf.cpp:2471 and
SKW_QUEUE_NOISE_GEN2. The original-media New Game test verifies the movement
with a private two-entry sound binding and checks the selected sample, priority
and volume. Cross-map and rejected-actuator cases also pass. The binding is
synthetic and does not establish audible playback or retail sample availability.

## DOS interface floor sensors

Interface movement now plans supported DB3 type 1/2 floor transitions
before committing the party move, using the same sensor planner as walking.
SKWINDOS/dm2bya.cpp:3397-3426 and SKULLWIN/c_moverec.cpp:1790-1914
describe the transition and sensor dispatch. Seeded DOS original-media tests
verify source departure and destination arrival timers across maps and
rollback when a sensor requires unsupported sound. The sensors are private
test records. Other actuator types, creature interactions, resumed mutable
maps and natural-play equivalence remain unverified.

The seeded interface sensor test also verifies complete timer-queue exhaustion leaves the party and queue unchanged.

A seeded type 2 directional sensor also verifies matching-facing arrival and departure timers.

The directional fixture also checks mismatched facing and its inverse arrival action.

## DOS floor sensor sound requests

Supported type 1/2 floor sensors now plan sound requests alongside timer
updates for walking and interface transitions. The source floor decoration
ordinal is resolved through the active map's floor graphics list, following
SKULLWIN/c_record.cpp:1288-1313 and c_moverec.cpp:1938-1969.
A seeded DOS interface test verifies the undecorated sound class, priority,
volume and duplicate suppression using a private sample binding. A second
fixture verifies distinct samples for the map-local decoration and the
undecorated source. Audible playback and natural encounters remain unverified.

The timer-exhaustion fixture additionally verifies that planned sound requests
are discarded when the movement transaction fails.

## DOS inert floor actuators

Party movement now permits DB3 floor types 5 and 6 without invoking an
actuator or requesting sound, following SKULLWIN/c_moverec.cpp:1858-1860.
The planner checks both byte orders and transitions. The seeded DOS
original-media interface test checks movement across these records without
creating sensor timers. Natural encounters and other floor types remain open.

The party planner also handles type 3 facing sensors and type 4's
unmatched item predicate for the party sentinel, following
SKULLWIN/c_moverec.cpp:1820-1860. A seeded mixed-type DOS transition verifies
that the directional sensor queues its timer while the item predicate
does not. Natural encounters and other actuator types remain unverified.

Type 7 also leaves the party sentinel unmatched in the floor dispatch
at SKULLWIN/c_moverec.cpp:1862-1871. The seeded DOS interface test verifies
that it creates no timer or sound request. This covers party movement only.

Type 8 now uses the existing bounded party possession search when it can
prove a matching item. The seeded DOS test selects an actual living hero's
item and checks the resulting transition timers. Unmatched searches remain
fail-closed because the source hand-container mode global is still unowned.
The isolated planner tests both resolved results. Natural encounters and
hand-container mode parity remain open.

For a closed champion panel with no detached chest, the floor query now
resolves an absent item after a complete bounded inventory search.
The DOS fixture checks this negative result against the live party and
retains the unknown-mode result for other callers. Active hand-container
mode remains unresolved when no match is found.

The floor query now also searches the eight detached slots when the active
hand chest and its runtime owner agree. The DOS chest fixture isolates a
detached item and verifies the mode-5 match. Other active panel modes remain
unresolved when the search has no match.

The shop stock filter now uses the same bounded hand-mode owner as floor
queries. The detached-slot and closed-panel predicates are covered by the DOS
fixtures. Natural shop navigation with an open chest and other panel modes
remain unverified.

A seeded DOS interface test now plans both type-8 floor transitions with a
matching item present only in the open hand chest. It checks the source
mode-5 predicate and the two planned timer actions. This fixture does not
establish a naturally encountered route or a matched executable trace.

DOS hand CONSUME now applies the source antidote potion through the live
poison timer owner and replaces the potion with a flask. A seeded retail-media
fixture checks partial cure across two source timers. Natural selection and
other platform hand transactions remain unverified.

The DOS hand CONSUME path now also owns kind-6 self-enchantment and its
0x48 expiry timer. The seeded retail-media hand test checks power, duration,
flask replacement. The existing cursor potion regressions remain separate.

## Light-bearing hand EQUIP

The DOS EQUIP transaction now retains source light contribution deltas and
requests the existing light-check path after the ownership and weight changes
succeed. SKULLWIN/c_item.cpp:88-93 and 194-204 identify the two light triggers.
A seeded retail-media test verifies a light-checking item moves from the pouch
to the hand and schedules the check. It does not prove a matched DOS light
walk or natural command selection.

Inventory clicks now accumulate source light contributions across the
removal and equip callbacks and publish them after a successful swap.
Light-check requests use the same runtime tick path as hand EQUIP.
The seeded DOS fixture checks the hand-to-cursor and return ownership
transitions and the pending light check. A nonzero light contribution
and matched original lighting still need independent verification.

## Lateral door panel and jamb source routes

The DM2 viewport now selects lateral D1–D3 panel fields, RAW4 panel
rectangles and side-frame fields from the SKULLWIN tables. Movement
remapping applies to the side-frame selection. The source-route test covers
both sides of all three distances, and the DOS GDAT test binds their
panel and jamb commands against local original graphics. The focused
door replay test also passes. These checks do not establish matched
emulator pixels or complete frame ordering.

The RAW4 query now follows the reference nested-anchor clipping branch.
DOS GDAT checks cover both opening directions, four door states and movement
remapping at all six lateral squares. A live viewport fixture consumes a
partially clipped split door. Fully clipped halves retain a source receipt
without drawing pixels. Matched DOS output remains unverified.

The viewport now composites the rear door jambs after the panel and overlays
as called by SKULLWIN/c_gui_vp.cpp::DM2_DRAW_DOOR. A DOS GDAT pixel test
checks overlapping jamb and panel pixels. Frame evidence now authenticates
each consumed door command rather than relying on the last door's indices.
Retail DOS and French door-control tests verify the resulting clickable
frame. Matched emulator captures remain necessary for full visual parity.

The player-tile DRAW_DOOR call in SKULLWIN/c_gui_vp.cpp passes frame flags
6 before the panel. Its viewport route now includes the source jambs and
default button in that pre-panel pass. The DOS GDAT fixture verifies their
consumption alongside the panel, including movement selection.

The source-scheduled top frame now uses table1d6efd and table1d6f0b
from SKULLWIN/dm2data.cpp and binds the selected GRAPHICSSET image to
its RAW4 destination. The initial top frame is painted before the panel.
The DOS GDAT test exercises all six D1/D2 top-frame routes. Center-frame
jambs run in the initial pass, and D3 lateral jambs follow their separate
pre-panel and post-panel flags.

The DOS GDAT fixture also checks overlapping center D1/D2 top-frame and
panel pixels, excluding side-jamb rectangles, to verify panel precedence.

Door materials now use the shared source-aware image palette reader.
The DOS GDAT fixture verifies that all six 8-bit top frames retain identity
indices instead of interpreting the end of the image as a local palette.
The focused door suite passes 20 tests.

The PC C8 top-frame path now consumes a full 256-entry source light map.
The lighting test compares every index at six light levels with the source
action-table calculation, and the DOS frame fixture checks map consumption.
Frames retain base indices when the live light receipt is unavailable.
This does not establish matched moving-view or platform-wide lighting.

## Direct-color door palette routing

The C8 door panel and side-jamb paths now retain a full 256-index light
mapping through the blit. Panel distance controls the source darkness
calculation; QUERY_TEMP_PICST also selects the active GRAPHICSSET/RAW7
conversion before the interface action table. The PC source-table test
checks all indices at each distance and light level, including the
graphics-set conversion rows present in the DOS data. The focused door and
lighting selection passed 21/21 tests locally.

Native C4 door panels now apply the source distance and graphics-set
conversion before the interface light mapping. The DOS source-table test
covers 16 local entries at four distances and six light levels, including
a graphics set with conversion rows. The expanded 21-test selection passed.
When a live light receipt is absent, native panels retain the existing
base-palette path.

Native C4 side jambs now use QUERY_TEMP_PICST's distance-zero conversion
and live light mapping. The source-table test covers both jamb directions
and the focused door selection passed 21/21.

Bound native C4 upper door frames now use DRAW_DUNGEON_GRAPHIC's direct
light mapping without a GRAPHICSSET conversion. The source-table test
covers the direct frame route separately from temporary panel and jamb
routes. The expanded door selection passed 21/21.

Default door buttons now bind the source view distance for
DRAW_DEFAULT_DOOR_BUTTON's QUERY_TEMP_PICST palette conversion and light.
The renderer consumes full C8 mappings for default buttons and retains
the custom wall-button route. Source-table checks cover C4 and C8
distance/light combinations. The expanded door selection passed 21/21.

Door QUERY_TEMP_PICST lighting now follows SKProject's moving-view
distance table and selects GRAPHICSSET/RAW7 at distance + 9 during motion.
When a conversion exists, the source uses the live light parameter directly.
The PC source-table test covers stationary and moving C4/C8 routes at six
light levels. The expanded 21-test selection passed. Matched DOS motion
captures and conversion rows absent from the installed media remain unverified.

Default ornate and destroyed-door overlays now bind source distance and
consume the same stationary or moving QUERY_TEMP_PICST palette routes as
their source calls. The PC source-table test covers both overlay kinds in
C4 and C8. The 21-test door selection passed. Exact composite ordering
and motion still require matched DOS captures.

## Authentic DOS light-command XP

The DOS EN hand-row census found one action-6 row, two action-38 rows
and no action-39 rows. All three available rows have positive field-9 XP.
The live hand test now executes available actions 6 and 38 without
overriding their CMDSTR XP, checks the receipt against the mounted row
and verifies the hero's experience changes. The separate injected-XP
and queue-rollback checks remain. Natural play and an authentic action-39
hand row remain unverified.

## Authentic DOS minion destination hand command

The DOS media fixture now executes action 44 with its mounted CMDSTR field 9
and verifies the live destination word against the party's map and coordinates.
It checks the source XP result and retains the separate injected-XP and
out-of-bounds tests. The hand menu slot is resolved again after dispatch.
Natural acquisition and selection of the map during play remain unverified.

## Resumed DOS interface target clearing

The interface command now reads saved tile links for resumed games when
locating a subtype-15 marker and clearing target flags. The DOS SKSAVE3
fixture checks every active saved target word and confirms the party remains
in place. A separate seeded saved-map fixture verifies subtype-16 movement
between plain floors on different maps. Floor planning reads saved tile links
and tile values. Natural command selection and additional interactions remain open.
The resumed step fixture now seeds the saved DB3 owner and checks rejection
of an unsupported sensor type after verifying arrival and departure timers.

## Resumed lighting source ownership

The light identity now includes saved tile bytes, column indices and ground
links. The source walk reads saved cells and admits differing empty wall and
floor cells. It rejects differing cells requiring mounted-dungeon receipt
helpers. The light identity test covers mutations of each saved array, and
the DOS resume fixture verifies saved-cell reads and strict rejection.
Complete saved-map light walks still require matched original captures.

## Resumed empty-floor lighting receipts

The flags-4 no-record floor receipt now consumes the resolved tile and
record link from the active map owner. Differing saved class-0 cells can
therefore use the same source calculation. The DOS resume fixture checks
the class restriction and the light-ops test compares direct receipts
with mounted-media receipts. Four focused tests passed. Changed
record-bearing cells and matched full light walks remain unverified.

The flags-4 floor record walk now accepts the live saved record pools.
The media test compares the pool and mounted receipts and changes a
temporary pool link and ornament field to verify ownership. The DOS
resume fixture checks admission of saved class-0 records. Other lighting
branches and complete matched light walks remain open.

The flags-4 class-1 summary now validates the saved record chain rather
than the mounted chain. The media test compares both receipts and rejects
a deliberately broken temporary link. Other class summaries remain pending.

The flags-4 stone-room summary now resolves its record prefix from the
saved pool. Across the installed FM Towns maps, the light-ops test compares
eligible class-2 summaries and rejects a temporary self-link. The focused
DOS resume tests also pass. Directional flags-3 and remaining record
summaries still require saved-owner verification.

The flags-3 class-2 empty and class-5 stone-room paths now use saved
pool summaries on resume. The DOS fixture checks saved class admission,
and the FM Towns media test compares class-2 pooled summaries. The
special class-5 sensor/creature fallback and other flags-3 record paths
still need saved-owner receipts.

Flags-3 class-2 record prefixes now feed the saved summary and prepass.
The DOS resume fixture verifies a changed saved cell through the actual
prepass. Non-teleporter summaries derive the absence of teleporter detail
from the resolved tile type. Full matched light walks remain unverified.

Resumed teleporter prepasses now query the saved origin and destination
tiles and live record pools. The DOS fixture changes each tile temporarily
and checks the missing-origin and missing-destination results. Four
focused tests pass. Matched moving-view lighting remains unverified.

The resumed flags-3 class-1 summary now reads actuator and text chains
from the live pool. The media test compares both summary types against
mounted receipts and checks rejection of a broken link.

Class-3/4 lighting summaries now resolve adjacent side roots from the
resumed map and validate their live record chains. The FM Towns test
compares all admitted directions with mounted receipts. A DOS resume
fixture checks a redirected side against the saved adjacent root.

The class-5 sensor/creature fallback now reads the saved record pools.
The FM Towns fixture compares its receipt with the mounted source and
rejects a broken temporary link. Complete moving-view lighting parity
still requires matched original captures.

The resumed class-4 light receipt now handles an adjacent coordinate
outside the map as an end-of-chain root, matching SKW_GET_TILE_RECORD_LINK
in dm2byc.cpp:930-935. A DOS resume fixture temporarily places a side-facing
door on each map edge and verifies the returned root. Both resume interface
tests pass with local original media. Border passage appearance and complete
moving-view lighting remain unverified.

The mounted class-4 light route now also resolves synthesized border tiles
and their empty record links. The focused light test and both DOS resume
interface tests pass. This does not verify border pixels against DOS.

The loader and mutable pool owner now share bounded record access without
requiring the standalone loader tests to link the full pool implementation.
This addresses the macOS CI link failure. The legacy first-map fixture now
declares its map-data byte count, which the loader requires. Standalone
loader, pool and lighting tests pass locally. macOS verification is pending.
