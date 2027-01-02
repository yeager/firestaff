## CSB from New Game to the ending: order of work

Found while walking the whole route with the original media, highest
priority first. The faults that stopped the route are fixed, see
`DONE-csb.md` ("CSB from New Game to the ending").

1. Nobody has played the whole game by hand. On Atari ST 2.1, Amiga 3.1 and FM
   Towns, English and Japanese, a script has played one party from New Game
   through the prison to the victory page. Health, mana and food were refilled
   each time. Play it through in a window, on at least one edition, and compare
   with an original or an emulator.

## Dungeon Master party into the main adventure (deferred)

The original utility disk takes the party of a saved Dungeon Master game into
the main adventure (CEDTINCD.C F7051). The start menu offered this, but the
importer expects a file layout no game writes, so it is hidden. Save work is
deferred (AGENTS.md). Taking a CSB prison party there is not affected.

## CSB rules against the original Atari ST program

Measured in an emulator, see `docs/parity/ORIGINAL_EMULATOR_COMPARISON.md`.
Maps 0 to 8 are identical to the original Atari ST 2.1 program for 160 ticks
from most of the tried places: party, creatures and random numbers. Two known
differences remain, both where the original reads memory it never set, so there
is no rule to copy:

- A group that a projectile hits gets a reaction event whose remaining ticks
  are not initialised (GROUP.C F0209:1979, BUG0_68). Firestaff uses 0, which was
  the original's value in about nine of ten cases measured; now and then it held
  another number, and the group then waits longer.
- The smell test of that same reaction (GROUP.C F0209:2217) compares a distance
  that is not initialised. Firestaff treats it as far away, which matched the
  runs measured.

Rest, weapons, spells, food, clothes and throwing were compared too, see
`DONE-csb.md`. Random play on all levels is compared too, on Atari ST 2.1 only.
The Amiga and FM Towns originals cannot be run here; their rules were read in
the programs and compared between Firestaff's editions.

## CSB groups and things in flight against the Atari ST program

One general loop now follows MOVE.C F0266 for every group move, whatever
flies on the two squares (`csb_v1_runtime_f0266_group_projectile_impacts`),
and F0267 follows teleporters, pits and stairs to the end for groups and
for what they drop. About 1,200 random rounds from the campaign dungeon were
played in the original Atari ST program and in Firestaff with the same
clicks, and the whole dungeon, the events, the champions, the random
numbers, the picture and the sounds were compared after every tick
(DONE-csb.md). They cover thrown things, bombs and spells among groups,
teleporters, pits that open under groups, false walls that close on them,
doors in every state, falls to other levels and the deaths, drops and
floor sensors that follow. No difference is open. The former notes about
single cases of F0225, F0252, F0266 and F0267 are closed by this.

What the rounds do not show:

- Amiga and FM Towns could not be compared with their own programs, only
  with the Atari ST edition and the source.
- Record pools that run out of space are being compared now (F0165).
  More than 60 things in flight or 50 explosions at once were not tried.

## Atari ST screen and input: what is left

The screen, the random numbers, the sounds and the whole dungeon have been
compared after every tick of about 1,300 random rounds with ST 2.1, see
`docs/parity/ORIGINAL_EMULATOR_COMPARISON.md` and `DONE-csb.md`. Left: a real
keyboard, mouse and loudspeaker.

Known and left as it is, champion icons on the Atari ST: a champion who turns
or dies while an icon is held can leave an old icon on the original's screen.
The pointer there puts back what it covered (48 pixels wide, over the left icon
as well), and an icon that is let go is drawn in the direction it was picked up
in, until the next turn or click redraws it. Firestaff shows the real party.
A champion who dies while the party sleeps makes the original draw the row of
names over the spells again without its hatching (F0393); Firestaff keeps the
hatching until the party wakes.

Known and left as it is: the original keeps one shrunken picture for the left
and the right side wall (F0491, G0190). A mirror two squares away is 10 pixels
wide on the left and 11 on the right (G0205, set 5), so the side seen second
shows the first one's picture, one column narrower or squeezed. Firestaff
draws each side with its own width.

## Atari ST startup: what is left

The whole way from a cold start to the open entrance doors has been compared
with ST 2.1 in Hatari, see `DONE-csb.md`. Left: ST 2.0 media, machines at 60 Hz
(US TOS), the STE, and real hardware. Firestaff uses the 50 Hz clock for all.

