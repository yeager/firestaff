# Firestaff DONE — Nexus

## 2027-01-01 — Games from a whole backup memory image

- A backup memory image of an emulator or a cartridge dump can be laid in `saves/nexus` in Firestaff's data folder as `memory.bkr` (the console's own memory) or `cartridge.bkr`. Continue then lists its `DMNEXUS__01` to `DMNEXUS__04`. A place that has a file of its own uses that file, and a new save always goes to such a file. The image itself is never changed.
- Both kinds are read: one byte after the other, and with 0xFF between the bytes as Yabause keeps it.
- Checked with an image that the original wrote in Yabause (development only): the game read from it has the same bytes as the one taken out by hand before, and it was loaded in Firestaff's window on Linux and played on. `test_nexus_v1_play_session` makes an image of each kind from a kept game and continues from it.

## 2027-01-02 — Gamepad, touch and clicks on the title

- A simulated gamepad was played in Firestaff's own window on Linux with the Japanese disc: title, New Game, Continue with a party of four, walking and turning with the D-pad and the stick, side steps, the pointer, the spell ring, the inventory, change of leader, pause, and the gamepad pulled out and put in again. No real gamepad has been tried. New: the right stick makes the quarter turns of Q and E.
- Found that way and fixed: a click did not get past "Press start button", and a click anywhere in the title's menu chose New Game, also on Continue. A click now chooses the row it hits, in the menu and in the options (`nx_title_pick`; the original has no pointer there).
- Touch, with simulated fingers: a tap clicks, a finger drawn to a side and held walks or turns, two fingers go back, three pause. Before this a finger could not walk. No real touch screen has been tried.
- Later the same day: one finger held still for 0.6 seconds opens the inventory, two fingers the spell letters. A tap, or a mouse click, on a champion's name or bars makes that champion the leader, and one on the two CHANGE labels of the inventory presses Y or X. None of this is in the original, which has buttons for it; the host sends those same buttons. Tried with simulated fingers in the window on Linux with the Japanese disc: leader changed to the third champion, inventory pages turned, automatic attack switched off, two letters chosen and the spell sent off, and back to walking.

## 2027-01-01 — From New Game to the ending without help in fights

- In one unbroken run from New Game to the ending film, 7.2 million frames and about 35 minutes, the automatic party won every fight by the normal rules. It lost 197 tries on the way, each time going back to an earlier moment of the same run. No internal check failed. What was helped is told below.
- Before that it finished the whole Japanese game twice in stages by the normal rules without ever being made strong. A champion's death means going back to an earlier moment and trying again, as a person does with saved games. Each stage went on from the game that the stage before had saved, through the title's Continue. The second time there were three stages (New Game to level 14, level 14 to 15, level 15 to the ending film) and 446 lost tries. No internal check failed.
- Correction 2027-01-02: earlier versions of this entry named only food, water and magic doors as helped. Going through the player line by line showed more help, in every run told of here: three of the four champions joined by a direct call, and the party was moved straight to the first mirror on level 1; on level 8 the two creatures of the door at (49,36) were placed in their cells; on levels 3, 4 and 12 the things that must be thrown were made from nothing. Two more were found later the same day: on levels 2 and 3 the weights left on floor plates were also made from nothing, and wooden doors that a weapon can break were broken by a direct call, without a blow. Fights, wounds, keys, switches and walking were not helped. Since then the party has cast the open door spell itself and thrown only what it carries, on levels 3 and 4, in runs of those levels alone. Whether the whole game can be finished without any of this help has not been shown.
- Still helped: food and water were topped up when they fell below a limit (often, from level 7 on), and doors that need the open door spell were opened by a direct call. Without the topping up the party starved on level 3, as the script wanders for hours. Eating, drinking potions and changing weapons are direct calls to the port's own routines too, with what the party carries. No person has played the game through.
- What the party had to learn, read from the rules in the port: a blow's strength comes from the attack in the weapon's combination (0603C120, table at 0607FB9C), so against armoured creatures the second attack does several times the harm of the first, and it pays to wait for it. Healing potions brewed while resting give back up to half the health and heal a wounded weapon hand, which halves the strength (0603A7FA). Mana must be rested back before a fight. A party standing in a doorway is crushed by the door. Level 8 has floors that hurt the party again and again while it stands there (0602063A): the party must walk on, not rest. Resting there had cost hundreds of tries.
- Every piece of clothing and armour in `ITEM.IBS` (57 items) has 0 in the byte that 06027A74 reads as its armour. So what a champion wears on head, body, legs and feet weighs something and protects from nothing. This is how the original's data and code are, in the Japanese and the English edition; the port leaves it alone.
- Level 7: the button at (31,24) raises and lowers the lift that leads to the key at (29,25). The party first stood too close and pressed beside it for millions of frames; the lift was never at fault. On level 14 no spell works in the cells marked for it (flag 06079B4C), and the party must not try to brew there.

## 2027-01-01 — A party of four with the normal rules

- The automatic player now also plays by the normal rules: four champions, creatures at full strength, wounds that count. It fights, throws fireballs, rests through the inventory, eats, drinks at fountains, fills its water skins and puts on what it finds. When a champion dies it goes back to an earlier moment and tries again; after six tries the party is made strong for a while, which is counted as help. Food and water are never let down to nothing, as the player searches for hours where a person would not. Doors that need the open door spell are opened by a direct call.
- One run on the Japanese disc went from level 1 to level 15 in this way, 5.7 million frames, with over 300 creatures beaten, no failed internal check after the correction below, and the film in the middle of level 14. Level 2 needed no help. Help was given 54 times in all, mostly from level 7 on.
- The ending was reached the same way on a second try. The run saved its game on arriving at level 15, a new run loaded it through the title's Continue, solved the level and played the ending film, 130,000 frames later, again with no failed check. Help was given six times there, the last time right before the end. The entry above tells how it was later finished without help in fights.
- A fault of the original, found in that run: a combination of blows has three steps, but 0603A472 lets a fourth through. It takes the byte after the three attacks for an attack, and the number of the first attack for the skill it asks for. With weapons 0x13 and 0x14 that is skill 11 in swinging. The original then stops with "not found menu parts = 255, Assertion Failed: FILE yam\menu.c, LINE 795"; seen in Yabause (development only) after giving the champion that weapon and skill in memory. The port ended up drawing from a wrong place in memory. It now allows three steps.

## 2027-01-01 — Saving and loading

- Ported from `DM.BIN`: packing and unpacking a game (0602233A, 0602250E, 0602E7B4, 0602EB4C and the parts they call), the save and load screen (06026A88 to 06027342), Continue on the title, and the choice between CONTINUE and END after the party has died (060319A0, 06031C84, 06031DD6). The backup memory of the console (one place) and of a cartridge (four) are files in Firestaff's data folder with the original's 20,480 bytes. A new file is written completely before it takes the place of the old one.
- Compared with the original code on the same memory, 3,720 calls with random parties, items, timers, levels and choices: no difference on level 1. On levels 2, 5, 9 and 12 the packing and unpacking was compared as well. What differs there is a number the original leaves in a block it has freed, and one the original leaves in the buffer after loading. Not compared: the calls to the console's backup library (06021CFC, 060220C0, 0602211C), which the port replaces, and the two loops after the party has died.
- Tried in the port with the Japanese disc, by scripts: a party jumped from level to level with items in the bag, saved on levels 2, 4, 7, 8, 10, 13 and 15, and a second start of the game went on with it. Packed again at once, the kept levels were the same byte for byte. What had changed was the time, hunger and thirst, and the creatures on the level where the party stood.
- A game saved by the original in Yabause (development only) goes on in the port, and a game saved by the port on level 4 goes on in the original, at the same place with the same levels kept.
- Also tried: saving over another game with No and Yes, loading in the middle of a game, leaving the title's list five times and then loading, and going on after the party has died. A file with one changed byte is refused and the list stays open. A file whose parts point outside the game is refused too; the original would read them.
- In Firestaff's own window on Linux, with pointer and key events from `xdotool`: Continue, loading, and saving to the second place of the cartridge by clicks, and going back with Escape. Not tried on Windows or macOS.
- One deliberate difference: after leaving the title's list the original (going by its code) keeps its mark that the list is open, and the START button does nothing on the title any more. The port clears it.
- `nexus_v1_play_session` saves a game with one champion, starts again, goes on with it, and then damages the file (needs the disc; run with the Japanese and the English edition).

## 2027-01-01 — Parts that no comparison had reached

- Line coverage of the port was measured during the comparisons with the original code, and comparisons were written for the lines that had never run: items in the hand, filled alcoves, pressed switches, items on the floor, the party in the way of moving pieces, doors that close on somebody, returning to a level already visited, and the pages of the menus. Three faults came out of that:
- Level 8, the three alcoves at (26,21) to (28,21): items numbered 0x80 and up were not recognized, so the right items could set off the trap. The original reads the number as an unsigned byte (002011CC in `SLEV08.BIN`). An earlier comparison had shown this difference, and it had been taken for a meaningless one.
- Level 15: a piece that hits the party throws it one cell, not two (00201E52 in `SLEV15.BIN`).
- The glow over a creature that dies or turns to stone climbs from part to part every seven ticks. In the port all parts started together (0602DBEE).
- After the corrections the level programs of levels 1 to 15 (about 160,000 calls with varied input) and the state kept for a level already visited agree with the original. The differences left are return values that no caller reads, and bytes the original leaves unset in the timer that closes a blocked door (06021AC4).
- The automatic player went through the whole Japanese game again with these corrections, with the same help as before: 4,035,377 frames to the ending film, no failed internal check. The English edition was not replayed after them.
- Level 8, the two creatures that must stand in the cells (45,39) and (45,28): they can be caught by play. A script of button presses walked to the plate (44,34), where they appear, stood with a creature between the party and an open cell, and attacked with item 0x46 in the hand (it lies on level 4 at (52,7); its action 8 frightens some creatures, one time in four). The creature fled into the cell, the button beside it (44,38) or (46,29) shut the door, and when both were shut the door at (49,36) opened. It took 18 attacks and about three minutes. The party was placed in the room and given the item, and its health was kept up.
- Pictures from 74 places picked at random on levels 1 to 15, each after arriving there, beside the original in Yabause (development only): compared pixel by pixel, and 16 of those that differ most also by eye. Walls, floors, doors and light agree. What differs is edges and texture steps of a pixel, where creatures have got to, the small random place a thing gets on its tile when the level loads, and half-transparent robes: the port mixes them with what lies behind as the VDP1 manual says, and Yabause's software renderer draws them too bright.
- A dead champion brought back on level 1 by pointer and buttons: with two champions, one was killed by a direct call, the bones were picked up from the floor, and they were laid in the altar at (31,11) from (31,12). The champion stood up with 44 of 88 health (90 before), as the rule at 06035A62 says. Taking the bones out of the bag again was done by a direct call.

## 2027-01-01 — The one who leads casts the spell

- Spells were always cast by the first champion. The original takes the champion who leads the party (06010822 passes the long at 0608009C to 0602C5A4). Every event of the main loop (060100FA, 35 kinds that buttons, menus and timers send) is now compared with the original on random parties with any champion leading; that is how this was found. The earlier checks had always let the first living champion lead.
- A throw with a strength byte of 0x80 or 0x81 got the fastest speed instead of the slowest (0601C202). The makers' message layer is cleared when it is switched on (06010A84).
- The pages of a champion mirror and of a new name were compared key by key as well. The 597 routines of the main program were run again with any champion leading, and the menus were played with random buttons beside the original from six levels. The differences left are those explained below and in [TODO-nexus.md](TODO-nexus.md), plus one: a creature that circles the party can take its step from a register the original never set (0603E9F4); the port keeps the step it had.

## 2027-01-01 — The mouse in menus, and B after the spell letters

- After the ring of spell letters was closed, the game stayed in the menu's event mode, so B no longer opened the inventory and the party could not use the pointer. The original goes back to the former mode there (06024B96, called at 0602A1F0); the port now does too. Seen by running the same buttons in both.
- A left click chooses the round button, list cell or letter it points at. The original has no mouse: the click goes through the original's own routines for moving the choice and accepting it (`nx_menu_pick`). A right click goes back one step in menus and in the inventory.
- Tried in the port with the Japanese disc, by a script of clicks and pictures: the eight round buttons of the inventory, the item list, putting an item in a hand, a spell letter and the cast, and a champion who joins by rebirth with a new name written by clicks. Rebirth with a new name was also tried with the pad. In Firestaff's own window on Linux, with pointer and key events from `xdotool`: joining a champion, the item list, putting an item in a hand, the map, and going back with the right button. Not tried on Windows or macOS.
- A key pressed and released within one picture (1/60 second) is no longer missed.

## 2026-12-31 — Traps, a switch puzzle and other faults in the level programs

- Every routine of the level programs `SLEV01.BIN` to `SLEV15.BIN` (550) was run again beside the original code, now also the ones that a level starts by a timer, with varied level variables, party places and creatures. The earlier comparison, recorded below as without a difference, had left those out and had passed over calls in which only the port touched memory that does not exist. Both gaps are closed.
- Traps that throw fire, lightning and the like on levels 5, 7, 10, 11, 14 and 15 started at column 0 instead of their own place, so nobody saw them: the place is written as two words, as at 00200A06 in `SLEV05.BIN`, not as a long and a word. The six lightning places of level 14 also start over after the last one again.
- The four switches of level 5 (00200E64) were read at the wrong address, so their teleporters never changed. The moving block of level 15 (00201AD0) was set up at a wrong address. The first event of level 10 (00200054) ended with the wrong request. The swinging traps of level 4 (00200B80) keep to 16 bits.
- Main program, 597 routines checked the same way: the light after a read message returns step by step (06032D86), and stopping the moving textures of a creature that dies or turns to stone handles its three tracks, not nine (0602DEAA). The port used other fields of the creature as tracks there.
- Differences that remain and why: the collision cases in [TODO-nexus.md](TODO-nexus.md); more than 20 creatures, where the original writes past its table and the port refuses; routines that wait for the display or load files; and return values that no caller reads.
- Random buttons in the original with every call compared have now been run on levels 11 to 15 as well.
- The automatic player went from the first champion's mirror to the ending film again in one unbroken run on the Japanese disc, with these corrections and those of 2027-01-01 above: 4,033,673 frames without a failed internal check, with the same help as in the run below. It sometimes loses its way on levels 7 and 12; a run that rested for 37 frames on entering level 12 got through.
- The English edition was played the same way with the same corrections: the same frame count, the same ending, no failed internal check.
- Fights with normal rules on levels 2 to 15 with four champions and no help in the fights, 1,244,872 frames: no failed internal check. Earlier on level 2, with one and with four champions: monsters are killed, health grows and returns, and when the whole party has died the game over film and the title follow.

## 2026-12-31 — Levels 1 to 15 played from entrance to exit

- An automatic player, kept outside the repository, plays the port on the Japanese disc with button presses and pointer clicks through `nexus_v1_play_session`. It explores, picks up keys, opens locks, presses switches and levers, puts items on plates and leaves by the exits. It reached the exit of every level.
- One unbroken run went from the first champion's mirror on level 1 through levels 2 to 15, with the middle film, to the ending film: 3,632,031 frames, about 17 hours of game time at 60 frames a second, without a failed internal check. Before it, New Game was started from the title and the party was placed at that mirror. The walk from the starting place (29,47) to the mirror (20,14) and joining the champion were done in a separate run with button presses only, and end in the same place.
- Help it gets: the party cannot die, creatures have one point of health and are killed by a direct call when they stand in the way, items are dropped or exchanged, a few items thrown and a few spells cast by direct calls to the port's own routines, and doors that must be broken are broken by a direct call. On level 8 two creatures must stand in two cells to open a door; the test places them there. So this shows that the levels, puzzles, doors, stairs and films work to the end. It does not show that the fights are fair or that a person has finished the game.
- Spells through the game's own ring of letters, with real button presses: the light spell raises the light of the party, and the opening spell opened the door at (24,41) on level 5.
- A door that can be broken, (48,51) on level 2, gave way to a club with the attack button. The party must stand close to it, as in the original routine 0601E60C. Bare hands did not break it.
- The level 5 door trap, level 6 riddle, level 12 pedestal and the way back from level 13 to level 11 needed no change in the port. The faults found on the way were fixed earlier the same day: things that could no longer be clicked, the gates of level 1 and doors that could not be broken.

## 2026-12-31 — New Game and the first level are playable

- The original program `DM.BIN` is ported to C in `src/nexus/nexus_v1_play_*.c`. Each routine names its original address. Firestaff runs it without an emulator, a BIOS or an SH-2 interpreter, and reads the disc (CUE, BIN, ISO or ZIP) or a folder into memory only.
- Emulator comparison: the same button script was run in the port and in the original program (Yabause, development only). Title, New Game, walking, turning, a champion mirror, joining, pause, inventory, spell menu and one attack gave the same pictures apart from dither edges, a blinking cursor and random food values.
- Routine comparison: every routine of the level programs `SLEV00.BIN` to `SLEV15.BIN` was run against the original code on the same memory with varied input, without a difference.
- Original-media test: `nexus_v1_play_session` with `FIRESTAFF_NEXUS_PLAY_DATA` set to a disc starts New Game, walks and turns. Without the disc it only checks that unusable media is refused.
- In Firestaff itself, title, New Game, walking, quarter turns, the mouse pointer and leaving the game were tried with the Japanese disc on Linux. Windows and macOS have not been tried.
- Older scene viewer: a remapped face material now takes its second word from bytes 10 and 11 of the table entry, as at 0608F262, instead of the flags in bytes 8 and 9. `nexus_v1_scene_face_material` and `nexus_v1_scene_face_candidate` pass again; they still expected a direct material of zero to drop the face, which the original does only for a remapped one (0608F234, 0608F27A).
- No BIOS and no emulator: a system call trace of `firestaff --game nexus` with an empty home folder, from start to the first level, shows that only the CUE sheet and its tracks are read as game data and that no other program is started. Leftover code for starting Mednafen, which no option could reach, is removed.
- Films: `nexus_v1_play_film.c` reads `DMV0.AVI`, `DMV1.AVI` and `DMV2.AVI` from the disc with the code tables of the disc's own player `TM.BIN`. Sampled pictures of all three (82 pictures) are identical to FFmpeg's TrueMotion 1 decoder in 15 bits per pixel, and all sound samples are identical to its DK4 decoder. The port was played from New Game to level 14, given that level's middle film event (0x06064634 code 3), and went on at level 14 with the same party. The ending event of level 15 (code 5) plays the ending and returns to the title. Both events were sent directly, not reached by solving the levels.
- Levels 2 to 15: the view at an arrival place of each was compared with the original. Levels 3 to 15 differ in 0 to 1,445 of 71,680 pixels, level 2 in 3,598, spread along texture edges.
- Random buttons in the original on levels 1 to 10, with every call compared with the port. Differences left: waits on hardware, the collision cases listed in `TODO-nexus.md`, the level change itself, and one moment where memory that the port does not use changed during a drawing call (not explained).
- Game over, sent as the original's own code 4: the picture is pixel for pixel the same as in the original, and the opening film and the title follow.
- Effect animations: 0601C0A8 called itself in the port, so spell and hit animations never ran. Found by an automatic player with random buttons, fixed.
- Sound effects: `nexus_v1_play_sound.c` plays the level's `SNDLEVnn.SAL` and `.MAP` files after Sega's driver `SDDRVS.TSK`. The 39 effects of level 1 were recorded from Yabause's detailed sound chip and from the port. Loudness, pitch, length and the first strike agree where a single note is heard (correlation 0.9 and up for most). The echo program of the disc runs too, but its result differs from Yabause's: the emulator gives one slap 0.34 s later, at a distance that matches none of the delays in the program, so the echo is not confirmed by any reference.
- Music: the CD tracks named by the CUE sheet, from separate files, one file or a ZIP. An English ISO without sound tracks plays effects only. The length of the fade-out (one second) is a guess.
- Limits: no saved games. Only level 1 has been played side by side with the original. See [TODO-nexus.md](TODO-nexus.md).

## 2026-12-17 — Grid projection and materials

- The flat-grid source projector matches the captured geometry and material words for 121 faces. Its projected outputs match projection of the captured inputs under the same matrix. Texture-state ownership remains separate.

## 2026-12-17 — Grid geometry and camera handoff

- The flat-grid generator matches 484 vertices and 121 faces in the title capture. The camera handoff matches three authentic snapshots. The VRAM pool initializer accepts the captured configuration.

## 2026-12-17 — Source graph projection

- The source graph projection route matches captured-bound camera coordinates, screen words, masks and face flags for 59 retail nodes. Built-in grid geometry is separate.

## 2026-12-17 — Title scene graph

- The bounded title graph reproduces 61 captured nodes, including root and trailing built-in mesh references, and their links. The source-generated built-in geometry remains open.

## 2026-12-17 — Source scene placement list

- The bounded source placement list reproduces the order and transforms of all 59 directory-bound title nodes in the captured grid window. The root and built-in tail remain open.

## 2026-12-17 — Source texture uploads