## CSB on the Amiga and FM Towns: no program to compare with

Ceiling pits, side ceilings, stairs, wall and floor ornaments, false walls,
mixed fields, blasts, thrown and shot things, monster magic and food at the
mouth are the same as in the Atari ST 2.1 program, in pictures, random numbers
and damage (random rounds, see `DONE-csb.md`). The Amiga and FM Towns programs
have not been run beside Firestaff. What they do differently was read in the
programs and is covered by tests. When such a machine or a trusted emulator
with its ROM is at hand, compare these pictures and their pace:

- FM Towns: the resume, wait and damaged-save dialogs, the utility's dialogs
  and its Undo button, the credits, the pointer at the entrance, the scrolling
  message lines with several lines at once, the candidate's panel, compass and
  object descriptions, held bones with a name, floor plates, piles of things,
  stairs at the edge of the view, wall ornaments on later levels.
- FM Towns Japanese: every text. The CD holds no font; the letters come from
  the machine's `FMT_FNT.ROM`, which is not here. Firestaff draws them with a
  free font. Also the scroll, the status names with mixed letter widths and the
  file choice dialogs.
- Amiga: the status boxes, messages, the champion mirror straight ahead, the
  party asleep, champions raised at an altar, the localized statistics and
  spell names, and the return to the entrance after the end sequence. No
  unmodified disk of the English release 3.1 is at hand.
- Both: the natural meeting with Chaos and the victory.

## CSB situations that only a test has set up

These follow the source and have a test. Nobody has looked at them on the FM
Towns or the Amiga during play:

- a champion who dies in a fight while that champion's page is open;
- a Giggler that steals while the magic map is shown;
- creatures that follow the party's smell to another level;
- a Fluxcage met on the way, before the last act;
- the Freeze Life and frighten actions, charged items and the special weapons.

## CSB dungeons with scripts (DSA)

Dungeons written for CSBWin can hold scripts. No such save or dungeon with a
known origin is at hand, so only made-up ones have been tested. Save work is
deferred (AGENTS.md).

## CSB real-media tests that need missing media

`csb_v1_fmtowns_archive_launch_real` and its Japanese variant need the 429 MB
FM Towns ZIP. They have not been run here. The other start, menu and picture
tests pass with original media, see `DONE-csb.md`.

## CSB FM Towns: making a new adventure

CEDTINCI.C F7090 copies the champions with F7088 and then passes the prison
game, not the new one, to F7020. CEDT007.C F7067 and F7068 therefore seem to
change the statistics after the copy has been made, unlike what the comment in
F7090 says. Compare a party before and after with the original FM Towns
utility when a machine or a trusted emulator is at hand.

## CSB Modern, to be looked at on a real graphics card

Only software OpenGL has been used. What is left needs a person and a real
graphics card, best at 4K and 32:9:

- Play with the creature bodies, the
  [carved stone](docs/csb/MODERN_CARVED_STONE.md) and the torchlight. Look at
  moving shadows at doors and corners, reflections in the floor, bloom, haze, focus and
  motion blur during turns, and shimmer on distant stone.
- Measure the frame time in a crowd with several torches, at start-up and
  after a change of level or palette.

## CSB Modern on Windows, macOS, Atari ST and Amiga

See [docs/csb/MODERN_3D_PLATFORMS.md](docs/csb/MODERN_3D_PLATFORMS.md).

- macOS: the code and shaders follow Apple's OpenGL 3.3 limits, but nobody has
  run it on a Mac.
- Windows: run it on a real Windows computer with a graphics card. So far a
  cross build has run under Wine with software OpenGL.
- Nobody has played the Atari ST or Amiga campaign by hand in the 3D view. A
  script drew it at every step of a scripted game, see `DONE-csb.md`.
- FM Towns Japanese on Windows and macOS uses the same code, not run there.

## CSB Modern distant special surfaces

Review peripheral horizon behavior on displays. D4 walls, stairs,
doors and pits now retain floor/ceiling extension without special geometry.
Natural pit verification remains open.

## CSB Modern large displays