- The native Structure2 upload helper reproduces 82 descriptor/image spans and 81 indexed CLUTs against the authenticated title VRAM capture. Addresses are supplied by the caller; allocation and lifetime remain open.

## 2026-12-17 — Static scene face binding

- Authentic title evidence binds 498 static textured faces across 59 source-owned nodes. The test verifies source selectors and runtime relocation and rejects a changed selector. Live VDP1 allocation and submission remain open.

## 2026-12-17 — Source floor decorations

- The bounded Structure1F decoder uniquely matches 32 captured title nodes to retail records. Real-data checks verify six SH2 opcode anchors and reject duplicate and truncated input. Two captured nodes remain unbound.

## 2026-12-17 — Retail heading and scene evidence

- The SH2 vector producer and retail trig table resolve all four cardinal headings. North and East are calibrated by paired movement captures. South and West follow from the verified vector arithmetic.
- The relocated Structure3 directory binds 59 of 62 captured title nodes. Flat-ground source placement reproduces 25 node positions and angle words.
- Native projection matches all vertices for three uniquely matched LEV01 groups in the frame-1605 trace. This comparison does not establish temporal ownership.
- Japanese warning layout, decision branches and bounded indexed VRAM writes pass real-data checks. Live warning timing and descriptor state remain open.

## 2026-12-17 — Same-frame scene projection analysis

- The Ymir analysis tool joins vertex reads to hash-verified retail mesh
  signatures and compares projected coordinates with SH-2 table stores.
- The authentic frame-1605 capture has 496 vertex reads and no dropped rows.
  The native projection agrees with the reference implementation on the
  evaluated candidates. Reused slots and tables leave temporal ownership
  and draw order unresolved.
- The scene planner can also project a specified owned candidate using a
  caller-supplied matrix. Projection still grants no raster permission.

## 2026-12-16 — Source-owned scene candidate enumeration

- The scene planner exposes the complete ordered list of valid Structure1F
  ownership chains in the party, forward and side cells. A capacity query
  reports the required size without modifying the output.
- The authentic LEV01 test verifies multiple candidates and their source
  identities. This list does not establish visibility or draw order and
  grants no raster submission permission.

## 2026-11-02 — Decode authentic MAPD NBG0 bitmap rows in C

- Added a capture-only C decoder for the authentic frame-891 / VDP2 serial-1280 NBG0 8bpp bitmap profile. It consumes hash-pinned VDP2 VRAM, CRAM, registers, and all 224 Ymir per-row scroll states.
- The real-data CTest compares the decoder's pixels to Ymir's NBG0 candidate layer: all 20,302 active pixels match RGB, priority, and special-color flags; all 51,378 index-zero pixels match transparency. The generated plane SHA-256 is `7a1e9053ab5cf14795828ad646c148cbd288a4b188599e8558b628c11255592a`.
- This proves the capture-only source decoder when external row state is supplied. Runtime derivation of that state, full VDP1/VDP2 composition, and production-renderer admission remain open. Raw captures remain outside Git. See [`docs/nexus_vdp2_nbg1_mapd_4bpp.md`](docs/nexus_vdp2_nbg1_mapd_4bpp.md).

## 2026-11-02 — Verify full-frame NBG0 replay against Ymir

- Captured all 224 output rows in authentic Japanese retail VDP1 frame 7486 / VDP2 serial 8199. The same-frame register snapshot has `BGON=0x0003`; Ymir reports 224/224 row samples, 1,568 complete layer records, no truncation, and zero frame-scoped VDP2 VRAM/CRAM writes or dropped trace rows.
- The independent Ymir analyzer maps authentic 8bpp VRAM and CRAM to NBG0 layer-slot-2 colors and priorities exactly at all 71,680 pixels. It reconstructs the same-pass full RGB frame exactly; there are 21,455 active priority-4 pixels and 50,225 transparent pixels.
- Built and ran `nexus_v1_vdp2_nbg0_live_rows_real` on TRV2 with the real frame-matched capture configured. The CTest executed rather than skipped: Firestaff's capture-only C compositor matched all 71,680 same-pass Ymir RGB pixels. The wrapper also verified all 4,096 authentic NBG1 map entries and the transparent character bytes before accepting NBG0 replay.
- This verifies one captured startup state only. It does not establish interactive menu or gameplay/HUD parity, arbitrary-frame source timing, NBG1 output, Saturn hardware parity, or production-renderer admission.
- Added the capture analyzer, full-height real-data test and report. Hash-pinned raw inputs remain outside Git at `/Volumes/Extern-disk/firestaff-evidence/nexus/nexus-vdp2-full-frame7486-sameframe-20261102`; IPL, profile, backup RAM and save-state files are excluded. See [the frame-7486 composition report](docs/nexus/nexus_vdp2_layer_output_frame7486.md).
## 2026-11-02 — Verify authentic MAPD NBG1 4bpp pixel output

- Added a real-data CTest that runs Firestaff's NBG1 4bpp tile decoder and
  validates Ymir's complete per-pixel fetch trace against the adjacent
  authentic VRAM snapshots.
- For VDP1 frame 891 / VDP2 serial 1280, all 71,680 traced NBG1 pixels have
  valid source provenance and exact 4bpp nibble matches. PND sources switch
  from the preceding VRAM snapshot to the target snapshot between rows 83 and
  84. Firestaff's decoded dot and RGB match Ymir's final RGBX output on all
  44,800 pixels where NBG1 has nonzero priority; 26,880 zero-priority pixels
  are excluded from the NBG1 contribution.
- This verifies one authentic layer contribution only. It does not verify the
  complete VDP1+VDP2 frame composition, all MAPD transition frames, Saturn
  hardware parity, or production renderer admission. Details and replay
  instructions are in
  [`docs/nexus/nexus_title.md`](docs/nexus/nexus_title.md); raw inputs remain
  outside Git.

## 2026-11-01 — Correlate authentic SCU DMA payloads with VDP2 VRAM

- Added a reproducible analyzer for the complete Ymir SCU descriptor and bounded payload traces from an authentic Japanese retail cold boot.
- Four complete 7,168-byte transfers to VDP2 bus address `0x05e5c000` match their captured WRAM source bytes and Ymir's recorded 16-bit bus writes. The last descriptor in the complete trace, transfer 6462, also matches the final VDP2 VRAM snapshot for all 7,168 bytes.
- The same capture has 113 complete NBG0 live-row samples for frame 7486 and zero VDP2 VRAM/CRAM writes in that frame range. Final memory snapshots are at frame 7663 and are not used as frame-7486 pixel references.
- The frame-7663 VDP2 register snapshot maps this interval to the NBG1 Plane A/B page base. SCU descriptors have no frame IDs, so the transfer-frame register binding and actual pixel fetch remain unproven. The SH-2 VDP2-write ring dropped 1,660,912 master rows; exclusive final-writer attribution and CPU-write timing remain unproven. No visible pixel composition or renderer admission is claimed. See [the SCU DMA source-correlation report](docs/nexus/nexus_vdp2_scu_dma_source_correlation.md); raw evidence remains on the external disk.

## 2026-11-01 — Match 16-bpp VDP1 source alignment to Ymir

- The VDP1 command parser now aligns mode-5 CMDSRCA down to a 16-byte
  boundary, matching Ymir's `VDP1PlotTexturedLine` fetch behavior. This keeps
  the captured VRAM span, source-range bounds, DGN material join, and replay
  on the bytes the consumer actually reads.
- The decoder boundary regression passed three runs. With hash-verified
  Japanese retail Nexus data and authentic frame-300 Ymir dumps, the VDP1
  stepper and combined VDP1/VDP2 composition/source-join checks each passed
  three runs; the combined test compared all 71,680 pixels.
- Frame 300's 15 mode-5 draws are already 16-byte aligned, so that capture
  verifies no regression but does not exercise align-down. No odd-CMDSRCA
  mode-5 draw was found in the 112 retained Nexus command-trace CSVs scanned.
  The parser fixture is protocol coverage, not game data or a parity claim.
  Details: [`docs/nexus_vdp1_frame300_ymir_composition.md`](docs/nexus_vdp1_frame300_ymir_composition.md).

## 2026-11-01 — Re-verify the authentic frame-8037 VDP composition

- On the current parser head, the frame-8037 VDP2 composition and retail
  source-join tests each passed three consecutive runs on TRV2. The display
  output matched both pinned Ymir passes across all 71,680 RGB pixels; source
  matching reproduced the existing Japanese retail receipt.
- This is a second, title-menu capture state after gameplay frame 300. It
  remains capture-only and does not prove menu input, dungeon/HUD states,
  original-Saturn parity, selected Structure3 face ownership, or production
  renderer admission. Details are in
  [`docs/nexus_vdp1_frame8037_ymir_composition.md`](docs/nexus_vdp1_frame8037_ymir_composition.md).

## 2026-11-01 — Verify frame-300 visible pixel source classes

- The authentic Japanese frame-300 composition joins all 65,991 visible VDP1
  pixels to their last-writing command and verified source receipt. Of these,
  65,500 visible VDP1 pixels map to retail indexed `LEV01.DGN` rows. The 15
  direct-RGB DGN draws join retail data but own no final visible pixels in
  this capture. The remaining 491 CRAM pixels map to Ymir-captured Japanese
  retail polyline command row 79 (60) using same-frame VDP2 CRAM entry `0x83`, and Japanese retail
  `MENU.BPK` entry 144 at sprite row 80 (431).
- The combined real-data regression now asserts this exact source-class
  distribution alongside the full VDP2 RGB match and command/source joins. It
  also checks that each visible VDP1 pixel matches between the replay and
  display framebuffer planes before counting command owners.
- Sprite row 80's 431 visible pixels are joined to Japanese retail
  `MENU.BPK` entry 144: decoded indexed bytes match the captured 16x41 VDP1
  texture, and every used nontransparent PALT word matches same-frame VDP2
  CRAM. A separate complete cold-boot trace captures SCU transfer 3303 writing
  1,312 bytes to VDP1 offset `0x643c0`; its first 656 bytes match the retail
  entry and its full payload matches same-run final VDP1 VRAM. This is a
  cross-run join; it does not bind DMA timing to row 80. It remains capture-only
  evidence, not renderer admission or whole-HUD state ownership. See
  [`docs/nexus_vdp1_row80_scu_dma_source_join.md`](docs/nexus_vdp1_row80_scu_dma_source_join.md).
- The remaining 60 visible pixels are rasterized from command row 79 in the
  authentic Ymir trace of the Japanese retail execution, pinned as an
  untextured 16x16 outline with PMOD `0x00e0` and CMDCOLR `0x7083`, selecting
  same-frame CRAM entry `0x83` (`0xe73f`); Ymir line stepping records 64 writes, including four duplicate
  corner writes, for 60 unique visible pixels. Its
  original UI meaning remains unknown.
- This still does not establish selected Structure3 face ownership or
  production renderer admission. Details are in
  [`docs/nexus_vdp2_gameplay_frame300_composition.md`](docs/nexus_vdp2_gameplay_frame300_composition.md).

## 2026-11-02 — Resolve additional authentic face-row owners

- The frame-1605 SH-2 face-to-command analyzer now uses nearby, independently
  resolved face rows as source anchors when duplicate vertex-index tuples
  occur in the retail corpus. Candidate DGN ordinals must match the observed
  12-byte WRAM-H row stride for at least two anchors within 96 bytes.
- The hash-verified authentic capture resolves six additional distinct face
  pointers (ten command records), increasing source joins to 93 of 120 face
  pointers and 111 of 138 capture records. It verifies 425 same-entry anchor
  pairs with no stride conflicts. Twenty-seven pointers remain unresolved.
- This is a single-frame source-owner join; it does not establish pixel
  ownership, complete VDP1+VDP2 parity, or renderer admission. See
  [`docs/nexus/ymir_face_to_vdp1_command_trace.md`](docs/nexus/ymir_face_to_vdp1_command_trace.md).

## 2026-11-01 — Match an authentic gameplay VDP pass in Firestaff

- Added an optional real-media test case with SHA-256-pinned VDP1 FBS, VDP2
  VRAM/CRAM/registers and Ymir final RGBX input for Japanese retail gameplay
  save-state frame 0.
- On TRV2, the capture-only priority compositor reproduced every one of the
  71,680 RGB pixels in the Ymir 320×224 final software-rendered framebuffer.
  The resulting layer counts are 64,804 VDP1, 3,297 NBG0, 74 NBG1 and 3,505
  NBG2 pixels, with no empty pixels or unsupported color-calculation/shadow
  cases.
- Ymir's NBG1 8bpp trace had 71,680 valid fetches; all dot bytes agreed with
  the same-pass raw VDP2 VRAM snapshot. The existing test also passes without
  external capture variables.
- This is one state on Ymir and capture-only host composition. It does not
  establish all-frame/hardware parity or authorize the live renderer. Details
  and reproduction steps are in
  [`docs/nexus_vdp2_gameplay_pass0_composition.md`](docs/nexus_vdp2_gameplay_pass0_composition.md);
  raw evidence remains on the external disk.

## 2026-10-31 — Replay authentic NBG0 live-row scrolling

- Added a capture-only NBG0 bitmap sampler that consumes verified Ymir
  per-row scroll and coordinate increments, falling back to the captured
  register snapshot on rows without live state.
- The retained authentic Japanese intro capture reproduces all 71,680
  screenshot samples exactly when the live `0x1f79/0x0bcd` scroll state is
  applied to rows 4–116. The prior final-register replay matched 70,454.
- The real-data CTest pins the VDP1/VDP2 dumps, screenshot, and retained
  baseline replay. The replay receipt reports 21,455 NBG0-selected pixels and
  50,225 VDP1-selected pixels; the prior replay matched 70,454 screenshot
  upper-left samples, while the scanline replay matches all 286,720 samples
  across the 2× screenshot blocks exactly.
- This remains capture-only; a screenshot match does not by itself prove a
  source-to-VRAM timing join or authorize production renderer admission.
  Evidence and reproduction are in
  [`docs/nexus_vdp2_nbg0_live_rows.md`](docs/nexus_vdp2_nbg0_live_rows.md).

## 2026-10-30 — Exact Ymir VDP1 replay for one captured frame

- The capture-only integer stepper replays 124 indexed mode-1 distorted
  sprites and 28 flat polygons from the authenticated frame-13162 Ymir trace.
- Its real-data CTest pins the complete 168-row trace, VDP1 VRAM/FBS/registers,
  VDP2 registers, and frame receipt. The 320x224 output matches Ymir FBS buffer
  0 exactly across all 71,680 RGB555 pixels and opacity bits.
- The companion frame-window test verifies that the other eight mode-5 draws
  are transparent, accounting for all 160 draws in the captured window.
- The stepper claims no DGN ownership and retains `renderer_permitted=false`.
  This single captured-state replay is not Saturn hardware parity, arbitrary-
  frame parity, or production renderer admission. See
  [`docs/nexus_vdp1_frame13162_dgn_window.md`](docs/nexus_vdp1_frame13162_dgn_window.md).

## 2026-10-31 — Replay the authentic frame-59 title prompt

- The capture-only NBG0-over-VDP1 compositor accepts the hash-pinned Ymir
  frame-59 zero-scroll, zero-palette-bank register profile. It writes 18,513
  NBG0 pixels and 53,167 captured VDP1 pixels and matches all 71,680 RGB
  pixels in the retained native-size Ymir reference.
- The real-data CTest also compares the replay with the authentic 640×448
  screenshot: all 286,720 doubled samples are within eight RGB levels, with
  maximum channel error eight. The test pins the raw capture, complete VDP1
  command bundle/trace, register receipt, reference and screenshot hashes.
- The two VDP1 framebuffer buffers are byte-identical. The raw VDP2 register
  word at offset `0xf8` is `0x0004`; an older evidence note's `0x01f4` value
  does not match the hash-pinned register dump. The compositor stays
  capture-only and does not claim full bitmap source ownership or production
  renderer admission.
- Evidence and reproduction steps are in
  [`docs/nexus_vdp2_title_frame59_composition.md`](docs/nexus_vdp2_title_frame59_composition.md).

## 2026-10-30 — Admit authentic CUE-only Nexus media

- M12 now binds a Saturn CUE/BIN source to its own ISO data track and admits
  its region only when canonical `DM.BIN`, regional `RLOWFIX.BIN`, and at
  least two localized title/menu/font hashes agree. Every CUE-declared media
  file must be present.
- Existing extracted or recognized full-image owners keep precedence. A
  directly selected unverified CUE is terminal and cannot fall through to a
  sibling Nexus disc.
- The authentic-media `nexus_v1_native_menu_mouse_title` regression passed
  on TRV2 for direct CLI and pointer-menu routes from an isolated Japanese
  CUE/BIN set and for rejection of an authentic non-Nexus CUE beside a valid
  Nexus sibling.
- The engine reaches the established title compositor gate. Nexus still
  does not have a verified playable viewport/HUD path.

## 2026-10-29 — Verify regional ownership for extracted Saturn resources

- M12 now distinguishes extracted Japanese, English, and French Nexus data by
  authentic `RLOWFIX.BIN` plus at least two matching localized
  `TITLE.BIN`/`MENU.BPK`/`FONT256.S2D` fingerprints. The byte-identical
  `DM.BIN` no longer proves a Japanese edition by itself.
- A supplemental Saturn CUE/ISO is admitted to an extracted runtime only when
  its canonical shared `DM.BIN`, `RLOWFIX.BIN`, and at least two present
  localized resources agree with the extracted region. The authentic Japanese
  CUE in the staged English test remained unattached.
- On TRV2, the real JP and staged real EN menu tests passed through the
  capture-gated title route. Direct `DM.BIN` launches retained the matching
  extracted region and supplemental CUE; the canonical EN ISO menu route
  retained its full-image edition. No game-media bytes were modified.
- This does not open the native title/menu compositor gate. A standalone CUE
  with its referenced tracks is now recognized, but the game still does not
  have a verified playable viewport/HUD path.

## 2026-10-29 — Identify the authentic BKR health pair

- The BKR source halfwords at champion offsets `+0x38/+0x3a` map to runtime
  `+0/+4`. `FUN_0603b014` initializes those same runtime cells from the PLRD
  health value. The pair is therefore current/maximum health, not an unnamed
  recovery pair. Health updates after Continue have not yet been bound.
- The BKR receipt and authentic-media regression now expose and check the
  values as `champion_health_current` and `champion_max_health` across all four
  hash-pinned retail saves. The engine still does not apply a complete Saturn
  Continue payload.

## 2026-10-29 — Identify the authentic BKR mana pair

- `FUN_0602eb4c` maps BKR halfwords at `+0x40/+0x42` to runtime `+0x10/+0x14`.
  The New Game initializer fills those cells from the PLRD mana value at
  `+0x0a`; `FUN_060361a8` increments the first toward the second. This binds
  the pair as current and maximum mana.
- The BKR receipt and authentic-media regression now expose the fields as
  `champion_mana_current` and `champion_max_mana`. The four authentic saves
  contain `18/20`; the retained retail update capture shows `19/20`.
- The complete payload mapping and Firestaff Continue application remain
  incomplete.

## Superseded — Initial conservative label for the health pair

- `FUN_0602eb4c` projects signed BKR halfwords at champion offsets `+0x38/+0x3a`
  to runtime longwords `+0/+4`. `FUN_060361a8` caps increases at the gap
  between the two values. These were initially described as recovery fields
  because the domain had not yet been identified. Follow-up evidence in the
  section above maps them to current and maximum health; the receipt and real
  media check now use health names. Full BKR application to the engine and
  playable Continue remain open.

## Superseded — Initial conservative label for the mana pair

- `FUN_0602eb4c` projects signed source halfwords at champion-record offsets
  `+0x40/+0x42` to runtime longwords `+0x10/+0x14`. `FUN_060361a8` adjusts
  the first value within the second value's ceiling. The retained Ymir trace
  shows retail changing `18/20` to `19/20`.
- This pair was initially left as a generic bounded value and limit while its
  game meaning was unknown. Follow-up evidence above identifies it as current
  and maximum mana; the receipt and real-media check now use those names.
- This does not complete the champion schema or apply a Saturn save to the
  Firestaff engine.

## 2026-10-29 — Bind the authentic BKR stamina pair

- `FUN_0602eb4c` projects signed save halfwords at champion-record offsets
  `+0x3c/+0x3e` to runtime longwords `+0x08/+0x0c`. The retail updater
  `FUN_060360fc` subtracts from `+0x08`, handles values below one as damage,
  and clamps against `+0x0c`, identifying current and maximum stamina.
- The bounded BKR probe returns this pair for each champion. The regression
  checks all four hash-pinned authentic saves: `66/67` for each champion in
  the two-, three-, and ordinary four-champion samples, and `67/67` in the
  leader-index-3 sample. No synthetic game data was added.
- All remaining champion fields stay opaque, and applying Saturn Continue
  state to Firestaff's engine remains open.

## 2026-10-29 — Bind the authentic BKR party leader index

- pcrecomp/Ghidra decompilation of `FUN_0602eb4c` shows payload byte `+0x61`
  sign-extended into runtime context `+0x0c`. All four authentic BKR payloads
  match same-run Ymir WorkRAM at `0x0608009c`, including the leader-index-3
  save (`0, 0, 0, 3` across the two-, three-, and four-champion samples).