Measure sustained frame times on a physical 4K and 32:9 display.
Check temporal depth reuse on discrete GPUs during sustained camera
movement and repeated scene-scale changes, including actual presentation.
Calibrate an asynchronous producer GPU timer against SDL composition
and presentation before enabling adaptive scaling on the shared path.
Skip unavailable query results without blocking and retain the CPU
policy when timer support or context ownership cannot be established.
The current renderer synchronously reads its RGBA8 framebuffer back to
the CPU, where the frame bridge composites source HUD and post overlays.
M11 then uploads the result to the selected SDL renderer. Investigate an
opt-in shared OpenGL texture path with explicit context sharing and
synchronization. Preserve the CPU path for screenshots, unsupported
backends and failures. Verify orientation, brightness, overlays, resize
and Original mode against F31E/J captures before enabling it.
Evaluate a wider 3D aperture while preserving the original HUD and
gameplay coordinates. The current path retains source framing.

## CSB native HDR10 validation

Verify ST2084 swapchain negotiation and output on a physical HDR display.
Profile the CPU PQ encoder at 4K and 32:9 and investigate GPU encoding.

## V2.2 Ruster source-image discrepancy

ReDMCSB `DUNVIEW.C` G0219:1632 lists creature type 5 front, side
and attack aspects at native items 600-602. All three decode as only
3x3 pixels from both original F31 English and Japanese GRAPHICS.DAT.
Resolve the F31 presentation path or locate authenticated full-size
art before admitting Ruster into the 3D viewport. The isolated decoder
check proves the shipped dimensions, not how the original game presents
or omits this creature.

The original English and Japanese F31 startup `DUNGEON.DAT` files each
contain only 12 group records: five Rockpiles and seven Mummies. Their
absence of Ruster, Materializer and Lord Order does not establish
absence from saves or later dungeon data; obtain a matched emulator
encounter before changing the three guarded 3D aspect paths.

## F31 wall parity follow-up

Verify native palette and wall ornament routing against matched Tsugaru
frames beyond the five controlled poses. Extra lateral non-wall squares
still use the existing handoff and need a source-order review. The
controlled comparison is not a full live gameplay parity test. The packed
startup test now waits for SWITCHTW and passes on both F31 editions.

Review the Modern double-bit axe and Hardcleave during natural CSB
encounters. Compare the head silhouette and haft with F31 bitmap 512.

Review the Modern stone club in a natural encounter against F31 bitmap
543, especially the head width and placement of the sloping handle.

Review the Modern wooden club against F31 bitmap 542 in a natural
encounter, including the grip and head proportions.

Review the Modern bow in a natural encounter against F31 bitmap 513,
including the string attachment and stave curvature.

Review the Modern crossbow in a natural encounter against F31 bitmap 544,
including the prod, bolt rail and stock proportions.

Review floor Slayers in natural encounters against F31 bitmap 545.
Review ordinary arrows against F31 bitmap 515 in a natural encounter.
Verify airborne interpolation and extend modeled flight to other weapons.

Compare flying Slayers in a natural encounter against matched F31 frames.
Verify flight interpolation and extend modeled flight to other weapons.

Review the shared F31 bitmap 510 staff in natural encounters and verify
whether individual identities need distinct Modern geometry.

Review weapon normal and roughness variation in a natural close-up
encounter, especially material transitions and dominant-plane seams.

Review the Modern Morningstar chain and spikes against F31 bitmap 532
in a natural encounter.

Review per-band weapon metalness under changing dungeon lighting in
natural encounters.

Review the quarter-resolution bloom on small emissive objects in live
Modern scenes. Measure sustained 4K and 32:9 frame times on physical displays.

Review flying swords, daggers and axes against matched original encounters,
especially their apparent thickness in end-on views.

Review flying wood and stone clubs in natural encounters against F31
graphics 468–473, including their diagonal pose and reflected views.

## CSB PC-9801 runtime verification

The pcrecomp comparison covers launcher load-module windows. The packed
CSBGAME has separate entry candidates and a character-generator port
pattern. The separate NEC16 driver has a source-matched static graphics
initialization path and FFh vector setter candidate. Trace its BIOS
requests, vector installation and game calls in a PC-98 emulator, then capture a matched video frame. Static
paths and isolated instruction comparisons do not establish execution.
The temporary harness adjustments remain necessary for this host.

## References

[Dungeon Master Encyclopaedia layout coordinates](http://dmweb.free.fr/?q=node/1493) and [GreatStone's Dungeon Master resource browser](http://greatstone.free.fr/dm/index.html). Use HTTP for both sites. ReDMCSB remains the source reference for implementation behavior.

Dated notes of finished work from October to December 2026 stood here until
2 January 2027. They are in the history of this file.