- The bounded BKR probe now returns this index and rejects negative or
  out-of-roster values. The real-data test uses all four hash-pinned saves and
  derives malformed cases from authentic payload bytes; it introduces no
  synthetic save fixture.
- This identifies one context field only. Complete payload mapping, engine
  state application, and playable Continue remain open.

## 2026-10-29 — Join authentic BKR name prefix to Japanese PLRD roster

- Extracted the Japanese `RLOWFIX.BIN` from the authentic Track 1 image in
  memory and verified its 72,332-byte SHA-256 against the pinned retail
  identity. Compared its PLRD/TABL entries against all four hash-verified BKR
  payloads without adding original media to Git.
- Every champion record in these saves starts with `a3 88 96 80 80 00`.
  The first three bytes uniquely match PLRD roster row 2 and TABL codes
  `0x88`, `0x65`, `0x6d`; the loader copies six bytes to runtime `+0x2c`.
- Documented the unresolved two-byte suffix, the missing runtime text
  consumer, and the need for an authentic save with a different roster member.
  This is a partial source join, not a BKR import or text-rendering feature.

## 2026-10-29 — Expand authentic BKR roster projection checks

- Extended the pcrecomp/Ghidra-directed analyzer to verify 83 loader
  operations per champion across authentic two-, three-, and four-champion
  captures. The checks cover byte spans, byte-to-halfword conversions,
  sentinel handling, repeated tables, and signed/unsigned halfword fields.
- Added validation of the retained leader-3 write trace for post-load changes
  to runtime offsets `+0x18` and `+0x1a`. The expanded capture now includes all
  four runtime records and explains all 16 final-value differences across
  offsets `+0x08`, `+0x10`, `+0x18`, and `+0x1a`.
- Kept save-field semantics unassigned and champion records opaque in
  Firestaff. This evidence advances the mechanical roster projection only; it
  does not implement Saturn BKR loading or playable Continue.
- Re-ran the analyzer against all four authentic captured payloads and the
  complete leader-3 trace. The two-, three-, four-, and leader-3 runs report
  166, 249, 332, and 332 checks, respectively. The full leader-3 update
  capture explains all 16 final-value differences, with none unresolved in
  the four tracked runtime fields.

## 2026-10-28 — Source-bind Japanese Configuration foreground and mouse route

- Enabled the Configuration foreground for the hash-verified Japanese retail
  `TITLE.BIN`. The 14 UI text sprites and active/inactive palettes are read from
  real retail offsets, whose 71 text, palette and marker spans match the
  English retail source byte-for-byte.
- Opened Configuration with Accept and routed pointer row/value/Exit input for
  both admitted retail regions. The M11 integration test covers Japanese
  Configuration mouse selection and exit.
- Added `scripts/verify_nexus_japanese_configuration_page.py`. It compiles the
  production renderer, checks seven menu states against decoded Japanese retail
  bytes, and matches all 12,518 visible text pixels against an authentic Ymir
  screenshot. Scene background, Japanese interaction-state captures, and exact
  marker-animation pixels remain unverified. No synthetic game assets were
  added.

## 2026-10-28 — Correct English Configuration scene match accounting

- Re-ran both source joiners against the authentic English Ymir frame-119
  capture and hash-verified local Nexus media. The source scan examined 148
  draws: 121 informative spans match DGN Structure2; 16 other informative
  spans match other admitted retail resources but not DGN Structure2, and 11
  spans are zero-filled. The DGN command join confirms 113 indexed image/CLUT
  matches and 8 direct-color matches; 105 have candidate Structure3 owners.
- Added explicit DGN-only counts and VDP1/DGN encoding checks so source-span
  matches cannot cross indexed and direct-color formats. The report remains
  candidate evidence only; active face, camera, placement and composition are
  unbound.
- Reproduction details and limitations: [English Configuration DGN join](parity-evidence/verification/nexus_english_configuration_scene_dgn_join_20261028/README.md).

## 2026-10-28 — Join Japanese Configuration scene commands to retail DGN

- Added a Ymir trace-prefix reader for complete capture files whose current
  frame has not reached VDP1 END. It validates the capture receipt, command
  indices and addresses, current-command cursor, zero dropped rows, and VRAM
  size without claiming that the observed display list is complete.
- Applied it to the authentic Japanese Configuration-page capture at frame
  599. Of 132 textured draws, 11 are all-zero indexed textures with
  transparency enabled and no visible texels. All remaining 121 informative
  draws join to authentic DGN Structure2 bytes and matching indexed CLUT or
  direct-colour data; 105 have at least one candidate Structure3 face owner.
  Sixteen matched draws have no candidate face-owner row.
- The joins still leave shared material ownership, active level instance,
  selected faces, camera transform, culling, display origin, and VDP2
  composition unresolved. Renderer admission remains blocked. The full report
  and capture are retained on the external evidence volume; no retail data was
  added to Git.
- The 16 matched draws without face-owner rows are early distorted-sprite
  quads using five 48x48 materials from `LEV00.DGN`. Their vertices form a
  receding tiled plane at the bottom of the scene, consistent with a floor or
  menu backdrop; the active level and map selector remain unproven. Ymir source
  confirms the 11 all-zero indexed draws are transparent with the captured
  PMOD. No rendering permission follows from these candidate roles.
- Receipt: [Japanese Configuration DGN trace prefix](parity-evidence/verification/nexus_japanese_configuration_dgn_trace_prefix_20261028/README.md).

## 2026-10-28 — Bind a partial Japanese title source span to NBG0 writes

- Added a bounded verifier for the complete authentic Ymir VDP2 write trace.
  It authenticates the Japanese CUE and `TITLE.BIN`, checks the matching
  frame-8,060 snapshot receipts, proves a frame-6,869 clear and replays the
  frame-7,729 byte writes to reconstruct a 921-byte `TITL` record 2 span at
  NBG0 offset `0xd404`.
- The span at `TITLE.BIN+0xb8a2` contains 295 nonzero bytes. Full bitmap decode
  forming the native one-row title divider at `x=13..307, y=106`. Full bitmap
  decode and display consumer work remain open; no presentation admission or
  synthetic data was added.
- Verification used the retained external capture bundle and local authentic
  Japanese CUE. Raw media and emulator dumps remain outside Git.

## 2026-10-28 — Render verified regional title-menu foreground sprites

- Added bounded title-menu rendering for English New Game/Continue and
  Japanese New Game/Continue/Configuration selections. Each layout is selected
  only for a matching
  full-size regional `TITLE.BIN` fingerprint; sprite spans, placements and
  palette offsets come from authentic Ymir captures and retail data.
- The Japanese Continue markers use the palette at `0x1b16`; Japanese New Game
  markers use `0x15d6`. Text palette bytes match seven identical retail copies.
  The renderer uses the captured 31/32 color calculation over the black
  back-screen. It does not draw the unbound background or full Configuration
  page.
- The source verifier matches all visible sprite texels against the retained
  authentic screenshots: English New Game 1,451/1,451, English Continue
  1,451/1,451, Japanese New Game 1,495/1,495, Japanese Continue 1,441/1,441,
  and Japanese Configuration 1,453/1,453.
  Screenshot-to-command-frame identity remains unproven.
- The four English/Japanese New Game and Continue checks and the separate
  Japanese Configuration capture verifier pass against the authentic CUE and
  retained Ymir screenshots. No game media or emulator dumps were added to Git.

## 2026-10-27 — Keep MAPD decoding separate from Saturn capture admission

- Corrected `nexus_title_load`: successfully decoding the five real
  `TITLE.BIN` MAPD planes into the bounded asset renderer no longer sets
  `startup_title_vdp_capture_verified`. That field remains fail-closed until
  a capture-backed Saturn display-consumer receipt admits VDP1/VDP2 ownership
  and composition.
- Rebuilt `firestaff` and ran
  `tests/test_nexus_v1_native_menu_mouse_title.sh` against the installed
  authentic Japanese Saturn media. Keyboard/mouse launcher selection reached
  the title route and correctly stopped with
  `title-vdp-owner-compositor-capture-required`; it did not claim a Nexus menu
  or playable runtime.
- The broader
  `tests/test_firestaff_cli_startup_diagnostics_real_media.sh` matrix also
  passed its installed-data checks: direct CLI media selection for all five
  games and Nexus's blocked-start assertion. Its DM2 Macintosh diagnostic was
  skipped because that authentic archive is not installed.

## 2026-10-27 — Document English-version Ymir menu reference

- Recorded the authenticated English-version no-save Ymir cold boot to the
  native three-choice menu alongside the Japanese retail checkpoints.
- A replay of the captured same-frame state reproduces the English screenshot
  pixel-for-pixel. The source join has 126 informative matches among 137
  textured draws; 11 zero-filled spans are excluded. This remains partial
  provenance and does not identify the visible menu asset/CLUT owner.
- Updated the README, status matrices, startup gap analysis, Nexus reference
  pages and wiki summaries. They distinguish the English-version disc image
  from the Japanese retail release and state that Nexus is not yet playable
  through Firestaff. Capture hashes and reproduction details remain in
  `docs/nexus/nexus_startup.md`; the raw capture stays outside Git.

## 2026-10-25 — Desktop input build and authentic menu-route verification

A clean Linux Release build of `firestaff` completed with the unified desktop
movement-pad routing and reverse leader selection. The focused desktop-input
and leader-switch regressions passed. The authentic Japanese Saturn pointer-only
menu regression also passed against that binary: it reached the title capture
gate and rejected a playable-runtime claim. Run this regression with Bash,
including from CTest, because its output checks use here-strings.

The same binary passed the authentic Theron JP raw-BIN startup regression,
including keyboard and mouse pose/tick checks. These results do not establish
Nexus menu/gameplay parity or full Theron parity.

## 2026-10-25 — Parse authentic Saturn Backup RAM containers in C

- Added a bounded, read-only Saturn BKR parser for 64-byte and 512-byte block
  geometries. It validates directory references and continuation blocks,
  rejects overlap/cycles, and copies game payload bytes without interpreting
  their contents.
- Added a real-data regression pinned to the SHA-256 of all four 32 KiB Nexus
  BKR images reported as retail-written. On TRV2, the C parser returned the expected
  `DMNEXUS__01` entry and 20,480-byte payload for each image; all payload
  SHA-256 values matched the existing Python parser byte-for-byte.
- The retail card images use 64-byte blocks, 512 blocks per image and 354
  allocated blocks per entry. This does not establish payload field meaning,
  BUP selection UI, or loading into the game engine. Continue remains
  incomplete. The retail provenance of the BUP used in the Ymir run was not
  independently established because its original transfer chain was not
  retained.

## 2026-10-29 — Bound the authentic Nexus Continue payload roster

- Added a C probe for the decompilation-bound `DMNEXUS__01` source-relative
  pointers, roster count, `0x11c` source table, `0xe0` stride, and
  count-dependent payload span. Champion record contents remain opaque.
- Extended the real-data regression across all four SHA-256-pinned retail BKR
  images and verified that mutations to the source pointer or roster count are
  rejected. The CTest uses the private authentic corpus and is labeled
  `real_data;no_synthetic`.
- The probe does not map these records into Firestaff's champion structure or
  implement Continue; the engine handoff remains open.

## 2026-10-29 — Probe one explicitly selected Saturn card file

- Added a path-based, read-only BKR file probe with a 4 MiB input bound. It
  requires exactly one `DMNEXUS__01` entry and the existing verified payload
  receipt, then returns only card and roster metadata; payload bytes are freed
  and no gameplay state is applied.
- Exercised the path probe against all four authentic, hash-pinned retail card
  images. It does not scan the game-data directory or decide which card the
  player selected.
- The launcher and Load-panel flow still need explicit card-selection state,
  full save mapping, and a verified engine handoff before Continue is playable.

## 2026-10-24 — Verified title and media diagnostics

## Available local retail media

2026-10-23 direct-start diagnostic recheck: the installed English Saturn CUE
and original media root selected the authenticated `nexus-saturn-en-fan-v2`
image, loaded `TITLE.CG`, `STABG.BIN`, `LOGOBG.DG2` and all 20 `FACE.BIN`
records, then completed the title animation. The startup receipt remains
`status=blocked`, `levelLoaded=0`, `menu=0`, with
`menu-bpk-prs3-capture-required`. The old `runtime-entered` phase label was
therefore false for this title-only state; the pending source change reports
`title-entered`, and the updated original-media CLI checks require the blocked
receipt and reject a runtime claim. This diagnostic correction does not make the
Nexus menu or playable level available. The 2026-10-25 Linux build and authentic
Japanese pointer-route regression above now verify the title-only boundary;
the earlier English diagnostic remains separate platform/media evidence.

The current `nexus_v1_bpk_archive_runtime_upload_plan` already decodes PRS3
payloads for bounded evidence, but explicitly emits no drawable pixels and
keeps each row blocked. A successful PRS3 decode alone does not establish
Saturn PALT/CRAM ownership, VDP1 upload framing or destination semantics. The
startup gate separately requires the menu text consumer and its VDP2 placement.
Next evidence must bind the post-title menu's input transition and these
source-owned consumers from the same authentic Saturn session; do not bypass
the gate by drawing decoded surfaces or substitute generated menu material.

The staged JP retail set supplies the CUE, nine BIN tracks, CDDA WAV tracks,
and the original ZIP package.  The disc itself does **not** contain a Saturn
VDP1/VDP2 VRAM dump, CRAM dump, register snapshot, or frame/timing capture.
Firestaff reads the CUE/ISO members directly in memory; it must not manufacture
either a capture or a presentation claim from those disc files.

The native title renderer consumes the retail `TITLE.BIN`/`TITLE.CG` MAPD
planes, selector sequence and BGR555 palettes directly from the selected CUE/
BIN media. `test_nexus_v1_title_mapd_real`, `test_m11_nexus_startup_gate` and
`test_m11_nexus_startup_runtime_handoff` cover this bounded path. The renderer
does not authorise the separate menu, face, HUD or dungeon compositors.

The French `TITLE.BIN` now has a separate exact SHA-256 corpus profile and a
real-CUE regression for its 60 RES* directory entries. The receipt preserves
observed IDs, offsets, record heads and chain bounds only; regional menu
rendering remains blocked.

Four authentic 32 KiB Saturn Backup RAM images with a `DMNEXUS__01` entry
are available in the private real-data corpus. The savegame editor now reads
their block chains and exposes each exact 20,480-byte payload as read-only
hex and can compare same-name entries from another image using payload-relative
byte offsets; it does not assign payload fields or allow rewriting. The BKR
self-test accepts only these four filename/SHA-256-pinned captures, while
`nexus_v1_saturn_bkr_real_data` validates their container structure and skips
when the private sample corpus is absent. Native Saturn save/load compatibility
remains blocked until the payload schema and retail consumer are source-bound.
Across the authentic two-, three-, and four-champion samples, the big-endian
value at payload offset `0x0a` is `0x0274 + champion_count * 0x00e0`, and the
payload tail from that value is zero in all four images. This narrows the
observed count-correlated boundary but does not establish record or field
semantics; trace the retail BUP save/load consumer before decoding or writing it.

An end-to-end check against the installed English Saturn CUE on 2026-09-27
confirms that `--game nexus --platform saturn` opens the original disc and
reaches `phase=nexus-title` with `titleReady=1` after 140 frames. Sending Enter
after 500 title frames still leaves the process at `nexus-title`, with no menu
or level loaded; the startup receipt reports `blocker=faces`. The separate
retail `FACE.BIN` decoder passes for all 20 authenticated portraits, so this
is not missing user media or failed portrait decoding. The remaining join is
PLRD roster row to FACE.BIN ordinal: `nexus_v1_champions.c` deliberately leaves
each `portrait_index` unknown (`-1`) because no Saturn consumer trace proves
the ordinal mapping. CLI launch to the title is therefore verified, but the
interactive Nexus start-menu handoff remains blocked until that real-media
mapping and the corresponding menu consumer are captured.

A same-revision, media-immutable title-session receipt now joins retail CD
FIFO records for LBA 6063--6089 to SH-2 RAM source writes for the same range,
cached SH-2 reads, and frame-stamped VDP2 writes/registers for frames
13294--13455. This closes title CD-to-RAM-to-VDP2 provenance only; it is not
menu, HUD, dungeon, audio or input evidence and does not widen the native
presentation boundary.


## 2026-09-29 — Keep unproven floor decorations out of the altar registry

- Removed the production conversion of every Structure1Fb floor-decoration
  record into a Vi altar. The DGN decoder continues to retain the authentic raw
  decoration records, but neither their model/aspect bytes nor the Saturn event
  consumer proves altar ownership.
- Extended the authentic LEV01–LEV15 production-load regression to require an
  empty altar registry after each level load. This is a fail-closed semantic
  boundary, not proof that the retail levels contain no altars.
- Built the real-data regression on TRV2 and passed it in three consecutive
  serial loops against `/home/trv2/.firestaff/data/nexus`.

## 2026-09-29 — Verify the production floor-item handoff across playable levels

- Extended the real-media boot regression to check every playable retail level
  LEV01–LEV15 after loading it through the production engine. Each Structure1Fa
  item must match the exact floor-registry position, declaration ID, quantity,
  raw attributes, and source-entry index; extra floor items fail the check.
- Extended the production semantic-boundary regression to exercise the real
  mechanics tick with an ISO source identity and a queued forward command. The
  tick must leave party pose, tick count, and queued command unchanged while the
  Saturn action owner remains unbound.
- Configured and built both test targets on TRV2 against
  `/home/trv2/.firestaff/data/nexus`. Both CTests passed in three consecutive
  serial loops; the all-level path used the hash-admitted retail DGN files and
  source-bound ITEM.IBS bank. This verifies source handoff and the fail-closed
  production boundary, not item action semantics or full Nexus playability.

## 2026-09-29 — Keep unproven Structure1B door candidates out of runtime

- The retail DGN parser may retain type-8 Structure1B cells as geometry
  candidates, but no authenticated Structure1E-to-cell join or Saturn state
  consumer is established. The production mechanics loader now resets the
  legacy door registry without populating it from those candidates.
- The hash-bound real-media boot test confirmed LEV01 contains type-8
  candidates, then loaded every playable retail level LEV01–LEV15 twice and
  verified the runtime door registry stayed empty. The separate 16-level
  Structure1E corpus test also passed twice against TRV2's authentic files.
  This preserves the source boundary; it does not claim that retail doors are
  implemented.

## 2026-09-29 — French retail title corpus receipt

- Pinned the authentic French `TITLE.BIN` SHA-256
  `3bd33594cb952ea9be9e398b85bb8c9a112483088eb6c93cb628bba14c57262d`,
  matched to the already recorded French MD5 identity. The streamed French
  CUE member is 112,216 bytes and has the same 60-entry RES* table, class
  counts, IDs, offsets, record-head tags, and contiguous source-tail chain as
  the documented Japanese/English profile. Added a real-media CTest for the
  French CUE and a raw-file fallback SHA gate. This is structural admission
  only; it proves no image semantics or regional presentation.

## 2026-09-29 — Pin the authentic BKR payload boundary observation

- Extended the hash-pinned real-corpus self-test to verify that the value at
  payload offset `0x0a` follows `0x0274 + 0x00e0 * champion_count` for the
  authentic two-, three-, and four-champion images, and that the payload tail
  after that value is zero in all four samples.
- Re-ran the updated self-test on TRV2 against all four authentic 32 KiB BKR
  images. Their pinned identities, `DMNEXUS__01` entries, and 20,480-byte
  payloads passed. This records a count-correlated boundary only; no record
  size, field semantics, or Saturn save import is inferred or enabled.

## 2026-09-28 — Verify English and French retail PLRD rows

- Extended the regional CUE real-media regression to compare all 20 parsed
  PLRD rows against each authenticated member's own bytes: current/max
  statistics, raw class levels and portrait type, six TABL indices and codes,
  ten row-local equipment words, the unbound eleventh slot, and empty
  inventory. It also asserts that unsupported labels/provisions/portrait
  identity remain unset. The check verifies byte preservation, not gameplay
  meanings for regional values.
- The English retail `RLOWFIX.BIN` (MD5
  `14c3a7e6fed2dc9e53a727640d4c9348`) and French retail `RLOWFIX.BIN` (MD5
  `ecbecff383d6ee8330e68e38417be9c8`) both passed all 20 rows from their
  original CUEs. `nexus_v1_title_res` passed with `fail=0`; no synthetic game
  data or emulation was used.

## 2026-09-28 — Round-trip authentic ITEM.IBS floor images

- Extended the ITEM.IBS real-media test to render every decoded floor image
  with an admitted pixel hash and compare the materialized RGBA pixels against
  the source decoder's hash, including all 109 descriptors in the installed
  retail bank. The authentic `ITEM.IBS` SHA-256 on TRV2 is
  `fc32ca5875906e6e0dc69e0b5edfa5d00cb1f4401b7d497397c699be7c4530c1`.
- The targeted ITEM.IBS CTest passed on TRV2 and reported 109/109 source
  floor images round-tripped. This validates source decoding/materialization
  only; it does not infer item semantics or open the Saturn item-use route.

## 2026-09-28 — Bound PLRD equipment reads to authentic rows

- Corrected the RLOWFIX champion parser so equipment reads stay within the
  40-byte tail of each 64-byte PLRD row. The unsupported eleventh slot and
  backpack offsets remain empty instead of inheriting bytes from the next row
  or `CRET` resource.
- Added a regression against the authenticated Japanese RLOWFIX SHA-256 that
  compares all 20 rows' ten retained equipment words against their own source
  bytes and checks the unsupported eleventh slot and inventory remain empty.
  The test passed against the real Japanese RLOWFIX corpus on TRV2. A
  temporary out-of-row mutation made it fail, and after restoring the exact
  test source hash it passed again. The authentic bytes place the final PLRD
  row directly before `CRET`; no BIOS or emulator was needed for this source
  boundary check.

## 2026-09-28 — Japanese retail title corpus gate

- Added a dedicated CTest entry for the authentic Japanese `RLOWFIX.BIN` in
  the retail CUE. It reports CTest skip (return code 77) when the Japanese
  CUE is absent, and fails on identity, engine-open, or RES decode errors;
  English/French media cannot accidentally satisfy this Japanese gate.
- Built and ran `nexus_v1_title_res_real_japan` on TRV2 against the installed
  Japanese retail CUE. The engine opened its 137-file disc and verified
  `RLOWFIX.BIN` MD5 `bb650a4e6f7b6374ba8aa86a61f8f523`; all 14 RES entries
  decoded and the authentic champion roster seeded. CTest passed. No game
  data was copied into the checkout or Git.

## 2026-09-28 — Authentic Saturn card metadata inspection

- Extended the read-only BKR overview to show the raw language and timestamp
  bytes plus every allocated block ID. The authentic-corpus self-test checks
  those displayed values against the original header bytes, validates unique
  in-range block IDs, and keeps the payload read-only and uninterpreted.
- On TRV2, rebuilt the editor script in an isolated temporary directory and
  ran `--self-test-bkr` against authentic two- and three-champion retail-written
  BKR images. Both images are 32 KiB, each contains the 20,480-byte
  `DMNEXUS__01` payload using 354 blocks, and both passed. Their SHA-256 values
  are `3d60856119df55ffa4937d13b5dc7487157c7c6b131a999a2e61683316679634` and
  `d9c86de3b0c668f9961a16529b1d5fd72f3e095823f8f0021cf8db8bfba48e9b`. The
  authentic images remain in TRV2 capture storage; no card or game data was
  copied into Git. This does not decode Saturn save fields or enable import.

## 2026-09-28 — Regional real-media test discovery

- The regional title/RES tests now share the normal media-root lookup and fall
  back to `~/.firestaff/data/nexus` when `FIRESTAFF_NEXUS_DATA_DIR` is unset.
  On TRV2, the title/RES test was rebuilt and run with that variable explicitly
  unset; it opened the authentic Japanese CUE, verified the pinned
  `RLOWFIX.BIN` identity and real PLRD rows, and reported absent English and
  French CUEs as skips. No synthetic media was used.

## 2026-09-28 — Absolute-frame-bounded VDP1 trace generation

- Added inclusive absolute-runtime-frame filters for the external Mednafen
  VDP1 write, writer-code, writer-register and snapshot diagnostics. The raw
  capture's VDP1 markers remain relative to its selected window; the launcher
  passes and records the absolute bounds. A source-copy build on TRV2 compiled
  successfully, and the launcher regression passes with an explicitly bounded
  interval. This is capture tooling only; it proves no Nexus asset owner,
  consumer, or presentation behavior.

## 2026-09-28 — Bounded VDP1 pre-capture writer corridor

- The hash-bound 701-frame JP capture beginning at runtime frame 13197 has a
  VDP1 write trace capped at ten million records before captured frame 0.
  In that distinct pre-capture prefix, the exact starts `0x58b58` and
  `0x58c58` are each written once by master-SH-2 PC `0x0601307c`; later rows
  at the same addresses come from PC `0x06026260`. The trace is bound to raw
  SHA-256 `43b8979b79fb69ebe2bad08ae1090e42b784f0a3b700fbdf2bb99a6af130b80c`
  and trace SHA-256
  `2d169758e5fad0ca1783e68224f56a0a2aa18d92c861a8a0aa17da6bd50ce73f`.
  This is a writer-PC observation only; the prefix cannot be joined to the
  701 captured frames, and it does not prove an asset or display consumer.
- The same-session code receipt at PC `0x0601307c` is manifest-hash-bound, but
  its 96-byte instruction window has no exact match in either byte order in
  the 156 authentic files under `.firestaff/data/nexus`. The supplied
  `DM.BIN` is SHA-256
  `3bbca125e0bfb486897e4926541e7c31adbff010d01a9b0c736637f432aad124`;
  the code window also does not match that file at the documented
  `0x06010040` static code mapping. A later raw WorkRAMH snapshot confirms
  DM.BIN image bytes at `0x06010000`, so neither value is a universal runtime
  mapping for every capture. Do not infer a `DM.BIN` routine or source owner
  from the runtime PC alone. Traces and all game data remain on TRV2.

## 2026-09-28 — Fresh JP VDP1 window did not reproduce the retained sources

- Captured a no-input, hash-bound JP retail window on TRV2 with
  `skip_frames=13197` and 701 frames. The raw SHA-256 is
  `43b8979b79fb69ebe2bad08ae1090e42b784f0a3b700fbdf2bb99a6af130b80c`; the
  VDP1 write-trace SHA-256 is
  `2d169758e5fad0ca1783e68224f56a0a2aa18d92c861a8a0aa17da6bd50ce73f`.
  Scanning every captured frame found neither recurring source offset
  `0x58b58` nor `0x58c58`; frame 700 instead has one 1,008-byte mode-0 source
  at `0x415a0`. The ten-million-record VDP1 trace budget was reached before
  frame 0, so its writes are a pre-capture prefix and cannot be joined to
  this frame window. This fresh cold-start capture does not reproduce or
  replace the earlier retained window and does not identify a retail owner.
  Keep the existing source-ownership and presentation blockers open. The raw
  capture, traces, BIOS, disc and private game data remain on TRV2.

## 2026-09-28 — Regional MENU.BPK source-scan identity

- Corrected the VDP1 retail source-join scanner to accept the independently
  verified Japanese, English and French `MENU.BPK` SHA-256 identities. This
  prevents the Japanese retail member from being rejected merely because the
  scanner previously preferred the English alternate hash. Added a regression
  test and a dedicated CI check; unknown filenames still grant no identity.
  This improves source investigation only and does not identify either
  recurring VDP1 span, authorize a menu compositor or widen runtime output.
- The analyzer now authenticates and prepares retail members once per run,
  rather than rereading and word-swapping the full corpus for every draw. On
  TRV2, the 701-frame authentic Japanese capture completed its frame-700 join
  against 137 hash-verified retail members with zero rejected files. The
  recurring `0x58c58` and `0x58b58` source spans still have no exact or
  word-swapped retail join; other DGN surfaces did join. Menu ownership and
  semantic admission therefore remain blocked. The capture and game data stay
  on TRV2.
- The source-join summary now reports per-draw coverage instead of labeling
  the whole frame `verified` after any single hit. Re-running the authentic
  frame-700 Japanese capture reports `source_joined_draws=225/227` and
  `source_join=partial`; the two recurring spans remain the unmatched draws.

## 2026-09-28 — VDP1 write-trace pre-capture prefix

- Both VDP1 write-trace analyzers now accept valid V2 records emitted before
  the first frame marker and keep them separate from frame-bounded writes. The
  source join reports pre-capture coverage independently; the summary tool
  selects it only with `--pre-capture`. Parser tests cover the observed prefix
  format and retain V1 behavior. On the hash-bound TRV2 Start/input and control
  captures at frame 10500, both had 20,000 pre-capture rows, no writes in the
  selected frame, and the same mode-5 source span at `0x63e00..0x6c000`; the
  prefix did not cover that span. This is transport evidence only and neither
  identifies the menu asset nor admits presentation. The authentic raw dumps
  and traces remain on TRV2.

## 2026-09-28 — Retail MAPD CD-to-RAM capture integration

- Captured a fresh, hash-bound 162-frame JP retail receipt on TRV2. The real
  verifier accepts all 27,441 CD FIFO words against Track 1 and 13,312
  contiguous loader writes from LBAs 6063--6088 to WorkRAMH, locating the
  authenticated MAPD record and palette. Updated the real-media CTest to
  discover both flat legacy traces and current `traces/`-nested receipts;
  the integrated test passes on the captured retail files. This proves only
  CD-to-RAM transport; RAM-to-VDP2 ownership and semantic admission remain
  blocked. No game media or captures were added to Git.

## 2026-09-28 — Paired Start table-reader observation

- A same-scope cold-start control/Start pair on TRV2 captured frames
  10500--10507 with identical JP BIOS, retail CUE, raw VDP bytes and rendered
  frame 10507. The broadened SH-2 trace reached the same table read at
  `0x0602c940` / PC `0x0601462c`; `R4` was `0` in control and `0x10` in the
  one-frame Start-input run. The analyzer now reports this register state
  rather than assuming a button value as a chain requirement. It labels the
  chain observed, not semantically verified; no rendered/menu transition was
  observed and semantic admission remains blocked. Artifacts remain on TRV2.

## 2026-09-28 — SH-2 RAM read receipt V2 analysis support

- The fail-closed controller-buffer receipt analyzer accepts both V1 and the
  current V2 register-owner format, rejects slave-SH-2 register ownership, and
  can select one frame from a bounded multi-frame trace. Parser regression
  cases cover V1 compatibility, V2 selection and owner rejection. The actual
  TRV2 Start-only V2 receipts parse at frame 10507; their bounded address
  filter omits downstream linked-buffer/table reads, so full consumer-chain
  verification and all menu/action semantics remain blocked.

## 2026-09-03 — Native CUE-media regression audit

- Re-ran the native production boundaries for combat, magic, light, rest,
  experience and world actions, plus CUE data-track and CDDA binding. The
  retail CUE route and native title mouse route passed without BIOS or
  emulator runtime dependencies. ISO-only probes remained skip-safe because
  the staged retail set is CUE/BIN/WAV media, not a standalone ISO.

Reviewed 2026-08-26. Completed work only.

- Native CUE-media corpus checks read the supplied Saturn title resources,
  SAL, MAP, SLEV and raw data without a runtime emulator dependency.
- The full `LEV00.DGN`–`LEV15.DGN` Structure3 mesh corpus is read directly
  from the supplied retail Track-1 CUE/BIN into RAM and checked against its
  canonical per-level MD5 before parsing.  This is source verification only:
  it does not authorize an unbound Saturn mesh renderer.
- The native sound owner now binds retail CUE-declared audio Tracks 02–09 to
  their original BIN payloads and rejects host WAV/OGG/MP3/FLAC substitutes.
  This is source selection only; playback remains closed without a verified
  Saturn decoder and dispatcher.
- An authenticated Saturn capture verifies NBG1 hardware state: enabled
  bitmap mode, 256-colour code, BMPNA palette bank 0 and scroll origin
  `(0,0)`. It does not identify the bitmap/CLUT source or authorize drawing.
- The same authentic frame's full 512×256 indexed NBG1 span and 256-entry
  CRAM decode in native code using the capture's recorded Saturn byte order.
  This is capture-only evidence: it does not identify an asset owner or
  authorize production presentation.
- The real Japanese CUE independently proves Track-1 `STABG.BIN` reaches the
  native STMP/DMWeb first-map consumer (320×168 with retained source palette);
  it remains `no_draw` without an exact VDP source join.
- Development-only VDP tracing has deterministic emulation-frame filters and
  retains fail-closed source correlation for unbound rendering writes.
- A same-session Japanese retail receipt verifies one SH-2 RAM-to-VDP1 copy:
  PC `0x060135e8` transfers 2 KiB from `0x06027874..0x06028074` to
  VDP1 `0x10a00..0x11200` with Saturn word byte order. It is a completed
  transport observation, not an asset, palette, command or title-rendering
  admission.
- A post-intro Japanese retail title receipt binds the full `TITLE.CG` payload
  to word-swapped VDP2 VRAM `0x24020` and the MAPD palette to word-swapped
  CRAM `0x400`. The raw MAPD planes, tilemap transform, layer placement and
  timing remain unbound, so this does not authorize title rendering.
- The post-intro input receipt is completed as a negative observation: title
  frames 13000–13039 are bit-identical with and without verified Start/A
  pulses, so that window is not an interactive start-menu transition.
- The Nexus gameplay Tab action cycles the loaded party's leader slot. An
  authentic Ymir `--debug` run on Japanese retail media visibly confirmed L/R
  changes the leader marker and portrait; the guest RAM owner remains unknown.
  See `docs/nexus/nexus_input.md` and
  `parity-evidence/verification/nexus-leader-cycle-debug-20261025/`.
- The hash-pinned Japanese retail `DM.BIN` event-44 route now has checked
  control flow through its context resolver and slot-pair read/clear/write
  helpers. It uses a `0x13c` context stride, a `+0x110` slot-pair array with
  two 16-bit words per slot, and 40-byte item metadata records; slot 7 takes a
  separate path. This does not bind its context index or opaque auxiliary word
  to Firestaff's champion/inventory model. The reproducible checker is
  `scripts/analyze_nexus_mouse_event_crossrefs.py`.

## 2026-10-28 — Japanese retail Configuration title selection

- Firestaff now renders the selected Japanese Configuration title row from
  authentic regional `TITLE.BIN` sprite and palette spans. The mirrored right
  marker follows the captured VDP1 horizontal-flip flag.
- Mouse selection accepts the Japanese Configuration row when the authenticated
  Japanese retail title source is active.
- The real Ymir capture verifier binds five VDP1 commands to retail texture and
  palette bytes and checks all 1,453 visible screenshot texels. The production
  C renderer's output was independently compared against the same authentic
  capture and matched all 1,453 texels.
- English Configuration support, full title background and composition,
  destination execution, Continue/save loading, and gameplay/HUD parity remain
  open. See `docs/nexus/nexus_startup.md` and
  `docs/nexus/nexus_title.md` for the evidence boundary.

## 2026-10-28 — English retail Configuration title selection

- A Ymir `--debug` menu-state replay on authentic English retail media selected
  Configuration with one scheduled Control Pad 1 Up pulse.
- Firestaff renders the five English Configuration-selected foreground
  sprites from hash-verified `TITLE.BIN` texture and palette bytes, including
  the flipped right marker. Mouse selection is enabled for this authenticated
  English region.
- The capture verifier binds all five VDP1 commands, source spans, CRAM
  palettes, placement, priority, color-calculation ratio and 1,069 screenshot
  text pixels. Marker screenshot RGB depends on the still-unbound NBG0
  background.
- The production C renderer's framebuffer index map matches all 1,459 source
  texels from the captured commands with zero differing pixels.
- Full title background/composition, Configuration page controls, destination
  execution, Continue/save loading, and gameplay/HUD parity remain open. See
  `docs/nexus/nexus_startup.md` and `docs/nexus/nexus_title.md` for the evidence
  boundary.

## 2026-10-28 — English retail Configuration page foreground

- The English-region title runtime now opens and renders the authentic retail Configuration page foreground, including value sprites and the animated focus marker from hash-verified `TITLE.BIN`.
- Ymir 0.4.2-dev `--debug` captures establish defaults (Music ON, Sound STEREO, Game Level NORMAL, Monster Gauge ON), keyboard row/value navigation, and Exit/B return to the title menu. Mouse row/value routing is covered by the runtime tests.
- The production C renderer matches the captured 320x224 indexed foreground and all 256 palette entries for seven real capture states. Reproduce with `scripts/verify_nexus_english_configuration_page.py` and the captured evidence directory documented in `docs/nexus/nexus_startup.md`.
- The 3D/DGN page background, cold-boot setting persistence, audio/difficulty/HUD effects, Japanese Configuration page, and New Game/Continue destination execution remain open. No synthetic game art was introduced.

2026-12-18: Party-cell and continuous-pose scene entry points now accept
source HUD composition. The retail LEV01 integration test verifies both
routes against separate composition and checks failure output preservation.
Live VDP state ownership remains open.

2026-12-18: The source HUD can bind its party count and leader slot from the
validated native champion pool. Tests cover leader changes, duplicate slots
and invalid champion indices.

2026-12-18: Nexus HUD marker submission now occurs at its supplied VDP1
command ordinal, so subsequent scene draws operate on its pixels. The retail
scene test covers beginning, middle and end queue insertion, failure output
preservation, and source marker composition. Live command ordering remains
caller-owned.

2026-12-18: Gameplay and HUD composition accept verified NBG0 scanline
accumulators. The hash-pinned Ymir gameplay frame-0 replay matches all
71,680 RGB pixels. A diagnostic mid-frame scroll change and invalid row
coverage are tested separately. Live state ownership and other layers'
scanline changes remain open.

2026-12-19: Configuration option clicks now use the same two-dimensional
sprite bounds as the retail renderer. Tests cover each option's horizontal
and vertical edges. Row selection outside the option sprites remains available.

2026-12-19: Muting Nexus music now stops an active or paused host CD
transport. Resume respects mute and preserves the paused state on callback
failure. The runtime receipt test covers these transitions. Retail CDDA
playback and stereo routing remain unverified.

2026-12-19: Gameplay sessions can update VDP2 captures and owned scanline
registers together. The real-data scene regression checks equivalent static
output, rejected inconsistent lines and explicit return to static state.

2026-12-19: The authentic LEV01/DM.BIN movement regression now compares
forward, backward and both strafe commands at a fractional live heading
against the source movement owner. The comparison preserves the special-square
event boundary. The explicit retail-media test also passes across LEV01–LEV15.

2026-12-19: The Nexus host CD transport now clears its playing flag when
paused. The runtime receipt test covers repeated pause, failed and successful
resume, and mute after resume. This does not establish retail CDDA playback.

2026-12-19: Continuous movement exposes its last result and reports newly
blocked special-square destinations in debug mode. The authentic LEV01
regression checks the guard with a test-only square projection. Retail
special-square event dispatch remains open.

2026-12-19: The source-bound gameplay HUD inserts verified full stat-bar
indices before NBG0 priority and color calculation. Real-data tests check
palette binding, the captured bar interiors and gaps, and preservation of
winning VDP1 pixels. Partial bars remain capture-gated.

2026-12-19: The boot title renderer now rejects missing or incomplete
source surfaces before clearing the framebuffer. The retail MAPD test checks
unchanged output for rejected titles and successful rendering of real maps.

2026-12-19: The M11 retail title integration test now exercises the pinned
Ymir debug gameplay handoff through keyboard and mouse, checking source-scene
readiness and camera movement after New Game. Live scene production remains
open.

2026-12-19: Removing a captured party slot now clears its verified NBG0
stat group as well as its NBG2 panel. Retail HUD tests cover removal and
reject unknown bitmap pixels. Partial stat rendering remains unverified.

2026-12-19: All six cold-game movement screenshots match Ymir at every
displayed pixel. The viewport depth step now preserves its previous state
when the pitch selector or vertical step is invalid. The dedicated depth-step
test covers rejection and subsequent valid advancement.

2026-12-20: The gameplay renderer now derives the next depth shift from
the preceding scene bounds using the SH-2 shift loop. The fast-right capture
requires shift 11 and previously differed by 327 native pixels. The corrected
renderer matches the displayed frame. Movement tests also check the captured
shift and far bound, and video edges advance depth after blocked movement.

2026-12-20: The source-bound Magic composer helper reproduces the six
captured first-action writes and the four-entry buffer. Mana application
remains caller-owned. The desktop Magic window and spell execution are still
unconnected.

2026-12-31: Clicking in the view keeps working. The original clears the
32-bit count of click areas (06064DC8, cleared at 06013F90) as a long word.
The port cleared only its upper half, so after about 40 areas in total no
item, switch or lock in the view could be clicked. All fixed addresses in the
port were then compared by width with a scan of the original's constant
loads. Three more differed and now follow the original: 06079844, 06079888
(long words) and 06079E4C (a byte). The count was not caught earlier because
the routine comparisons started from a count of zero.

2026-12-31: The gates of level 1 open. The level programs ask for the number
of champions through the service at 060209D0. The original reads the word at
06080090; the port read its first byte, which is always 0, so the gates that
wait for a champion stayed shut and level 2 could not be reached on foot. An
automatic player that walks, turns and clicks through the normal input now
gets from the start of level 1 to level 2 without being moved.

2026-12-31: Doors can be broken down. A blow that may open a door looks ahead
through 06015178, which takes a margin in the fourth argument and the place
for the door number in the fifth (call at 0601E67A). The port had the two
exchanged, so no door was ever found. The door in cell 6,24 of level 4, which
has no switch and which the player must break, now opens. This was tried by
starting the blow's effect in front of the door, not yet by swinging a weapon
through the menus. All other callers pass 0 for both arguments.
