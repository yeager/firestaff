## Teleporters that shine in DM1 Modern

Mist between the sparks and blue light on the stone, in the middle view and the
side bands. Looked at in five places on PC 3.4, two of them at 32:9. A field that
fills the view at 3840x2160 takes 29 ms to paint on one slow processor core, 13 ms
before. Seen only in stills, not in motion. At 32:9 a few sparks are cut where two
teleporters meet.

## Dark joints on the side walls of DM1 Modern

Seen along a wall, the lamp lit the end of the next stone inside each joint.
Compared before and after in seven views on PC 3.4, one of them in weak light.

## Whole shadows on the walls of DM1 Modern

The carved stone is drawn a little away from the mesh it is painted on, and the
shadows were still looked up on the mesh. They broke off where the mesh ends and
lay in front of the feet. Compared before and after in six views with creatures,
six with things on the floor and four at 32:9, on PC 3.4. Not seen on other
editions, which share the code.

## Dark pits in DM1 Modern

The wall of an open pit was as bright as the floor, so at two squares it read as
a step up. Looked at in nine places on PC 3.4 and in two at 32:9, where the side
bands follow the same rule.

## Even curves on the Resurrect and Reincarnate buttons

The lamp and the wheel are still the original's pixels, drawn along their lines
(`modern_display_scaling.md`, "Smooth HUD"). Looked at on PC 3.4, Atari ST 1.2 and
Amiga 3.6; the panel has the same pixels on Amiga 2.0. Not seen: FM Towns and Apple
IIGS. Opening the page at 3840x2400 took 0.12 s before and 0.28 s after, in
software on four processor cores, once for each time it opens.

## The page of a champion in a mirror, DM1

- `CHAMPION.C` F0281 leaves out C04 of the rename panel, prints typed text from the
  top of the screen (91 and 109) and erases the old name. Firestaff left out C06,
  counted the 33 rows above the view twice and wrote EMPTY. Seen on PC 3.4, Atari
  ST 1.2, Amiga 2.0 and 3.6; Apple IIGS has the same correction, not seen.
- `REVIVE.C` F0280 makes the first candidate the leader and the owner of the open
  page. On PC that only happened in Original, so Modern had no box at the top.
- Test: `m11_dm1_*_rename_page_real`, in Original and Modern.

## The glide on slower graphics in DM1 Modern

On a busy Ryzen 9 9950X3D's own graphics the glide gave up after a few moves at
1920x1080 and above, because game ticks asked for full pictures in the middle of
it. Such a picture now waits until the party has arrived. In the real window at
1280x800 with software drawing, eight moves showed no picture on the way before;
after the change each move showed 9 to 11, except while shaders were compiled.
Measured again on that chip, with the processor 91 to 99 percent busy: 16, 12, 32
and 28 of 32 moves glided at 1280x800, 1920x1080, 3840x1080 and 3840x2160, with 6 to
10 pictures each, 16 to 22 ms apart. The others fell in the pause after two late
glides. A closed door took 94, 150, 131 and 171 ms, other views 89, 135, 104 and 167.

A single late picture no longer counts as a slow computer. Most pictures of two
glides in a row must be late, and the way waits up to 120 ms for late ones. That
part is tested, and in the real window with software drawing and all four cores
busy, 26 turns in a row glided. Not yet measured on the chip.

## Save dialogs in DM1 Modern

The original's dialogs (F0427) were enlarged as flat gray and orange with blots at
the button corners. `dm1_modern_dialog.c` gives them iron and wood. Looked at with
one, two and four choices on PC 3.4, Atari ST 1.2 and Amiga 3.6. CSB's dialogs are
unchanged.

## Slow views of closed doors in DM1 Modern

Measured on a Ryzen 9 9950X3D's own graphics: a closed door ahead, with no item or
monster in view, took 411 to 461 ms a picture at 3840x2160, against 82 to 138 ms
elsewhere. `dm1_modern_scene_overlay_panel_preview` shaded the door on one
processor core, and the shader's own door then covered all of it. It is skipped
when the shader painted every pixel of the door. Six views with doors are the same
to the pixel. The time after the change was only measured in software drawing
(306 to 223 ms at 1920x1200).

## Paintings behind closed doors in DM1 Modern

Modern knew the art on a wall (F0107) by its colors on the finished page. Where a
door drawn later (F0111) was black over black art, it still counted as art, so
the knight behind the first doors of the Hall of Champions showed as a figure on
them, with specks of red from two squares away. A door, a button or an object now
takes the pixel from the art. Checked on PC 3.4, Atari ST 1.2, Amiga 2.0 and 3.6.

## The dungeon behind menus in DM1 Modern

The F10 panel, the question about the start menu and the play timer's pause made
the view fall back to the enlarged original page. The stone scene now stays, dimmed
behind the questions, sides included. GAME FROZEN was hidden by the stone scene
and shows again. Seen in the real window on PC 3.4 and Atari ST 1.2, at 16:10 and
32:9. The timer's pause and the Amiga editions use the same path but were not
looked at. Design: "Boxes over the dungeon" in `docs/dm1/modern_carved_stone.md`.

## The Modern picture test with OpenGL runs to its end

`m11_dm1_modern_progressive_gpu_real` stopped early, at a key whose skin only
the OpenGL renderer has. It now compares both renderers on the meshes they
share, and the creatures at the side match to within a few samples. No fault in
the game was found. The rest was the test's own:

- it expected creatures in the places they had before the walks were recorded
  again, and the models that lay on the floor before the scanned ones;
- shared outlines with the original pictures were measured again. Some
  scanned things (G506, G518, G521, G539, G540, G571, G572, G574, G576 to G578),
  the Rusters two and three squares away and the far Dragon share less of them
  than the older models did, so those limits are lower now;
- the four shiny metal things (G508, G514, G517, G561) have a few highlights
  that the two renderers place a fraction of a sample apart. Their mean
  difference may be 2 of 255 per channel (1 for all others), and nine of ten
  channels must still lie within two levels.

## The Modern picture test without OpenGL runs to its end

`m11_dm1_modern_progressive_real` stopped at walks recorded before creatures
followed the party's scent. Each walk now starts from a fixed seed that leads to
the wanted places, and all later checks run again. They found these faults:

- A wand lying alone one or two squares ahead was missing in Modern. The
  original's scaling drops its only row of pixels, and the clearing of hidden
  things took it for a thing behind a wall (all renderers).
- Without OpenGL: the middle of the view turned black with a Mummy behind a shut
  grate, a dark outline stood round a creature among things on the floor, and
  Vexirks went back to the original's flat picture when one of their own shots
  passed in front of them.
- Without OpenGL: a club beside a Mummy, necklaces at the foot of a wall, an
  Oitu in front of three others, groups of Screamers in the side lanes and the
  Red Dragon behind its own shot had no models.
- On the older event list Lord Chaos did not turn to the party before he spoke
  (TIMELINE.C F0446).

The run takes three to thirteen minutes, so its time limit went from 2 to 30
minutes. The entry `m11_dm1_modern_display_scales` started the same program
with an argument it never read, so it ran the same test twice and is gone.

## The endings in DM1 Modern

After the last champion died, the stone of the dungeon was drawn over THE END
and the credits, as these pages still counted as views of the game. They, and
the champions' page of a won game, now go through the smooth title painter. The
last dungeon view darkens with its sides at 32:9 (F0444, 8 or 15 VBlanks).

The film of the PC ending (ANIM END) is drawn in speckles of a few colors.
`dm1_modern_film_draw` evens them out and keeps the edges. Design: "The endings"
in `docs/dm1/modern_carved_stone.md`.

On Amiga 3.6 the mirrors on the champions' page stood 8 pixels too far left of
the portraits (C412_ZONE is at x 19).

- Seen in the real window: a lost game on PC 3.4 and on Atari ST 1.2, there also
  at 32:9, a won game on Atari ST 1.2 and Amiga 3.6, and the PC film, which ran
  to its end with 900 frames and 43 sounds. The end of the game was forced by a
  test build. Software OpenGL only.
- Not seen: Amiga 2.0, FM Towns and Apple IIGS.
- Tests: `dm1_modern_entrance` and the `win_screens_real` tests check this.

## The entrance, title and credits in DM1 Modern

The opening pages were still shown in original pixels. `dm1_modern_entrance.c`
now paints the entrance as stone, metal and leaves with relief, read from the
page of the player's own files, and draws the FTL logo, title and credits with
smooth edges. Design: "The entrance" in `docs/dm1/modern_carved_stone.md`.

- Seen in the real window on PC 3.4, Atari ST 1.2 and Amiga 3.6, at 16:10, and
  on PC also at 32:9. Software OpenGL only.
- Not seen: FM Towns, Apple IIGS, and Amiga 2.0, which share the code.
- Tests: `dm1_modern_entrance` (new).

## The three lords of the final scene in DM1 Modern

- When Lord Chaos is fused, F0446 turns him into Lord Order and then into the Grey
  Lord without changing the direction of the group. The original has only a front
  picture of those two. Modern could show their backs; now they face the party, also
  in CSB Modern.
- Their colors were compared with PC 3.4 Original on the square of Lord Chaos on map
  12, with software OpenGL. The capture tool got the case names "kind25" and "kind26"
  for this. The fusion itself was not played again. Made by Claude Opus 5.6.

## Gliding steps and turns in DM1 Modern

A step and a quarter turn glide for 180 ms, as in CSB and DM2 Modern, and the
torchlight goes with the party. The rules are not touched. Design: "Gliding
steps and turns" in `docs/dm1/modern_carved_stone.md`.

- Looked at on random steps and turns at 16:10 and 32:9 with creatures, objects
  and doors on PC 3.4, a few on Atari ST 1.2 and Amiga 2.0 and 3.6, and filmed
  in the real window with the clock slowed down. Still views are the same
  pixels as before.
- Software OpenGL only. It has not been seen or timed on a real graphics card.
  Tests: `m11_dm1_modern_glide` (new).

## Bronze in the distance in DM1 Modern

Bronze plates, wall grates and mirror frames were bright orange two and three
squares away. The shader still lifted their tones for the dark palettes of the
original, which Modern no longer uses there. They keep their color now. Looked
at on 44 ornaments and 24 random views on PC 3.4 with software OpenGL only.
Tests: `dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`.

## Stone locks in DM1 Modern

The frame of the stone locks was three pale lines without a lower edge, and the
joints of the carved wall ran through the lock. The lock is a smooth slab of
stone with its keyhole now, from the front and on side walls. Looked at on PC
3.4 and Amiga 2.0, with software OpenGL only. Tests: `dm1_modern_marks`,
`dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`.

## Turquoise lock in DM1 Modern

The cyan lock with blue patches (map 6 at 16,5 north) looked like camouflage
paint in a ragged frame. It is a plate of polished turquoise now, and so are the
blue inlays of other ornaments. Of 126 wall ornaments on PC 3.4, only the six
with turquoise changed. Looked at with software OpenGL only. Tests:
`dm1_modern_marks`, `dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`.

## Stones and buttons of doors in DM1 Modern

The rubies on gold and steel door locks looked like brown holes, the blue
stones were dull, and door buttons had a pale rim and original pixels. The
stones are red and blue again, also two squares away on the gold door, and the
button is bronze in a dark hole. Looked at on 32 doors of every kind on PC 3.4,
and the button also on Atari ST 1.2 and Amiga 3.6, with software OpenGL only.
Tests: `dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`,
`dm1_modern_side_marks`.

## Colors of nineteen creatures in DM1 and CSB Modern

Next to Original, the Magenta Worm was pink, the Demon beige, the Red Dragon
orange, the Trolin beige with faint blue, and the Giggler gray. They now have the
original's colors, as do the Scorpion, Wizard Eye, Pain Rat, Ruster, Ghost, Stone
Golem, Mummy, Skeleton, Giant Wasp, Oitu, Swamp Slime, Screamer, Couatl and Water
Elemental. Only the color maps changed; the bodies are byte for byte the same. The
colors are in `tools/dm1_creature_dyes.py` and two edits in
`tools/edit_dm1_creature.py`, made by Claude Opus 5.6. Every placed type of the
PC 3.4 dungeon was compared with Original from the front, the side and the back,
with software OpenGL only. DM2 Modern shares the Golem, Ghost, Mummy and Skeleton.

## The Vexirk's robe and hood in DM1 Modern

The Vexirk had a gray habit with a yellow cord and red hands, and it stooped so
far that it looked headless from behind. All Vexirks that the PC 3.4 dungeon
places stand on map 8, where Original draws an orange-brown habit, a dark face,
blue eyes and olive hands. The same Tripo model now has those colours, an
upright and larger hood, a shorter and wider body, and hands held together
before it. The change is in `tools/edit_dm1_creature.py` and
`tools/dm1_creature_rigs_robed.py`; the body and maps were exported again by
Claude Opus 5.6. Compared with Original from the front, the back and the side,
and in the spell pose, with software OpenGL only.

## Brass and bronze locks on walls in DM1 Modern

The locks looked like stickers: the white, gray and red edge lines of the
original were still painted on them, and they threw no shadow. The lines are now
tones of the metal, the edge is round, the brass shines a little and the stone
beside and below is darker. Looked at on PC 3.4, Atari ST 1.2, Amiga 2.0 and
3.6, and in the side bands at 32:9, with software OpenGL only. Tests:
`dm1_modern_marks`, `dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`.

## Hidden switches in DM1 and CSB Modern

The original paints the small and the tiny switch (wall ornaments 7 and 14)
with a piece of the wall around them. On the carved stone that piece was a pale,
blurred patch, and the switch could hardly be found. Now only the switch is
left: a dark hole with a knob of stone. Found when 126 wall ornaments on all
14 maps of DM1 were compared with Original, where no other was missing. Looked
at on PC 3.4, Atari ST 1.2, Amiga 2.0 and 3.6 and CSB FM Towns with software
OpenGL. Test: `dm1_modern_marks`.

## Ornaments on the outer walls of a map in DM1 Modern

A map that begins at column or row 0 has its outer walls at -1. ReDMCSB
DUNGEON.C F0172 hangs random ornaments there too, but Modern kept the squares
of ornaments as unsigned bytes, so none of them showed: a fountain on map 4,
manacles, and plates with a ring. Beside the view they fell back to square
pixels. The squares are now signed. In a sample of 42 such walls on PC 3.4,
three had an ornament that was missing, and all three show now (software
OpenGL). CSB Modern was not affected. Test: `test_m11_dm1_modern_side_fill_real`
compares two of them with the bare wall; only its checks of creatures and
ornaments were run, not the full walk.

## Nails, plates and window frames on wooden doors in DM1 Modern

Nails were flat gray discs. The vote that smooths their outline also tells each
pixel where the middle of the iron lies, which now gives the nails a round head
and the lock plates and window frames a rounded edge. The wood below them is in
shadow. Looked at on PC 3.4 at ten doors with software OpenGL. Tests:
`dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`.

## Thin black strips at distant wall corners in DM1 Modern

Where the original ends a wall three squares ahead short of its place in the
grid, the shader looks past it for the next wall. It looked 8.4 source pixels to
that side, but up to 8.5 are missing, so a strip two pixels wide stayed black
(level 8, 7 6 west, and level 4, 18 5 north). It now looks 10.8 pixels. A
script compared the columns at the horizon of 270 views with the map, and no
other wall was missing. Looked at on PC 3.4 with software OpenGL. Tests:
`dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`.

## Firelight across the edge of the middle view in DM1 Modern

At 32:9 the glow of a Black Flame or a Materializer stopped in a straight line
at the edge of the middle view. The side band counted the same flame twice, and
a flame beside the view gave the view no light. Both now use one list
(`progressive_side_fires`, `fire_lights`). Test: `dm1_modern_carved_stone_gl`.
Looked at on PC 3.4 in eleven views of levels 12 and 13 with software OpenGL.

## Fittings behind the nearest side wall in DM1 Modern

Half of the manacles on level 13, 6 5 west, hung on the wall beside the party.
The mesh of the grid stands elsewhere than the wall in the picture there, so the
shader now leaves out the pixels of a fitting that lie behind the stone it sees.
Test: `dm1_modern_carved_stone_gl`. Looked at on PC 3.4 with software OpenGL.

## Closed doors in the distance in DM1 Modern

The stone shader looked through closed doors more than three squares ahead, so
they showed the wall or the dark behind them. They are now solid for the shader
and get a plain panel of their door set: grate, boards, iron plates or Ra
(`stoneFarDoor`). Fittings behind them are left out. Looked at in 13 views of
distant doors and 26 random ones on PC 3.4, in 16:10 and 32:9, with software
OpenGL. Tests: `dm1_modern_carved_stone_gl`, `dm1_modern_still_gl`,
`dm2_modern_gl`.

## Rules that differ between the editions, read from the original source

Every DM1 file of the Atari ST 1.2 source was compared with PC 3.4, and these
places followed PC 3.4 everywhere:

- Atari ST, Amiga 2.0, FM Towns 2.0 and Apple IIgs stop making new monsters at 60
  groups on the level, PC 3.4 and Amiga 3.6 at 110 (TIMELINE.C F0245).
- After a shot or a spell the party may not step that way for four ticks. That
  rule came with the later editions (CHAMPION.C F0326).
- Invisibility lasts an eighth as long on the early editions (MENU.C F0412), and
  they show no sign of it on the icons and the portrait (CHAMDRAW.C, PANEL.C).
- When the dungeon's table of groups is full, the early editions also throw away
  a group that carries something, and leave its things on the floor. Atari ST
  also takes things from squares with an active sensor (DUNGEON.C F0165).
- On Atari ST a champion may climb down a pit with the rope although a creature
  floats over it (MENU.C F0407).
- The Ninja bonus for damage to the champion is left out before those editions.
- On Atari ST and Amiga 3.6 a group strikes back at once when the party walks into it. Elsewhere
  it first waits half its attack time. The original leaves a byte of that event
  unset (BUG0_68); on Atari ST 1.2 it held 0 after a step and 55 after a blow in
  all 134 such events that were read.

- Events of the same tick and type follow their priority strictly on every edition
  but PC 3.4, which lets an event in a lower place of the list go first
  (TIMELINE.C F0234, MEDIA331 against MEDIA707). Amiga 3.6 had the PC 3.4 rule, so
  monsters moved in another order.
- On Atari ST, Amiga 2.0, FM Towns and Apple IIgs a poison bolt does no damage of
  its own and leaves no cloud (PROJEXPL.C F0216, MEDIA020). Keys thrown at a closed
  door stop there, except on Atari ST 1.0a and 1.0b (PROJEXPL.C F0217).

All editions:

- A small thing on the floor can be taken by clicking a little above or beside
  its picture, as the original allows, and things in an alcove by clicking them
  and not the bare alcove. Each of the piles in reach has one place to click, and
  the piles are asked in the original's order (DUNVIEW.C F0115, CLIKVIEW.C F0377).
- A Giggler that stole from a champion whose things had lain in a chest stopped
  the game, which then stepped back in time. Such a thing still points at the
  next one in the chest (BUG0_12); the theft now cuts that link.
- Text on a wall is part of the wall: Thieves Eye opens through it, a spell or a
  monster on the party's own square covers it, and it grows dark with the view.
  It was drawn on top of everything.
- When a champion died while their action menu was open, nobody else could open
  one until the party slept. PC 3.4 and Amiga 3.6 close the menu at once; the
  earlier editions leave it until the next click on it (CHAMPION.C F0319,
  MENU.C F0391).
- A click on the box of a dead champion opened their page, and the party could not
  walk until it was closed. The original ignores the click (PANEL.C F0355). Found
  by random rounds with weak champions against the Amiga 3.6 original.
- A pit or teleporter that opens under a group that stays there, for example one
  that flies, also leaves the last thing on the square: the original's walk spends
  one step on the group (TIMELINE.C F0249). Seen in the Atari ST original by the
  work on Chaos Strikes Back. Test: `dm1_f0249_flying_group_last_thing_pc34_compat`.

Checked with unit tests, with `m11_dm1_*_square_contents_real` on seven original
editions (text, rope and a coin on the floor), and with the random player, which
can now carry things with such links (`FIRESTAFF_SOAK_CHEST=1`): 13 levels, three games of 1200
ticks each, without a refused event. Twenty-eight more rounds of random play on
Atari ST 1.2 (501-528) are equal after every tick, random numbers included; round
517 is now a test, and so is round 12 with a poison bolt that hits the party. They
found the walking rule and the clicks. More than twenty rounds (139 to 628 ticks) in the original for Amiga 3.6
are equal too, event list included; they found the event order and the blow at
once. Three are the tests `m11_dm1_amiga36_round_*_real`. The shot, generator
and discard rules follow the source and were not met in the original programs.

## Mirrors in the Hall of Champions in DM1 Modern

A mirror two or three squares away had brown patches of stone in its glass: the
streaks of light are gray in the original, and gray fittings become stone. They
now shine. Mirrors also no longer glow brighter than the wall around them three
squares away, where the glass turned bright blue. Looked at on PC 3.4 with
software OpenGL. `dm1_modern_carved_stone_gl` checks the streaks.

On the nearest side wall, as at level 1, 13 3 east, PC 3.4 kept the small side
graphic with black glass and a jagged frame. It counted as the mirror straight
ahead, because both are drawn at full size. It now gets the front graphic turned
onto the wall, as on the other editions. No test covers this.

## Holes in the walls of DM1 Modern

The graphic with two holes (ornament 41) paints an edge of light stone around
them. On side walls it became a white pixelated ring, which also shone in the
dark of a long corridor, as at level 11, 7 13 west. Only the dark inside is used
now. At 32:9 a hole also hung on a wall that has none (level 11, 5 14 west): the
bands close the opening behind a wall beside the party, and the mark belonged to
the hidden front behind it. A wall with more than sixteen marks in sight keeps
the nearest. Looked at on PC 3.4 with software OpenGL. No test covers this.

## Distant walls in DM1 Modern

The source draws nothing more than three squares ahead (ReDMCSB DUNVIEW.C F0128),
so every corridor ended in a black box with sharp edges. An altar farther away
still showed there and floated like a glowing chest, as at level 1, 4 14 south.
The stone shader now follows its own ray past the source page and shows the walls
until they fade nine squares from the camera. A closed door farther ahead than
three squares still hides what is behind it and stays black. The altar's candles
fade with the wall, and only their flames remain. Models fade too.

The same change removed a black notch at the end of side walls three squares
ahead, loose pieces of the nearest wall (level 1, 15 8 south) and, on Atari ST
and Amiga 2.0, a black gap in distant side walls. Looked at on PC 3.4, Atari ST
1.2, Amiga 2.0 and 3.6, also at 32:9, with software OpenGL only. There a frame
takes one to three percent longer. `dm1_modern_carved_stone_gl` checks the light
of a wall five squares ahead, a closed door and an open corridor.

## Distant doors beside the view in DM1 Modern

At 32:9 the shader lets stone go black nine squares away, but door leaves in the
side bands kept their color and hung as brown squares in the dark, as at level 7,
17 24 north. They now fade with the stone. Nearer than 4.6 squares nothing changes.
`dm1_modern_side_marks` checks it.

## Corners of distant walls in DM1 Modern

The original paints the far end of a side wall four pixels wider than Modern's
camera does, and the wall two lanes to the side ten pixels wider. Where the
squares behind were open, those strips showed a piece of the near wall, a dark
band and a distant wall above each other, as at level 4, 14 27 north and level 9,
10 9 south. The near wall now fills the strip (`stoneCorner`).
`dm1_modern_carved_stone_gl` checks both corners. 56 random views looked
through on PC 3.4, with software OpenGL only.

## Pressure plates and grates in DM1 and CSB Modern

Plates in the floor were pale or dark see-through patches of the original
bitmap, with holes where a monster stood, and grates were orange blocks. They
are now modelled by the stone shader of both games
(`dm1_modern_floor_set_gl.inc`): plates are slabs of stone in a dark joint, the
tiny one as hard to see as before, and grates are rusty bars over a black shaft,
with moss around the square one. They also show at 32:9 beside the party.
`dm1_modern_carved_stone_gl` checks their light, their size and that no paint
shows through. Looked at on PC 3.4, Atari ST 1.2, Amiga 2.0 and 3.6, and on CSB
for FM Towns, with software OpenGL only. In DM1 a plate with footprints on it
keeps its bitmap.

## Worms beside a wall in DM1 Modern

A worm that faces along the view lies with its tail to the side. Beside a wall
the tail stood in the stone: a ragged cut, with the tip floating on the wall, as
at level 4, 14 27 north. `keep_sides_off_walls` moves a body by as much as the
pose needs to stay inside its square. Of 213 views of monsters only those of the
worm and the demon need it, the demon by at most 0.04 squares.
`m11_dm1_modern_side_fill_real` checks the tail. PC 3.4, software OpenGL.

## Fire pits in DM1 and CSB Modern

The fire pits of the Black Flames (floor ornament 5, level 13 in DM1 and level 3
in CSB) were the enlarged original bitmap: square black and orange blocks in a
jagged ring. The floor now opens into a shallow round hole with a ring of
dressed stones, a wall lit from below and a bed of coal with glowing seams
(`dm1_modern_fire_pit_gl.inc`, shared by both games). Their light falls on the
stones around them. They also show at 32:9 beside the party, and farther away
than the three squares of F0108. As in the original, the pit under the party is
not drawn. Footprints on a fire pit are not drawn in DM1 Modern.
`dm1_modern_carved_stone_gl` checks the embers and that nothing of the painted
pit shows through. Looked at on PC 3.4, Atari ST 1.2, Amiga 2.0 and 3.6, and on
CSB for FM Towns, with software OpenGL only.

## Heads and edges of distant monsters in DM1 Modern

Beholders, mummies and other monsters three squares away lost everything above
a straight line, and those behind the corner of a wall lost a strip beside it.
The depth buffer held the walls and the ceiling of the source camera, while the
picture and the monsters belong to the stone camera. The bodies now meet walls
where the picture shows them (`draw_wall_depth`), and later passes get the old
depth back, so stone, shadows and blur are unchanged. Things on the floor are
tested in the same way, and stand at the right side of a monster's legs.
`m11_dm1_modern_side_fill_real` checks a beholder's stalks (246 pixels) and the
strip beside a wall (164), none before the fix, and that a near wall hides the
boots behind it.

A torch on a wall farther away shone as a black shape through the nearest wall,
as at level 2, 12 9 east. A black rectangle stood beside a distant wall where the
original draws more of it than the stone camera sees, as at level 13, 19 9 west.
Both are gone. Compared before and after on PC 3.4 with software OpenGL: 270
views of monsters, 257 of things and 464 of walls. Amiga 3.6 shows the monsters
beside the view at 32:9 as PC 3.4 does, in 25 views. Seven views on Atari ST 1.2
and Amiga 2.0 look right too. Not seen on a real graphics card.

## Whole monsters in front of doors in DM1 Modern

The Oitu lost most of its body in front of the door on level 12, 0 12, the
giant wasps a part of a wing, and the stone giant a piece of its club. Pixels of
an old sprite stood beside things that lay behind an Oitu. The strict binder for
reviewed poses was still asked first in carved views, and it does not let a model
cover a door or an ornament behind it. Now only the Dragon uses it there, since
it stands nearer in that fit and so clear of the walls.
`m11_dm1_modern_side_fill_real` covers the Oitu with active groups as in play:
6831 changed pixels, 3348 before the fix. In 263 views of every kind of monster
on PC 3.4, asleep and awake, with software OpenGL, only these changed.

## Things beside the view at 32:9, and their size on Atari ST and Amiga 2.0

In the side bands of DM1 Modern, things in a pile now stand in front of each
other too. A coin or a key at the edge of the middle view was cut in two, since
the original draws nothing of it there. It now lies a little farther out, whole.
A post of wall, two pixels wide, stood alone at the left edge of the middle view
where the wall three squares ahead ends. It is gone.

Atari ST and Amiga 2.0 store object bitmaps with empty columns up to a multiple
of 16 pixels. The side bands took that width, so an apple was as wide as a
cushion, and small things such as coins were missing. They now use
`M11_GameView_GetDm1ObjectPictureSize`, with the same table as the middle view.

Looked at with software OpenGL: 88 views of piles and 24 of the wall on PC 3.4,
and 6 on Atari ST 1.2, Amiga 2.0 and 3.6. `m11_dm1_modern_side_fill_real`, its
GPU variant and `dm1_atari_names_real` (bitmap size on original media) pass.
`dm1_amiga_names_real` rejected the Amiga 2.0 archive at hand before its checks.
Known limit: three squares ahead the middle view shows black beside that wall,
while the band shows the wall behind it.
## Saves made by the original Atari ST and Amiga programs

They load and continue on the original's event list, as those of PC 3.4 do.
Checked with genuine saves: Atari ST 1.2 saves made in Hatari, two Atari ST 1.0
saves from a disk image and one Amiga 2.0 save. Nine ST 1.2 saves were loaded
both in the original and in Firestaff and played on with the same clicks for 76
to 469 ticks: the random numbers, creatures and champions are equal after every
tick.

- Atari ST 1.2 and later end a save with the sum of the dungeon's bytes.
  Firestaff took it for damage and refused every such save. A wrong sum is now
  what makes it refuse one.
- On Atari ST, things carried by the champions came back in the wrong places:
  the file begins with the hands.
- The party's trail, which creatures follow, was lost on Atari ST and read from
  the wrong bytes on Amiga. The Amiga's C compiler fills bit fields from the
  highest bit, Atari ST's from the lowest.
- Amiga saves were refused unless the only event was the play time counter.
- The copy protection event (C22), and events for creature groups that no
  longer exist, are accepted, as by the originals.
- The leader turns to the party's direction when an original save is resumed,
  in PC 3.4 saves too (F0278, F0368).
- Champions with a negative mana maximum, in an altered save, no longer make
  the boxes at the top disappear (F0287).

`m11_dm1_atari12_original_save_{dat,bak}_panels_real` and
`m11_dm1_amiga20_original_save_panels_real` load genuine saves. No genuine
Amiga 3.6 save was at hand.

## Atari ST and Amiga play on the original's event list

Random clicks were played in Dungeon Master 1.2 for Atari ST in Hatari, held
between game ticks, and given to Firestaff in the same ticks. In all 33 rounds of
150 to 740 ticks, at least one on every level, the random numbers, creatures,
timers and champions are equal after every tick.

- A new game on Atari ST, Amiga 2.x and Amiga 3.6 now starts on the original's
  own event list, as PC 3.4 did. Slots decide which of two simultaneous events
  comes first. Atari ST and Amiga 2.x take the lowest free slot, and the copy
  protection check has its slot from the start. Saves keep the edition.
- Creatures on Atari ST, Amiga 2.x and FM Towns follow the rules from before
  Amiga 3.x and PC 3.4: when they attack, turn, flip and make sounds.
- Before Amiga 3.x and PC 3.4 neither darkness nor Invisibility changes how
  often a creature hits (F0230). Firestaff used the later rule everywhere.
- The Atari ST program compares the game clock with the last creature attack as
  signed numbers. So before the first attack of a game, fighting gives half
  the experience and not double, and champions turn back to the party's
  direction (F0304, F0331).
- Lord Chaos' double move starts from his second direction to the party (F0209).
- Before Amiga 3.x and PC 3.4 a step also costs dead champions stamina (F0366).
- The last creature of a generated group gets the first random health (F0185),
  in every edition.
- Creatures that fall and die leave their things where they land, and the sound
  follows one tick later (F0187, F0188). This is for every edition.
- The champions' bars round up on Atari ST and Amiga 2.x, and down on later
  editions (F0287). Only the right mouse button opens the inventory from them.

`m11_dm1_atari12_round_*_real` replays five of these rounds, once straight and
once with a save and a load before every long wait, and compares every tick.
The scripted game with help, on this event list, reaches the end with Lord
Chaos fused on Atari ST, Amiga 2.0 and Amiga 3.6. Nobody has played the whole game by hand.

## Food and water bars on Atari ST and Amiga 2.0, and a knock on Amiga 3.6

- The food and water bars end on the last pixel the original fills on Atari ST
  and Amiga 2.x (PANEL.C F0343, F0344). Firestaff drew them two pixels short.
  Found in frames of an Atari ST save loaded in the original and here.
- A click on a bare wall straight ahead now gives the knock on Amiga 3.6 as on
  PC 3.4 (CLIKVIEW.C F0664). Atari ST and Amiga 2.0 have none.

`m11_dm1_*_panels_real` checks the width on Atari ST and Amiga 2.0, and the knock
on Amiga 2.0 and 3.6.

## Piles of things, shadows in alcoves, empty flasks and green gems

Things that lie on the same spot grew into each other in DM1 Modern: an apple
sank into a cheese, and two flasks became one in two colors. Now the thing that
F0115 draws last covers the others. Black squares of the original drawings no
longer stay under such a pile. Things in alcoves threw their shadow on the wall
below the alcove, and now they darken the shelf. Empty flasks are clear glass
instead of brown. Small things near the party have a shadow that reaches less
far. The white shine of the green gems in the walls looked like bare stone and
is now a light facet, and their rims are no longer black blocks. Looked at on PC
3.4 with software OpenGL: 104 views of every pile in the dungeon without
monsters, 12 alcoves, and 227 views of wall ornaments. CSB has neither fault in
20 alcoves. `dm1_modern_carved_stone_gl` checks that the stone shows through an
empty flask.

## Pictures of carried items

Hands, backpack, chest and pointer show a rendered picture of each object in
DM1 Modern. 192 pictures, one per object icon, shared by DM1 and
CSB and looked up by icon number. Without a file the lit original icon is
shown, as before. See
[the import notes](docs/dm1/tripo-item-import.md#pictures-of-carried-items).
Looked at on the champion page with all 192 in turn (PC 3.4).

## Doors in the side bands, and walls at the edge of a map

Doors in the side bands were blurred, with pure yellow fittings. Now their
source pixels vote on the color of each point, as in the middle view, and yellow
is gold. At the edge of the 32 x 32 grid the stone camera stands outside it.
The shader painted walls there that had no depth, so a door (map 5, 20,31
north), the sparks of a teleporter or a thing showed through them. Those walls
are now in the scene. A single open pixel at the corner of the D1 door frame is
filled. Looked at on PC 3.4 with software OpenGL, 79 views with side doors and
16 from the edge of a map. `dm1_modern_side_marks` checks the gold and the
rivets.

## Whole things in the alcove ahead

A thing in an alcove ahead (F0115, C2548) was cut to the pixels of its original
drawing in DM1 Modern, since only walls, floors and ceilings let a model show
outside them. Thin things lost most of their shape, as the Whip on map 12. The
pixels of the carved niche now count too. Found while closing the joints around
niches and the rune stone of the altar (`roomJoint`), which DM1 and CSB share.
The strip of bare wall above and below the red gem (ornament 47) is five
pixels wide and is now left out like the narrower ones. Looked at on PC 3.4 in
28 views of alcoves and 227 views of wall ornaments, and in CSB for FM Towns in
20 views of alcoves, all with software OpenGL. CSB never cut its things.

## How strongly creatures smell the party's trail

Found by comparing creature movement tick by tick with Dungeon Master 1.2 on
the Atari ST.

- Every 64 ticks (16 while resting) the trail grows weaker, but on PC 3.4,
  Amiga and FM Towns not where the party stands (F0331). Firestaff weakened it
  there too, so creatures lost a trail the party had crossed twice too early.
- The Atari ST editions compare the square but ignore the answer. There the
  whole trail weakens, and each step gives the whole trail the strength of its
  newest square (F0317).

`dm1_v1_champion_needs_pc34_compat_integration` checks both rules.

## Champion names and spell area on Atari ST, Amiga and FM Towns

The same mouse clicks were given to Dungeon Master 1.2 for the Atari ST in
Hatari and to Firestaff, tick by tick, and the whole screens compared. The
choice of four champions in the Hall is now the same in every pixel.

- The leader's name is gold and the other names light gray (F0292). Only the
  PC editions have yellow and gold; Firestaff used those everywhere.
- Before Amiga 3.6 and PC 3.4 the spell area appears when the first champion is
  accepted (F0282), not when the mirror opens (F0280), and the open mirror's
  candidate has no tab there.

`m11_dm1_*_panels_real` checks the colours on PC 3.4, Atari ST and Amiga.

## Three small differences found by random clicks in the PC 3.4 original

The same random mouse clicks were given to PC 3.4 in DOSBox and to Firestaff
from 13 saves (rounds 563-590), and every picture was compared.
The rounds also showed the missing teleporter field beside the party.

- The original VGA driver names register 24 twice and register 23 never in the
  third light row, so one green shade keeps its value from the row shown
  before. Original presentation on PC 3.4 does the same; Modern does not.
- A new leader redraws the names of both champions (F0368, F0292), which wipes
  the damage mark of either one unless the inventory of that champion is open.
- A "JUST GAINED A LEVEL" line and a wall text from the timeline stay for 70
  ticks from the tick that wrote them, not from the tick after.

Game state was the same in every round but 577. There the original waits for a
time that nothing has set before a creature strikes (BUG0_68); the memory held
0, and Firestaff takes the longer wait. The pictures that still differ hold
random specks, a randomly mirrored explosion, or something shown one picture
earlier or later. Nobody has played the whole game by hand.

## Whole explosions beside the party in the side bands

At 32:9 in Modern an explosion beside the party ended in a straight line at
the edge of the view, and one a square ahead had a seam, because the band gave
it another place and size than F0115 (DUNVIEW.C:5915-6137) gives it in the
view. A cut explosion also shrank into a small ball in the part that showed.
The band now uses the anchors of layout item 696, and the drawing knows the
whole box of a cut bitmap. This also holds for the view alone at 16:10.
Looked at on PC 3.4 from zero to two squares ahead, left and right, with fire
and poison. `dm1_modern_effects` compares a cut burst with a whole one.

## Moving water in the modelled fountain

The water of the Medusa fountain moves in DM1 and CSB Modern: rings run out
from the stream through small waves, and streaks run down the stream. Both
shaders use `dm1_modern_fountain_water_gl.inc`, with the numbers of
`tools/add_dm1_fountain_water.py`. A fountain in the view now asks for new
pictures between source ticks, as creatures do. Tests and captures have no
clock, so their water stands still. `dm1_modern_carved_stone_gl` checks that
only the water changes with time and that the same time gives the same
picture, and `csb_v22_gl_sculpt` checks CSB's clock.

Compared from the front and from both sides, two squares away in DM1 (PC 3.4)
and in CSB (FM Towns), with software OpenGL. Not seen in live play yet.

## Every view against the Atari ST original

Dungeon Master 1.2 was started in Hatari with EmuTOS, the party was put on
every open square in all four directions on all 14 levels, and the 25,500
pictures were compared with Firestaff. Creatures and things came from the
memory of the original. Found and fixed (the first three in every edition):

- Two worms, rats or other creatures of that size, side by side and seen from
  the front or behind, were invisible on the squares left and right of the
  corridor. F0115 counts the first cell as 1, Firestaff counted it as 0.
- A wall text with an empty line lost its last row when seen from the side or
  from two or three squares away. F0107 counts empty lines too.
- A thing behind the front of a wall showed beside an alcove on the wall's
  side. Only an alcove seen from the front shows things (F0119 to F0124).
- On Atari ST and Amiga 2.x a hidden door that looks like a wall can carry a
  lever, manacles or a fountain (F0172, F0171). Firestaff left the wall bare.
- There the walls of the two outermost far squares were missing (D3L2, D3R2),
  and things lying there showed although the original leaves them out.
- There the colours of far things, door buttons and the order of the door
  frame's pieces followed PC 3.4, and a creature showed when only its last
  column of pixels was in view.

What still differs is motion between the two pictures, the random specks of
magic fields, creatures on the party's own square, which cannot happen in
play, and one column of the mirrors in the Hall (`TODO-dm1.md`).

## Water in the modelled fountain

The basin of the Medusa fountain is filled and a thin stream runs into it in
DM1 and CSB Modern. The original shows blue-green water there; the model was
dry. `tools/add_dm1_fountain_water.py` adds 912 triangles to the mesh and
paints the broken light on the ripples, since the shader mirrors no room in
them. Looked at from the front, two squares away and along the wall in DM1,
and from the front and the side in CSB on FM Towns.

## Sleep passes quickly

While the party slept, Dungeon Master on PC, Atari ST and Amiga kept the waking
pace of 200 to 240 ms a tick. COMMAND.C F0380:2347 sets the longest wait (G0318)
to 0 until CHAMPION.C F0314:1396-1399 wakes the party, so a tick ends on the first
clock callback: 55 ms on the PC, 20 ms on Atari ST and Amiga
(`M11_GameView_IdleTickIntervalMs`, test `csb_v1_m11_startup_vblank_cadence`).
This follows the source; it has not been timed against the original programs, whose
own work may have made a tick longer on slow machines. Chaos Strikes Back was left
as it was.

## Creatures beside the party in DM1 Modern

In the side views of wide screens the jointed creature bodies took the size of
the nearer square and the floor of another camera, so they were about half as
high as they should be and sank into the floor. They now scale with their
square. Creatures and things on the squares right beside the party (D0L, D0R)
were left out there and now show. In the main view DUNVIEW.C F0125/F0126 leave
a few pixels of such a creature at the edge; carved views show the body there,
in one piece with the side view.

Looked at 24 places with a creature on that square and 16 with things, PC 3.4,
at 1280x360. `m11_dm1_modern_side_fill_real` checks the height of a Ghost there.

## Creatures, missiles and clouds at their own places on Atari ST and Amiga 2.x

These programs keep the places of creatures, missiles and explosions in
graphic 558 and shrink distant pictures to 20/32 and 16/32, not to PC 3.4's
21/32 and 14/32 (DUNVIEW.C F0115, VIDEO.C F0129). Firestaff used the PC 3.4
places and sizes there, a few pixels off. It now reads graphic 558. The
French and German Amiga programs without that graphic keep the PC places.

- A small creature right beside the party is drawn on Atari ST and Amiga 2.x.
  PC 3.4 never draws it.
- In every edition a distant creature loses the pixels whose changed colour
  equals the changed key colour (F0115). Only the Ruster has any.

`test_m11_dm1_editions_square_contents_real` checks all 27 creatures at three
distances pixel by pixel against its own reading of graphic 558.

## Names in an exported PC 3.4 save

Firestaff pads champion names and titles with spaces and wrote them that way.
The original prints up to a zero byte (REVIVE.C F0280), so in DOSBox the name
ran on into the title, over the bars and the party's figures. Names and
titles now end with a zero byte. A champion whose hand was still resting
after a blow is now saved as resting (F0330, F0253); the original let that
champion strike at once.

## The whole screen against PC 3.4

Exported games were opened in DOSBox and in Firestaff, run tick by tick and
compared as whole 320x200 pictures, every fourth tick for 80 ticks. Found and
fixed this way:

- Firestaff drew the POISONED label below a poisoned champion's status box,
  over the dungeon. The original shows it only on the food and water page of
  the inventory (PANEL.C F0345).
- FUSE makes its cloud on the square ahead even when that is a wall. In an
  alcove the original shows it (F0115); Firestaff did not.

Then the same clicks were sent to both programs, from eight saved games on
Levels 9 to 12, and every picture compared. Found and fixed:

- An original save (or an export) got the wall, floor and door ornaments of
  the launched DUNGEON.DAT's tables, read from a wrong place, so levers,
  drains and door fronts were wrong on every level. They now come from the
  loaded game.
- Looking at a thing with the eye showed no description at all on Atari ST
  and Amiga 2.x: their ring is a 32x27 picture and Firestaff insisted on PC's
  26x26. On PC the ring stood three pixels to the left and one too high, and
  the name one pixel too high (PANEL.C F0342, zones C504 and C506).
- The name of the thing in the leader's hand was spaced eight pixels a letter
  instead of six, so long names were cut. It also hides now while the eye is
  pressed (OBJECT.C F0034, PANEL.C F0352).
- The inventory now has its red frames: the mouth of a hungry, thirsty or
  poisoned champion, the eye when a statistic is weakened, and wounded body
  parts. The acting champion's hand has its own frame (F0291, F0292).
- A chest in the action hand stays open in the inventory (F0291:624).
- A dead champion's empty bars were painted over the skull (F0292).
- Things on the nearest squares reached one row below the dungeon view.
- Chosen runes stood one pixel too far to the left on PC.
- The casters' names are hatched too while the party sleeps.
- The overdue stamina bar is drawn when a champion becomes or stops being
  leader or changes place (F0368, F0070).

Random clicks over the whole screen followed, the same in both programs, with
the party, creatures, random numbers and pictures compared. Found and fixed:

- The movement arrows are hatched while an inventory is open, but a click on
  them still moved or turned the party on PC (PANEL.C F0355, G0449).
- An open action menu stays on the screen, hatched, while the party sleeps
  (F0456, F0390). Firestaff showed the three hands instead.
- A chest in the back left corner of a square was mirrored and one in the back
  right corner was not (F0115:4995). The same holds for the two other things
  the original mirrors, and for things on the squares to the left and right.
- The star with the damage of a blow picked other pixels of the picture than
  F0129 does.
- A new message gave the line above it another 70 ticks. In PC 3.4 and Amiga
  3.6 the old line keeps its time (TEXT.C F0047), and on Atari ST and Amiga
  2.x too.
- Opening or closing an action menu draws an overdue stamina bar (F0388,
  F0389).
- A late stamina bar could show its old value again when a thing was picked up
  and put back. Any other redraw now settles it.

A third round used whole actions: walking, fighting, spells, throwing, eating,
swapping things and sleeping, on Levels 3 to 12. Found and fixed:

- After loading a game Firestaff forgot rules of the edition: the green skill
  rows after a new level (F0351), and on Atari ST also the order of
  calculation in F0306 and the throwing fault of F0307. An original save also
  lost the edition's floor sensors and creature timing off the party's map.
- The shield's frame was wiped out around the portrait of the champion whose
  inventory is open (F0292). That portrait is hatched while the party is
  invisible (F0354).
- A full water or food bar was one pixel short (F0344).
- An overdue stamina bar is drawn when the damage star goes away or the hand
  is ready again (F0254, F0253), and for the whole party when a shield or
  invisibility begins or ends (F0293).

The save menu names the drive as each program does: DF0: on Amiga, "PUT GAME
SAVE DISK IN DRIVE A:" on Atari ST (DIALOG.C). Clicks no longer reach the game
behind the session timer's pause dialog.

## Wall slabs and empty corners at 32:9 in DM1 Modern

The stone camera stands behind the party, so the side bands see past the near
end of the walls beside it. Where a passage opened behind the party, the inner
end of such a wall filled up to a whole band as a dark slab. The party cannot
see that passage, so the lit wall now goes on to the edge of the picture
(`lateral_stone_open`). Before and after were compared in 16 places, and 80
places were looked at.

With the party at the edge of a map, the lower corner of a band could stay
empty and show one blue-gray color. The plane behind the grid was too low there
after the warp of the side bands. `m11_dm1_modern_side_fill_real` checks three
such places.

## Lit inventory icons in Modern

Modern replaced some inventory icons with pictures of 3D models. Objects that
share a model became impossible to tell apart: all potions lost the rune that
names them, full and empty waterskins looked the same, and the shields, most
helmets, two crowns and two amulets shared a picture. Weapons stayed flat.

icon_has_own_model in m11_dm1_modern_progressive.c now keeps a model only when
no other object of the type shows it. Every other object uses its original
icon through m11_modern_icon.c, which takes outline and colors from the 16x16
source and adds a rounded, lit surface. The same picture is used for the
pointer. Icons beside a carried object keep their Modern look.

Robes and aketons had turned sideways after their models were rebuilt
(00945ad27b). All 163 object icons of PC 3.4 were compared by eye with the
original inventory, and pages from Atari ST 1.2, Amiga 2.0 and Amiga 3.6 with
PC. FIRESTAFF_MODERN_HUD_SMOOTH=0 keeps the earlier icons.

## Modern creatures without hidden work

The scene shader colored each pixel of the Pain Rat on level 9 about 2.4
times, since its body, limbs and fur overlap. draw_meshes in dm1_modern_gl.c
now finds the depth of creatures and items with a small shader first and then
colors only the surface that shows. With software OpenGL the scene draw of
that view fell from 36 to 25 ms at 1080p; the kept walls were never the
cause. In 120 views of PC 3.4 from all levels 93 are equal byte for byte. In
the others at most 63 pixels differ, where two faces lie at the same depth.

## A menu-started game as an original PC 3.4 save

The save menu's export now writes games that use the 467-slot event list of
the PC program. The file has the original layout: header, global data, 110
active groups, party, events, timeline, portraits and the dungeon, 48,561
bytes. Two genuine saves that were loaded and written again differ from the
originals only in redraw flags and unused bytes. In random play on all 14
levels (42 runs of 1,600 ticks) every exported game loaded and gave the same
file when written again.

Seven exported games (levels 2, 4, 6, 8, 10, 12 and 13) were opened in the
original program in DOSBox 0.74. It accepted all of them. Party, creatures and
random numbers then stayed identical to Firestaff for all ticks compared: 200
on level 10, 120 on the others, and 78 on level 13, where the party dies.

Faults found on the way, all when an original save is loaded:

- Firestaff's own save of such a game was refused after a restart.
- A save was refused when a creature group came from a generator, and lost its
  event list when a generator waited to start again (F0246).
- Creatures 2 to 4 of a group lost their pose, the weight of the held object
  was missing from the leader's load, and the music setting was not restored.
- The game stopped when a wall launcher fired, if the saved missiles in flight
  had gaps in their list. The number in flight was counted wrongly.
- The defence changed if a champion had just punched at nothing (BUG0_54).

`test_m11_dm1_pc34_soak_real` checks the export, the import and the restart
every 200 ticks.

## Mouth held over a chest or scroll

- On Atari ST and Amiga, and in the Modern views, FOOD and WATER now replace
  the chest or scroll only while the mouth is held with an empty hand. They
  stayed after the button was released. Reference: ReDMCSB F0349 and F0350.
  Test: `m11_dm1_*_panels_real`.

## Fast keys outside the PC 3.4 original view

Atari ST, Amiga and the filtered and Modern views keep waiting steps in a
queue of their own. A turn overtook the steps before it, so a route typed
quickly ended in the wrong place, and a waiting step ran one tick late. Keys
now run in the order they were pressed, as soon as the party may move (F0380),
on the same ticks as the PC 3.4 queue. Atari ST and Amiga hold four commands.
Walking into something and entering another level discard the rest (F0357).

On Atari ST and Amiga the stamina bar at the top now also waits for the next
champion redraw after a step (F0325), as on PC 3.4. `m11_dm1_*_panels_real`
and `test_m11_dm1_source_input_order_pc34_compat` check both.

## Thrown things cut off by the left edge in Modern

A torch or staff thrown to the left, partly outside the view, made the
renderer refuse the frame, and the whole dungeon flickered back to the flat
picture while it flew. `m11_dm1_pc34_spell_flight_real` checks it.

## Walls and Modern mode on Atari ST and Amiga

Compared on original media with PC 3.4 English: 560 random places and the 43
wall decorations in Original mode, and the decorations, doors, stairs, pits,
texts, teleporters and floor items in Modern mode. Editions: Atari ST 1.2,
Amiga 2.0 and Amiga 3.6. Fixed:

- Readable wall texts were missing on Atari ST and Amiga 2.x. Their letters
  are graphic 120, and the empty wall behind them is graphic 86 of the wall
  set (F0107).
- Teleporters were grey noise on Atari ST and Amiga 2.x. Their sparks are
  graphic 73, the masks 69 to 72 and the fluxcage 74, in boxes of their own
  (G163, G188). Graphic 76, used before, is the ceiling there.
- Modern mode showed the original picture on these editions. It now draws the
  same stone, doors, stairs, items and creatures as on PC 3.4. Their item
  pictures have empty columns at the sides, which would stretch the models;
  Modern leaves them out.

- Creatures smelled the party through imaginary fake walls on Atari ST, Amiga
  2.x and FM Towns. Only the later editions allow that (F0198).

`m11_dm1_*_panels_real` cover the texts, a teleporter, the Modern surfaces and
an item. Random play in Modern mode on levels 2 to 14 presented all 406
pictures on each edition, with no failure. Differences left as in the
originals: PC 3.4 and Amiga 3.6 show two more far walls at the sides, and
random decorations follow each edition's own dungeon file.

## Combat rules of the older DM1 editions

Atari ST, Amiga and FM Towns used simplified PC rules. The source and the
tables in the original GRAPHICS.DAT files of Atari ST 1.2, 1.3 and Amiga 2.0
(items 559 and 560) give:

- Champions and creatures roll dexterity as F0311 does: load, sleep and chance
  count. Champions hit too easily before, and creatures missed too often.
- Hits follow each build of F0230 and F0231. With 16-bit numbers a slow
  creature needs luck to be hit; darkness and the untouchable dexterity 255
  exist only from MEDIA720 on; Luck counts single, not double (F0308).
- Strength is rolled after the hit, with the weight of any held object, and
  Diamond Edge, Hardcleave and Vorpal Blade have their effects.
- Nine creature types are easier to frighten and the Water Elemental sees
  farther (G0243).
- BLOW HORN, HEAL, CALM and BRANDISH give no experience, and SHOOT gives 9 in
  Atari ST 1.0 (G0497).

In every edition a thrown flask that is no bomb lands with its contents
(F0217); it vanished. The attack of a bow fills one byte and wraps (F0212).

`dm1_v1_native_melee_kernel_pc34`, `m11_dm1_*_pages_real` and
`dm1_v1_throw_shoot_pc34_compat` cover this. Weapon, armour, junk and the other
action tables of those files equal the ones in Firestaff.

Random play (`test_m11_dm1_pc34_soak_real` with `FIRESTAFF_SOAK_MD5`), with
saving, loading and the safety net, ran 84 games of 1,500 ticks on all 14 levels
with each of Atari ST 1.2, Amiga 2.0 and Amiga 3.6 without a stop or a
differing save.

## Playing DM1 with mouse and keyboard in the real program

Tried by hand-like clicks in the `firestaff` program, from the entrance to a
champion, a spell, sleep and a saved game, with PC 3.4, Atari ST 1.2, Amiga 2.0
and Amiga 3.6. Fixed:

- Resume at the entrance opens the latest saved game on every one of them. It
  started a new game on Atari ST and Amiga 3.6 and stopped Amiga 2.0. Without a
  save it does nothing, as in the original.
- Leaving the program no longer replaces the remembered save with the one from
  the launch before, in any game. Continue opened an old game, or none.
- Atari ST and Amiga saves have their own file
  (`firestaff-dm1-classic-dm1save.sav`). They and PC saves cannot open each
  other, and one replaced the other.
- PC: the save menu showed nothing when opened from a champion page. Ctrl+S
  saves too; the original has only Alt+S there.
- Atari ST and Amiga: a click between the boxes of an open champion page dropped
  the held object on the hidden floor. F0355 replaces G0448 with G0449 there.
- Every edition: the bonus of a ROS, KU, DANE or NETA potion was lost when the
  champion put on or took off an object before the next recovery step (F0331).
  F0349 and F0299 change the same `Statistics` array in the original.
- Continue in the launcher, clicked with the mouse, opens the latest PC save and
  the game takes clicks at once. A chest can be taken from the floor, opened and
  emptied by mouse on PC 3.4 and Atari ST 1.2.
- Amiga 3.6, and CSB 3.x on Amiga: with two sounds playing, a third one held the
  whole game until an earlier one had ended, up to several seconds. F0709 sends
  ADCMD_FINISH without ADIOF_SYNCCYCLE, which cuts the quieter sound off at once.
- Atari ST and Amiga: Escape freezes the game (C147), and a click or Escape
  goes on. F1 to F4 open the champion pages. The I key opens the food page and
  nothing before there is a champion. The disk, sleep and close pictures react
  on their whole area (G0449), and the mirror page hides them.
- Atari ST and Amiga: the mirrors in the Hall of Champions are drawn. The
  entrance and credits have their own colors (G0019, G0020).
- Sleeping shows the original's black page with WAKE UP, and a click in the
  view wakes the party on Atari ST and Amiga.
- Dialogs name the edition's own version, such as V2.0.

`m11_dm1_*_pages_real` and `m12_quick_resume_gate` cover this, except the
entrance colors and Resume, which were checked in the running program only.

## Champion portraits in DM1 Modern's mirrors

The 24 portraits in the Hall of Champions no longer show the squares of the
source page. The shader follows up to seven colors around a pixel instead of
four, blends them more softly inside the portrait box of DUNVIEW.C F0107, keeps
the stone grain off the glass there, and paints the one red and the one yellow
of the palette calmer. Checked by drawing all 24 mirrors.

## Slime, puddles and grates on the floor in DM1 Modern

The colored floor marks were flat green, blue and orange. The shader now reads
blue as a dark puddle with a faint sheen, green as wet slime and brown as rusty
iron, and lights them more two and three squares away, so they stay visible.
Checked on the 142 places of the level-by-level list whose original picture has
color in the lower third; the distance light was then tuned on six of them.

Slime on a wall (G283, G284, G325, G326) had the emerald green of the gems and is
olive now, like the slime on the floor. Seen in a drain two squares ahead; G325
and G326 were not drawn in a test view.

## Arrow keys and WASD in PC 3.4

The original only moves the party with the keypad (COMMAND.C G0459), and since
Firestaff reads that keyboard list the arrows, WASD, Q/E, Home/End and the
player's own movement keys did nothing in the PC game. They now press the
matching keypad key, so queue, speed and the open champion page work as with
the keypad. Letters still write names, and Alt with an arrow still moves the
mouse. One press is one step, as in the original. Tried in the real program
with the English files; `m11_dm1_raw_keyboard_pc34_compat` checks the table.

## Locks, gems and mirrors in DM1 Modern

The pure palette colors that were left on wall fittings are gone. The red shade
of gold and copper plates and their keyholes is dark bronze, green and blue
stones are emerald and turquoise, and the champion mirrors look like glass, also
from the side. Portraits keep their colors. Side walls next to an opening had
a strip of streaks one source pixel wide at their corner, from the change that
straightened the corners; it follows the wall now. A monster hidden behind a
wall beside the party no longer throws its shadow on the front of that wall: the
source page shows that wall nearer than the mesh of the grid does. Checked by
drawing the 359 places of the level-by-level comparison again, and the 74 with
shadows a second time.

## The Power Gem in DM1 Modern

The amalgam on level 14 (G371 to G376) was a flat drawing in orange and brown.
Its veins now have a round section, from the distance to the black hole around
them, with folds where the graphics are dark red, and they shine like copper. The
gem is a ruby that lights the metal around it. The palette of the second row
draws the gem brown, so it is found by its place in that palette. Three squares
away the original shows no gem, and Modern shows none either. Known limit: only
PC 3.4 numbering of the graphics is recognised.

The colors inside every wall fitting now vote on their edges, as the outlines
already did. Locks, bars and shackles no longer show the squares of the page.

## The top of the screen and attacks without damage in other DM1 editions

- Atari ST and Amiga show the damage picture over a champion's name or, with
  the champion page open, over the portrait, at the places of F0320. They
  drew it at the PC 3.4 place or not at all. In every DM1 edition it now goes
  after five game ticks (event C12); it followed the drawing speed before.
- Champion names start one pixel inside the box everywhere (F0292). Short
  names stood too far right outside PC 3.4 English.
- The German and French Atari ST and Amiga editions say "ZU WEIT WEG",
  "MEHR MUNITION", "TROP LOIN" and "SANS MUNITION" (F0385). In the other
  editions the two messages follow the interface language.

The status boxes, runes, action menu, arrows, champion pages and rest screen
were compared with PC 3.4 in 21 situations on Atari ST 1.2 and Amiga 3.6. What
still differs is in the graphics files of those editions. The
`m11_dm1_*_panels_real` tests cover the three changes.

## Walls, colours and switches on Atari ST and Amiga

Compared picture by picture with PC 3.4 on original media:

- Small switches on a front wall could not be pressed on Atari ST and Amiga
  2.x, because the click area came from another table. It now follows the
  place where the ornament is drawn (F0107, F0377). On Amiga 3.6 some of
  these switches were invisible; it now uses its own layout (item 696).
- Random alcoves, marks and floor grates stood on the wrong walls. F0169
  works in 16 bits on Atari ST and Amiga as on PC. Atari ST and Amiga 2.x
  have no random alcoves in imaginary walls.
- Creatures take the map's own two colours on Atari ST and Amiga
  (F0093/F0695). The darker light rows of Amiga 2.x were black there. PC 3.4
  used the IIgs table for colour 9 and 10 at distance 3 and now uses its own.
- Atari ST switches palette at scanlines 31 and 170 (MAIN.C E015), so the
  top and bottom of the screen no longer darken with the dungeon.
- Amiga 3.6 draws the whole dungeon view with the PC 3.4 layout, which its
  file repeats exactly. The right door post is mirrored, the outer walls,
  floor grates and stairs stand in place, and magic footprints show.
- On Atari ST and Amiga a held object is dropped, not thrown, before a closed
  imaginary wall, and the last drawn object in an alcove is the one taken.

`m11_dm1_*_panels_real` presses a switch and empties an alcove in each
edition, and `m11_dm1_amiga36_view_real` compares five views with PC 3.4.
Of 7,804 views about 1,200 still differ between Amiga 3.6 and PC 3.4: its
maps 0, 5 and 10 are one square wider, which moves the random marks, its
creature pictures are cropped closer, and teleporter fields are random.

## The champion page on Atari ST and Amiga

The inventory page lacked much of what PC 3.4 shows. Atari ST and Amiga 2.x
now show FOOD and WATER (their word pictures are padded to 16 pixels, so the
page refused them) and POISONED at its own height. Atari ST, Amiga 2.x and
Amiga 3.6 now outline empty body slots, show wounds there, put the open
champion's portrait in the status box, open the chest or scroll in the action
hand at once and after the eye is released, hatch the movement arrows, and
blank the disk, sleep and close controls while a mirror's champion is shown
(F0291, F0292, F0347, F0354, F0355, F0456). Atari ST hatches the other half of
the checkers (VIDEO.C F135). `m11_dm1_*_panels_real` checks this on original
media, with Atari ST German and French added. FM Towns and Apple IIgs keep
their own pages and were not checked.

## Eating on Atari ST, Amiga and FM Towns

Eating showed each of the four mouth pictures for eight game ticks, while the
game went on and the swallow sounded at once. PANEL.C F0349 stops the game,
draws each picture and waits eight VBlanks (F0022), then plays the sound.
These editions now do the same, at 50 VBlanks a second (60 on FM Towns, which
is untested). `m11_dm1_*_panels_real` eats an apple in each edition.

## Changing marching places on Atari ST, Amiga and FM Towns

Only PC 3.4 let the player move champions within the party by the icons in the
upper right corner (COMMAND.C C125..C128, F0070). Atari ST, Amiga 2.x, Amiga
3.6 and FM Towns ignored those clicks and drew the icons in joining order.
They now lift an icon on one press and place it on the next, or by dragging.
Atari ST and Amiga 2.x use their fixed boxes, which start at X 274, and drop
the icon untouched when the pointer leaves them (BASE.C F0071). Checked on
Atari ST 1.2, Amiga 2.0 and Amiga 3.6 (`m11_dm1_*_formation_real`); there is
no FM Towns media to check with. Apple IIgs is outside the source used here
and still ignores the clicks.

## The death of the party on Atari ST and Amiga

These editions showed a plain "GAME OVER" box. They now run the original's
screens (STARTND2.C F444, ENDGAME.C F0444): the scream over the last dungeon
picture, THE END, the restart button when a game has been saved or loaded, and
the credits. Atari ST waits 599 VBlanks at the button and fades in 8 steps;
Amiga 2.x fades two colour levels at a time; Amiga 3.6 takes the button texts
from its own language table and has a quit button. The restart loads the game
that was last saved or loaded. DM1 1.x on Atari ST never leaves the credits;
Firestaff returns to the menu on a click. CSB and DM1 share this code. Tests:
`m11_dm1_*_loss_screens_real` (Atari ST 1.2 English and German, 1.3 French,
Amiga 2.0, Amiga 3.6 in three languages). FM Towns has the same screens in the
original, but still shows the box here: there is no media to check it with.

Amiga 3.6 drew the dungeon with the PC's VGA colours. It now uses the Amiga
palette rows (DATA.C G0021, MEDIA425), like Amiga 2.0.

## Fireballs and thrown things on Atari ST and Amiga 2.0

A new game started from Atari ST or Amiga 1.x/2.x media had no free records
for flying things and explosions. A fireball took the mana and never
appeared, and a thrown item could not fly. LOADSAVE.C F0434 (STARTND2.C F434)
adds spare records to a new game. The sixteen numbers stand at the end of
graphic 559 on the Atari ST 1.2 and Amiga 2.0 disks and equal those of PC 3.4.
FM Towns now gets them as well, but that has not been tried on its media. The
event list has the original's size in all these editions too.
`m11_dm1_*_panels_real` casts a fireball in each edition.

## Panels around the dungeon view in every edition

- In all editions the spell area went black after a spell that was cast while
  an attack menu was open, and stayed black until the champion could act
  again. CASTER.C F0394 and MENUS.C F0387 always leave both areas on screen.
- Atari ST and Amiga 1.x/2.x store the pictures of the champion panels with
  rows padded to 16 pixels. Firestaff refused them, so those editions had no
  status boxes, bars or party icons, and no damage pictures. The Amiga had no
  attack menu either. The damage pictures now use the boxes and text places
  of graphic 560 (MENUS.C F0385, Atari ST release).
- An original Amiga save now brings the four portraits it holds. Without them
  the status boxes stayed away.
- The spell area is open when the first champion joins (REVIVE.C F0282) and
  after a game is loaded (START.C F0457). Before, one had to click it first,
  except in a new PC 3.4 English game.
- "RESURRECTED" and "REINCARNATED" now appear in the message area of the
  other editions as well.

`m11_dm1_*_panels_real` checks PC 3.4, Amiga 2.0, Amiga 3.6, Atari ST 1.2 and
an original Amiga 2.0 save.

## Wall texts at a distance in Modern

F0107 (ReDMCSB DUNVIEW.C) draws a text as a scribble unless it is on the wall
ahead. Modern smoothed that scribble into gray blobs. The carved stone now
shows the text itself, cut into its wall face in perspective. Compared in 24
original views with texts ahead, beside and behind a teleporter. Sparks of a
teleporter in front of an alcove or a fitting now glow like the others.
`dm1_modern_carved_stone_gl` and `m11_dm1_side_creatures_real` check it.

## Champions without mana keep the status boxes

As soon as a champion with no mana joined, such as Halk, the status boxes, names,
hands and party icons of the whole party disappeared from the top of the screen.
A maximum of 0 mana is now accepted, and that champion shows no mana bar
(CHAMDRAW.C F0287:307-346).

## Spells behind creatures in the side views

A creature or item in the wide Modern side views hides the part of a spell,
explosion or thrown thing behind it. As in F0115 (ReDMCSB DUNVIEW.C), a spell
covers the creature on its own cell and an explosion covers its whole square.
`dm1_modern_side_marks` and `m11_dm1_pc34_spell_flight_real` check it. The rays
of an explosion no longer meet in a small star.

## Creatures beside the corridor

Creatures one square to the side were drawn in the middle of the view, or not
at all, in Original and Modern. F0115 (ReDMCSB DUNVIEW.C) shifts those lanes by
100 pixels, and layout item 696 of the PC 3.4 GRAPHICS.DAT holds the shifted
points as zones C3200 to C3394. `dm1_viewport_3d_c3200_creature_cell_zone_point`
returns them for all 13 squares. Each member now stands on its own cell
(F0176), and the edge of the view cuts it.

- Side doors at D3, items and creatures behind the corner of a nearer wall are
  no longer skipped. Things that such a wall hides completely are not drawn.
- `m11_dm1_side_creatures_real` checks four original views.

## Every object on a square is drawn

A square with more than four objects showed only the first four, so the others
could not be seen or picked up. The view now draws the whole chain, up to 64
objects, as DUNVIEW.C F0115:4826-5090 does. Found while playing Theron's Quest,
which uses the same view.

## Doors in the lanes beside the party

Closed doors without an ornament are drawn at D1L, D1R, D2L and D2R again, and
all doors at D3L and D3R (F0111). `dm1_v1_side_door_zone_blits_pc34` places them
by the layout zones C3700 to C3809 of GRAPHICS.DAT. The panels at D2L and at D1L
and D1R moved by a few pixels to the original places.
`test_m11_dm1_modern_side_fill_real` checks four of them on the original maps.

## DM1 and CSB Modern doors and footprints beside the view

The [wide side views](docs/dm1/DM1_MODERN_ULTRAWIDE.md) of DM1 Modern show door
buttons (F0110) and magic footprints (F0108). CSB Modern gives doors beside the
view [jambs, a lintel and a button](docs/csb/MODERN_CARVED_STONE.md#shader).
The handrails around a party that stands on stairs have [real depth](docs/dm1/modern_carved_stone.md#stairs-and-alcoves-with-real-depth) in DM1 Modern.

## Original PC 3.4 saves go on as in the original

Saves made in the original PC 3.4 English game were resumed both there and in
Firestaff, and compared tick by tick: random numbers, health, stamina, mana,
wounds and every creature on the level.

- A resumed save uses the original's own event list, so events keep their
  order (TIMELINE.C F0234).
- Loading starts the creatures of the party's level afresh, as F0003 does
  (NEWMAP.C, BUG0_63), without entering the level a second time.
- Creatures that fought when the game was saved keep their places. The saved
  array has holes (GROUP.C F0184), which the import now skips.
- An event for a creature group that is gone no longer refuses the save
  (GROUP.C F0209:1911-1914).
- Light, invisibility and shields under way no longer send the game back to
  Firestaff's own event list, whose order differs.
- The scent trail comes back. The export writes its two indexes where the
  original keeps them.
- A dead champion keeps the wounds (CHAMPION.C F0319 leaves them).
- 2026-12-31: saves made while a door opens, a poison cloud burns, a potion
  shield is on one champion or a party shield runs also go on like the
  original for 60 to 200 ticks, with doors, clouds and shields compared too.

## DM1 actions, blows and doors follow the original

- 2026-12-31: ZO on a door leaves the open-door explosion and no longer plays
  a thud (PROJEXPL.C F0217:485-490 breaks instead of returning). Also in CSB.
- 2026-12-31: the scripted game without any help plays again from New Game to
  the first Gold key on map 3. The party strikes and steps away, never into a
  dead end, and companions in reach strike too. The Matrix Gold, map 3
  arrival, Apple, first supply and first Gold checks pass.
- 2026-12-31: more differences found by running PC 3.4 beside Firestaff.
  THROW gives the action hand back, a potion spell without an empty flask
  keeps its runes, creatures with Defense 255 cannot be hurt in melee, a
  walk into the edge of the map hurts, and creatures react to blows and bumps
  at the original pace.
- The action area shows the damage, CAN'T REACH and NEED AMMO pictures, and
  its icons rest until the next tick (MENU.C F0385, F0390). An open action
  menu still works after a spell.
- Door buttons use the small PC 3.4 picture (graphic 453) and its places.
  A party in a doorway sees the frame beside it (graphic 86), and doors to
  the side have the original's posts, lintels and pit edges.
- The Thieves Eye opens a hole through walls and doorways (graphic 41).
- Modern's side views no longer go missing when a creature or an object is
  hidden behind a wall in the main view.
- The movement keys rest while an inventory is open (PANEL.C F0355).

## DM1 creatures and missiles treat the party as PC 3.4 does

- 2026-12-30: found by running the original beside Firestaff. A creature with
  the party to its north-west now turns north or west (F0228). Sight is
  compared as an unsigned word, so darkness and Invisibility do not hide the
  party in this edition (F0200). A wound to the head, torso, legs, feet or
  hand now weakens that part and no other.
- Stepping past a missile lets it hit the party (MOVESENS.C F0266), and the
  rear rank of a group that moves is checked as well. A creature that a
  teleporter sends back to its own square no longer stops the game.
- Modern and filtered modes run the menu's games on the same event list as
  the original picture, with the original loss screens and RESTART THIS GAME.

## Original DM1 saves keep the whole champion

- 2026-12-30: resuming a PC 3.4 or Amiga save restores Luck, the lowest value
  of every statistic, the sixteen hidden skills, temporary experience,
  shields, the last attack and movement times, chosen runes and the object in
  the leader's hand; PC 3.4 also the random number. The Atari ST import
  gained Luck. Checked with an artificial PC 3.4 save.

## Modern jointed creature bodies

The OpenGL renderer draws 25 DM1 creature types with [jointed bodies](docs/dm1/modern-creature-skins.md)
made from written descriptions, with looping walks and strikes. The Black
Flame and the Materializer are glowing volumes. Bodies cover the wall
fittings and floor marks behind them. The Ghost and the Giant Wasp's wings
are translucent, the Demon strikes with tentacles, the Rock Pile shows its
eye and six arms, and the Ruster has a forked tail. The Water
Elemental is translucent in DM1 and CSB, and waves run over it, the Swamp
Slime and the Screamer. Poses follow Original: the Rock Pile hides as a heap,
the Water Elemental rises from a pool, the Wizard Eye has eyelids, and seven
creatures have jaws that open.

Fifteen bodies were replaced on 2026-12-31 and 2027-01-01 by a second model with a
stricter description: Giant Scorpion, Swamp Slime, Giggler, Pain Rat, Ruster,
Trolin, Giant Wasp, Demon, Lord Chaos, Mummy, Stone
Golem, Red Dragon, Hellhound, Oitu and Screamer. They were checked at rest and in the strike in the games where
they occur, in software OpenGL only.

## DM1 Modern speed at 4K and ultrawide

Side views skip hidden columns and expensive redraws at rest. [FSR 1](docs/dm1/modern_display_scaling.md#fsr-1)
is an optional Scaling filter that lets the scene shrink to 4×. The same page has
the first frame times with active side views. While the party stands still,
the renderer [keeps the finished dungeon](docs/dm1/modern_display_scaling.md#kept-dungeon)
and redraws only creatures, items and their shadows.

## Modern stairs and alcoves in 3D

Stairs and alcoves have [real depth](docs/dm1/modern_carved_stone.md#stairs-and-alcoves-with-real-depth)
in the main view and the side views. One shader file follows the view ray
into them.

## Modern carved stone and torchlight

DM1 Modern walls, floors and ceilings use [carved stone](docs/dm1/modern_carved_stone.md)
that follows the PC34 wall frames, with one warm party light. Stairs, pits,
distant door frames, doors, handrails, wall fittings and floor plates use
matching materials. All creature groups stand in this dungeon as models.

## Worn surfaces for plain DM1 items

Armour, helmets, shields, boots, keys, coins and tools with flat colours get
[baked wear](src/engine/dm1_modern_weathering.c) in Modern mode. Jerkins, robes
and mail shirts lie folded on the floor. The [object review](docs/dm1/modern-object-visual-review.md#worn-metal-and-leather)
records the new scores.

## Modern floor weapon models

All 46 DM1 weapons have [floor models](src/engine/dm1_modern_weapons.c) in
Modern mode. They share 27 [baked Tripo models](docs/dm1/tripo-item-import.md#textured-floor-weapons). The [object review](docs/dm1/modern-object-visual-review.md#floor-weapons)
records the source comparison and the remaining gaps.

## DM1 draws each square as the original does

- 2026-12-30: the PC 3.4 English view paints every square from far to near, as
  DUNVIEW.C F0115 does, with no visibility test of its own. Creatures show
  through the holes of a closed grille, each member of a group stands at the
  point of its own cell, and an image that crosses the edge of the view is
  cut instead of dropped. The [cell order](src/dm1/dm1_v1_f0115_creature_order_pc34_compat.c)
  covers all 195 creature points in GRAPHICS.DAT item 696.
- Plain gates and grilles to the left and right, and distant doors beside the
  corridor, were never drawn. The two halves of a sideways door showed the
  wrong part of the picture (F0111:4320-4325).
- Fireballs and harm spells are drawn in every visible square, not only
  straight ahead and to the right. A missile just beside the view is not
  counted as a missing picture.
- Checked on the original files by `m11_dm1_pc34_f0115_draw_real`. FM Towns
  keeps the older group plan. Modern mode shows thrown things as models in
  every lane.

## DM1 saves the whole game

- 2026-12-30: Save game, F5 and save-and-quit failed in every game started
  from the menu. They now write a [complete save](include/memory_world_snapshot_pc34_compat.h):
  party, creatures, doors, objects, missiles, timers and random numbers. The
  previous save is kept as `.bak` and used if the new file is damaged. The
  menu's Continue, the save list and RESTART THIS GAME after death read it.
- A missile through an open door, and a creature stepping into a square where
  another had just been hit, no longer stop the game for good. Several
  explosions at once no longer slow it to a crawl.
- Checked with the original files by saving and loading on all 14 levels, by
  a random-play test and by saving, dying to a Mummy and restarting.

## DM1 runs from New Game to THE END

- 2026-12-30: a scripted run through the
  [assisted full-ending profile](docs/dm1/dm1_pc34_assisted_full_ending.md)
  recruits the party, collects every key and gem, builds the Firestaff, traps
  Lord Chaos and plays the whole end animation. It uses the original files and
  the same event list as a game started from the menu. It tops up health,
  stamina and mana; it is not a person playing.
- Falling or being teleported onto a creature removes it completely and drops
  what it carried (MOVESENS.C F0267:813). It was left half removed before,
  which could stop the game for good some minutes later.
- Loading, saving and busy fights cost less time per step.
- Creatures follow the party's scent trail again (GROUP.C F0201:1447). The whole
  trail was thrown away as soon as one step had strength 0, which is normal in
  the original (MOVESENS.C F0267:782, CHAMPION.C F0317:1501-1519). Atari ST
  saves with such a trail also load.
- An event that cannot be carried out no longer stops the game for good. The
  game goes back to a copy from the last few seconds, says so in the message
  area and plays on. The copies are kept in memory, not on disk.

## DM1 creatures, projectiles and mirrors follow the PC 3.4 source

- 2026-12-30: Creatures (GROUP.C F0202-F0209) animate while they wander,
  notice the party sooner, attack when they bump into it, turn on delayed
  moves and react to being hit by a missile. Ghosts pass closed doors,
  levitating creatures cross pits, tall creatures need a high enough door,
  and Lord Chaos can move two squares. Lone creatures centre and dodge.
  A creature that changes corner before a melee attack only takes a free one
  (F0209); two could share a corner, where missiles missed them.
- Projectiles (PROJEXPL.C): half-square creatures are hit where they stand,
  impacts make their explosion and thud sounds, flight continues through
  chained teleporters, and defence 255 takes no damage. Poison clouds alarm
  survivors, and Harm Non Material only hurts a Zytaz that is attacking.
- Mirrors (REVIVE.C): the first champion starts the movement clock, opening
  a mirror closes the attack menu, cancelling closes the spell area, and a
  title cannot start with a space.
- The stairs key runs the same sensors as walking, and several wall sensors
  in one cell see the hand as each of them leaves it (F0275).
- With an attack menu open, clicking the right part of an attack no longer
  opens another champion's menu (CLIKMENU.C F0371).
- Checked against the original PC34 dungeon by
  `m11_dm1_pc34_source_side_effects_real` and by the new
  `dm1_native_group_projectile_rules`. About 40 outdated tests were repaired.

## DM1 side effects of slot, rope and viewport controls

- 2026-12-30: The status boxes' hands and the drop key now share the
  inventory's CHAMPION.C F0299-F0302 effects: modifiers, torches, scrolls
  and the open attack menu. Moving a staff between routes no longer leaves
  maximum mana too high or too low.
- CLIMB DOWN enters MOVESENS.C F0267 itself. Departure and arrival sensors,
  scent, the landing square's group and the F0003 map entry now run, so
  creatures on the new level wake up. F0330 stamps the departure map while
  that entry is pending.
- A held object can be thrown or dropped through a closed illusory wall
  (CLIKVIEW.C F0377:404,452-512). A painted floor object under a
  non-levitating creature stays put (F0373:99-116).
- `m11_dm1_source_side_effects_pc34_compat` covers these with constructed
  data. `m11_dm1_pc34_source_side_effects_real` repeats them in the original
  PC34 English dungeon: a staff, six pits, four fake walls (one illusory)
  and a floor item under a creature on map 1. The same test fails on
  07e5a9c8. It places the party and items by hand, so it is not
  natural-play evidence.

## Modern smooth HUD

DM1 Modern enlarges the original HUD page with reconstructed contours
instead of repeating a 2x EPX image. The arrangement, text and colors come
from the source page. F0136's disabled checkerboard is shown as a dimmed
box. Pages over the viewport, including F0351's resurrect and reincarnate
panel, bypass the 3D scene that previously covered them. Original PC34
pages pass at 1280x800 and 3840x2160 with the CPU scene. Original mode
retains exact palette colors. See
[display scaling](docs/dm1/modern_display_scaling.md#smooth-hud).

## Modern model quality audit

The [quality report](docs/dm1/modern-model-quality.md) scores all 27
creature meshes and 76 static object imports against seven criteria.
It records source comparisons and visual limitations. No model earned 100.
The review corrected the Screamer Slice, Worm Round and Dragon Steak
geometry assignments. The [Tripo trial](docs/dm1/tripo-mummy-quality-trial.md)
remains a private candidate pending cleanup and rigging.

## Editable Modern creature rigs

All 27 default creature meshes have [editable GLB rigs](assets-v2/creatures/modern3d/generated-rigs/README.md)
with Idle, Walk and Attack clips. The [native rig adapter](docs/dm1/modern-creature-rigs.md)
shares their bindings and preserves source motion with corrective deformation.
The 27 exports passed glTF validation and all 81 sampled Blender clips
passed coordinate checks. Some clips depend substantially on corrective
shapes. Photorealism and all directional forms remain unverified.

## Native creature palette ownership

PC34 D2/D3 creature draws now use the map's ordered F0093 replacements.
The [palette audit](docs/dm1-creature-palette-audit.md) records the source
rules and the remaining Modern material mapping gap.

## Local multi-view creature review

The [Bob review guide](tools/bob/README.md#dm1-creature-view-and-palette-review)
documents original pose availability and edition-specific palettes. The local
comparison tool reports per-view silhouette overlap and optional unlit linear
RGB error. Its synthetic tests cover palette replacement and transparency.
These measurements do not establish photorealism.

## Modern Dragon breathing

Bound the skull and lower jaw to two editable joints. The
[motion audit](docs/dm1/modern-creature-motion.md) compares all 27
meshes and records the distinction between baked and joint motion.

## Modern Red Dragon

Refitted the lowered snout, braced paws, hocks and sweeping tail.
The rear scales carry a brighter red stripe. The [map 13 measurements](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#red-dragon-anatomy-and-palette)
cover all four native views and both replacement colours across six
light tables.

## Modern Animated Armour

Refitted the legs, helmet, arms and paired swords using G643–646.
The [map 11 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#animated-armour-fit-across-g643646)
covers 21 poses across three distances and checks the active PC34
palette entries for the diagnostic light level.

## Modern PC34 creature references and Skeleton

Checked all 87 archive slots and [mapped 86 usable images to 27 models](docs/dm1/modern-creature-views.md).
Adjusted the Skeleton’s shoulders, sword and shield across four poses.
The [map 9 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-skeleton-projection)
shows improved silhouette overlap in all six D1 cases.

## Modern Materializer spark spacing

Adjusted 62 sparks along the five Bob coils. Both
[map 11 profiles](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-materializer-projection)
improved at D1–D3. The core geometry stayed unchanged.

## Modern Ghost fingers

Reshaped all eight Bob hooks around the existing Tripo eyes. The
[map 3 masks](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-ghost-projection)
improved at D1–D3 in both poses and reflections. CPU and OpenGL
agreed in all twelve views.

## Modern Water Elemental surge

Separated the five jets and widened the middle of the G652 surge.
The [map 10 checks](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-water-elemental-projection)
improved at D1–D3 in both reflections. The G651 pool is unchanged.

## Modern Couatl profile

Raised the neck and tapered the upper coil in the Bob profile. The
[map 4 comparison](docs/dm1/modern_couatl_bite.md) improved at D1–D3
and in both G624 reflections. The CPU and OpenGL masks agreed.

## Modern Giant Wasp claws

Curved the [six pale claws](assets-v2/creatures/modern3d/bob/README.md#giant-wasp-g639g642)
around their toe joints. Bob verified closed geometry in four poses.
The native mesh test checks the bend at rest and during the strike.

## Modern Red Dragon eyes

Shaded the [two lenses](assets-v2/creatures/modern3d/bob/README.md#red-dragon-g665g668)
on the posed mesh. The map 13 fireball and five isolated views passed
on CPU and offscreen OpenGL. The rear frame was byte-identical on both.

## Modern Vexirk spell reflections

Baked [G630 arc lighting](assets-v2/creatures/modern3d/bob/README.md#vexirk-g627g630)
on the raised sleeves and hood. Both map 8 single casts passed on CPU
and offscreen OpenGL in the original encounter and with controlled
bright lighting. G627 and G628 frame captures remained byte-identical.
The separate door 132 walk still needs verification.

## Modern Stone Golem relief

Fitted eight [stone ledges](docs/dm1/tripo-creature-import.md#stone-golem-id-9)
across the chest and back. Verified the controlled PC34
views on CPU and offscreen OpenGL, including the reflected profiles and
strike. Bob verified the emitted mesh in five poses.

## Modern Mummy cheek wrap

Fitted a [diagonal linen turn](docs/dm1/tripo-creature-import.md#mummy-face-and-linen)
under the sockets and over the bridge. The mesh checks cover its slope
and depth through the strike. The combined figure has 5,460 triangles.

## Modern Mummy torso wraps

Reshaped four [Bob linen turns](docs/dm1/tripo-creature-import.md#mummy-torso-wraps)
to follow the broad torso within the existing 5,448 triangles. Verified
the generated mesh in five poses and the PC34 torch encounter, sidesteps,
threshold, trio and grate on CPU and offscreen OpenGL.

## Modern PC34 puddle reflections

Both presenters check [G438](docs/dm1/modern_planar_water.md) against
the actual floor writer and current frame. The two clear approaches
to map 0 (16,17) passed the focused CPU and offscreen OpenGL checks.
Each changed 2,440 fragments before postprocessing, all on the blue
surface. The north-facing approach to (4,10) also passed. All 448
output pixels of the G526 apple matched the dry reference. The
opposite approach now reflects all 2,896 blue fragments. The G525
cheese stayed hidden behind the wall, with 1,264 identical output
pixels in the fixed-camera comparison.

Map 1 (24,29) facing east passed two teleporter phases over the G498
chest. All 2,544 chest and field pixels matched the source EPX output
while the 2,896 blue water fragments reflected the room.

## Modern direct PQ output

Metal now gets tightly packed HDR10 upload rows. A Vulkan probe
emulating SDL Metal's upload stride reproduced the second-row
readback failure and passed the original pixel checks after the fix.

AUTO now negotiates HDR when the launch window has active HDR,
valid SDR white and headroom above 1. The offscreen PC34 GPU probe
reproduced the G630 cast with both automatic selection and explicit
PQ. Each produced 1,685 samples above reference white. Software,
explicit SDR, forced renderer and unsupported surface checks passed.

The [SDL GPU path](docs/dm1/DM1_MODERN_HDR_DISPLAY.md#direct-pq-output)
packs the finished Modern frame and side views into 10-bit BT.2020
with ST 2084. The transfer and gamut vectors passed. Vulkan readback
preserved all test colours. Simulated HDR support on a real SDL GPU
renderer covered startup on SDR, temporary capability loss and recovery.
The CPU encoder reuses identical rows and preserves upload padding.
Physical HDR10 output
and mastering metadata remain open.

## Modern HDR display

[Linear output](docs/dm1/DM1_MODERN_HDR_DISPLAY.md) preserves
scene highlights in FP16 while keeping interface colours at SDR white.
The GPU returns a second linear image for adaptive progressive scenes.
The map 8 Vexirk cast preserved highlights at 4×, 8× and 12× canvas
scales with simulated headroom. CPU and GL side bands now preserve
linear highlights on the map 0 test. Opted-in Direct3D and Metal
renderers can retain linear output on SDR at startup. Simulated
SDL properties cover HDR activation, loss and recovery. Physical display validation
remains open.

## PC34 Hall full-screen RGB

The [PC34 mouse replay](docs/parity/DM1_PC34_DOSBOX_HALL.md) matched
52 full DOSBox-X frames from the initial Hall pose through Iaido's
resurrection, a turn, six steps and six wall collisions. The stamina
bar retains its last drawn value as movement spends stamina between
champion redraws. The small damage indicator covers the name for
five ticks and the final idle frame shows the name again.
A second run matched four complete champion rows and two Hall
frames when opening inventory before and after damage. The large
indicator appears only when the inventory is open as damage lands.
With the recorded DOS random state set before F0280, a third run
matched both recruitment draws, four full inventory screens including
food and water, and two full Hall frames. Normal seeding is unchanged.
The inscription at (8,4,S) uses
the English PC34 wall crop and placement from M712 and C735.
All 64,000 pixels matched in each frame. The route starts with native
party coordinates. The original turn command checks remain separate.

## PC34 Dragon profiles from the west

The [map 13 profile checks](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#dragon-profiles-from-the-west)
cover the two orientations of G666, G925 and G924. Modern keeps
the 3D Dragon visible while preserving G297 on the left wall and
both floor items in the distant view.

## PC34 centred Lord Chaos

The [map 12 checks](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-lord-chaos-projection)
cover 18 controlled D1–D3 views, including both casting hands. Original
and Modern use the individual direction and aspect, the inclusive
set 1 anchor and the native bitmap samples. Modern fits the D3 crown
under the ceiling and widens the two distant profiles.

## PC34 centred Black Flame

The [map 12 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-black-flame-projection)
matches six resting views against DOSBox-X. Original and Modern now
follow the individual attack and reflection bits. The progressive
tests verify the surviving plate pixels in all twelve views.

## PC34 centred Ghost

The [map 3 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-ghost-projection)
covers the resting Ghost at D1–D3. Map 7 portal tests check both
attack reflections against the field and the nearer wall. The new
Bob shroud keeps the two Tripo eyes and narrows the arms and tail.
D1 silhouette overlap rose from 13% to 34% at rest and from 15% to
32% on attack.

## PC34 centred Rockpile

The [map 3 and map 2 comparisons](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-rockpile-projection)
cover the resting stones at D1–D3. Controlled strikes show both
lightning directions in Original and Modern. Two map 3 approaches
also show both attack orientations during ordinary host idle ticks.

## PC34 centred Water Elemental

The [map 10 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-water-elemental-projection)
covers each pool reflection at D1–D3. Controlled host strikes
select the surge consistently in Original and Modern. The revised
Bob model uses the map’s two deep blues. Its shallow fan raises
the D1 silhouette overlap from 52% to 80%.

## PC34 centred Trolin

The [map 10 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-trolin-projection)
covers four headings at D1–D3. Modern preserves the left wall
ornament and renders the lone Trolin at all three distances.

## PC34 centred Animated Armour

The [map 11 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-animated-armour-projection)
covers four headings at D1–D3 and both D1 fronts. Modern now shows
the distant armour with its full helmet on the eastward approach.

## PC34 centred Skeleton

The [map 9 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-skeleton-projection)
matches all four headings at D1–D3. The Skeleton uses the original
D2 height and both sword swing reflections. Modern keeps the indexed
actor in the two distant views with an inscription and floor item.

## PC34 centred Stone Golem

The [map 6 comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-stone-golem-projection)
covers all four headings at D1–D3. Original and Modern use the full-square
anchor, reflected D2 front and per-creature swing selection.
The revised G612 swing braces both legs and lifts the club over
the left fist. At D2 the model’s crown reaches the first source
row in all eight controlled poses. Modern keeps the full indexed
Golem visible at D3, where placing
the 3D model inside its source square cut off its head.

## PC34 centred Pain Rat

The Pain Rat uses the [original half-square anchors](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-pain-rat-projection)
and scaled bitmaps. Original and Modern share the indexed projection.
The mesh reflects the special D2 front and both profile orientations.

## PC34 Ruster position and distance

A centred Ruster uses the original profile height and derived scaling.
[The controlled DOSBox-X comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md#centred-ruster-projection)
covers four headings at each of three distances. The Original and
Modern indexed views agree in all twelve cases.

## PC34 creature profile direction

The indexed viewport and Modern meshes now agree on which way a
creature faces when viewed from the side. [A DOSBox-X comparison](docs/parity/DM1_PC34_CREATURE_PROFILE_DIRECTION.md)
checks the Ruster’s cyan fork against both original profile directions.
CPU and OpenGL tests cover wall, floor, item and field occlusion.

## Modern ultrawide Ruster turns

A lone Ruster keeps its size as it turns between profile and rear views.
[Map 8 tests](docs/dm1/DM1_MODERN_ULTRAWIDE.md#ruster-turns-in-the-side-bands)
check both profile orientations and two different wall corners.

## Modern ultrawide Demon profiles

A lone Demon can appear in profile beside the central view. [Map 12
tests](docs/dm1/DM1_MODERN_ULTRAWIDE.md#demon-profiles-in-the-side-bands)
cover both mirror states, partial wall occlusion and rejection when the
Demon moves level with the camera.

## Modern ultrawide Rockpile and Ghost

A lone Rockpile or Ghost can appear beside the central view on an
unmarked corridor square. [PC34 map 3 tests](docs/dm1/DM1_MODERN_ULTRAWIDE.md#rockpile-and-ghost-in-the-side-bands)
cover the Rockpile turning behind a wall and the Ghost entering the
indexed viewport.

## Modern ultrawide Screamers

One standing Screamer or a northeast/northwest pair can appear in the
side bands. Original PC34 map 1 tests cover independent facing, movement,
wall and member occlusion, stale owners and the unchanged centre.
See [side-band coverage](docs/dm1/DM1_MODERN_ULTRAWIDE.md#standing-screamers-in-the-side-bands).

## Side views at every DM1 position

The 21:9 and 32:9 side bands no longer go black when a door, item,
creature, pit or stairs comes into view. They show terrain and every Thing
with a Modern model around the unchanged original canvas. The strict walk
remains available for source comparisons. See
[side views](docs/dm1/DM1_MODERN_ULTRAWIDE.md#side-views).

## Launcher resolution choices for 32:9 displays

The per-game selector now includes 3840×1080, 5120×1440 and 7680×2160.
Original and upscaled pointer mappings and the shared indexed presenters
cover the new targets. The PC34 Modern launcher retained each selection
in a local original-media check. See [display setup](docs/dm1/modern_display_scaling.md#display-setup).

## Modern intermediate ultrawide layouts

With 32:9 selected, the side presenter crops its 32:9 world view to fit
intermediate drawable widths without stretching the image. Focused layout
and SDL readback tests cover 16:9, 21:9 and 32:9 dimensions. Original PC34
CPU and OpenGL checks cover [stairs and a pit beyond the crop](docs/dm1/DM1_MODERN_ULTRAWIDE.md#terrain-outside-a-cropped-view).
Objects and creatures still require full-width validation. A drawable
resize drops the old crop before it can expose unverified columns.

## Modern pendants

[The Hellion and Pendant Feral](docs/dm1/tripo-item-import.md#the-hellion-and-pendant-feral)
share G558 and use separate inventory models. The focused CPU and GL
tests covered pickups at controlled positions on maps 8 and 12. On
map 12 the party took the weapon first, moved The Hellion from the
alcove to the floor at their feet, then picked it up and packed it.
Both cursor views and the backpack retained icon 123.

## Modern Moonstone

The [Moonstone](docs/dm1/tripo-item-import.md#moonstone) uses separate
neck and floor poses. Focused CPU and GL tests walked to Chani, removed
her original necklace, dropped it on the Hall floor and picked it up.

## Modern PC34 gems

[Icons 129–131](docs/dm1/modern-object-visual-review.md#gem-display-revision)
use a separate Bob cut. The nine detached glints retain their source
colours. Backpack mask overlap improved from 40.8% to 91.9% on all three.
CPU and GL checks cover the floor cut, new display cut, ready-hand pickup
and pointer. The G514 amulet keeps its original cut.

## Modern Mirror of Dawn

[Two Bob poses](docs/dm1/tripo-item-import.md#mirror-of-dawn) preserve
the blue back of G563 and silver face of icon 134. CPU and GL passed
a controlled map 4 pickup, Hall drop, second pickup, cursor and backpack
check with the original Thing 0x2895. The TP50 exit keeps native G563.
The revised inventory grip increased cyan stripe overlap from 2.4% to
35.0% and overall icon silhouette overlap from 84.3% to 86.3%.

## Modern Corbamite

The [map 8 Corbamite](docs/dm1/tripo-item-import.md#corbamite) now
has a faceted body and nine separate cyan sparks. Native PC34 CPU
and OpenGL checks covered the floor, pickup, leader cursor and backpack.
The shared G573 floor model leaves Zokathra's icon 197 intact.

## PC34 Mummy attack selection

At ticks 464 and 480 the first Mummy faces Chani with ACTIVE aspect
0x80 and no attack cue. The indexed D1C draw now selects G616.
Both Modern presenters follow that choice. Native CPU and OpenGL
checks covered the torch encounter, both sidesteps, the
[doorway](docs/dm1/modern_general_static_ownership.md#stepping-into-the-first-doorway),
the grate kill and the three-Mummy group in both directions.

## Modern Mummy face and linen

The [revised Mummy](docs/dm1/tripo-creature-import.md#mummy-face-and-linen)
has a broader wrapped brow, two eye openings and a mouth that opens
in G616. CPU and OpenGL check the cloth between the sockets and
the light change when the torch goes out. Bob verified five poses.

## Modern Mummy attack step

The [PC34 sole comparison](docs/dm1/tripo-creature-import.md#mummy-foot-placement)
shows the trailing foot catching up in G616. Bob verified closed geometry
at three attack weights. The mesh test checks both feet and the trailing
calf and thigh rolls at each weight and both extremes of body sway.
The first native PC34 torch encounter now reflects G819 on D2. CPU
and OpenGL readbacks verify the mirrored step, the lead foot at D1
and the even stance in the Modern strike.

## Modern Mummy anatomy and linen

The existing realistic Tripo body now carries ten modeled Bob linen
turns. The G614 profile separates the wrists and knees. Both hands
rise for the attack. The fabric is rough and nonmetallic on both sides
of the UV seams. Bob verified closed geometry in four poses. Focused
PC34 CPU and OpenGL checks covered the trio, torch combat, both sidesteps,
the threshold and the descending grate.

## Modern source-creature focus

Autofocus considers the projected lower edge of a source creature when
estimating the floor distance beneath its feet. The adjustment is bounded
to twice the creature's forward distance. The focus unit test covers flat,
truncated and non-source primitives. Native Mummy CPU and OpenGL captures
showed less blur on the floor beneath the feet. The CPU reference measured
a 3.019 to 0.039 pixel blur radius at the sampled floor point.

## Modern source texture uploads

The OpenGL renderer retains bounded copies of the packed source surface and
ornament pages. Unchanged pages skip texture replacement. Content changes,
including in-place edits and temporarily absent pages, remain visible. The
OpenGL adapter test exercises both page types and restores their original
contents. Six original-media Vexirk views matched the uncached OpenGL
captures byte for byte. The focused CPU and OpenGL encounter checks passed.
Sustained frame-rate improvement remains unmeasured.

## PC34 map 8 Vexirk pair

[Original-media checks](docs/dm1/modern_progressive_creature_ownership.md#map-8-pair-0x1049)
verified independent turns, reflected casts and rear-to-front overlap
for 0x1049 in fifteen centred CPU and GL views through D3. Six
[backstep views](docs/dm1/modern_progressive_creature_ownership.md#centred-casts-while-backing-away)
verified G852 and G853 casts including both cases where a remote
button on door 132 used to block the 3D pair. The east-facing
caster covered 728 pixels of the other member. Nine lateral views
verified foreground walls, two right-edge strafes, the clipped D2L
profile and D3L after a strafe and backstep. The D3L wall hides 35
rear sprite samples. Opening door 132 let the pair walk into D3R.
Each robe retained all 203 indexed samples in darkness and after Tiggy
cast Um Ful. Six views of two single Vexirks also passed.

The [spell checks](docs/dm1/modern_progressive_creature_ownership.md#centred-spell-projectiles)
verified eleven live G482 and G483 draws in seven centred views.
Both presenters preserved the spell colours over the 3D pair on the
six backstep frames. The PC34 scale and bottom anchor correction
puts two spell samples over the eastward pair and seven over the
northward pair at update 20. Original rejected a damaged fireball
record while retaining the separate harm non-material shot.

A [native left strafe](docs/dm1/modern_progressive_creature_ownership.md#spell-passing-on-the-right)
verified one G483 shot in the right lane on two consecutive updates.
The spell left the viewport at D0R while both C14 records remained
live. CPU and GL preserved both 3D Vexirks in all three views.

The [DOSBox-X Hall comparison](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md)
matched the position and RGB of CHANI's G482 and G483 shots in 24
centred and 14 right-lane frames, including launch and D3.
A backstep verified that the farther half of D3C hides a live C14. Admitting the
G482 fireball in both D1R cells restored 57 then 30 visible pixels.
The first shot clips at column 223. From the other formation slot each
spell stays off-screen for three updates before appearing in D2R.
These are player casts. The Vexirk fight lacks a matching retail capture.

The [forward movement check](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#forward-movement-after-a-spell)
verified the four-tick projectile delay in English PC34. Original and
Modern keep a single forward input queued after Lo Des Ew. A sideways
step remains immediately available and clears the lock. The stationary
and moved frames match DOSBox-X.

[Throwing CHANI’s shirt](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#forward-movement-after-a-throw)
also keeps a forward step queued while the shirt flies. Both input types
and presentation modes waited for the original delay. The action hand
and full projectile pool paths passed separate synthetic checks.
[Silk shirt projection](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#silk-shirt-projection)
matched twelve DOSBox-X views across the two front cells and eight
[adjacent-corridor images](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#silk-shirt-seen-from-the-adjacent-corridor)
through D3R in both indexed modes. The [Modern shirt](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#modern-shirt-visibility)
retained every source colour in fifteen views and preserved the
nearer wall in two controlled views. CPU, OpenGL and
the host agreed on the map 1 launch and next-frame masks. Three
[matched throws](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#matched-throw-timing)
reproduced the four, five and six updates to landing with the recorded
random states. Both the default queue and native event pool passed.
The [three floor images](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#floor-after-landing)
match the retail pixel changes after restoring odd-cell pile shifts at
D2C and D3C and keeping corridor text separate from mirror possessions.

## Modern 32:9 closed pits

PC34 maps 7 and 11 show [ordinary floor over closed pits](docs/dm1/DM1_MODERN_ULTRAWIDE.md#closed-pits).
The CPU and OpenGL checks cover both bands, a strafe onto a cover
and a return to the same viewpoint after the map 11 pressure plate
opens four pits. The [map 7 pressure plate](docs/dm1/DM1_MODERN_ULTRAWIDE.md#one-cover-and-one-unmarked-sensor)
route also verifies a generator firing and the same view before and
after a single cover opens. Visible openings retain the central view.

## Modern 32:9 hidden and closed teleporters

Four PC34 views show [ordinary floor across a teleporter](docs/dm1/DM1_MODERN_ULTRAWIDE.md#teleporters-without-a-visible-field).
The CPU and OpenGL checks compare each path with an obstructed copy
and verify the original map 2 rotation and map 9 destination.
[Paired teleporters](docs/dm1/DM1_MODERN_ULTRAWIDE.md#two-invisible-teleporters)
on maps 2, 4 and 9 pass independent checks for both squares. Native
input reaches the third-square limit on map 4.

## Modern 32:9 closed fake walls

The side views stop at one [bare closed fake wall](docs/dm1/DM1_MODERN_ULTRAWIDE.md#closed-fake-walls).
Four PC34 fixtures cover the imaginary and random flags on both
backends. A native map 3 strafe enters the wall and returns. Open
walls and mismatched grids cannot reuse the cached view.

Three additional PC34 views cover an unmarked plate beside a closed
fake wall. The map 10 test trips the pressure plate and returns to the
same pose. Both CPU and OpenGL reject the old scene after the wall opens.

## Modern 32:9 floor catalog

The [floor catalog](docs/dm1/DM1_MODERN_ULTRAWIDE.md#floor-catalog-and-source-dimensions)
uses the original PC34 subtype and graphic dimensions to place one
reviewed floor model. CPU and OpenGL checks covered six side views
with Gold and Solid Keys, an Empty Flask, the Gem of Ages and a Scroll.
Central floor draws, the D1C Magnifier fit and stale compact records
keep the fitted view. All six catalog views and the three G503 coin
views rejected a stale decoded next link and recovered after restoring
both records on CPU and OpenGL.

Unmasked side items now sample the same normal and roughness maps in
OpenGL as on CPU. The G561 map 1 RGB error dropped from 478 to 286
across 147 samples at the existing limit of 441. Both Gold Key views
responded to the mesh detail setting.

The [outer edge test](docs/dm1/DM1_MODERN_ULTRAWIDE.md#items-outside-the-view)
keeps the bands when a nearby model is entirely behind the camera or
outside the widest view. Five original PC34 items passed the CPU and
OpenGL checks, including a walk past the Buckler and back.

## Modern 32:9 Basinet

The [map 3 Basinet](docs/dm1/DM1_MODERN_ULTRAWIDE.md#basinet-behind-a-wall)
now appears in the left side view when walking past a corner. CPU and
OpenGL checks cover complete and partial wall occlusion, the original
D2R draw and the return to the side view.

## Modern 32:9 G503 coins

[SAR and gold coins](docs/dm1/DM1_MODERN_ULTRAWIDE.md#sar-and-gold-coins)
now use their own metal finishes in the side views. Original-media tests
covered maps 1, 3 and 13, a sidestep into D1C and back, stale records
and silver coin rejection. CPU and OpenGL used equal-resolution samples
for the small coin silhouettes.

## Modern 32:9 Buckler

The [map 1 Buckler](docs/dm1/DM1_MODERN_ULTRAWIDE.md#buckler-in-the-side-views)
uses its verified floor mesh on either side. Original-media CPU and
OpenGL checks cover three views and the turn into a clipped D2L draw.
A mismatched armour record or another shield with G553 prevents admission.

## Modern 32:9 Hall corridors

[Invisible Hall records](docs/dm1/DM1_MODERN_ULTRAWIDE.md#invisible-hall-records)
now allow 29 more controlled PC34 poses. A native walk from the start
exercises one through four records, both bands and mirror recruitment.
CPU and OpenGL checks reject visible text and stale grid or record data.

## Modern 32:9 hidden wall fittings

The side views now remain visible behind a single
[wall fitting](docs/dm1/DM1_MODERN_ULTRAWIDE.md#hidden-wall-fittings).
Original-media CPU and OpenGL checks covered four mounting directions,
both sides of each wall and turns behind the Hall mirror. The 3840 × 1080
Hall capture preserved the central image pixel for pixel.
[Mixed wall and floor sensors](docs/dm1/DM1_MODERN_ULTRAWIDE.md#a-hidden-fitting-and-an-unmarked-floor-sensor)
also retain the sides in five checked views on maps 2, 9 and 11.
Turning the fitting towards the party restores the fitted centre.

## Modern 32:9 unmarked floor sensor

[Unmarked party sensors](docs/dm1/DM1_MODERN_ULTRAWIDE.md#unmarked-party-sensors)
can retain the side images. CPU and OpenGL checks covered a sidestep
onto map 1 sensor 0x0C09 and back, marked and malformed controls, and
byte-identical center rendering.

The map 2 and 3 CPU and OpenGL checks now include an unmarked group
generator, two sensor squares and a linked pair of party sensors.
The appearance of group 0x1032 on a side ray correctly restores the
fitted central view.

Map 12 covers three unmarked C003 sensors on a single plate. Original
PC34 CPU and OpenGL checks verify Chani strafing onto the plate and
back, a pit outside the right crop and the right filtering margin.

## Modern 32:9 side resolution

[Side rendering](docs/dm1/DM1_MODERN_ULTRAWIDE.md#side-resolution-and-fallbacks)
now covers 1080, 1440 and 2160 drawable lines on OpenGL. Offscreen SDL
tests on PC34 map 0 checked all three sizes and the 3840×2160 center-only
control, input bounds, unsupported terrain and forced GPU failures.

[Adaptive side resolution](docs/dm1/DM1_MODERN_ULTRAWIDE.md#adaptive-side-resolution)
reduces the cost of changing scenes and restores detail after a pause.
The controlled map 0 camera sweep verified reduction, one refinement,
renewed motion and the fixed-scale setting. The 11× refinement took
267 ms on the test host.

## Modern 32:9 side Vexirk pair

The [map 8 corner route](docs/dm1/DM1_MODERN_ULTRAWIDE.md#independent-visibility-checks)
verified seven CPU and OpenGL views of 0x1049 across both bands. Independent
renders confirmed that a wall hid all of one member and part of the other
on updates 11 and 20, then both on update 66. A central draw suppressed
the right band on the second route.

## Modern 32:9 side Vexirk

The [map 8 edge test](docs/dm1/DM1_MODERN_ULTRAWIDE.md#a-lone-vexirk-at-the-western-map-edge)
verified six CPU and OpenGL poses of 0x104a across both bands. The
mesh followed the active turn on update 61 and remained visible after
Tiggy cast Um Ful. The opposite band and central canvas stayed unchanged.

## Modern 32:9 creature surface detail

The [map 1 comparison](docs/dm1/DM1_MODERN_ULTRAWIDE.md#creature-surface-detail)
checks the same pixels on CPU and OpenGL for a Screamer and Mummy.
OpenGL now applies material detail without a central visibility mask.
Mean RGB channel errors fell from 1.924 to 0.028 for the Screamer and
from 6.030 to 0.916 for the Mummy.

## Modern 32:9 side Mummy

The [map 1 right-side route](docs/dm1/DM1_MODERN_ULTRAWIDE.md#original-media-regression)
verified one live walking Mummy with CPU and OpenGL. The wall hid every
sample on updates 2 and 20. The mesh returned on update 52, and the
central canvas and HUD stayed byte-identical. Cache reuse, changing walk
phase, stale records and forced CPU fallback passed. The Mummy and
both Vexirk groups now reject a mismatch in the raw GROUP type, member
count or active slot as well as duplicate slot ownership.

## Modern GL temporal resolve

[Fixed-scale PC34 checks](docs/dm1/modern_display_scaling.md#fixed-scale-temporal-resolve-on-radeonsi)
measured faster temporal resolve at 4K and both pillarboxed 32:9 sizes.
All 18 matched canvas hashes and four focused temporal and GL tests passed.

## Authored sky apertures

[CPU and GL tests](docs/dm1/modern_scene_foundation.md#directional-shafts-in-authored-scenes)
verified an open shaft, partial and opaque canopy, wall occlusion and
reopening. Clear-air checks also verified direct sunlight on walls and
floors, including a single open canopy texel and a translucent canopy.
Two native torch views remained byte-identical.

The D1 G248 preview casts a cutout shadow in authored scenes through
all four vertical travel states. The PC34 panel passed 66,048 CPU ray
checks. CPU and GL wall and fog probes agreed on the original bitmap.
Native ceiling pits remain inter-level openings with no inferred daylight.

## PC34 wood-mounted wall ring

[Native movement and CPU and GL host captures](docs/dm1/modern_wall_ornaments.md#modeled-g272-fitting)
verified the Bob G272 model, exact source coverage and fallback on a
stale asset.

## Atmospheric perspective in PC34 rooms

[CPU and OpenGL checks](docs/dm1/modern_scene_foundation.md#atmospheric-perspective-and-local-light)
verified height-dependent extinction, local light scattering and wall
shadows. Native torch transitions preserved all 4,454 indexed grate samples.

## PC34 Vexirk casting

[Map 8 checks](docs/dm1/modern_progressive_creature_ownership.md#map-8-vexirk-profiles-and-casts)
verified both G628 profiles, the G627 turn and both G630 cast reflections
with original media on CPU and OpenGL.

## The Vexirk’s robe and casting hands

The [Bob model](assets-v2/creatures/modern3d/bob/README.md#vexirk-g627g630)
uses a fitted CC0 MakeHuman head and two hand poses. All three
derived OBJ files reproduced byte for byte from the pinned inputs.
The 23,994-index mesh passed the shared CSB packet test. CPU and GL
checks covered smoother nail beds, knuckle highlights and darker finger
creases in both poses. The hand shading preserved the indexed screen
and palette in five controlled map 8 views on both renderers.
The [skin maps](assets-v2/creatures/modern3d/bob/README.md#vexirk-face-and-palm-detail)
use the matching CC0 diffuse texture. Both renderers showed the brow
and cheek variation on map 8. The open-hand UVs remain fixed as
the fingers curl. The Vexirk render test checks the upper and lower
iris, the white flash and its shaded edges, and the grey smile.
It requires shallow and pronounced wool relief on the lower robe.
The CPU and OpenGL map 8 checks showed both G628 profiles, G627 and
G630 under torchlight. The projected casts kept their ochre robes
and blue arcs. In the G629 pair view both renderers preserved source
ownership and measured robe widths of 31 and 33 native columns.

The hood now runs from the folded edge around the face down to the
nape. The mesh test checks the overlap at the brow and temples at
rest and during the cast. Compared with the preceding Bob bake, the
four pose bounds and all points outside the crown and cowl stayed
identical. Native PC34 torchlight captures covered the front, both
profiles and both cast directions on CPU and OpenGL.

The [sleeves](assets-v2/creatures/modern3d/bob/README.md#vexirk-g627g630)
now meet the angled cuffs. The previous resting sleeves cut across the
rolled edges in G628. A local edge and triangle check found five
crossings inside each resting shoulder before the change and none in
either revised sleeve at 21 cast weights across three gait samples.
The mesh test checks cuff spacing at rest, halfway through the cast
and with both hands raised. All four baked pose bounds are unchanged.

G627 and G630 now show a small opening at the foot of the robe.
The central fold turns underneath the hem and the opening grows
during the cast. The mesh test checks the depth and lift on both
sides of the opening. The four baked poses keep their previous
bounds. CPU and OpenGL captures covered the front, profiles and
both casting directions under torchlight on map 8.

The G630 eye flash now reaches the surrounding skin. The Bob bake
added a light table for the face and reproduced all previous tables
byte for byte. Of 1,092 face vertices, 83 receive some light from
the eyes. The two PC34 torchlit map 8 casts changed 414–418 pixels
each at 1280×800 on CPU and OpenGL, all around the eyes. The G627
and both G628 captures were byte-identical to their previous frames.

## Picking up flasks beside the Oitus

[PC34 CPU and OpenGL checks](docs/dm1/tripo-item-import.md#flasks-beside-the-map-11-floor-ornament)
verified the red and green flasks beside the map 11 floor ornament.
Native pickups restored 173 floor samples each and moved the correct
flask to the leader’s hand. The wall hid 16 helmet samples.
The [two Oitus](docs/dm1/tripo-item-import.md#oitus-after-pickup)
stay in 3D on the pickup tick and during the subsequent west turn.
The centre Oitu and the wall fully hide the third creature.
The [G656 strike](docs/dm1/tripo-item-import.md#the-g656-strike)
appears for the attacking Oitu alone. Original and Modern produced
identical indexed viewports on ticks 7 and 9.
[Distant Oitu checks](docs/dm1/tripo-item-import.md#distant-oitu-turns)
verified the active direction during D2 and D3 turns, including
the hidden rear G902 on the west approach.
[Reflection checks](docs/dm1/tripo-item-import.md#oitu-reflection)
matched both approaches, including the six toe pixels hidden
behind each flask neck.

## Fighting in the first doorway

[PC34 CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#stepping-into-the-first-doorway)
verified the rear G823 pose, both sole contacts, the G613 turn and
the first hit. Four overlapping floor items and the visible parts of
G358 kept their original indexed colours. The Mummy covers the wall
decoration wherever the mesh wins the depth test. The OpenGL regression
requests the 44×48 material region again after the forced fallback case.
At ticks 417, 427 and 447 it counted 165, 12 and 25 covered samples.

## Closing the first grate

[Native CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#closing-the-grate-on-the-first-mummy)
verified the centred Mummy during all five impacts, the visible grate
bars and the indexed death cloud. After polling the queued torch
release, V1 and V2.2 matched on all 51 dungeon frames, party poses,
door states, Mummy health values and master RNG seeds on ticks 412–462.

## Sidestepping the first Mummy

[Native CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#sidestepping-the-first-mummy)
verified both turns, the raised-arm attack in OpenGL, the original
G542 weapon pixels and the floor behind the Mummy.

## Two Screamers beside a wall ornament

[PC34 CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#two-screamers-beside-a-wall-ornament)
verified the approach to group 160 through three distances, including
the original G268 pixels beside the pair.

## Three Mummies and the floor marking

[Native CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#three-mummies-and-the-floor-marking)
verified both approaches to group 6, the mirrored side views, the
turn and every surviving floor mark in both Modern presenters.

## Four Screamers in the map 1 corridor

[CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#four-screamers-in-the-map-1-corridor)
verified both rows of group 153 at three distances and fallback
when the wall text faces the party or the group loses a subcell.
[Side movement](docs/dm1/modern_general_static_ownership.md#screamers-moving-to-either-side)
verified five lateral views and four source pixels hidden by a nearer wall.

## Ghost between separate teleporter fields

[Map 7 CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#ghost-between-two-separate-fields)
verified G807 and G607 on both approaches between portals 93 and 94,
including every visible field sample and fallback after a portal change.

## Third Ghost and wall clipping

[Original-media checks](docs/dm1/modern_general_static_ownership.md#third-ghost-behind-the-wall)
verified all 39 covered G806 pixels and the original teleporter shimmer
over three moving Ghosts on map 7.

## Two Ghosts at portal 93

[Controlled original-media checks](docs/dm1/modern_general_static_ownership.md#two-ghosts-at-portal-93)
verified the left and right approaches and two moving Ghosts under
one field. CPU and OpenGL preserved every visible plate sample.

## Mummy after portal 4

[Original-media CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#returning-through-portal-4)
kept the rear-facing Mummy in 3D until it teleported at tick 3290.
The wall inscription and right-side field retained their source pixels.

## Ghost and teleporter

[CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#a-creature-behind-or-inside-a-field)
kept Ghost 66 in 3D as it walked onto portal 93. From a controlled
map 7 start, the native field covered 8–38 original creature pixels
per sample. Each retained its exact indexed foreground.

## Mummy and teleporter

[Native CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#a-creature-beside-a-field)
kept portal 3 visible beside the approaching Mummy and verified
its turn from G821 to G613. Synthetic overlaps retained source art.
Under default cellar lighting, both renderers matched the direction of
the outstretched arms in both G821 poses. Reversed, frozen and missing
meshes failed the paired pose test.

## Visible portal fields

[CPU and OpenGL checks](docs/dm1/modern_general_static_ownership.md#visible-teleporter-fields)
cover the first two party portals on the normal-resource HOLD route.
Modern preserves the original blue field head-on and at the edge after
a right strafe. Field animation keeps the room lighting stable.

## First grate during combat

Verified the [first Mummy step](docs/dm1/modern_source_local_light.md#doorway-and-grid-step)
on CPU and OpenGL over 36 consecutive ticks. The open grate retains
the green button, both jambs and the floor behind the Mummy. The
bandages stay distinct on the step into D1.

## First Mummy floor contact

Verified the [two distant poses](docs/dm1/MODERN_CONTACT_SHADOWS.md#first-mummy-at-the-open-grate)
in the native PC34 combat route. CPU and OpenGL shade the restored
G78 floor at both feet in G822 and G819 and retain the G613 result.

## First Mummy and torch transitions

Original-media CPU and OpenGL runs followed group `0x10a9` through
G822, G819 and G613 at the first open door. The rear view retained
337 source owner pixels. The [combat replay](docs/dm1/modern_source_local_light.md#first-mummy-encounter)
covered torch removal and replacement during attacks. The default
cellar lighting check distinguishes the actual rear pose from an
incorrect west-facing mesh and verifies both dim frames. A separate
run reached burnout between two attacks.

## Modern torch burnout

On PC34 map 1, Chani retained the original torch through 15 charge
losses at the closed grate. CPU and OpenGL checks covered all six
dungeon palettes and the 4,454 opaque grate pixels. The foreground
floor fell from 156 to 18 at zero charge, compared with 97 before the
lighting change. See the [route and measurements](docs/dm1/modern_source_local_light.md#torch-burnout-and-room-lighting).

## Modern Lord Chaos silhouette and casting pose

The separate [Bob model](assets-v2/creatures/modern3d/bob/README.md#lord-chaos-g661g664)
follows G662 to the right before mirroring. G664 raises the cuff and
claws across the chest. In controlled D1 views of map 12 group 0x105f,
the modern and PC34 silhouettes overlapped by 85% from the front,
83% during the attack, 77% from either side and 85% from the rear
(intersection over union). CPU and OpenGL differed by at most two
material-mask pixels at 896×544 in the updated D1 check. The other Lords keep their shared robe.

## Modern Lord Chaos materials

The PC34 map 12 group 0x105f at (15,0) retained its source ownership
masks on CPU and OpenGL across four controlled directions. The original
front view uses two warm centers with dark red edges. The rear view has
no visible eyes. CPU and OpenGL tests cover both views and the attack
without incident light. All 1,170 Bob vertices and pose deltas matched
the existing bake.

## Modern Ruster shell, legs and profile

Map 8 group 0x104c from (23,11) now faces the same way as G601
and carries the fork to the left in G602. The direct PC34 D1 palette
places cyan on the fork. This supersedes the earlier leg-edge study.
The [Bob model](docs/dm1/tripo-creature-import.md#ruster-id-5) has 90
overlapping plates, raised eye sockets and six articulated legs.
CPU and OpenGL coverage agreed across five controlled original-media
views. Source silhouette overlap reached 72% from the front, 71% from
the rear and 56% from either side. Mesh and render tests cover both
stride extremes, the attack and chitin detail.

## Modern Giggler stride

Bob 1.3.1 verified the 5,346-triangle Giggler as watertight at rest,
in both strides and on attack. The independent shoulder, knee and
ankle guides now carry the asymmetric reach and running pose. Both
white eyes reflect light more sharply beneath the lowered brow.

With the turn correction held constant, the original and Modern
silhouettes on map 9 overlapped by 43.2% from behind, 36.7% in
profile and 47.7% from the front. Before the refit they overlapped
by 41.7%, 27.1% and 38.1%. These figures measure intersection over
union at entry and after three and eight idle ticks. They include
the painted PC34 shadow in the source mask. Modern casts a separate
shadow. CPU and GL differed by at most one creature sample at 896×544.

## Modern Giggler turns

On map 9 at (7,7) looking north, group `0x104e` turned from G592
through a reflected G591 to G590. F0147 already reported south
during the five profile ticks. Both Modern paths now use the
selected graphic to orient the body. The white eye in G591 faces
right before reflection, and G592 keeps the raised hand on the same
side as G590. The CPU and GL checks cover the native turn after a
controlled party entry. The heading tests also cover G774–G779.
The group directions, theft and movement rules are unchanged.

## Modern Giggler arm colors

Map 9 group 0x104e kept identical PC34 ownership masks from (7,7)
in four controlled directions on CPU and OpenGL. The render fixture
checks both blue and cyan in the front, profile, rear and strike poses.
The previous front view failed that check with zero deep blue samples.

## Modern Pain Rat tail bands

The CPU and OpenGL map 8 replays preserved the PC34 ownership masks
across seven views of groups 0x1047, 0x1046 and 0x104d, with source
lighting and with fixed lighting. The G598 render check looks for
three separate bands on the visible outer curl. The previous renderer
showed none. Bob reproduced the 306 articulated additions to the
imported body.

## Modern Wizard Eye silhouette

The globe now spans 52.9 of the original 53 columns at the iris centre
in the north view on map 5. The ten Bob stalks bend around the wider
globe. The cornea has a sharper reflection than the surrounding scales.
The silhouette overlap with PC34, measured as intersection over union,
rose from about 69–73% to 82–84% across the two orientations and the
two poses. CPU and GL produced identical creature masks at 896×544
under source and fixed lighting. The attack checks used a controlled
cue. The importer reproduced the 5,440 triangles and 580 motion
records from the existing Tripo globe and the revised Bob scene.

## Modern Wizard Eye orientation

The PC34 Wizard Eye has no side or rear graphic. In controlled map 5
views from (1,7), the groups at (1,6) and (0,7) both faced north.
Looking north had shown the back of the model and looking west had
shown its side. Both views now show the iris with the original crown
reflection. G594 retained 2,570 source pixels in both views. Selecting
G595 with a controlled attack cue retained 2,554 pixels and opened the
pupil. CPU and GL passed these views and the G781 and G783 pair checks
from (1,8,N) and (2,7,W). The group directions and AI were unchanged.

## Modern Wizard Eye attack iris

A controlled facing and attack cue on map 5 at (1,7) north gave
G594 and G595 for group `0x10a3`. Both renderers kept the PC34
ownership masks and changed only the iris area during the attack.
Five ordinary views remained byte-identical on each backend. Bob
reproduced 1,134 added vertices and 581 packed motion records.

## Modern Wizard Eye highlights

Five PC34 map 5 views kept their ownership masks on CPU and OpenGL
under source and fixed lighting. The render fixture checks gold on
the crown and below the iris in G594 and G595 while retaining cyan
on the globe. Bob reproduced all 1,134 articulated vertices and their
gait and attack deltas.

## Modern Swamp Slime folds

Looking east from (23,8) on map 4, the CPU and OpenGL replays kept
all 5,143 source samples for the two Swamp Slimes under both source
and fixed lighting. The G588 and G589 fixtures check deep blue in the
folds and on the siphons while retaining green and cyan. Bob reproduced
the pose deltas of all 1,292 additions to the imported mantle.

## Modern Rockpile facets

Seven map 2 views of PC34 groups 0x100e and 0x1015 kept identical
ownership masks on CPU and OpenGL under source and fixed lighting.
The replays cover G605 and its D2 and D3 derivatives. Bob reproduced
all 1,590 added vertices and their strike deltas. The G605 render test
checks normal changes between adjacent stone faces at similar depth.

## Modern Ghost eye highlights

PC34 G607 and G608 each have two yellow pixels among 36 red eye
pixels. The CPU and OpenGL fixtures check both yellow highlights in
darkness at rest and on attack, along with the green mouth opening.
Map 7 group `0x1073` retained its 388 source pixels from (21,14) east
and (22,15) north on both renderers.

## Modern Red Dragon anatomy and finish

The Bob rig retains the study's throat and shoulder plates, snout scales,
nostril rims and hind talons. Its tail sweeps around the haunch. A
perspective adjustment keeps the splayed forefeet inside the close
source frame. Map 13 mask overlap improved from 63.7% to 68.8% in G665,
55.9% to 63.7% in G666, 67.6% to 76.2% in G667 and 68.2% to 72.6%
in G668. The focused CPU and OpenGL checks covered both profiles.
The palette evidence is in the Bob scene README.

## PC34 Red Dragon facing and strike

The single live Dragon follows the active direction and aspect through
G665–G668 and their distance derivatives. Side and rear images suppress
an attack pose. The focused Map 13 Dragon97 check follows two idle ticks
from a controlled start through the first fireball, then isolates five
poses without the missile and checks native CPU and OpenGL composition.

## Modern Red Dragon tongue

The G668 attack fixture checks two lighter grey folds separated by a
darker groove on CPU and OpenGL. The mesh check keeps the shading on
the same 90 Bob vertices as the lower jaw moves. On map 13 the three
original-media profiles looking east from (23,9), (22,9) and (21,9)
retained G666, G925 and G924 under the existing floor sensor checks.
Those views do not exercise the 3D attack.

## Modern Black Flame ash

Compared the PC34 G617 and G618 seams against Bob's nine curling
sheets and eighteen branches. CPU and OpenGL check the grey streaks
and red flare over sixteen phases at rest and on attack. Seven idle
views of map 12 groups `0x1081` and `0x1082` retained their original
source ownership masks with room lighting on and off. Two G617 views
covered 2,023 pixels each and five G827 views covered 899 each.

## PC34 FUSE visibility and Grey Lord handoff

The F0444 champion screen no longer covers the I34 dungeon while
F0445 is drawing. The [map 12 regression](tests/test_m11_dm1_modern_progressive_real.c)
uses controlled cage positions and cooldowns with Halk. It invokes
the Fluxcage and Fuse actions directly, then checks all 43 dungeon
draws, their sound flushes, the 12 Chaos/Order switches and the
phase 3 handoff. The first G670 still has visible cages. Modern
admits the Grey Lord mesh on the last two draws after G0077 hides
the remaining C050 fields. The focused CPU and OpenGL runs passed.
This setup bypasses campaign travel, inventory and action menus.

## Modern Lord Order anatomy and clothing

The [editable G669 model](assets-v2/creatures/modern3d/bob/README.md#lord-order-g669-and-grey-lord-g670)
folds the arms across a split robe with a dark red lining. Bob verified
23 closed parts in four poses. The controlled map 12 D1 test for PC34
group 0x105f improved from 66% to 94% silhouette intersection over union.
CPU and OpenGL produced identical 896×544 creature masks. Both check
the blue and gold shoulders, visible lining and wool relief. All 26
other creatures retained their geometry in four sampled poses.

## Modern Grey Lord anatomy and clothing

The [editable G670 model](assets-v2/creatures/modern3d/bob/README.md#lord-order-g669-and-grey-lord-g670)
has connected fingers on open hands, a fluted beard, a knotted rope
and a wool robe edged in gold. Bob verified closed geometry in four
poses. In a controlled D1 view of PC34 map 12 group 0x105f, silhouette
intersection over union improved from 76% to 87%. CPU and OpenGL
material masks matched at 896×544. All other creature meshes retained
their previous vertices and indices across four poses.

## Modern Lord Order and Grey Lord colors

Decoded the 64×93 PC34 fronts G669 and G670. Bob 1.3.1 reproduces the
912 and 1,518 vertices at rest and in the baked motion poses. The
material test checks that neither pair of eyes emits light. CPU and GL
fixtures check both faces, Lord Order's blue shoulders and the Grey
Lord's blue eyes, gold cuffs and gold hem. These are isolated front
views. The fusion sequence was not exercised.

## PC34 Couatl approach and retreat

On [map 4](docs/dm1/modern_couatl_bite.md#active-approach-and-retreat-on-map-4),
Halk approached a turning Couatl through G840, G841 and G624, then
retreated from G626 to G845. The controlled G844 camera used the
same live bite. All six CPU and OpenGL masks agreed. The centred
single creature uses PC34 scaling, offsets and inclusive bottom
coordinates. Both Modern presenters share the profile and bite fit.

## Modern Couatl flight and bite

The [editable Couatl](assets-v2/creatures/modern3d/bob/README.md#couatl-g623g626)
banks in G623, folds both wings back in G624 and raises them in G625.
The live G626 bite exposes the gold belly and the recessed palate.
The [map 4 checks](docs/dm1/modern_couatl_bite.md) cover both mirrored
profiles and three natural bite frames. CPU and OpenGL matched all
seven D1 creature masks. The 26 other meshes retained their geometry
in four sampled poses.

## Modern Couatl attack colors

In a controlled original-media probe on map 4 at (28,15) south,
setting the attack cue and active aspect for group `0x102d` produced
G626 with 2,557 source pixels. CPU and OpenGL showed cyan wings with
blue tips and a brown palate in front of the darker throat. Seven
non-attacking views of groups `0x102a` and `0x102d` retained identical
frame bytes on each backend. The probe did not wait for an AI attack.

## Modern Mummy face

G613 and G616 have a small black opening below the eye sockets.
CPU and OpenGL check its contrast against the adjacent linen. Nine
original-media views on map 1 retained their coverage, with both rear
views unchanged byte for byte under fixed lighting. A controlled
attack cue and active aspect for group `0x1009` from (1,18) south
produced G616 with 4,152 source pixels across the two Mummies.

## Modern Skeleton stance and equipment

The [editable Skeleton](assets-v2/creatures/modern3d/bob/README.md#skeleton-g619g622)
turns with the indexed G620 profile, stretches its stride and raises
the shield in G622. Bob verified all 82 parts as closed in four poses.
The focused map 9 test at (3,12) north controls group 126 and checks
the original images, the D2/D3 selection and five D1 compositions.
CPU and OpenGL differed by at most one silhouette pixel at 896×544.
Overlap with the PC34 mask ranged from 41% in the rear view to 60%
in the attack. The original mask includes a broad black floor shadow
that the 3D renderer handles separately. The smooth skull replaces
the former flat facet. The tests now check the exact pole in all four
transforms and an upward-facing area of the rendered profile.

## Modern Skeleton rib cage

Six pairs of ribs now reach from the spine to the sternum. Bob
verified the new chest and shoulder geometry at rest, at both gait
extremes and during the strike. The bounds and every vertex outside
the 485-point chest assembly stayed unchanged. On CPU and OpenGL,
five map 9 views retained the indexed frames and ownership masks.
They covered the controlled G619 guard and G622 strike and the G621
rear at (3,12) facing north, plus the four Skeletons at (3,17) seen
from the west and south.

## Modern Skeleton knees

G619 and G621 show grey seams below the white kneecaps. Bob's
paired femoral condyles now carry this shading through the strike.
CPU and OpenGL map 9 checks retained the native ownership masks at
group 0x107e with controlled facing and attack cues, and at four
unmodified viewpoints. The shield and falchion are unchanged.

## Modern Skeleton sockets

In an original-media probe on map 9 at (3,12) north, controlling
group `0x107e`'s direction, attack cue and active aspect produced
G619 and G622. CPU and OpenGL changed 176 and 160 pixels respectively
around the eye and nose openings. Both retained the 1,490 and 1,558
source pixels. Three rear views stayed byte-identical in fixed light.

## Modern Screamer root sweep

The leading root hooks left in G603 and crosses the centre in G604.
Bob's regenerated tables changed 365 vertices of the second root fan
and its forks. All other creature positions and motion records stayed
unchanged. CPU and OpenGL retained the source ownership masks in ten
map 1 views and in a controlled front and attack comparison at
(31,10) north. The previous renderer left both tip test areas empty.

## Modern Screamer crown spots

Verified the G603 and G604 crown against PC34 and the 2,987-point Bob
mesh. A controlled map 1 view of group `0x1004` from (31,10) north
used the attack cue and active aspect for G604. CPU and OpenGL kept
the source masks of 2,014 idle pixels and 2,001 attack pixels. Six
idle views with normal room lighting also kept their source masks.

## Modern Screamer bark streaks

Short grey streaks follow the trunk and roots in both G603 and G604.
Ten map 1 views and controlled front and attack views at (31,10)
facing north retained the original ownership masks on CPU and OpenGL.

## Modern Magenta Worm profile

The map 3 pair at (16,21) now shows its teeth on the right in G632
and on the left when mirrored. Both jaws bend about the neck. The
source group directions, all four Bob pose bounds and the G634 strike
geometry are unchanged. CPU and OpenGL retained both owner slots in
seven map 3 views covering front, both profiles, rear and a single
member attacking. With the heading correction alone, only one tooth
ring was visible from (15,21) facing east. Bending the jaw exposed
teeth on both members in that view.

## Modern Magenta Worm ridges

Warm bands follow the raised edges of the coil and the curled tail.
CPU and OpenGL kept the original ownership masks in map 3 front and
profile views and a controlled strike at (16,20) facing south. One
worm attacked while the other held its resting pose.

## Modern Water Elemental spray

Pale tips follow the crests and jets, and the larger airborne drops
catch light at the top. Three map 10 views and controlled pool and
strike views at (7,27) facing south retained the original ownership
masks on CPU and OpenGL.

## Modern Oitu carapace

The Oitu’s paired brows and abdomen now share one shell. The mesh
keeps the previous bounds in all four baked poses. CPU and OpenGL
on PC34 map 11 retained the same source masks for the front, back,
both profiles and a controlled strike. In the live pair the centre
Oitu struck on tick 7 and its neighbour turned on tick 9. Each
flask pickup restored 173 floor samples. The pair test checks
ownership in the default cellar and measures red coverage under
the calibrated room light.

## Modern Oitu claws and needle

Both Modern renderers show pale claw tips in G653 and G656, with
yellow barbs and a grey needle during the strike. Thirteen map 11
views and controlled front and strike views at (24,19) facing north
retained the original ownership masks on CPU and OpenGL.

## Modern Animated Armour sword poses

The [editable plate and swords](assets-v2/creatures/modern3d/bob/README.md#animated-armour-g643g646)
follow the selected PC34 view. The G644 profile faces right before
reflection. Bob 1.3.1 verified 45 closed groups in each pose. Four
samples of each of the other 26 creatures remained byte-identical.

On map 11 at (9,24) north, controlled views of group 20 matched the
original masks at 72% intersection over union in G643, 60% in both
G644 profiles, 67% in G645 and 69% in G646. CPU and OpenGL silhouettes
were identical at 896×544. The focused test checks all four yellow
guard counts and the D1, D2 and D3 graphic IDs. A separate idle
approach composed the natural rear, mirrored profile and guard.
The new guard and strike fit the 89-row D1 height.

## Modern Animated Armour cuirass

One shell joins the breastplate to the three rolled waist plates.
The lunge retains about 95% of the standing width scale, up from 63%.
All four baked poses keep their previous bounds. On PC34 map 11,
CPU and OpenGL checks of group 0x1014 kept the indexed frames and
ownership masks for the controlled G643 guard and G646 strike at
(9,24) facing north, the G645 rear and the G644 profile at (10,23)
facing west. The raised sword can still extend above the frame.

## Modern Animated Armour leg plates

The rear of the thigh plates now shows dark backing and brown trim
from PC34 G645. Six map 11 views and controlled front and strike views
at (9,24) facing north kept the original ownership masks on CPU and
OpenGL. Both swords retain their geometry and finish.

## Modern Demon torso

The Demon’s upper body now bends from a narrow waist into a single
surface across both shoulders and the neck. The four baked poses
retain the previous bounds and limb motion. On CPU and OpenGL,
five PC34 map 12 views kept the same indexed frames and creature
ownership masks. They include a controlled G660 strike at (13,16)
facing south and two distances for the pair at (19,5). The G658
and G909 profiles preserved 206 and 374 side-floor writes.

## Modern Demon spine

Bob reproduced all 2,787 vertices at rest and in the strike.
CPU and OpenGL map 12 checks preserved all five native ownership
masks, including the 3,145 pixels of G659 at (19,1) north. G658 and
G659 showed the ridge. The controlled G657 and G660 captures at
(13,16) south stayed byte-identical on each backend.

## Modern Demon claws and fangs

The four claws have pale tips in G657 and G660. Both fangs brighten as
the jaw opens. Five map 12 views and a controlled comparison of the
front and attack poses at (13,16) facing south retained the original
ownership masks on CPU and OpenGL.

## Modern Vexirk robe folds

Bob reproduced all 2,805 vertices at rest and during casting.
CPU and OpenGL map 8 checks kept the G628 and G629 ownership masks.
Controlled facing and attack cues for group `0x103b` at (23,26)
north retained all 1,088 G627 pixels and 1,471 G630 pixels in the
source masks. The central fold changes from dark brown to ochre.

## Modern Vexirk smile and spell arcs

The smile stays grey as the Vexirk casts. G630 uses curved blue arcs
with bright centres and red inner streaks in the raw palette. Two
torchlit map 8 casts retained the projected blue trails on CPU and
OpenGL. The Bob model kept its cast bounds and triangle count.
CPU and OpenGL retained the original ownership masks
in two map 8 profile and rear views and a controlled front and cast
comparison at (23,26) facing north.

## Modern Giant Wasp wingspan

The G639 front view now spreads the wings to the outer legs.
The prior mesh fell short on both sides in the render fixture.
Bob regenerated only the 624 wing vertices and their motion.
CPU and OpenGL map 10 checks retained native ownership in eight
ordinary views and in a controlled front and attack comparison
at (25,13) south. The G640 profile passed the existing width check.

## Modern Giant Wasp leg markings

Both Modern renderers follow the yellow bands on the three pairs of
legs in PC34 G639–G642. Eight map 10 views and a controlled front and
strike comparison at (25,13) facing south kept the original ownership
masks. The raised forelegs retain their markings during the strike.

## Modern Giant Scorpion profile and strike

The G585 profiles at (17,31,E) and (7,17,E) on map 9 face right,
matching PC34. The controlled G587 strike at (18,30,S) keeps both
hooked pincers visible as the wrists drop. Only the 456 pincer
vertices move differently. All four pose bounds and every forward
coordinate match the previous bake. CPU and OpenGL retained the
original masks in eight map 9 views, including controlled turns.

## Modern Giant Scorpion pincer joints

The blue and cyan markings stay on both moving fingers in G584 and
G587. Four map 9 views and a controlled guard and strike comparison
at (18,30) facing south kept the original ownership masks on CPU and
OpenGL. Only the two claws changed in the controlled pair.

## Controlled lighting for Modern material checks

PC34 CPU and OpenGL probes use the fixed atrium only for the
[calibrated color measurements](docs/dm1/modern_source_local_light.md).
The original absolute limits pass for food, flasks, Oitus and the
adjacent helmet and wall, the Trolin, Couatls and the first Mummy.
Map 11 LIGHT0 and LIGHT5 and the first open door also ran under
ordinary cellar lighting. The default game lighting is unchanged.

## Modern Trolin stance and skin

The [editable Trolin](assets-v2/creatures/modern3d/bob/README.md#trolin-g635g638)
uses separate poses for the low G636 grip and raised G637 heel. The
torso and legs have continuous contours. Bob 1.3.1 verified 35 closed
parts in each pose. Four sampled poses of the other 26 creatures
produced byte-identical meshes before and after the bake.

On map 2 at (1,15) south, the projected Modern silhouette overlapped
the PC34 source mask by 75% for G635, 78% for the controlled G638
strike and 73% for the controlled G637 turn. Both G636 group profiles
reached 68% intersection over union at D1. CPU and OpenGL material
masks differed at most by one pixel at 896×544. The mirrored G865
D2 profile also composed on both paths.

## Modern Trolin face and club strike

The new Bob head joins the double crest, brow, eye sockets, nose
and jaw in one surface. The face and pupils showed no self-intersections
at rest, on contact or at the two gait extremes. All four pose bounds
and all points outside the head are unchanged.

PC34 map 2 at (1,15) south retained 2,522 source pixels in G635 and
2,527 in G638 on CPU and OpenGL. The LIGHT0 comparison under cellar
lighting controlled the attack cue and active aspect for group 0x109f.
Both renderers showed the club moving from above the head to beside
the chest. The three G636 and G865 profile checks also passed.

## Modern Trolin leg markings

Both Modern renderers follow the green streaks above the feet in
PC34 G635–G638. Ten map 2 views and a controlled front and strike
comparison at (1,15) facing south retained the same native ownership
masks. Only the legs changed in the two controlled views.

## PC34 Materializer at three distances

On map 11, group 0x1084 at (16,22) presented five controlled views
from (15,22) facing east and (16,24) and (16,25) facing north. The
centred single member now follows its active direction and attack
aspect even when the group record and global cue disagree. F0675
scaling gives 42×55 at D2 and 28×36 at D3. The source profiles
retain 138 and 54 samples, the rear cores 29 and 10. Modern fits
the existing spark and core meshes to these views. The focused
native PC34 replay passed all 15 poses on CPU and OpenGL, with
at most one differing material pixel per 896×544 frame.

## Modern Materializer coils and sparks

The [editable Bob scene](assets-v2/creatures/modern3d/bob/README.md#materializer-g647g650)
adapts the Zytaz spiral without modifying CSB. On map 11, group 0x1084
at (16,22) presented G647–650 to an east-facing party at (15,22).
Both controlled G648 profiles now show 330–332 equivalent opaque
pixels against 323 in PC34, down from 1,197–1,230. G650 silhouette
intersection over union improved from 27% to 67%. The CPU and OpenGL
material masks agreed in all five D1 cases. The G649 core retained
its previous bounds.

## Modern Materializer rear view

On PC34 map 11, looking north from (30,19), group 0x1089 presents two
G649 cores. The CPU and OpenGL replays retained all 116 source samples
and placed both shaded cores within a quarter of a native pixel of the
source bounds. Three captured G647 and G648 views stayed byte-identical
to their respective baselines. The mesh, CPU, OpenGL and contact shadow
tests passed. The focused render tests also cover G650 and mismatched
receipts.

## Modern Stone Golem face, club and profile

The [Bob Golem](assets-v2/creatures/modern3d/bob/README.md#stone-golem-g609g612)
faces right in G610 before mirroring. The grip drops to the waist
and G611 lifts the trailing foot. Bob verified all 27 parts in four
poses. The mineral transfer uses the original G609 Tripo export.
On map 6 at (4,15) north, controlled group 113 gave five native D1
views. Mesh overlap with the original profile rose from 53% to 72%.
At 896×544 CPU and OpenGL differed by at most one silhouette pixel.
The PC34 mask includes a floor shadow that Modern casts separately.

## Modern Stone Golem torso

The [Bob torso](assets-v2/creatures/modern3d/bob/README.md#stone-golem-g609g612)
now curves from the hips into both shoulders. Bob verified 101 closed
components in four poses. The overall bounds and the positions, motion
and finish of the 2,462 retained vertices matched the previous model.
Four map 6 views of group 0x1071 from (4,15) facing north kept the
indexed frames and creature masks on CPU and OpenGL, including the
controlled G612 strike with 3,818 source samples.

## Modern Stone Golem shading

PC34 map 6 group 0x1071 kept its original ownership masks in four
controlled directions from (4,15) on CPU and OpenGL. The front view
shows the shadow beneath the hands without changing the eye area.
All 2,929 Bob vertices and animation deltas matched the bake. The
render tests cover the G612 strike and check that shading descends
with the clasp.

## Modern armour beside Oitu profiles

The existing [Boots of Speed and helmet](docs/dm1/tripo-item-import.md#armour-beside-oitu-profiles)
meshes appear beside Oitu groups on map 11. Across four controlled views,
all 1,065 floor samples beneath the boots matched a reference draw with
the pair removed. The CPU and OpenGL tests covered the toe direction,
foreground wall and right viewport edge. Both 164-frame PC34 runs passed.

The D3 Boots of Speed now follow the PC34 distance palette. The
six-level check covered the upper, sole and gold trim. Controlled
map 11 CPU and OpenGL comparisons also verified that the other three
boot views retained identical output.

## Modern floor at the horizon

[The distant floor](docs/dm1/modern_general_static_ownership.md#distant-floor-and-projected-motion)
now uses the same filtered PC34 lighting on CPU and OpenGL. A stationary
camera no longer creates false vertical motion over projected floor and
ceiling pixels. Tests cover jitter, protected marks and a bright G78
patch beside the Boots of Speed on map 11.

## Modern foreground stone

[Nearby stone surfaces](docs/dm1/modern_stone_grain.md#close-stone-surfaces)
use two perpendicular samples of the rock scan. The CPU and OpenGL
tests measure the visible detail inside 37 flat G78 samples beneath the
first Mummy. The native map 8 Vexirk check preserves the original black
floor behind the left opening. The source joint and ownership checks
remain in place.

## Modern wall outlines

[Diagonal stone edges](docs/dm1/modern_stone_grain.md#sloping-wall-edges)
follow the original wall and floor or ceiling boundary at 4× and above.
The first Mummy encounter checks the diagonal on both CPU and OpenGL.
The interface and indexed ownership remain unchanged.

OpenGL now holds the width constant while restoring opaque alpha and
flipping the readback rows. A host test used the native T446 owner page
and scaled color samples in place of a GPU transfer. Over 31 warm trials
with GCC 15.3 at -O3, median time for the edge pass and row copy fell
from 1.00 to 0.34 ms at 2688 × 1632 and from 0.27 to 0.12 ms at
1344 × 816. These are the central scenes for 3840 × 2160 and 3840 × 1080
at full scale. The timings exclude GPU work, the transfer and display.
GCC and Clang produced identical RGBA bytes to the CPU reference at
4× through 12×, including checks with an unaligned destination and
untouched row padding.

## Modern floor cracks

[Foreground G78 joints](docs/dm1/modern_general_static_ownership.md#foreground-g78-joints)
now follow the original floor in progressive PC34 views. CPU and OpenGL
checks covered all six light levels on map 11. The source crack stays
visible and the generated vertical seam through the stone is gone.
Synthetic checks cover all four directions, protected marks and walls.

The [native entrance walk](docs/dm1/modern_general_static_ownership.md#live-floor-transitions)
also verified that the full and progressive presenters retain the
same G78 joints on consecutive steps. All 16 poses preserved the
expected orientation on CPU and with OpenGL enabled.

## Modern ceiling lighting

The [G79 ceiling](docs/dm1/modern_general_static_ownership.md#live-ceiling-transitions)
now follows the original light gradient on both presentation paths.
Across the first four Hall views, the near ceiling varied by four
levels instead of 122. The native walk and six controlled map 11
light settings were checked on CPU and with OpenGL enabled.

## Modern wall relief

The [built-in masonry](docs/dm1/modern_general_static_ownership.md#wall-relief-under-torchlight)
now lights raised edges consistently on all four sides. The previous
renderer inverted the vertical slope on two sides. A four-sided
test caught the inversion on CPU and OpenGL. The native PC34 Hall,
torchlit map 8 and controlled map 11 checks passed on both paths.

## Modern wall lighting

[PC34 walls](docs/dm1/modern_general_static_ownership.md#live-wall-transitions)
now use the same per-graphic lighting on both presentation paths.
The 16-pose Hall walk verified the repeated near wall and removal
of a second grid of mortar lines. Both 164-frame original-media
checks passed, along with six controlled map 11 light settings.

## Torch and grate in Modern DM1

The [native Chani route](docs/dm1/modern_source_local_light.md#live-torch-transitions-at-the-first-grate)
reaches map 1 with the original torch. Both presenters restore the
lit viewport after removing and replacing the torch. The corridor
and foreground floor show through the grate while all 4,454 opaque
source samples remain protected on CPU and OpenGL.

## Shadows across Modern floor joints

The [grounded contact pass](docs/dm1/MODERN_CONTACT_SHADOWS.md#shadows-across-procedural-floor-joints)
now shades mortar joints on the built-in floor. The bright map 11
test found no isolated highlights through the Oitu shadow on CPU or
OpenGL. Controls covered walls, height, normal direction, custom maps
and casters without mesh bounds.

## Modern compass

PC34 G533 reuses the CSB compass case and dial with DM1 source binding.
The inventory needle follows the party direction. CPU/OpenGL projection,
mirror, source identity and Bob export checks passed, as did the integrated
164-frame PC34 regression. The dial and needle retain a small clearance
in the shared model.

## Normal-resource direct map9 arrival

The original-media direct-stair profile reaches map9 at (12,0,S), tick
33063, with HP 21/72/4. It uses native rest and a third WUUF-funded Ya.
The Green Gem is uncollected in this profile. This establishes arrival,
with the rest of the campaign still open.

## Modern copper and gold coins

PC34 G503 copper and gold coins reuse the CSB radial body with distinct
finishes, embossed rims and milled edges. Raw inventory icons and source
subtypes are checked before selecting the model. Bob, focused CPU/OpenGL
tests and the integrated 164-frame PC34 regression passed. Silver G582
retains its source presentation.

## Modern rolled parchment and waterskin

PC34 G500 scrolls use an authored rolled-parchment mesh with curved paper
and brown curled ends. G505 waterskins reuse the shared CSB body with
DM1 source binding, sewn seams and cap rings. Bob exports and focused CPU
and OpenGL tests passed. The integrated 164-frame PC34 regression passed.
Waterskin inventory icons retain the original charge-dependent graphics.
The models interpret the native silhouettes and palette.

## PC34 center floor-object scale

The center floor renderer uses G2027 view depth for PC34 object bitmaps.
CHANI's sandals now occupy 217 changed pixels near D1C, 127 far D1C
and 59 far D2C, matching the original English DOS capture counts.
[The paired Hall measurements](docs/parity/DM1_PC34_C2500_CENTER_DEPTH_2026-12-27.md)
record the F0635 origin correction. All six original occupied views
match the DOSBox-X viewport.

## PC34 floor piles by cell

[The odd-cell Hall check](docs/parity/DM1_PC34_C2500_CENTER_DEPTH_2026-12-27.md#odd-cells-and-mixed-piles)
covers six opposite-lane placements and two-item drops. F0115 now starts
each PC34 floor pile in its own absolute cell. DOSBox-X confirmed all
990 sandal pixels and four complete shirt and mixed-pile views. A click
at (135,157) picks up the sandals at the corrected edge.

## Modern Hall sandals

[The native Hall route](docs/parity/DM1_PC34_C2500_CENTER_DEPTH_2026-12-27.md#modern-sandal-ownership)
now shows the G554 pair on verified floor in twelve views, including
the clipped D1L and D1R draws. The pickup and drop test checks all
1,995 original background samples and rejects a stale armour subtype
at either edge. CPU and OpenGL agreed on every item sample.

## Modern screen-space floor reflections

The OpenGL presentation traces bounded half-resolution floor reflections
before temporal resolve. Depth and ownership checks reject invalid hits,
with HDR environment lighting retained for off-screen or unavailable data.
The focused offscreen test verified changes only on the floor, zero-strength
behavior and stale-depth rejection. The integrated 164-frame PC34 test
passed. Reflections cannot show hidden or off-screen geometry. Physical GPU
performance remains unmeasured. Set `FIRESTAFF_DM1_MODERN_SSR=0` to disable.

## Adaptive Modern GPU scene resolution

A deterministic controller reduces only the scene target under sustained
load and delays recovery after an unsuccessful increase. The PC34 12×
regression verified 10×, 8× and 6× scenes against their fixed-scale renders,
including protected source pixels, the unchanged HUD and the 12× door
overlay. The measured map 7 scene averaged 19.71 ms after adaptation and
58.24 ms with full scale locked. See `docs/dm1/modern_display_scaling.md`
for the timing method, transient resize costs and quality override.

## Modern high-resolution host presentation

Fixed the inverted renderer success check that skipped large GPU targets.
The PC34 host regression verified the scene resolution, HUD, pointer,
touch, aspect fit and GPU failure fallback. Local offscreen timing for
the 3840×2160 drawable averaged 54.47 ms per warm presentation in one
map 7 scene. See `docs/dm1/modern_display_scaling.md` for the limits.

## Normal-resource PC34 map8 Door97 checkpoint

The bounded `dm1_pc34_normal_map8_door97` profile passed an original-media
replay at map8 (10,23,E), T32819, with Door97 open, the original scroll
uniquely carried, and HP 21/67/4. Three paid Lo doses restored stamina
through the native flask and mouth input. Rest stops at a health or mana
boundary. This receipt used retained local objects. The later Door98 route
and the full campaign remain unverified.

## OpenGL invalid motion rejection

The GPU now rejects invalid previous projections before motion blur in
both quality modes. CPU blur and GL scene tests passed, including finite
motion readback and valid moving sprites. The PC34 progressive test passed
on 164 frames. In a separate controlled check of the map 2 four-mummy
scene at 896×544, forcing the previous camera to face the opposite way
changed 1,020,177 color channels by more than one level with blur enabled
before the fix and zero afterward. Normal game camera cuts reset history.

## Modern Couatl in map 4 corridors

On original PC34 map 4, both CPU and OpenGL bound group 0x102d in
six views. G623 and its two smaller views retained 2,634, 1,132 and
507 source pixels. The G625 views retained 2,923, 1,271 and 563.
Removing a distant teleporter changed no indexed pixels or ownership.
A controlled near field still blocked mesh admission. The G624 mirror
flags were checked against 0x102a. Controlled renders exercised the
G626 bite. The other 26 creatures kept byte-identical vertex and
index data across nine poses.

## Modern boundary wall behind a side door

PC34 map 11 at (1,12) west looks past the side of door 0x9c at (0,11).
F0151 supplies the wall beyond it. Both renderers now stop at that plane.
The original 48×32 wall patch covers 24,576 samples at 4×. The previous
OpenGL result was uniformly blue-grey and the CPU sampled a distant floor.
Both now show stone with red values from 30 to 147. Separate checks cover
all four edges with central and lateral rendering. A closed front-facing
door still sits at depth 1.0 in front of the boundary wall at 1.5.

## Modern wall margins and distant floor

Original PC34 map 11 at (22,13) east and (26,13) west exposed two
texture issues. The F0104 side walls continue above and below the
projected geometry. Both renderers now extend the wall texture along
the view ray while keeping the nearer depth for occlusion. OpenGL
uses the CPU ray traversal at each jittered output column. The
supersampled pass has independent rays at both quarter-pixel offsets.

The F0098 floor starts at viewport row 39, above the 3D horizon at 68.
The floor now fades from physical shading at D4 to captured luminance
at the far clip. Both views match the original dark floor band. The
upper and lower side wall samples averaged 72–75 red on both renderers.
Two-color tests verified the projected wall pattern and the original
ground and ceiling depths.

A stepped wall and a perpendicular corner exposed a wrong OpenGL
face during six of eight jitter phases at 448×272. All phases now
pass on CPU and OpenGL, including the optional 2× color samples.
The largest 12× column buffer also passed a direct ray check.
The 164-frame PC34 regression passed on both renderers with local
dependency archives.

## Overlapping Oitu profiles on map 11

Original PC34 CPU and OpenGL checks covered six views. At (21,12)
east and (27,12) west, the foreground G654 and the dungeon cover all
1,092 G901 pixels. Only G654 enters the scene. The five sensors at
(24,11) produced 25 and 26 final floor writes. Disabling their ornament
changed 13 and 10 pixels. The renderer preserves all writes, including
those matching the floor color. A stale pixel or inconsistent sensor
ordinal still blocks mesh admission.

At (23,13) east and (25,13) west, 500 G901 pixels remain visible.
At (22,13) east and (26,13) west, G900 adds 90 and 89 pixels. Checks
covered the visible knees of the overlapping meshes and every original
floor item pixel in all six views. Tests used local dependency archives.

## Modern Oitu profiles on map 11

Both G654 views at (24,13) now show the Oitu mesh. The D3L2 and D3R2
sensors have zero floor ornament ordinal and no visible footprints.
Changing a distant D5 wall ornament left the native frame unchanged.
A nonzero outer floor ordinal still blocked admission.

Original PC34 CPU and OpenGL checks matched all 2,552 opaque writes
per profile. The knee and fork spanned rows 71–151. The near fork
swapped between columns 61 and 162 when mirrored. All 282 item pixels
in the west view retained their original presentation. The shared
transform reflects the lateral axis for positions, normals and the
previous pose. All 27 creature raster tests passed on CPU and OpenGL.

## Modern Oitu shell, forked feet and strike

On original PC34 map 11, G653 at (22,11) south and G655 at (24,19)
north retained 2,609 and 2,537 source-owned pixels. CPU and GL showed
red-orange shells and both green feet spanning rows 75–150. The source
silhouettes span 75–149 and 75–150 respectively. Controlled views
verified the extended needle during the G656 strike. The other 26
meshes retained identical vertex and index data in nine poses.

## Modern Trolin front pose and profile direction

On original PC34 map 2 at (1,15) south, group 0x109f retained 2,522
source-owned pixels. CPU and GL placed the Trolin’s raised club and
green feet at rows 61 and 143, the endpoints of G635. Two northbound
groups composed in both G636 orientations and in the mirrored G865
view. Controlled profile renders checked the club direction on each
backend. Both 164-frame progressive runs passed with retained local
objects. The other 26 meshes were byte-identical across nine poses.

## Modern Vexirk hood and casting pose

Measured all four original PC34 frames. The G629 pair on map 8 at
(4,8) north retained 2,141 source pixels across the two creature draws.
Both CPU and GL rendered the robes 30 and 33 columns wide, compared
with 30 in G629. Controlled renders verified blue eyes at rest, then
a red robe, white eyes and two blue arcs during the G630 cast.
The other 26 creatures retained identical mesh data in nine poses.

## Modern Water Elemental pool and spray

The revised Bob mesh follows the G651 pool and G652 surge. On map 10
at (8,28) west, the CPU and GL presenters bound group 0x1096 to all
1,288 G651 source pixels. The colored rim reached row 148 in both.
Both native images were measured in the original PC34 archive. The
G652 strike was tested in the mesh renderers. Natural combat playback
of that pose remains unverified.

## Modern Screamer roots and foliage

The revised Bob Screamer has forked roots, a branching ochre collar and
textured foliage. PC34 single and four-Screamer views passed CPU and
OpenGL checks. The other 26 creature meshes remained unchanged. Crown
texture stretches at some edges and motion between source poses is inferred.

## Modern floor apple and cheese

Verified the original PC34 G526 apple and G525 cheese bounds and excluded
four columns of shadow from their mesh widths. CPU and OpenGL checks
passed for the isolated objects, the cheese in the 32:9 side view and
the overlapping group on map 2. The 12× GPU encounter also passed.

## Modern Demon profile

The Bob Demon mesh and profile projection now follow PC34 G658 facing.
All six distance and mirror combinations passed native source checks.
CPU and OpenGL map 12 probes preserved 206 D1 and 374 D2 side-floor
pixels. The other 26 creature meshes remained unchanged. The gait is
inferred and the arm tips are thicker than the source silhouette.

## Modern long-neck glass transmission

Verified G501 and G579 on PC34 maps 4 and 3. CPU and OpenGL kept all
1,413 blue liquid samples in G501 and 178 stopper samples in each view.
A separate dark-to-bright floor test changed 2,583 neck samples per
model and roughly 9,576 empty-body samples. The blue body and all
14,993 samples over a wall were unchanged. The test also checks depth
and material IDs. The single-model path uses the saved floor and
an estimate of diffuse lighting.

## Modern flask transmission in floor stacks

A final clear flask can transmit the same-pixel shaded color of earlier
models in a fully restored floor stack. At (30,20,S) on PC34 map 7,
CPU and OpenGL each changed 939 samples in the empty flask after two
controlled drops. A separate rear-color test passed on CPU, OpenGL and
2× supersampled OpenGL with unchanged depth, motion and material IDs.
See [long-neck flasks](docs/dm1/tripo-item-import.md#long-neck-flasks).

## Modern flask pickup and stacked shadows

Recruited TIGGY through her mirror and used normal pointer input to pick up
G501, G579 and G567 at controlled map approaches. The three backpack slots
showed the correct meshes once the pointer moved away. Two drops onto the
same map 7 cell produced 47 overlapping opaque pixels with the
corrected cell counter at 27/32 scale. CPU and OpenGL restored the
original floor indices for all 47, including six shadow pixels. Restoration requires models for
every draw and no creature writes.

## Modern long-neck flasks

Matched PC34 G501 and G579 to the shared CSB F31 flask profile.
Potion subtypes 6–15 and 20 now use its geometry with PC34 neck heights,
blue or pale grey glass and a brown stopper. Original map 4 and map 3
checks passed on CPU and OpenGL, including all 15 detached shadow samples
per flask. The isolated floor path restores pre-blit static colors for
lighting and rejects a nearby teleporter. Controlled inventory and chest
tests verify slot boundaries, including the first chest’s C544 flask.

## Modern floor flask alignment

The floor mesh now fits the colored G566 and G567 bounds. Both floor
presenters retain the full source mask coordinates and F0115 draw order.
Three original PC34 bottles measured 48 colored pixels across at 4×
on both CPU and OpenGL. The item binding test covers all four directions
and both mirror states.

## Modern green flask

PC34 G566 has a transparent first row and the same remaining outline as
G567 after palette substitution. Potion subtypes 0–5 reuse the existing
flask geometry with a green PBR finish and grey stopper. CPU and OpenGL
render checks and the original-media inventory receipt test passed. The
opaque material approximates glass and liquid without refraction.

## Modern 32:9 side items

PC34 side views now admit a single chest, drumstick or cheese under
the [side visibility checks](docs/dm1/modern_display_scaling.md).
The CPU and GL probes verified four original poses in both side bands.
The central canvas stayed byte-identical with sides enabled and disabled.

## Modern D2 side floor ornaments

PC34 CPU and GL probes preserve 374 native D2 side-ornament pixels
on each side with the Black Flame. The G823 Mummy case preserves 208
pixels. Demon profile views now match PC34 G658 at three distances and both
mirror states. Overlapping and unsupported views stay guarded.

## Native campaign resource handoff

An original-media diagnostic replay used a paid Ya potion and the
original flask to restore WUUF’s stamina from 0 to 131 at T32693. The
route reached the map8 stair. Bounded native rest still failed at T32816.
The replay used retained libraries and objects, so a coherent clean build
and the full campaign remain unverified.

## Modern GL bloom and ambient occlusion

The four-neighbor bloom and ambient occlusion filters now share their
neighbor checks. All 164 PC34 4× canvases from maps 0 and 1 and the
mixed 12× encounter matched the previous bytes. The GL test checks
both filters separately, together and with Gaussian bloom against
the CPU reference, including clipped samples at the four corners.

## Modern side floor ornaments

PC34 D1L and D1R Black Flame views now admit the creature mesh while
preserving all 206 native floor-ornament writes in each view. CPU and GL
regressions passed. Overlapping and unsupported views remain guarded.

## Modern GL wall overdraw

The PC34 mixed 12× encounter at map 2 (28,11,W) averaged 116.1 ms
before and 61.4 ms after ordering the static grid near to far and
skipping hidden wall faces. These are eight warm offscreen compositor
frames on a Ryzen 9 9950X3D integrated Radeon. The complete 12× output
and 164 PC34 4× canvases from maps 0 and 1 matched their earlier bytes.
The GL adapter also compares all four directions in a closed room.

## Modern mixed encounter at 12×

On PC34 map 2 (28,11,W), the opt-in GL test matched all bytes of the
3840×2400 canvas with and without material readback. The control kept
720,144 protected pixels on the source image. Both creature and item
materials produced visible changes when admitted.

## Modern Animated Armour

The initial DM1 study had 137 closed components in four poses.
The other 26 creatures remained unchanged across nine sampled poses. All
27 creature tests passed on CPU and OpenGL. The later
[cuirass update](#modern-animated-armour-cuirass) corrected the narrow strike.

## Modern Scorpion

The owned DM1 study now has articulated tail plates and alternating legs.
Bob verified 69 closed components across four poses. All 27 creature tests
passed on CPU and OpenGL, and the other 26 creatures remained byte-identical
in the nine-pose geometry comparison. The rear tail is higher than G586.

## Modern environment lighting at vertical normals

Four visible pixels in the PC34 G620 Skeleton profile had exactly
vertical normals in a Linux OpenGL probe. The shader previously passed
two zeros to GLSL atan at those pixels. CPU and GL now use the center
longitude at either pole. The creature regression checks all three
HDR channels and reports the failing pixel, channel and backend.

## Modern square alcove

Verified the full-size G262 recess on PC34 map 4 (28, 18) facing east.
The CPU and GL probes agree on all 4,984 opaque samples. On map 2 at
(4, 17) facing east, G582 keeps all 28 item pixels, including five
whose palette index matches the stone behind them.

## Modern ghoul head

Verified G334 on PC34 map 3 (24, 29) facing east. The stone relief
follows the carving. CPU and GL preserve the transparent row in the
original image and the complete 2,861-sample mask.

## Modern lion fountain

Verified all 2,323 opaque PC34 G330 samples at map 1 (1, 22) facing
east. CPU and GL preserve the original mask while shading the lion
and basin separately from the water. A runtime comparison found no
changes outside the main image or on the detached source strip.

## Modern iron wall ring

Verified PC34 G280 at map 5 (28, 22) facing east. The CPU and GL probes
preserve the complete 280-sample mask. The guarded edge pass softens
the exposed loop while keeping the open center intact.

## Modern wood-mounted ring

On map 0 at (9, 12) facing east, the PC34 G272 CPU and GL probes
verified 522 opaque samples, the raised loop and separate timber
mount. Runtime captures showed no differences outside the assembly.

## macOS creature rendering test budget

The macOS OpenGL comparison now has a 120-second CTest timeout. Three
previous passes took 44.58, 52.86 and 57.28 seconds before the first
attempt of [run 52012539077](https://github.com/yeager/firestaff/actions/runs/52012539077/job/160818054118)
timed out at 60.05 seconds. The GL test renders every pose on both
backends. A focused Linux build passed all four creature tests and
confirmed that the Darwin CMake branch overrides the 60-second default
only for the GL test. Native macOS timing remains to be verified in CI.

## Modern front wall hook

Verified all 490 opaque PC34 G268 samples at map 0 (11, 6) facing east.
CPU and OpenGL preserve the mask while shading the timber and iron
separately. Only the hanging part receives inward corner filtering.

## Modern manacle edges

The full-size PC34 G332 outline now softens inward on verified wall
corners. Map 4 (28, 10) facing east passed the original-media CPU and
GL ownership probe. The 4× comparison changed only 444 corner samples.

## Modern wall manacles

Verified original PC34 G332 at map 4 (28, 10) facing east. CPU and GL
preserve the full ornament mask. The plank no longer inherits stone
joints and the iron fittings use source-derived bevels. The focused
wall probe also checks stale pages and the existing calibration modes.

## Modern open chest contents

Verified C537–C544 against the first PC34 chest. Five food slots use
the reviewed models. All pixels outside those slots match the EPX base.
A later write protects that slot while the other four keep their models.
Tests also cover a pickup gap, pointer overlap, eye inspection, stale
chest ownership and closure.

## Modern champion inventory models

Verified an original PC34 apple in backpack C520 and ready hand C507.
At 4× the backpack changed 2,297 output pixels inside its 64×64 slot.
Every pixel outside matched the EPX base. The original-media test also
checks stale state, pointer overlap, later writes, weapon fallback,
Original mode and bounded inventory composition at 6× and 12×.

## PC34 native floor item identities

Corrected the last 20 G0209 native offsets for 32 G0237 object rows.
Verified all 85 offsets and 180 aspect assignments against ReDMCSB,
then loaded G564–583 from the original PC34 archive. Updated the
Modern red flask binding to match the four G567 bomb subtypes.
The [graphics comparison](docs/dm1/greatstone_graphics_reference.md)
records the edition differences and the limits of the metadata check.

## Modern floor and ceiling projection

When a PC34 floor or ceiling pixel covers a vertical face, the Modern
CPU and GL paths now project the texture onto its horizontal plane.
A two-band test checks both surfaces at known ray intersections and
retains the original wall depth. Both paths passed 164 original-media
frames. At map 2 (28,11) west, the 1920×1200 GL capture retained identical
source owners, luminance, writer records and material IDs.

## Modern background behind overlapping creatures

The partial presenter now restores PC34 wall, floor and ceiling lighting
from the actual viewport before the first opaque creature draw. The
original-media check at map 2 (28,11) west covers the wall and floor
behind the second mummy and verifies that the final source owners stay
unchanged. When a verified creature covers a verified floor item, the
presenter now uses the surface captured before the item draw. All 319
covered samples at this pose matched the owner and luminance of an
independent diagnostic draw with the item omitted. The 20 visible item
pixels, door pixels and unsupported overlays retain their original owners.

## PC34 attack bitmap selection

F0115 now selects the second image and its matching D3/D2 cache pair
for Swamp Slime, Wizard Eye, Screamer, Rockpile, Ghost, Black Flame and
Water Elemental. The selector test covers all four directions. The PC34
archive dimensions agree with the Greatstone index for all 542 IMG3 entries,
including the 87 creature images. Live attack playback remains unverified.

## Modern high-resolution GPU shading

The GL adapter uses a 1792 × 1088 shading pass on large drawables. The
offscreen adapter test checks 4K and 32:9 drawable sizes, unchanged material
ownership and a return to the base image after resizing. It does not measure
performance on physical 4K displays.

## Modern creature meshes and materials

Bob-authored and adapted geometry now supplies all 27 source-visible creature
types, with baked gait and strike poses. The focused mesh test verifies all
types and their material roughness. CPU and GL share normal detail and emission.
The Black Flame's attack now spreads beyond its resting silhouette in all
16 cached phases in the focused CPU and GL tests.
Full visual parity and articulated motion vectors remain unverified.

## Modern wall ornament temporal history

Opt-in source luminance history rejection now covers wall ornaments on CPU
and GL. Controlled CPU temporal probes using original PC34 colors rejected
stale history. Actual animated transitions and GL temporal output remain
unverified. See the source light audit for the test settings.

## DM1 blocked-step injury

Non-IIGS DM1 movement now resolves wall, closed-door and fake-wall bumps
through the live F0286/F0321 sequence. CLIKMENU.C F0366:293-308 selects
both leading cells and requests party-damage sound only for positive damage.
Damage remains pending until F0320. A synthetic regression checks a single
champion is staged once. M11 syntax and the focused runtime test passed.
No emulator capture was used.

## Modern source door panel luminance

Authenticated panel previews support opt-in CPU and GL luminance
calibration. Twenty-four original PC34 panel fixtures reduced RGB error
with unchanged ownership masks. Live campaign and temporal coverage remain
unverified. See the source light audit for settings and measurements.

## DM1 timed F0324 candidate protection

Timed explosion and door damage now pass the live runtime context to F0321,
which rejects the mirror candidate after F0324's per-roster random draw.
CHAMPION.C F0321:1826-1835 and F0324:2015-2020 define this ordering.
The synthetic regression checks candidate protection and RNG advancement.
Immediate explosion creation retains its context-free adapter. No emulator
capture was used.

## DM1 F0320 wound-only pending state

Native F0320 now applies and clears pending wounds for roster entries even
when no damage is pending or the champion is dead, following CHAMPION.C
F0320:1720-1727. The synthetic runtime regression checks that this produces
no damage display or health change. No emulator capture was used.

## Modern source wall ornament luminance

CPU and GL now support opt-in bounded luminance calibration for opaque
source-owned wall ornaments. Original PC34 static pose probes measured lower
RGB error with unchanged ornament ownership masks. Temporal behavior and
broader dungeon coverage remain unverified. See the source light audit for
settings and measurements.

## DM1 F0324 party damage staging

Native explosion and closing-door party damage now resolves each champion
through the live F0321 path and stages damage and wounds for F0320.
CHAMPION.C F0324:2015-2020 calls F0321 for each roster entry.
The focused synthetic regression checks dead-slot RNG, delayed HP changes,
and self-damage scaling. No emulator capture was used.

## DM1 F0321 self-damage edition policy

Pit self-damage now excludes Ninja defense on Atari DM1, matching the
MEDIA720 guard in CHAMPION.C F0321:1888-1892. The registered synthetic pit
regression checks Atari and PC 3.4 damage with identical RNG and Ninja XP.
No emulator capture was used for this change.

## DM1 F0312 throw strength and stamina

The F0328 throw planner now applies the source edition's F0306 operand
evaluation order before the action-hand wound penalty. CHAMPION.C
F0306:1078-1104 documents the PC 3.4 and Atari differences. The focused
regression checks both orders at low stamina and verifies projectile energy.
This is source-based verification without an emulator capture.

## DM1 F0317 scent strength ordering

The F0317 adapter now follows the PC source's ascending SCENT pointer and
descending strength index. This preserves the source's mirrored updates when
scents match, including duplicate locations. The focused source fixture
checks both changed and unchanged strength entries. It is a constructed
regression without an emulator capture.

## DM1 F0331 stamina underflow staging

M11 now stages starvation and mana-regeneration stamina underflow through
the shared F0325 pending-damage path. CHAMPION.C F0325 calls F0321 and
GAMELOOP.C runs F0331 after the current F0320, so HP and the damage
presentation update at the following F0320. The runtime regression checks
the intervening HP, pending total and subsequent application. Constructed
fixtures passed with retained runtime libraries. No emulator capture was
used for this change.

## DM1 F0308 signed Luck snapshots

The F0322 defender snapshot now decodes PC34 MEDIA722 Luck current,
minimum and maximum as signed bytes, while preserving MEDIA029 unsigned
values. The shared I34E F0308 resolver also accepts raw byte values and
uses signed bounds without an extra random draw for negative Luck.
Focused regressions cover both edition policies, byte decoding and RNG
order. These are source-based constructed fixtures, not emulator captures.

## Native audible deferred group move regression

The physical F0267 teleporter path now has a focused C61 producer-to-landing
regression on both compact and native queues. The native check verifies the
physical EVENT fields before and after a blocked retry, then checks the
group and ACTIVE owners after landing. A full-pool control checks the
terminal publication failure and retained unrelated EVENT. A separate
off-map control verifies detached retry while another resident blocks the
destination. The fixture is constructed, with
retained runtime libraries. It does not establish original-binary parity.

## Opt-in PC34 source-lit Modern ceiling (2026-12-26)

The final source G79 ceiling owner and displayed VGA palette now drive a
bounded PBR ceiling base-color scale under an explicit opt-in. The three
source surface classes share one palette lookup and viewport scan. Original
PC34 fixtures improve ceiling RGB error at bootstrap, entrance west, and
T447 without changing depth or established object masks. Bright entrance
ceiling lighting and broader visual parity remain open.

## Opt-in PC34 source-lit Modern wall (2026-12-26)

The admitted same-frame wall owner and displayed VGA palette now drive a
bounded PBR wall base-color scale under an explicit opt-in. Original-media
fixtures improve wall RGB error at bootstrap, the west entrance turn, and
T447 while retaining depth, PBR maps, and established object masks. The
entrance wall still has substantial lighting/art error, and wider gameplay
or DOSBox-X color parity remains open.

## Opt-in PC34 source-lit Modern floor (2026-12-26)

The admitted same-frame floor owner and displayed VGA palette now drive a
bounded PBR floor base-color scale under an explicit opt-in. Original-media
fixtures improve floor RGB error at bootstrap, the west entrance turn, and
T447 while retaining depth, PBR maps, and established object masks. This
does not establish broader gameplay or DOSBox-X color parity.

## Opt-in Modern source surface class before shading (2026-12-23)

The three authenticated PC34 owner pages now feed wall, floor, and ceiling
classes to CPU and hidden GPU before PBR shading under an explicit opt-in.
Fixture checks found zero class-ID mismatches and unchanged physical depth
and established object masks. T447 source floor color is still uncalibrated;
normal gameplay and DOSBox-X RGB parity remain open.

## Opt-in Modern T447 floor material study (2026-12-23)

The authenticated first-Mummy fixture measures the floor as the largest
source RGB gap. A one-pose opt-in base-color calibration retains the PBR
normal and roughness maps and lowers floor RGB error from 87.520 to
62.582/255. The Mummy and outside-view pixels remain unchanged. This is
fixture evidence; normal-runtime and DOSBox-X visual parity remain open.

## Opt-in live Modern T447 first-Mummy capture (2026-12-23)

The public original-PC34 T447 `(6,0,S)` frame now admits an exact
same-frame ownership trial in the live Modern presenter. Its G613 Mummy
uses the source-projected 64×82 cutout, replacing an oversized generic
billboard. An offscreen Classic/Modern fixture capture verified the doubled
7,520-pixel Mummy silhouette and unchanged bytes outside the dungeon view.
Its source frame is incomplete outside that view. The fixture measured a
28.396/255 Mummy RGB error and 74.038/255 static RGB error; these do not
establish full gameplay color or DOSBox-X binary parity.

## Opt-in Modern same-frame ownership (2026-12-23)

F0098/F0128 now records wall, floor, and ceiling owners during the same
original-PC34 bootstrap, first-turn, and public T447 first-Mummy draws. The
T447 page also excludes opaque door-frame, button, creature, Scroll, and
G526/G527 floor-item pixels. The live opt-in Modern view consumes that page
after CPU or GPU rendering while retaining geometric depth and object IDs.
The focused original-media probes match independent final graphic
differentials at all 30,464 native pixels in each pose, and CPU/GPU projected
normal masks have zero mismatches. The source HUD stays byte-identical in
the 640×400 composition check. Other poses and static RGB parity remain open. See
`docs/dm1/modern_same_frame_static_ownership.md`.

## PC34 Eye hold panel emulator parity (2026-12-22)

A fresh DOSBox-X Chani Eye hold/release pair and a live native SDL pair show
the same transition. Both skill lines and six statistic rows were four source
pixels too low in the native held panel. Correcting their C557/C559 origins
made the complete champion panel rectangle pixel identical to the original
(0 differing pixels). The released FOOD/WATER frame has no fixed geometry
difference in this pair; remaining pixels track cursor position, random bar
lengths, and elapsed game time. See
`docs/parity/DM1_PC34_EYE_HELD_PANEL_2026-12-22.md` for the bounded comparison.

## PC34 held-object and eye presentation (2026-12-22)

`m11_dm1_real_object_names` passed locally with the original DOS 3.4 archive.
It checked held-cursor rendering for 605 original Things, including the
apple, and verified the source-font object label, object-description panel,
and native eye-button release path. Its in-memory frame checks establish
these runtime routes; they do not compare every cursor or label pixel with
an independently captured DOS executable frame.

## PC34 focused plates and doors (2026-12-22)

Local original-media checks passed for the Level 8 A plate and its native pit
fall, the Level 10 east plate/gate campaign receipt, Door125 button and route,
and the west-facing Door132 approach. The focused PC34 door-button source
control also passed. The Level 10 and door routes use controlled or
test-assisted approaches; they verify those local interactions, not a fully
normal-resource path from the entrance.

## DM1 mirror lifecycle across original editions (2026-12-22)

Eight local original-media lifecycle tests passed for the Amiga playable demo,
Amiga 2.0 English/French/German, Amiga 3.6, FM Towns English/Japanese, and
Atari ST. The controlled source mirror poses exercise recruitment,
cancel/accept and C161 behavior; the Amiga/Towns test also checks its
edition-specific fountain policy. These receipts do not establish pixel
parity for every mirror view or complete edition gameplay.

## PC34 complete graphics record decode (2026-12-22)

`m11_dm1_full_graphics_asset_audit_pc34` passed locally against the installed
original DOS 3.4 archive. It classified all 713 GRAPHICS.DAT records and
decoded all 543 bitmap records in memory: 0 suspicious bitmaps, 35 special
records, 4 empty records and 131 zero-sized placeholders. The combined pixel
digest was `e6f52374ebb6ba51`. This verifies record coverage and decoding;
matching DOS scene composition and other DM1 editions require separate
runtime evidence.

## PC34 normal-resource profile excludes assists (2026-12-22)

The campaign executable now rejects a normal-resource profile combined with
HP, mana or stamina assist flags before gameplay. A local negative invocation
returned code 2 with the new diagnostic; the original-media first-Gold normal
profile passed, and the explicit assisted native-map2 profile completed with
its assisted endpoint receipt. This guards the profile label; it does not
resolve the map3 Teowand route or reproduce the later six-plate checkpoint.

## Normal-resource PC34 first map3 Gold

`m11_dm1_pc34_normal_map3_first_gold_real` passes locally with the original
PC 3.4 archive and no resource refill. The continued party destroys Door48
with the original Axe, activates the timed TP33/HOLD104 transport, takes
Gold287c through the native C013 storage sensor, and returns through Door65
to `(23,30,E)` at tick18985 with all three champions alive. Source C696
places the TP33 button at viewport `(105,63)` with a 12×28 hit zone; the old
generic D1C center missed it. The route now clicks the material zone actually
used by the PC34 wall hit test. This checkpoint does not verify the later
Worm, Teowand or prisoner routes.

## Normal-resource PC34 first map3 supply

`m11_dm1_pc34_normal_map3_first_supply_real` passes locally with the
original PC 3.4 archive and no resource refill. The real-input Katana
controller leaves Rockpile29 alive at HP76 but opens a source-passable path
to the original Axe, three-charge waterskin and Cheese. All three champions
survive to `(24,31,W)` at tick18624. Native inventory and mouth input consume
all skin charges and the Cheese, while the independent ReDMCSB F0331 check
covers the following ordinary nutrition tick, including negative food.
The longer prisoner-release replay continues through this checkpoint; the
first-Gold checkpoint above verifies the later TP33 transport.

## Amiga 3.6 ceiling pits

F0112 now selects the native MEDIA720 ceiling-pit route for Amiga 3.6
and PC34. The original A36 bitmap dimensions and C696 anchors are covered
by an opt-in media test. Full interactive viewport parity remains open.

## PC 3.4 first-turn capture tooling

The DOSBox-X original viewport harness now permits a writable mount only
for a resolved disposable `.codex-scratch` stage. A local PC 3.4 capture
produced distinct initial and right-turn frames; the original archive hash
remained unchanged. The Firestaff wall-collision probe's optional
`--presented-palette` mode exports the active indexed RGB palette without
changing its existing default fixture output. The [capture audit](docs/dm1/DM1_PC34_FIRST_TURN_CAPTURE_AUDIT.md)
records exact pixel-class agreement and the unproven runtime/palette seams.

## Normal-resource map3 Apple recovery

The original PC 3.4 DOS archive replay reaches map3 `(30,31,N)` through the
normal-resource campaign. `m11_dm1_pc34_normal_map3_apple_real` retrieves the
carried original Apple through inventory UI, feeds WUUF through the native
four-frame mouth transaction, verifies exactly +500 food and complete C08
owner retirement, then rests through live game ticks until stamina reaches
100 and wakes with all three champions alive. The test passes locally with
the original media. This is a supply checkpoint, not a Rockpile or prisoner
release completion.

The longer normal-resource prisoner-release replay uses this same
authenticated Apple and REST transaction before its first Rockpile approach.
Its earlier failure was live Rockpile combat at tick18808; the first-supply
checkpoint above now passes.

## PC34 empty line-feed lifetime

F0046 now refreshes the previous message row when F0047 prints an empty
line-feed buffer. The focused trv2 UBSan test passed 210 checks and
reproduced the premature expiration on the previous implementation.

## PC34 scroll centering

The PC scroll raster now centers using the source F0645 width of 6*n-1
for nonempty lines. A focused original-font raster comparison passed
with zero mismatched pixels and reproduced 55 mismatches before the fix.
Full interactive M11 frame comparison remains open.

## PC message wrapping and scroll centering

F20E message scanning now uses the available pixel width and preserves
the source's last-space continuation behavior. Double trailing newlines
no longer add an extra centered scroll line. The focused trv2 UBSan test
passed 205 checks, including width and UTF-8 boundaries. Oversized words
without a space use a safe glyph split where the F20E source leaves the
result undefined. Interactive frame comparison remains open.

## Post-step movement timing

After a successful F0267 step, the DM1 runtime now refreshes F0309
maximum load before F0310 computes the movement cooldown. The public
M11 test covers both F0306 operand orders at a stamina boundary.
A/B verification passed on trv2 after reproducing the old timing error.

## PC 3.4 D0 side-square dispatch

F0125/F0126 now skip C19 and F0108 for D0L/R, following the source
branches to F0112/F0115. F0127 retains both D0C stair halves.
The trv2 scheduler and M11 wiring checks passed, with one media skip.

## PC 3.4 wall-face rotation coverage

The public F0107 raster fixture now rotates the map and party through all
four directions. The focused test passed on trv2 against the current M11
object. This synthetic check covers sensor-face selection, while original
interactive frame comparison remains open.

## PC 3.4 wall face selection

F0107 now samples the actual front or side face for each panel, using
F0171/F0172 direction ownership. A focused trv2 raster test failed before
and passed after the change. Full original-frame parity remains open.

## PC 3.4 door ornament lookup

The shared G0103 lookup now resolves special masks 15 and 16 to
graphics 439 and 440 and rejects unused indices. ReDMCSB STARTUP2.C
and DUNVIEW.C establish the mapping for DM1 and CSB. The focused trv2
UBSan test passed 95 checks.

## PC 3.4 invisible pit material

The F0636 material receipt now omits invisible D3 pits as required by
ReDMCSB DUNVIEW.C:6280–6282. M11 already skips this draw. The trv2
UBSan test passed 166 checks across the pit projections.

## PC 3.4 packed inscription span

The F0168 span scanner now treats 31 after escape 29 or 30 as
an index before checking for termination. Four synthetic cases passed
on trv2 with UBSan; original-media integration remains unverified.

## PC 3.4 cross-map position lookup

F0154 now converts viewport coordinates to global space before searching
target maps, including coordinates outside the source map. Focused trv2
tests cover both axes with UBSan. M11's separate viewport validity guard
still needs review. The inscription fixture now uses escape 30 for THE.

## PC 3.4 inscription escape 29

F0168 uses G0256 for escape 29. The raw decoder now preserves its
ASCII bytes, and the M648 raster gate rejects out-of-atlas cells.
All 32 codes passed focused trv2 checks with UBSan. No escape 29
occurred in the inspected original PC34 dungeon.

## PC 3.4 inscription escape 30 symbols

F0168 uses G0257 for escape 30. The decoder now emits the missing
single-cell entries 0, 1 and 4–9. The focused packed-word test covers
all 32 values and passed on trv2 with UBSan. The original PC34 data
contains only entry 2, so the added symbols are verified with synthetic words.

## PC 3.4 champion status name alignment

ReDMCSB COORD.C F0635 case 18 and TEXT.C F0650 place C163–C166
at the left edge with vertical centering. The PC 3.4 HUD now follows
that anchor. Isolated tests passed on trv2. A local original-font raster
comparison passed all six cases for 1, 4 and 7 characters in slots 0 and 3.
The full M11 original-media integration test remains pending.

## PC 3.4 dead champion name background

F0292 leaves C008 intact behind a dead champion's name before F0650
draws the glyphs. The presentation receipt now clears C159 only for living
champions. A focused synthetic background test verifies the operation order
and preserved bitmap pixels. Full glyph raster parity remains unverified.

## PC 3.4 native floor ornament placement

F0108 now uses the C696 C1502–C1510 anchors and F0635 bitmap centering for
ordinary floor ornaments and footprints. The focused public raster test
checks native placement against source anchors and distinguishes the former
fixed rectangles. Full original-frame parity remains unverified.

## PC 3.4 outer floor ornaments (2026-12-21)

ReDMCSB DUNVIEW.C F0676/F0677 call F0108 for D3L2/D3R2, including
front-door and footprint paths. The renderer now uses native bitmap sizes,
C1500/C1501 anchors, viewport clipping and the right-side flip. A public
M11 draw regression covers ordinary ornaments and both door orientations
with a synthetic asymmetric bitmap. Original PC34 C696 anchors and bitmap
dimensions were checked locally. Full original-frame pixel parity remains
unverified.

## PC 3.4 multilingual scent window (2026-12-21)

ReDMCSB F0267, F0331 and F0108 share the native scent window for I34E
and I34M. The runtime now synchronizes this window and draws its C15
footprints for both authenticated PC profiles. A focused M11 test covers
I34M transport and decay on trv2. Complete original-frame footprint
parity remains unverified.

## Normal-resource PC34 map 8 Door97 and original scroll (2026-12-21)

The continuous original-media replay enters map 8 from the native stair,
uses a paid IAIDO Lo Vi from the original flask to heal CHANI 15 to 26,
then walks through the original imaginary fake wall. Rendered button input
opens Door97 at `(8,23)` by T33956 with HP11/36/21. Ordinary movement
crosses to `(10,23,E)` at T33961, HP8/36/21. Public floor pickup and
inventory eye input read the original scroll `0x9c0d` as
`LIGHTNING BOLT / OH KATH RA.` The native hold keeps the same GameTime;
public inventory input stores the scroll with one physical owner. The
focused full original DOS 3.4 replay exits 0 at T33962, HP8/36/21,
with Door97 open and the same scroll carried. No resource refills or
state writes occur. CHANI later dies during the Door122 patrol approach
in the exploratory continuation; that corridor remains open work.

## Normal-resource PC34 Arena keys, Solid lock and map 8 stair (2026-12-21)

From the verified Arena exit at T33759, WUUF pays eight total mana for two
ordinary Lo Vi casts in the original flask. Native mouth input heals WUUF
11 to 20 and CHANI 19 to 30 while the nearest group is nine squares away.
The changed timing avoids a due projectile at the Arena chest approach:
ordinary rendered pickup retrieves chest `0xA406`, and native chest-slot input
carries its original Skeleton Key `0x28cf` at T33791. The original Solid Key
opens sensor225 and Door `(2,12)` at T33835, HP30/35/21. The Skeleton Key
is then consumed through its two source sensors, opening the Arena shortcut
fake walls. Ordinary movement reaches the real down stair `(4,20)` and
transitions to map 8 `(12,26,S)` at T33878. The focused continuous
original-media replay exits 0 with HP15/35/21, ten live map 8 groups, both
keys retired with zero owners, and the Solid door open. No resource refills,
dungeon-state writes, or synthetic combat are used. The later map 8 normal
resource route remains open.

## Normal-resource PC34 map 7 Solid Key and Arena exit (2026-12-21)

The continuous original DOS 3.4 replay now takes both source-owned map 6 floor
rations at `(28,24)` through ordinary pickup and mouth input. IAIDO receives
600 and 500 food; the intervening original floor item is stowed through public
inventory input with one owner. At the same square, 160 native REST phases
advance T33384 to T33544 with all three alive. Mana changes 13/0/5 to
18/5/10 and stamina 0/0/16 to 112/314/162. Ordinary movement reaches map 7
through the original stair at T33550. In this timing the live route opens
without a Ghost cast. Public inventory transfer restores two-tick movement,
and ordinary pickup carries original Solid Key `0x684d` from `(20,2)` at
T33670. Ordinary Axe actions destroy buttonless Arena Door152 by T33759.
The focused original-media endpoint exits 0 with HP19/34/11, one carried key,
one physical key owner, and the Arena exit open. It uses no state writes,
resource refills, or synthetic combat. A further exploratory continuation
loses the party near map 7 `(4,2)` at T33788 while seeking the Arena chest
key, so full normal-resource completion remains open.


## Normal-resource PC34 native Ghost118 death (2026-12-21)

After the public pre-stair storage below, the original-media party reaches
map 7 `(17,15,E)` at T33421 with HP13/10/5. The live route to the Solid
Key is blocked by original non-material Ghost118 at `(17,16)`, HP1.
CHANI turns south and pays 12 mana for a genuine Lo Des Ew through the rune
panel, mana14 to 2. Native projectile and C25 processing retire Ghost118
at T33426: HP0, raw and typed next `FFFF`, zero physical owners. Party HP
remains 13/10/5 and the live-group-aware route to the original Solid Key
at `(20,2)` opens. The opt-in original-media checkpoint exits 0. An
exploratory continuation later loses IAIDO to depleted food and water at
T33454 before picking up the key; normal-resource completion remains open.

## Normal-resource PC34 pre-stair storage and map 7 arrival (2026-12-21)

At map 6 `(25,25,N)`, T33362, public inventory and floor input store the
three original Rockpile Boulders `0x6816`, `0x680a` and `0x281c` on that
landing, each with one retained physical owner. Public inventory input moves
the original chest `0x6401` from CHANI to IAIDO without advancing time.
Loads become 171/163/37; all three remain alive. The continuous original-media
replay follows the native map 6 stair to map 7 `(12,20,E)` at T33391 with
HP24/29/7 and 17 live groups. It then uses ordinary movement to `(17,15,E)`
at T33421, HP13/10/5. The live-group-aware planner has no route from there
until the paid Ghost death described above. No key pickup or map 8 arrival
is claimed by this normal-resource continuation.

## Earlier normal-resource PC34 map 7 arrival (2026-12-21)

At native map 6 entry `(25,25,N)`, T33361, IAIDO has HP 16, mana 6,
stamina 0 and food -533. A public power-two Lo Vi cast spends his six mana
and transforms the original empty flask; the native mouth raises IAIDO HP
from 16 to 38 at T33362, restores the same empty flask, and preserves unique
item ownership. The continuous original-media replay then follows ordinary
movement into the original map 7 stair: map 7 `(12,20,E)` at T33404 with
17 live native groups. The following Solid-key approach stops at map 7
`(15,19,E)`, T33421, HP 0/3/3. The key and later normal-resource campaign
remain unverified.

## Normal-resource PC34 map 6 arrival (2026-12-21)

At the original Corn2890 mouth decision, WUUF has HP 23, stamina 16/525
and food -275, below IAIDO's HP and stamina. Public inventory input gives
the same finite Corn to WUUF; native F0349 raises only his food from -275 to
325, retires the unique Corn owner, and leaves dungeon time at T33103. The
continuous original-media replay then traverses map 5 and enters the
original map 6 stair at `(25,25,N)`, T33361, with all three alive and five
initial live map 6 groups. A later source-paid Vi and map 7 arrival are
verified in the newer checkpoint above. Full normal-resource completion
remains unverified.

## Normal-resource PC34 Timed Solid and Corn (2026-12-21)

At the three-Iron checkpoint, original carried food ThingE8E0 supplies WUUF
820 nutrition through the native mouth. Five public inventory transfers move
uniquely owned backpack items from IAIDO to CHANI/WUUF without advancing
dungeon time: IAIDO load falls from 443 to 257 and all three heroes have a
two-tick native movement cadence. The continuous original-media replay then
crosses both actual four-tick pad-off windows, opens Door131, and carries the
original Solid288F/icon178 at T33063. Its original lock consumes that unique
key, stops the clock, clears both pads and opens Door126. The party retrieves
and eats original Corn2890/icon169. A later source-paid recipient decision
and map 6 stair arrival are verified above. Full normal-resource completion
remains open.

## Normal-resource PC34 southern grave and third Iron (2026-12-21)

The continuous original-media replay uses source movement-gate waits and
strictly goal-improving F0702 edges at the southern ring. When original
group43 blocks `(17,22)`, ordinary IAIDO Katana action25 produces native
attack receipts: 81 to 33 HP, damage48 at T32835, then 33 to 0 HP, damage40
at T32856. Public movement reaches both original wall buttons; their
separate bits toggle AND166, whose native output opens the key passage.
The third original Iron282E, icon176 and raw payload0089, moves from its
original floor stack through the cursor to inventory. All three distinct Iron
lifetimes retain unique ownership. The southern route passes at T32905 with
HP 68/67/35. The later Timed Solid and Corn route is verified in the newer
checkpoint above. Full normal-resource completion remains open.

## Normal-resource PC34 southern Door72 checkpoint (2026-12-21)

A continuous original-media replay solves the four-alcove Riddle Room, then
uses public inventory clicks to move uniquely owned Thing287C from IAIDO's
full backpack to CHANI's empty slot at T32775. A paid Lo Vi raises IAIDO from
51 to 66 HP and restores the original flask and Katana. Ordinary F0070 pointer
input places IAIDO in front without advancing dungeon time or RNG. At
`(15,22,E)`, T32821, a live group is three tiles away, so the party defers
REST with native mana 7/14/12 and an available Des Ven caster. It opens the
original Door72 through the visible button and reaches T32831 with all three
alive, HP 68/66/36. Native group443 then occupies `(17,22)` and blocks the
prior southern ring approach. The subsequent source-paid retirement and
third-Iron passage are verified in the newer checkpoint above.

## Normal-resource PC34 map 5 and Riddle Room (2026-12-21)

A continuous replay on the original DOS English 3.4 archive waits on the
safe pre-TP54 square until a read-only F0702 projection from the portal's
actual destination has a complete return path. Native time, food, water and
AI continue during the bounded wait. The party then crosses TP54 by public
input, opens original Door60 and descends the native stair to map 5
`(6,20,E)` at T32537 with HP 68/50/36. Bow49, BlueGem129, Mirror134 and
Coin127 retain one original owner each across the handoff. The same normal
run places all four original riddle icons in their native alcoves; source
counters 616 and 135 reach zero and the Riddle Room latch passes at T32680.
The subsequent southern grave/third-Iron route has a later verified checkpoint
above, but does not establish the Solid key or a complete campaign.

## Normal-resource PC34 TP54 crossing (2026-12-21)

At the Treasure Stores return, original group 41 occupies TP54's map 4
destination `(9,17)` at T32151. Seventeen native idle phases move it away.
F0704 then projects exactly one audible hop to `(9,17,N)`, and ordinary
forward input performs that hop at T32168–32169 with the expected BUZZ14
receipt. All three champions remain alive with HP 68/47/35, and the original
four riddle-item owners remain unique. Group 41 then occupies `(10,17)` and
blocks the next source-planned corridor. This verifies TP54 crossing, not
the Door60 or map 5 handoff.

## Normal-resource PC34 Bow, Mirror and Treasure Stores (2026-12-21)

After the native map 4 arrival and two paid Vi doses, the public-input Bow
route returns through map 3 `(8,9)`. Three original Worm 33 Rounds remain
there. The rendered pile selects their actual source identities `a837`,
`a828` and `2821`; IAIDO eats them at T31061–31064 for exact food changes
`-532→-182→168→518`. Each pickup, owner retirement and nutrition receipt
passes. The same continuous original-media replay takes Bow49 and Mirror134,
crosses six native teleporters, retires Couatl42 behind the closed grate with
five paid Poison Bolts at T32022, takes BlueGem129 and Coin127 through public
pickup, and toggles original plate547 twice to close the return pit. All
three champions remain alive at the TP54 approach, map 4 `(3,20,N)` at
T32151 with HP 68/47/35. TP54 traversal and map 5 remain open.

## Normal-resource PC34 paid map 4 recovery (2026-12-21)

After the verified native map 4 stair, two actual Lo Vi doses use the same
original empty flask through public inventory and rune input. WUUF pays mana
6 to 2 and raises IAIDO HP 27 to 42 at T30870–30871; IAIDO pays mana 4 to 0
and raises HP 42 to 57 at T30871–30872. Native ownership and poison ledgers
pass after both drinks. The original Bow is then picked up at map 3 `(10,9)`
and the party returns through the upper stair to map 4 `(0,13)` at T31235.
IAIDO reaches zero HP on that return, so this is a bounded recovery receipt,
not a living Bow/Mirror or map 5 handoff.

## Normal-resource PC34 map 4 arrival (2026-12-21)

A continuous replay on the original DOS English 3.4 archive reaches map 4
`(1,8,W)` at tick 30870 through the native map 3 stair with all three
champions alive (HP 68/27/14). The map 4 entry census finds 12 native groups,
30 retained owners, and unique Gold, Ra, Teowand, flask and Throwing Star
ownership. The final Worm 33 death produces its native Worm Round, which the
party picks up and eats through public input at tick 27289. The controller
uses finite, paid Vi casts and drinks, source movement, observed topology and
one-tick input receipts; it writes no champion resources or dungeon state.
The subsequent riddle route fails at tick 31040 with IAIDO at zero HP, so
map 5 and a complete normal-resource campaign remain unverified.

## Modern DM1 Pain Rat study (2026-12-19)

The [Pain Rat](assets-v2/creatures/modern3d/pain-rat-blender/README.md)
study includes an editable scene and a standalone GLB. Reimport in Blender
5.0.1 preserved 29 mesh objects, 46,592 triangles, four materials and the
parent hierarchy. All four paws touch the ground plane. Animation and
runtime integration remain open.

## Modern DM1 Animated Armour study (2026-12-19)

The [Animated Armour](assets-v2/creatures/modern3d/animated-armour-blender/README.md)
study includes both swords and the four armour pieces listed for creature
18. Blender 5.0.1 reimported the GLB with the same 20 meshes, hierarchy
and pivots as the editable scene. Animation and engine integration remain open.

## Modern DM1 Giant Scorpion animation study (2026-12-19)

The Astra-authored scorpion now has a separate 49-frame stalking, tail-raise,
sting and recovery animation. Blender reopens the scene with 36 animated
articulation pivots and 108 transform curves. The GLB packages these as one
2.04-second clip with 36 synchronized channels. Source pivots, renders and
export are in
[`assets-v2/creatures/modern3d/giant-scorpion-blender`](assets-v2/creatures/modern3d/giant-scorpion-blender/README.md).
Attack contact, joint cleanup and runtime integration remain open.

## Modern DM1 Giant Wasp study (2026-12-19)

The [Giant Wasp](assets-v2/creatures/modern3d/giant-wasp-blender/README.md)
has an editable Blender scene and a standalone GLB. Blender 5.0.1 reimported
all 30 meshes with matching pivots, bounds and triangle counts. Animation
and engine integration remain open.

## DM1 wall text and sensor precedence (2026-12-18)

Visible wall text no longer overwrites a later sensor's ornament in the
active viewport. Focused source-order regressions passed with an isolated
linked M11 object and an unrelated missing-symbol stub. Matching original
frame comparison remains open.

## DM1 wall sensor ornament ordering (2026-12-18)

The active viewport now applies each visible wall sensor's ornament ordinal
in source order, including zero. The last matching sensor owns the result.
Champion portrait sensors retain their separate portrait ordinal while the
wall scan continues to later sensors.
A focused viewport regression covers zero and multiple sensors. The isolated
linked test passed with an older build and an unrelated DM2 link stub.

## DM1 F0311 PC and Atari disassembly (2026-12-17)

The decompressed DOS FIRES executable confirms the F0311 random draw order: base, upper bound, then lower bound. File offsets including the MZ header are 0x10974, 0x109D1 and 0x109E4. The minimum dexterity clamp occurs at 0x109BF. Atari ST 1.2 disassembly confirms the same order without the minimum clamp. After decoding START.PAK, the F0311 body begins at 0x163E4, with draws at 0x163F0, 0x1644E and 0x16466 and the bounded call at 0x16478. These are decoded-body offsets.

## DM1 wounded-hand throwing (2026-12-17)

Native DM1 throwing now uses the original action-hand wound bit. A public action regression checks kinetic energy with a wounded hand.

## Native PC34 pit hop injury (2026-12-21)

Native pit traversal now applies the source rope stamina cost on the first
hop and source injury, wounds and scream on later hops. A focused two-hop
regression and an original-media PC34 A-pit fall passed with newly compiled
engine objects. The original-media checkpoint uses a test-only approach pose;
broader campaign and viewport parity remain open.

## DM1 rope descent capacity (2026-12-17)

CLIMB DOWN now obtains current F0309 capacity before computing rope stamina. A public action regression covers a stale capacity cache.

## DM1 live carrying capacity (2026-12-17)

Native DM1 movement refreshes F0309 capacity before F0310 on every source edition. A public movement test covers stale capacity after stat changes.

## DM1 equipped speed boots (2026-12-17)

The native movement pipeline now resolves equipped C194 boots before calculating movement delay. The public M11 movement regression checks the reduced delay.

## DM1 PC fuse endgame text (2026-12-17)

I34E and I34M no longer execute the MEDIA130 endgame text walk. ReDMCSB ENDGAME.C places this walk in MEDIA130. The remaining F0666 and final cleanup timing still need verification.

## Native Gold57 handoff and assisted descent (2026-12-15)

The authenticated PC34 English normal-resource replay reaches the open
Gold57 door at map 1 (22,21,S). The original object portal, food weight,
Gold consumption and ownership checks pass. The live Mummy group is left
for the Copper encounter controller, which already owns its combat route.

A separately labelled assisted replay passes the original Copper/fountain
gate and first map 2 descent. Assistance raises current HP and replenishes
mana at explicit test boundaries. Normal-resource survival at the Mummy
encounter remains unverified. The first-descent controller no longer
requires a clear corridor before the remaining Screamer is handled.

## Native normal-resource Iron/Solid prefix (2026-12-15)

The authenticated PC 3.4 English campaign passes through the original Iron
and Solid locks, two live Screamer encounters and the next Gold pickup at
map 1 (9,3,W), tick 2372. All three champions remain alive with normal
resources. The endpoint checks native ownership and handles the source's
reuse of the consumed Iron slot for a Screamer Slice. Lo Vi tests account
for real mana recovery on the cast tick.

The longer continuation passes AND55, then encounters the live three-Mummy
group at the Gold57 exit. Survival through that encounter and later maps is
still unverified. No full normal-resource completion is claimed.

## Native Fluxcage expiry after transport

The PC34 C24 path now follows ReDMCSB TIMELINE.C F0261 and DUNGEON.C
F0164 when a previously transported cage expires. A cage back at its
original square is unlinked normally. When the old square has a valid
nonempty chain without the cage, the original search leaves the destination
link in place and frees the C15 record. The focused native control checks
the resulting stale link and subsequent slot reuse. The separate GameWon
path remains unchanged. Empty original squares encounter the source's
BUG0_01 invalid-index behavior and remain fail-closed.

## PC34 Entrance screen pixel match (2026-12-14)

A fresh Release-mode-independent local app build from commit `4c52d6536`
(`Firestaff v3.0.429`) was compared with the original English PC 3.4 Entrance
frame captured in DOSBox-X 2026.08.02. After cropping the DOSBox menu bar and
nearest-neighbor normalization to 320x200, 63,904/64,000 pixels match. All 96
differences are inside the host mouse pointer box `(250,52)-(261,68)`; HUD,
viewport and footer have zero differences. This verifies only the initial
closed-door Entrance menu, not the door-opening sequence, later HoC views or
an in-dungeon gameplay pose. The retained private screenshots and hash receipt
are under `~/.firestaff/screenshots/dm1/pc34-entrance-startup-2026-12-14/`.

## PC34 original viewport capture profile (2026-12-14)

The DOSBox-X viewport capture harness now emits the documented PC34 `svga_s3`,
16 MiB, dynamic-core, maximum-cycle profile and mounts the caller's original
game directory read-only. Its dry-run against the installed local PC34 data
confirmed the generated settings. This only repairs capture setup; no new
original gameplay frame or pixel-parity result was produced.

## English native C14 reclamation components (2026-12-14)

The explicit I34E source path now reclaims an eligible full-pool C14 through
F0165/F0214/F0215/F0166, deleting its real queued EVENT before unlink/drop/free.
The allocator distinguishes a new projectile, accepted magical no-birth,
accepted physical floor drop and terminal failure. Existing NULL wrappers and
other edition policies retain their behavior.

Four focused constructed targets pass: native reclamation, genuine C37/C38
reclamation, paid M11 callers and the retained paid-projectile control. They
cover sensor/teleporter side effects, typed/raw chain disagreement, no eligible
victim, source hand/load ownership, SHOOT, level-up RNG and fatal versus
accepted no-birth charge consumption. Twenty-one retained shared targets also pass, for 25 targets and 27 runs.
The frontend and six original-media fixtures are linked only at this stage.
Separately, a root-local authenticated English 3.4 prefix on the new archives
passes the original Mummy, Gold key and lock at tick720 with both champions
alive, normal resources and explicit native-boot selection. This does not
exercise full-pool reclamation in original media.
These are component results; a full original-media campaign and physical
presentation are not established by them.

## Confirmed mirror status uses the source champion name (2026-12-14)

C040 confirmation now formats the committed party champion's actual name.
The former catalog lookup confused C127/C026 identity with arbitrary text
storage order: an original-media negative control recruited IAIDO correctly
but reported LEYLA. The same test object against the corrected game-view
member reports IAIDO and completes the original Mummy/loss control. Cancel,
error and source rename paths retain their existing behavior; no World layout,
resource, timing or creature logic changes. Broader rename/pixel parity remains
separate.

## Native first Gold gate with normal resources (2026-12-14)

The existing four-key native first-key profile passes against the current
published runtime without resource assists. Real Mummy combat, original Gold
key pickup/consumption and passage through its lock reach map1:(1,3,S) at
tick720 with both champions alive and the native ownership census coherent.
This proves that bounded prefix, not later levels or full resource balance.

## Original Mummy-driven party loss (2026-12-14)

The optional `m11_dm1_source_loss_monster_original_pc34` control passes locally
with authenticated DOS English 3.4 media. Actual catalog NEWGAME and two original
recruitments lead to the original Mummy 169. One explicit edit lowers only the
two current HP fields to 1; all other World bytes are checked unchanged. Actual
regeneration raises HP to 2 before the Mummy's attacks at ticks 524 and 538 commit
both fatal wounds. The test observes source C38/floor/ACTIVE ownership, two
committed damage receipts, fatal mask 3, exactly one party-dead emission and no
native fault, within 85 of the existing 512 Idle phases.

The real source sound sink records decoded SCREAM 7 before THE END. Original
C006/C005 pixels and headless present/clock handoffs pass. Audible device
completion, physical SDL presentation, normal-resource death and saved-game
restart remain separate requirements. The Hall setup uses the retained
campaign input contract's five actual Idle calls after each command; UI-idle
alone had stopped at a partially open original door. This was a test-driver
correction, not missing ReDMCSB logic or a production door change.

## Current assisted native route through Level 12 (2026-12-14)

Published runtime 11755e7ba passes the unchanged Zoooom sequence with genuine
paid wound treatment, the Level 12 Topaz/Emerald/Ra locks, green wall and moving
pits, original Master Key pickup and ordinary descent to Level 13. The replay
stops at map12:(5,3,S), tick 39000, fault0: five keys are uniquely carried but the
required Axe is outside party custody. C04 record 103 references it; that record
has no verified physical owner location, so no recovery target is admitted.
Full native FUSE/END and normal-resource balance remain open.

The same 44-key assisted profile ran for 968.35s with exit1 and no signal
interruption. All owned processes were reaped; archive, executable and profile
hashes remained unchanged. No ZERO_HP_BEFORE_ASSIST marker occurred. This is a
bounded route result, not a completed campaign or physical frontend proof.

## DOS English 3.4 loss presentation (2026-12-14)

Actual F0320 party loss now owns F0444 without inventing victory or FUSE
receipts. The source scream request and 240-frame wait precede authenticated
C006. Successful presentation acknowledgement starts Delay300. Original-font
restart controls retain the input cut and 899-edge window; credits use C005.

Thirteen focused controls pass, including two retained victory targets and ten
input/terminal targets. A root-local original-media pixel/timing control passes
both no-restart and constructed restart-permission cases. It checks every 898
redraw edge, explicitly visits 12816 ms and retains the exact 12817 ms transition.
A separate original-media control starts native NEWGAME, recruits two actual
champions and receives two fatal attacks from original Mummy 169 after a one-time
assist setting current HP to 1. It verifies source C38 ownership, committed damage and party
death, decoded SCREAM sink identity and authenticated C006/C005 presentation.
Presentation acknowledgement is headless. Normal-resource loss, physical SDL,
audible completion and genuine saved-game restart remain unverified. Full
campaign and game/platform parity remain open.

## Source-owned raw keyboard and hold controls (2026-12-14)

The ordinary DOS English 3.4 path now keeps an independent raw keyboard ring,
physical make/break state, current mouse provider and source hold clock.
F0357 cuts the raw ring before the accepted command FIFO. F0361 processes
pending mouse input after each consumed raw word. Host-owned shortcuts do not
later replay as original characters, and ordinary discard retains ownership
after focus loss. Wake, wound and successful map-entry boundaries use the same
source-input service.

Fifteen focused constructed/compatibility targets pass against one coherent
build, including actual SDL queue-filter controls; the three F0003 controls
also pass. Separate root-local original-media NEWGAME, Hall scroll placement,
object names/cursor pixels (605 Things), and genuine recruited-food continuation
controls pass. The Hall control obtains an original ration through a real third
recruitment, completes paid food, then resumes the retained raw-key command.
A normal Original SDL-queued real-window route also completes two resurrections
without debug mode: both candidate panels close and the script is consumed.
CLI `key:` tokens now emit an owned-window make/break pair, so consecutive
presses use the real raw input driver. X11 software presentation is covered;
physical input and GPU presentation remain open. The complete original-media
object control passes 976 records in Original/V2.1 inventory roundtrips,
43 chest residents and original C08 food completion. It retains slot-mask,
hand/slot, chest-chain, release, GameTime/RNG, timer, sound and pixel assertions.
Continuous FUSE/END and normal-resource balance remain open.

## Assisted native Level 12 crossing and Level 13 entry (2026-12-14)

The continuous original-media replay passes the Ruby detour, Level 12
Topaz/Emerald locks, Ra Key, green wall and moving-pit controls. Paid Vi
healing with the party's original flask permits the live crossing at movement
interval 3. The original Master Key is retrieved and the ordinary northern
stair reaches Level 13 at map12:(5,3,S), tick39088, native fault0.

HP/mana/stamina test assists remain active. The run stops on the earlier Axe's
carry assertion: one global owner remains, but the cursor/direct champion
slots do not contain it. Full native FUSE/END and normal-resource balance
remain unverified. See the [run evidence and custody gap](docs/dm1/dm1_pc34_native_timeline_integration.md).

## Native map handoff retains raw group chains (2026-12-13)

F0003 now stages a bounded copy of native raw C04 records alongside decoded
groups. Projectile ownership checks can still traverse C04→C14 while group
admission is private. Invalid counts reject before copying; failure discards
the clone and successful admission publishes the existing raw projection.
The shared chain accessor and projectile validators remain strict.

The same regression object fails on the old native handoff and passes with
the correction, including malformed-count rollback. Existing compact success
and rollback pass unchanged; the twelve current input/compatibility controls
also pass against the corrected core and public CLI runtime.

A local assisted original-media continuation passes map8:(11,12,N) →
map7:(3,5,N) at ticks20473→20474, fault0 and an empty input FIFO. It returns
to Level 10 with the unique Ra Key and defeats Snake126 while retaining it.
It also passes the Level 11 Skeleton/Cross Key and southern Door136 routes.
Continuous FUSE/END, normal resources and complete physical input remain open.

## English source input, freeze and real-menu NEWGAME (2026-12-13)

Accepted movement and UI parents share the original FIFO, including five
ordinary slots, two reserved releases and F0357 pending/discard behavior.
Desktop inventory/formation drops carry explicit owner metadata as ordinary
posts. Freeze, modal and terminal UI retain their own consumers; frozen or
gated polling does not invent a gameplay tick. CSB's 120-byte legacy queue wire
image excludes the new host metadata.

Twelve current constructed/compatibility targets pass in a coherent Linux build. A separate local
original-media menu test starts authenticated DOS English 3.4 NEWGAME on the
native 467-slot backend and verifies the first ordinary Hall move, without
boot/resource overrides. This is bounded startup/input evidence, not continuous
FUSE/END or complete physical-input verification. A separate real-window SDL
route completes two resurrections with presented-candidate waits, a consumed
script and no pending candidate. See the [control inventory
and remaining limits](docs/dm1/dm1_pc34_native_timeline_integration.md#english-source-input-and-ui-ownership-2026-12-13).

## Historical pre-typed-queue campaign reaches Level 10 chest pickup (2026-12-13)

This result uses the earlier View1873312 runtime; it is not renewed coverage
for the current typed-queue View1873872 cohort.

The corrected F0188 runtime passes a continuous original-media replay through
generated Skeleton21 retirement, the Arena shortcut and the original
map7-to-map8 stair handoff. The source generator allocates a free C04 record;
the private controller authenticates generator, type, ACTIVE home/history
and unique ownership instead of assuming pool index18. Paid-attack and
complete retirement assertions remain enabled.

On map8 (in-game Level 9), native Axe combat defeats the original Ruster.
Door133, the B fakewall, C spinner, west/north route and Door122 pass. E's
floor sensor is reached through a fresh ordinary route to its actual square,
rather than requiring its occupied north neighbor. The real actuator, chest
transfer through the pit, native Level 10 descent and pickup of chest2405
all pass. Original C001 has no arrival-direction requirement.

The first stop is now opening that chest through the inventory UI at
map9:(11,1,S), tick20119, native fault0. The private opening sequence contains
an unjustified initial action-hand assumption; its exact failed UI substep
was not logged. The Green Gem retrieval/return and later puzzles remain
unverified. A global unique-owner count does not establish party possession.

This is assisted, scripted original-media coverage with declared current HP,
mana and stamina refills, not normal-balance or physical-input certification.
The private controller is not yet a published full-campaign implementation.
The 430.381-second run exits1 and reaps its child; executable, profile and
original-media hashes remain unchanged and temporary storage is empty.
Scalar receipts: executable `7a7feeaf8af5`, source tar `391575889cf3`,
raw log `2a095142ad05`. Original-data logs remain local.

## PC34 stolen-container death drops (2026-12-13)

F0188 now validates each possession's raw Next using its actual record size.
Container index1 occupies bytes8–15; the previous four-byte calculation read
container0's payload instead and rejected a valid chain before its first drop.
The caller could then finish retirement, leaving the stolen objects unowned.
Original DUNGEON.C G0235/F0156 and GROUP.C F0188 already contain the correct
contract; this is a Firestaff port correction.

A constructed public-input regression produces two genuine F0193 thefts,
including container index1, then kills the Giggler through paid M11 contact.
The same test object fails the final floor-owner assertion with the previous
core and passes with this correction. Both items have exactly one floor
owner, raw/typed links agree and the native fault remains zero. The test is
required on Linux, macOS and Windows. The rendering check reserves the same
16 MiB Windows stack as the game: nested View mirrors exceed the test's
default stack. Rendering and every gameplay assertion remain enabled.

A corrected continuous assisted original-media replay recovers both stolen
possessions, reequips the Katana, retires Mummy22 and opens the original
Solid-key lock at tick18045. It stops at the following optional Skeleton
identity check, which still assumes a fixed reusable pool index. Native
FUSE/END, normal resources and malformed-chain/fatal-return parity remain
open. The owned test process is reaped; media/profile/ELF hashes are unchanged.

## PC34 native campaign through Arena key storage (2026-12-13)

A continuous assisted original-media replay with the corrected English C38
runtime passes all three map5 Iron locks, the real clock/Solid sequence and
the stairs to map7 (in-game Level8). A live blocking Eye is retired by paid
Katana actions, including a legal zero-damage miss. No creature HP, owner,
party pose or RNG repair is used by these route corrections.

The authentic Arena chest key is retrieved by ordinary chest-slot input and
stored through the existing party inventory UI. The test checks its exact
held Thing, unchanged payload, unique final ownership, raw/typed empty
chest Slot and restoration of all prior action hands. The observed opener's
backpack is full; another champion has fourteen empty backpack slots.
Closing the actual selected inventory commits the transfer.

This is a private controller result, not a published controller change or a
complete campaign. The run exits1 at the next Solid-lock approach requirement,
map7:(3,9,W), tick18142, native fault0. The bounded Mummy22 controller
continues after its Katana is stolen; the final real Giggler21 Slot owns that
weapon. No recovery or later lock pass is claimed. Actual FUSE/END, normal resources and
default native physical-input parity remain open. The 406.963-second run
reaps its owned child; original media, profile and executable hashes remain
unchanged. Retained scalar receipts: ELF `4544ada8455f`, test archive
`e9e9f1568db5`, raw log `07c2b404cfda`. Original-data logs remain local.

## PC entrance opening crop (2026-12-13)

The I34E SELECTOR opening now samples the central aperture from the same
source column as its destination, matching `SELECTOR.C F8360:641-648`.
Previously it always sampled column zero, shifting the corridor strip while
the doors moved. Placement, palette and timing are unchanged.

An independent per-pixel source oracle checks all 32 frames with the original
105/128-pixel door widths, including crop boundaries and the remaining right
edge. The same test object fails against the old module at step1, pixel101,33
and passes against the correction. The regression runs without original media
and is required by CI.

Local authentic-media Wayland/OpenGL captures confirm that the closed frame,
first animation frame and last frame retain identical pixels. At step15,
13,169 pixels change, all within the source restoration rectangle
`[45,165) x [33,194)`. Both frontend processes exit and are reaped; original
media remain unchanged. These observations cover this crop correction, not
all entrance timing or other platforms.

## Native English C38 attack ordering (2026-12-13)

Admitted English native attacks now select the target cell before the caster
coin, perform F0207, pass its actual attack result into F0179, and only then
sample the continuation delay (ReDMCSB `GROUP.C:1691-1815,2415-2423`). F0179
requests its source sound inside the flip branch, before the Aspect write and
final deadline draw (`GROUP.C:235-281`). The existing pure wrapper and compact
planning behavior are preserved.

The admitted creature-projectile birth follows real F0516 allocation, linking
and F0238 publication. F0166 clears the new C14 record; its EventIndex stays
zero until the real physical event slot is published (`DUNGEON.C:2136-2138`,
`PROJEXPL.C:43-105`). Native C32-C41 handler failures now stop dispatch before
the next tick instead of discarding a failed mandatory publication. Earlier
attack, sound-request, RNG, Aspect and projectile effects remain intact.

Nine cold native C37/C38 cases pass under optimized GCC and Clang, including
no-target attacks, centered/packed Eye projectiles, a real Couatl sound request,
a rejected sound owner and a genuinely full continuation queue. The latter
retains real C75, C12 and C48 owners. The same GCC test object reproduces the
old erroneous tick103/fault0 result and passes the corrected tick102/fault1
result. Twelve focused executables pass in total, including canonical Luck,
retained Giggler/M11 inventory, admission, I34E vectors, the pure F0179 wrapper
and the existing legacy behavior suite (2915 checks).

The independent arithmetic model uses the original CREATURE_INFO field layout;
its earlier BaseHealth/Attack column error was corrected from `DEFS.H:1574-1585`
and `DUNGEON.C:682-733`. It reproduces Eye energies39/29 and Order/Grey61 without
executing the engine. Regenerate its literals with
`python3 tools/generate_dm1_c38_source_order_vectors.py --output-dir .codex-scratch/c38-vectors`.
The generated header is checked into `tests/`. These are constructed component
results, not native campaign completion. Pool reclamation, earlier C48-full
prefixes, other-edition/player Luck and physical SDL playback remain open.

## Source-ordered native campaign follow-up (2026-12-13)

A completed local original-I34E ZIP run uses the above published runtime and
a private campaign controller. It passes actual consumed-Iron record reuse
as a source Screamer food drop, the Gold57 Mummy encounter and subsequent
Copper handoff, and map2 Gem sheltered preparation at tick9056. The controller
retains real ownership, paid input and source drop checks. Its declared
current-HP-to-existing-maximum assist also handles an over-maximum current HP
value without changing the maximum or reviving a champion.

The controller now resolves the destination's actual Worm owner before its
proximity heuristic. The same runtime passes the living Worm31 bypass at
tick12358, Ghost32's genuine C25 death/smoke retirement at tick12519 and the
Teowand endpoint at tick12539; both original Worm30/31 groups remain alive.
The west-food route also passes. The next stop is the prisoner route at
map3:(5,24,N), tick13689, native fault0, after the Door55 Worm group's real
death and food collection. Its meal guard only recognizes the first four
receipts despite five actual drops; the full-list correction remains unverified.

This is a verified prefix, not native END, normal resource balance or physical
SDL coverage. The private controller is not yet published. The run exits1
after249.459675777 seconds; its child is reaped. The declared assisted FULL
profile and original ZIP hashes remain unchanged. Local raw-log SHA256 is
`6a1d17aafd4e201a2e6c2d85fba6db6f21e30b97792bac33e536b7bf0cc678eb`.
Original media and decoded traces remain local. See [open work](TODO-dm1.md).

## Saturated countdowns and PC sensor policies (2026-12-13)

Authenticated C006 SET at 511 completes as a no-op without masking later producer
failure. The saturation controls retain positive state change and malformed-owner
rejection. PC English and multilingual identity policies now select SET 1 / CLEAR 3 /
TOGGLE 2 for F0268 and threshold 34 for C009. The policy unit passes 471 checks,
and all nine retained targets pass. Other edition policy values are untouched.
See [source and binary scope](docs/dm1/dm1_pc34_native_timeline_integration.md).

## Native unchanged AND wall signals (2026-12-13)

Authenticated AND signals that change neither Data nor output complete without
fault. The same test object fails the baseline and passes three controls after
the correction: unchanged no-op, real C05 publication and malformed-owner
rejection. Classification precedes mutation and preserves producer failures.

## Native moving ATTACK partial-death event slice (2026-12-13)

The moving fear correction also passes its independent literal HP/RNG oracle:
HP982/982/981/981 and RNG4666855f, after a baseline matching the omitted-draw
model. The nine retained targets pass. Separate cold controls also pass the
successful fear/delay draw (gate15, delay21) and authentic fear15 immunity, with
exact HP/RNG and native ownership checks. Live fleeing movement remains
unverified. F0184 resets both ATTACK and FLEE to
WANDER on departure; the earlier test-only ATTACK endpoint was corrected from
that source rule without changing HP/RNG or inputs.

Known resident ATTACK groups delete/remap their native creature events before
survivor compaction and smoke publication. The unchanged constructed attack-slice
test reproduces the old smoke allocation at physical slot 4 and passes the
source-ordered slot 2 result with the correction. The retained six-target suite passes.
Fear, wider lane remapping, final-death and detached paths remain outside this
new proof; see [source scope](docs/dm1/dm1_pc34_native_timeline_integration.md).

## Native per-landing creature possessions (2026-12-13)

Moving partial-death possessions are published on each actual landing before
the next pit's damage draws. The unchanged constructed test reproduces the
old late-order HP result on the baseline and passes the source-order correction.
Broader pit parity remains open; see [source ordering](docs/dm1/dm1_pc34_native_timeline_integration.md).

## Native countdowns, pit smoke and genuine C08 transport (2026-12-13)

Native wall dispatch accepts authenticated latched-zero countdowns and genuine
C05 corridor outputs. Partial pit deaths publish source-owned C15/C25 smoke.
The same combined runtime passes six wall cases, two smoke-policy cases, three
retained pit cases and genuine C08 transport of 70 cold-linked things. No test
oracle or admission state was repaired between paired runs.

The assisted original-media route now passes Mirror and map4 exit, then
Riddle Room at tick 17002. South grave healing stops at tick 17149 after exact synchronous
Vi healing passes; its later HP-floor assertion is corrected only in the
private driver. This does not establish subsequent damage causality or END.

## Native pit group publication (2026-12-13)

Native partial falls retain the original newly unused HP word and compact
packed directions, formation and ACTIVE aspects with the survivors. Resident
F0189 clearing publishes all four HP words after destination drops and before
source unlink. Detached routes keep the sourceX=-1 behavior.

Same-object comparisons reproduce unwanted unused-HP clearing and incomplete
final clearing on the preceding runtimes. Three constructed C09 cases pass:
active-to-offparty partial fall, inactive-to-party partial fall, and complete
resident death. Raw/typed HP, floor/ACTIVE ownership and physical creature
EVENTs are checked. Layouts are unchanged. This is retained-library evidence,
without a new sanitizer/full-production-build claim. Fear, smoke, drop failure
order and wider pit controls remain open. The unrelated existing C08 fixture
fails identically before and after the partial correction.

## Native FUSE/PIT and C24 lifetime ownership (2026-12-13)

World-aware FUSE reads authenticated native ACTIVE ownership. F0446 publishes
packed directions, scalar facing, shield mirrors and the source clock together.
Cage cleanup authenticates the allocated lifetime before freeing it and retains
its exact pending C24 physical identity until the real GameWon pop. A reused
C15/runtime row has independent current ownership; the old pop preserves it.

Constructed FUSE/PIT, five retirement/reuse/transport/capacity cases and the
existing C24 regression pass. Retained test objects were relinked against the
final runtime. World/View/Context layouts are unchanged. This does not certify
original-media END completion or unrestricted receipt capacity.

## Native ignored wall C06 signals (2026-12-13)

Validated disabled/other-cell F0248 chains now complete without a native fault.
Pre-mutation classification preserves every applicable producer's existing failure
path. The same constructed object reproduces the first no-op failure on the old
runtime and passes disabled-only, other-cell launcher and malformed-owner cases
with the fix. C007 allocation exhaustion and C014 empty ammunition remain open.
See [scope and evidence](docs/dm1/dm1_pc34_native_timeline_integration.md).

## Native disabled-generator C05 (2026-12-13)

A validated corridor signal containing only disabled sensors now succeeds as
original F0245 does. The same constructed C65 test object fails on the previous
runtime and passes with the fix, preserving the generated group, source records,
RNG, sounds and real future C37/C65 events. Both retained normal/full-pool cases
also pass. This is component evidence; full native campaign remains open.

## Native ACTIVE direction projections (2026-12-12)

Native F0183 keeps the per-creature packed direction byte separately from
AI's scalar facing. Non-North multi-member groups now initialize coherently.
Partial projectile/F0191 damage, F0205 turns and both core teleporter routes
retain that separation and preserve the stored GROUP.Direction. Teleporters
read the authenticated ACTIVE byte; host row count and source slot capacity
remain separate bounds. Compact, detached and off-map behavior is retained.

Three constructed cases pass: a real queued physical dagger partially kills
a Mummy group through F0212/F0267/F0266/F0217; a real C01 closing door uses
F0241/F0191; and a real self-TP rotates packed55-to-AA/cellsE4-to39 while
scalar1 becomes2 and stored direction stays1. Source phases continue without
fault. Four existing player-melee and nine status cases pass by relinking
their unchanged test objects. Initial baseline scalar85/packed55 evidence is
retained. A Harm Non-Material fixture correctly did no direct damage: source
F0216 returns zero there, and C25 owns the later damage. That expectation was
corrected in the test, with no runtime damage change or seed search.

World147112, Context56 and View1873280 remain unchanged. Actual dependencies,
core archive replacement and retained library hashes were checked. These are
normal retained-library components, without new sanitizer/full-build evidence.
Separate mixed-turn/sparse-slot vectors, M11's remaining packed-direction
consumers, pit partial transport and full original-media parity remain open.

The local assisted native run on these retained libraries passes the complete
map1 prefix and map2 central chest/Matrix Gold/first exit lock. It stops on the
Cavern retired-C14 guard at tick8631, map2 (17,16,S), native1/fault0, all three
champions alive. Exit1 after140.224766291 seconds; child reaped. Raw log SHA256
`40c02056ab6e74844c6c0e41ffb30d8c84df62592539e7f11363e1af91bf1411`.
The original archive/profile/binary hashes are unchanged. This is a bounded
assisted prefix; the Cavern guard and later campaign remain unresolved.

## Native player-melee partial death (2026-12-12)

Source F0190 publishes the surviving ACTIVE formation, packed directions,
scalar facing and shifted aspect lanes. Prior formation is authenticated before
actual F0738 mutation. Stored GROUP.Direction, raw ACTIVE-slot alias, history,
unused HP and RNG are preserved. The last lane also publishes formation.

A short real-input baseline reproduced B1-to-2D while ACTIVE stayed B1; the
actual next C31 was popped and faulted at tick109. Corrected middle B1-to-2D
and last 78-to-38 controls advance to tick110 without fault. The two existing
survivor/freeze cases and nine shield/footprints cases also pass, the latter
with the same compiled test object. The expanded middle/last test has no
identical-object baseline comparison. Mixed-direction/aspect vectors, other
partial-damage callers and a fresh original-media campaign remain open.

## Native spell/fire shields and footprints (2026-12-12)

Actual offered shield actions and paid rune spells now publish physical
C77/C78/C79 events. Shared F0403 handles zero/partial mana, source WORD defense
and full-queue effect order. Footprints update their byte count and scent
window before publication. Expiry reads the actual source event; unrelated
C14 owners retain physical identity. Compact and save/import paths are unchanged.

Nine constructed cases pass: offered shields, partial/zero mana, signed wrap
and expiry, paid fire-shield/footprints casts, a declared cold byte255 boundary
and full-queue prefixes. That byte boundary does not reconstruct 255 prior
casts. Actual dependencies, archive membership and unchanged World/View/Context
layouts were checked. Two runtime units and one test unit were built against
retained libraries. Original-media, sanitizer/full-build, exact redraw timing,
broader scent-window and full F0412/campaign coverage remain open. ReDMCSB
already implements these behaviors.

## Native deferred moves, generators, melee reactions and poison (2026-12-12)

Native C60/C61 retain the complete source GROUP Thing while detached, retry
from the incoming deadline and land through source admission/link/wander
phases. C61 buzz occurs only on an admitted landing. Player melee publishes
its surviving-target C31 reaction through checked F0209; terminal publication
failure preserves the paid damage/XP/stamina prefix.

Native C65 follows real generator creation and sound before disabling the
sensor and scheduling re-enable. Expiry enables the first disabled generator
in the actual square list. Earlier native placement/scheduling failures stop
the later sensor prefix. Native C75 carries champion Priority and WORD Attack,
preserves decrement/byte-count/full-pool ordering and continues on the current
party map. Actual mouth-input antivenin physically removes the recipient's
C75 events while preserving another champion's chain and an unrelated C14.

Five focused targets pass: F0267 group owner, F0322 poison runtime, M11
antivenin, native C65 generator and M11 player C31. The old Worm test's
sleeping-defender oracle failed byte-identically against public and corrected
runtime libraries. It now observes source F0314 wake before PARRY and checks
the actual wake explicitly; damage, wounds, poison and RNG assertions remain.

Three runtime units and five test units were built using retained libraries.
World147112, RuntimeContext56 and View1873280 remain unchanged. Actual compiler
dependencies and archive membership were checked; the other thirteen libraries
were retained unchanged. These are constructed components, without a new
sanitizer/full-build or original-media campaign claim. C60 full-pool/off-map,
C65 earlier wander-publication failure, poison death cleanup, C31 all-killed/
full-pool/Archenemy and complete native campaign coverage remain open.
ReDMCSB already contains these behaviors; these are Firestaff port corrections.

## Assisted native first map2 descent (2026-12-12)

Original English DOS data now passes the continuous native route from Hall of
Champions through the first descent: map2 `(1,30,E)`, tick6741, three living
champions and a passing native ownership/queue census. The original locks,
object portal, AND inputs, Copper/fountain, combat, magic and stairs retain
their actual item/event/creature checks. No extra endpoint ticks are added.

The explicit assisted profile invokes existing helpers once after Copper and
before the descent: all three champions receive HP/current maximum2000 and
current stamina is restored to each unchanged maximum; WUUF mana15→30 while
its maximum stays30. No revival is allowed. NORMAL_RESOURCES is absent, and
the endpoint is labelled ASSISTED. This is traversal evidence, not normal
resource balance or full native campaign completion. The normal probe remains
separate and its earlier party-death result is retained.

Exit0 after133.887697679 seconds; child reaped. Raw log SHA256
`ba4d6f2e6d3d7bd93703b84c4e892ff5e0d452d81e0c294b6f6a52e3af725300`.
Original ZIP and profile hashes are unchanged. Dummy SDL and retained libraries
were used, with coherent Context56 runtime. Only the campaign test unit was
rebuilt for this assisted run. Reproduce with
`tests/profiles/dm1_pc34_native_map2_assisted_probe.json` and the existing
profile runner. Native sparse-event readers use actual occupied slots and
C14 indices; C04 checks use the authenticated ACTIVE-slot union. Genuine food
is collected before crossing AND55, preserving the later Slice-owner check.

## English I34E F0311 creature hit gate (2026-12-12)

The English-policy F0230 path also reads live signed Luck after PARRY, uses
exact source bounds and writes the resulting byte without the F0231 clamp.
A genuine C37/C38 baseline stored2 instead of required -3 (`0xFD`). The correction
passes three genuine signed/zero/positive C38 cases and nine API controls under
optimized GCC and Clang. Existing F0193 headless cases pass on both compilers,
and both M11 inventory cases and the old I34E reference vectors also pass.
For this Luck component only two M10 members changed; its other 14 archives
remain immutable. This is
focused component evidence, not a campaign or complete damage/failure-order result.

Authenticated English DOS creature melee now uses actual post-PARRY Dexterity,
load and source F0309 maximum load. F0311 consumes base/upper/lower RANDOM8
before threshold RANDOM32; the comparison uses unsigned WORD operands.
Original FIRES instructions at decoded-image E170–E1F9 and 278D–27AF establish
that order. Read-only snapshots consume no RNG. REST/creature-DEX255 skip the
calculation. This ordinary-melee component excluded Giggler; the subsequent
English F0193 results are recorded below. Other-edition/unbound paths remain unchanged.

Independent instruction/reference vectors pass, including load, bounds,
unsigned negative threshold, equality, Luck and skipped/invalid inputs. Four
actual F0195→native C37→C38 cases pass, including a declared I34E policy. The
new API has no old-baseline link comparison. Three runtime units and two test
units were rebuilt coherently: Context56, World147112 and View1873280. Only
two M10 archive members and one M11 member changed; other members/libraries
were verified unchanged. Engine/context clients must be rebuilt together;
old Context48 constructor objects must not be mixed with the new core.

A local original-media native run with normal resources passes AND55, the
object portal/Gold57 and Copper/fountain, the latter at tick 5815, HP65/48/40.
It stops with CHANI dead before the first stairs at map1 `(7,23,N)`, tick7058.
Exit 1 after119.104114929 seconds, child reaped. Log SHA256
`e0d0789d8c19fe046308566c194cbc3f5310c54563774718321fc8b3c6b36d38`.
Map2 and normal-resource completion are not verified. Further progression
checks will use explicitly logged, temporary HP/mana assists rather than
optimizing the normal-resource test controller.

This verifies the bounded I34E hit gate, not all F0230 damage, whole-world RNG,
other editions or Giggler theft. Earlier assisted END at19a and older native
prefixes are evidence for their recorded snapshots, not renewed full-route
certification after this shared NPC-RNG change. Dummy SDL and retained
libraries were used; no sanitizer or full production rebuild was run.

## Native continuation with food collected before AND (2026-12-12)

A private controller candidate collects actual Screamer160 food through normal
pickup/inventory UI before crossing AND55. The existing later Slice-owner
check then avoids the previously failed food-return detour. No game state,
resources, budgets or ownership/portal/gate oracles are injected or relaxed.
The local original-I34E run passes both AND inputs, actual object transport,
Gold57 and the Copper/fountain route; its latter endpoint is map1 `(16,26,W)`,
tick 5303, HP47/48/40. Native capacity 467 and normal resources are retained.

The first later failure is the pre-stairs controller death-count check at
map1 `(6,19,N)`, tick 6260. Its local count remains zero without any own-attack
log; the selected group/loop-exit state was not recorded. No native ownership
or group-size bug is established. Map2 is NOT REACHED. Exit 1 after 98.67986358 seconds, child reaped. Raw log SHA256
`aebc837b88df4eb73160b760f81bac4d577a7086fadb16ad4bc4237fa6efbe5c`.
The controller/profile remains unpublished pending its required endpoint.
This dummy-SDL, retained-library run proves neither full native campaign nor
complete combat/resource parity.

## Native F0248 AND/countdown publication (2026-12-12)

Native C005/C006 wall signals now publish outgoing square events through the
canonical native allocator. The former path called legacy-only F0721 and
rejected every such native remote result. Following TIMELINE.C F0248:1211/1288
and MOVESENS.C F0272:1191–1207, Data and OnceOnly changes commit before
outgoing publication. A failed native insertion retains that source prefix
and earlier events, marks a terminal fault and stops later sensors/rotation.
The existing compact transaction and rebase behavior are unchanged.

The identical constructed test object fails the old engine's first native
AND case and passes four candidate controls: actual native C06 updates AND
`0x30` to `0x31` and dispatches its zero-delay C10 against a real raw/typed C00
owner; a two-slot full-pool case preserves both visited countdown/OnceOnly
prefixes and the first remote event while leaving the third sensor untouched;
the two existing compact controls also pass. One core and one test unit were
compiled against retained archives. Only the core archive member changed.
Physical C14 stability is source-audited through the canonical helper, without
a C14 fixture in these controls. No sanitizer or full rebuild was run.

A subsequent local original-I34E run verifies both actual AND55 inputs:
raw/typed `0x31` at tick 3884, then `0x33` and first door-animation state 3
at tick 3946, followed by real door passage. Normal resources and dummy SDL
were used. Two genuine food Slices are then collected through UI with unique owners.
The next stop is the return-walk check at map1 `(18,17,N)`, tick 4100; the
cached route cannot step south into `(18,18)`. Door/NPC/fault state at that
step is not recorded, so its exact world cause remains unclassified. Map2 is
NOT REACHED. Exit 1 after 85.018178992 seconds, child reaped.
Raw log SHA256 `a987d1c14185836e83903763b182dedef21791e6e31c86fafccff2ab56df44db`.
This establishes the bounded AND transition, not full native campaign parity.

## Native creature melee admission and REST wake

The native admission API now accepts current ACTIVE directions independently
of cached C04.Direction, as original F0147/F0148 require. Raw/typed cached
Direction, owner and other metadata checks remain; the compact arm is unchanged.
GCC and Clang baseline objects each fail the one valid cached-East/ACTIVE-South
control and pass it with the correction; negative/legacy controls stay unchanged.
On the final combined Luck/admission archive, seven same-object controls pass:
admission, Luck and F0193 headless on both compilers, plus the two-case M11 UI
executable. No ABI change or genuine full-world admission run is claimed.

The authenticated English native Giggler branch now follows original F0193
rather than generic F0230 damage. Five genuine F0195/C37/C38 controls pass exact
RNG, signed Luck FD/FF, hand/Slot/raw ownership, AI state and F0208 continuation,
including both mandatory-service failure prefixes. Two actual M11 input cases
pass torch/menu and chest/inventory effects with exact load and Luck9/10.
The earlier F0193 ABI64 build passed 15 focused executables, including the
13 other selected regressions recompiled for that ABI. These are constructed
component/UI results, not original-media campaign, normal-resource or physical
SDL completion. Other editions and original BUG0_12 stale Next tails remain open.

Current-map native C38–C41 melee admission now compares raw C04 byte5 with the
authenticated ACTIVE source slot. The typed Cells field continues to describe
formation. The core validates the actual floor/ACTIVE owner, slot bounds and
uniqueness, raw metadata and health before selecting this union arm. The
existing compact admission API and receipt layout remain unchanged.

For a valid living ordinary melee target, F0207 now clears both runtime REST
flags before F0230 PARRY experience and the defender snapshot. This follows
ReDMCSB PROJEXPL.C F0230:1340–1351 and preserves wake on a subsequent miss.
Invalid/dead targets return before this wake, and the projectile path returns
earlier. The new unconditional wake excludes Giggler.

The same constructed test object fails baseline admission at the C38 attack
receipt and passes all three corrected cases: existing fanout, living REST wake,
and empty target preserving REST. Actual F0195 admission, native C37 dispatch
and source-produced C38 are used. Only two runtime units and two focused test
units were compiled against retained archives; all other archive members and
baseline libraries remained unchanged. The three existing compact admission
controls also pass on both engines with the same object; compact F0207 wake is
not covered. No sanitizer or full-production rebuild was run.

A subsequent local original-I34E run verifies a real Screamer C38 receipt at
source tick 2151 and REST wake despite zero damage. With normal resources it
continues through the Iron/Key Of B gates. It stops at tick 3883, map1
`(14,19,W)`, at the first AND55 input check: the queued input0 signal has not
changed raw/typed data `0x30` to `0x31` after the bounded dispatch wait; map2 is
not reached. Exit 1 after 67.052626607 seconds, child reaped. Raw log SHA256
`a189c80ba44fd9927a3e4c4a28247718977213e1760a91f56af518567cfa815e`. The
unchanged route oracle remains under investigation. Dummy SDL and retained
libraries were used; no full native campaign is claimed.

This historical wake component alone did not establish theft or full damage/RNG
parity. Subsequent English-policy F0311 and native F0193 results are recorded
in this document. Other editions, BUG0_12 stale Next tails and generic F0230
Luck handling remain separate limits.


## Original I34E native first Gold gate, normal resources (2026-12-12)

A local original-DOS-data run recruits two champions, kills Mummy 169 through
real action-menu combat at tick 574, picks up the original key `0xa854`,
verifies its unique ownership and consumption at the original lock, and passes the first
Gold gate. It ends at tick 699, map1 `(1,3,S)`, with both champions alive and
normal resources. Native capacity 467 has no fault; fourteen physical/raw/typed
and ACTIVE owners and fourteen queued C37 rows pass the endpoint census.
No observation ticks are added there.

The first attempt performed the identical 21-row gameplay trace but failed
an incorrect test equality between live ACTIVE rows and retained source-slot
storage. The reader now distinguishes those counts and validates bounded,
unique source slots; queued-C37 ownership checks are unchanged. No gameplay,
NPC, resource, RNG or clock write was added by this reader correction.

The successful run exits 0 in 17.15926949 seconds and its child is reaped.
Raw log SHA256 `e8e87369fbf783cbf61243362b68315756dbfbe5be40bc3a1d5deb2538776244`.
It uses dummy SDL and retained runtime archives with changed core/campaign-test
units, not a full production rebuild or physical display/audio test. This is
actual bounded native gameplay, not normal-resource game completion or a full
native campaign. Later full-route readers still need native slot/union review.

## Loaded native group ownership (2026-12-12)

The shared loaded-group validator now admits the current-map native C04
byte5 ACTIVE-slot union after authenticating its actual floor/ACTIVE owner.
Typed formation stays packed; legacy and off-map owners retain the packed
Cells contract. Original GROUP.C F0183:434–435 and F0184:477–478 define those arms.

Two new native controls start with genuine F0195 admission, without raw-byte
repair. Actual F0180 and physical F0267 movement preserve unique floor/ACTIVE
ownership and produce the new-square C37; an invalid source slot makes both
APIs reject without mutation. All eleven existing compact controls also pass.
The same test object fails the baseline at the first F0180 call and passes
all thirteen cases with the correction. Retained archives were used with core
and test translation-unit rebuilds, not a full rebuild or sanitizer run.
M11 Chaos-escape and teleporter callers are source-audited only: no actual M11
escape, original-media gameplay or native campaign is established here.

## Native C37 sensor failure: terminal cut and XP prefix (2026-12-12)

A genuine F0195-admitted C37 is popped and selects a legal ordinary move.
Its source XP/remote prefix succeeds, then a distinct arrival remote meets a
full native queue. Firestaff now marks that failed F0268 publication terminal
and delivers the existing reaction-owner XP prefix once, without replaying
sound. The earlier C20 and first remote remain queued; the later sensor and
C37 requeue do not run.

The same retained test object fails on the public baseline at the terminal-cut
assertion (`rc2/fault0/Steal0/sounds3/queue1`) and passes all nine constructed
cases with both corrections (`rc-1/fault1/Steal150/sounds3/queue2`). This is a
combined two-fix result, not an isolated XP-only differential. No baseline
rerun, original media, native campaign, sanitizer run or full rebuild is
claimed. Physical source restoration, WANDER continuation RNG order and
other generic F0267 receipt owners remain open.

## Opt-in original I34E native NEWGAME construction (2026-12-12)

An explicit test flag now selects the native EVENT pool before F0196/F0195
and their initial producers. The admitted factory English DOS 3.4 graphics
and dungeon owners are authenticated separately. Original source counts give
467 slots; already-produced events are never discarded by a late reset.
Default, save/import and other-edition construction remain separate.

A local original-ZIP probe recruits the original Hall champion through mouse
input and takes ordinary movement to the first stair. At actual map1 admission
T305, all 15 physical groups have matching ACTIVE owners and 15 genuine C37
events in the native pool. Eight actual ticks reach T313 without a native
fault; the C37 count stays at 15. The census proves initial publication and
coherent native state, without tracking event identity or AI dispatch. Raw C04 byte5
is checked against its ACTIVE source-slot alias, separately from typed cells.

The run exits 0 in 6.364 s and its owned child is reaped. Archive, binary and
profile hashes are unchanged. The build reuses retained runtime archives and
rebuilds the core, M11 and test translation units. Raw log SHA256:
`65b6be5303c2791bc3c9eff2b6c19e9088de8e491ff59857ec12264cbe233b27`.
The [two-key profile](tests/profiles/dm1_pc34_native_first_map_probe.json) and
[README command](docs/dm1/dm1_pc34_native_probes.md#native-i34e-startup-probe) reproduce this bounded
scope. Ordinary native startup, full native campaign, custom dungeons,
capacity 2916 and remaining editions are not established.

## Native ACTIVE union survives core writeback (2026-12-12)

Actual F0183/F0195 activation now publishes the stable ACTIVE source slot in
C04 byte5 while retaining packed cells in the typed group and ACTIVE cache.
All World-owned full-record writes in the core use the same serializer:
current-map owners retain that alias, off-map owners publish packed cells,
and free NextNONE rows retain their existing union byte. Possession Slot is
unchanged. F0003 commits using the new staged owner mapping after F0184 has
restored departing groups' cells. Compact serialization remains unchanged.

The regression no longer installs raw byte5 after admission: it asserts the
real F0195 result. Eight constructed cases pass, including F0180's behavior
reset, actual F0003 departure/return, F0189 free-byte preservation and the
existing compact/native sensor controls. The same final test object fails on
the public baseline at genuine F0195 admission. One core TU and one test TU
were compiled; other archive members and PUBLIC ABI remain unchanged.

Reference: ReDMCSB GROUP.C F0183:434–435, F0184:477–478 and F0189:759–766.
This closes the core full-writer projection gap, not full native startup.
Default M11 construction remains legacy. The separate opt-in factory I34E
startup probe above now verifies native construction before initial producers;
source-unowned probes and complete native campaign coverage remain open.
The constructed controls alone do not establish original-media coverage.

## Normal-resource recovery follows the source pulse (2026-12-12)

The prisoner controller now treats genuine stamina recovery as an explicit
phase ending at the next awake F0331 pulse, at most 64 ordinary ticks. Every
tick runs actual AI, checks receipts, living heroes and resident ownership,
and observes finite food/water. An adjacent threat interrupts the phase.
Waiting does not reset the no-damage counter; each phase is one decision with
a separate real-tick bound. No resource or clock field is assigned.

An original-media normal-resource probe verifies 123 phases and 2,120 real
recovery ticks. All phase caps are within 64, every idle advances exactly one
tick and each phase retains its no-progress value. The earlier T29788
recovery-budget stop is passed. The test TU compiles and links against the
retained public runtime; the assisted path remains outside the new branch.

The overall probe still exits 1: at T31214 all three are alive, HP43/16/40,
IAIDO stamina67/763, but retreat is blocked and the controller's one-eighth
stamina reserve refuses a strike. Map4 and complete normal-resource traversal
remain open. The process was reaped. Reference: ReDMCSB GAMELOOP.C:130–138
MEDIA240/I34E and CHAMPION.C F0331:2362–2412.

## Normal-resource prisoner stair handoff (2026-12-12)

The controller now checks current creature contact before its next actual
step toward the map3 stair. It expires movement gates before planning, leaves
future steps for later observations and prevents a turn on the spot from
bypassing that first-step check. Deliberate lure waypoints and the assisted
profile retain their earlier policy. No resource, creature or timer is edited.

A local original-media baseline returned from combat at T28542 with IAIDO
at 16 HP, then walked from `(8,9)` to `(9,9)`, next to Worm33 at `(10,9)`.
The resulting attack killed IAIDO at T28544. With the correction, the same
normal-resource prefix instead moves through `(8,8)`, `(9,8)` and `(9,7)`
with all three alive. One test TU compiles and links against the retained
public runtime, including the verified native sensor correction.

This is a bounded navigation result, not a normal campaign pass. The replay
later exits 1 at T29788 with HP32/16/40 and IAIDO stamina84/763: its
256-decision no-damage guard expires during genuine recovery. All processes
were reaped. The explicit normal probe profile retains full endpoint checks
and is documented as incomplete in the [test procedure](docs/testing/campaign_parity_procedure.md).

## Native sensor failure stops later effects (2026-12-12)

A failed native F0238 insertion now stops the current sensor loop before any
later OnceOnly sensor is disabled. The three common dispatch callers suppress
the final F0271 rotation after that failure. Direct F0189 deletion and F0190
killed-all handling consume their already-produced sound/XP prefix before
stopping cleanup; compact behavior is unchanged.

Seven constructed cases pass with the correction. The same final test object
fails on the public baseline. They include native room/full-queue cases through
actual F0189 and Fireball/F0190, plus the existing compact/native controls.
The full cases retain the untouched later sensor and original sensor order;
success cases disable it and rotate once. Direct F0189 checks switch sound
emissions and XP; the explosion API exposes live XP, not a TickResult output.
The fixture retains source F0304 startup scaling and the real C15 floor suffix.

Reference: ReDMCSB MOVESENS.C F0272/F0276 and TIMELINE.C F0238's separate
MEDIA720/I34E full-capacity branch. This is a source component result, not
native boot, a new campaign replay or physical audio verification. Generic
F0267 and reaction XP receipt ownership, sound-failure ordering, party
preflights and wall paths remain open.

## Fresh assisted PC34 Hall-of-Champions-to-END replay (2026-12-12)

The cleaned campaign controller and checked-in assistance profile pass a new
local original-media replay: exit 0 in 404.152 seconds, native END phase4 at
tick69396, 900 frames and 43 queued sounds, completed1/interrupted0. The child
was reaped. No FAIL or ZERO_HP_BEFORE_ASSIST diagnostic occurred. This records
observations at the instrumented assist sites, not every possible death history.

The test TU compiles and links with 60 test dependencies against the unchanged
public runtime archives. CMake configuration discovers exactly one optional
full-ending registration; the runner's missing-media, environment, timeout and
process-cleanup fixtures pass. The original archive remained unchanged.

Explicit HP/mana/stamina assists and restored temporary planning writes apply.
Normal-resource play, physical presentation/audio, manual UX and remaining
editions stay open. [Reproduction and evidence](docs/dm1/dm1_pc34_assisted_full_ending.md).

## PC34 NW pursuit key-drop recheck (2026-12-12)

The NW Vexirk continuation now rechecks its existing original-key drop
predicate after pursuit. Pursuit may perform real route combat and correctly
return false when the carrier no longer has a location. The caller previously
treated that result as failure before observing the completed key drop.

An original-data assisted replay observed the retired carrier with no physical,
AI or reaction owner and its unchanged original Skeleton Key on map8 `(1,6)`
with exactly one floor and total owner. The public entry compiles and links
with only this header changed; the generic pursuit and final floor/unique-owner
requirements are unchanged. The replay continued to map9 Zoooom and stopped
at its fixed timed crossing. Full public replay, normal resources and END
remain open. See the [evidence and scope](docs/dm1/dm1_pc34_nw_pursuit_key_drop.md).

## PC34 map5 campaign-test boundaries (2026-12-12)

The return from the northern grave now replans against the living Skeleton44
instead of demanding an immediately free destination. An original-data
assisted replay waited four real AI ticks, preserved its HP and unique owner,
then followed ordinary commands through the existing Door73 sequence.

The final stair receipt now starts after the actual movement gates expire.
The same replay verified gate T31523->31524, command T31524->31525, the exact
map6 destination, champion rotation and five living creature owners. An
independent build of the unchanged public campaign entry with only these two
headers compiles and links against the unchanged public runtime archives.
The assisted prefix remains unpublished; full public replay, normal-resource
traversal and END remain open. See the [evidence and scope](docs/dm1/dm1_pc34_map5_live_retry_and_stair_boundary.md).

## Native F0190 sensor-failure boundary (2026-12-12)

Native sole-group death now forwards a failed sensor publication before freeing
C04.Next, retiring ACTIVE, deleting C37 or creating death smoke. Both actual
F0189 entry paths publish only the four raw HP words at the source health-clear
step, preserving the allocated row's native ACTIVE-slot alias. The later real
F0164 unlink sets Next to END; this is distinct from the final free marker NONE.
Compact behavior is unchanged.

Constructed components use actual F0189 deletion and an actual F0213 Fireball
burst against one material Giant Scorpion with empty possessions. Genuine C37, future
C14 and newly published C25 fill the physical queue before the C007 sensor
request. The fatal case retains health clear, unlink, OnceOnly disable, all
three physical events, ACTIVE and the independently derived RNG prefix; it
publishes no remote C05 or later smoke. Positive controls complete cleanup.
These are source components, not paid-cast, native startup or campaign evidence.

The identical final test object fails on the published baseline at each of the
two independent boundaries and passes all five cases with this correction in
normal and ASan/UBSan builds. The unchanged delayed-thud suite also passes in
both configurations without sanitizer reports. All 55 registered cases across
23 selected normal targets pass without skips after normal CMake integration.
This remains a focused cohort, not a full-suite result. The earlier F0188 sound failure
still retains rawHP1: F0189 has not run there. Sensor failure after the actual
F0189 clear instead retains rawHP0. ReDMCSB already contains this ordering.
Remaining per-sensor sound/XP forwarding, later-sensor and rotation fatal cuts,
reclamation, native startup and complete campaign parity remain open.

## Native remote-square sensor publication (2026-12-12)

Native F0267 sensor results now use the canonical square-event scheduler.
The previous group-reaction-only scheduler rejected remote square events after
OnceOnly sensor mutation. Compact scheduling is unchanged. The constructed
F0189 regression verifies actual group deletion with a genuine queued C37,
C05/CLEAR at tick115, preservation
of an unrelated future C14, and a genuinely full physical queue retaining the
source-ordered mutation prefix. English PC34 priority0 remains unchanged.

The identical test object fails on the published baseline and passes with the
correction in both normal and ASan/UBSan builds, without sanitizer reports.
The normal CMake integration builds the registered target; all 46 registered
cases across 14 selected targets pass against the corrected libraries, with
no skips. This is a focused cohort, not a full-suite result.
These are source-component tests, not original-media campaign evidence.
Ordinary native startup, remaining fatal-return propagation and full DM1
campaign parity remain open. ReDMCSB already implements this publication.

## PC34 source sounds and native CM2 attack entry (2026-12-12)

Delayed metallic/wooden thuds now carry source C20 priorities 11/10. Off-party
requests return before allocation; same-map distance does not suppress the
EVENT. F0407 requests combat and delayed wood at the party square while C02
still targets the champion-facing door. Compact canonical sound sorting is
corrected without changing native MEDIA707 physical-slot ordering. Native
full-pool failures retain effects already performed at the source boundary.

Native C29–C31 admission reads raw C04 byte 5 as an ACTIVE source slot, checks
its unique owner/history and validates the actual popped EVENT/payload. Invalid
ownership stops before RNG or later dispatch; off-party and empty-square
source ignores remain skips. The separate compact API keeps packed-cell
semantics. The native shared handler can traverse a valid sparse SFT chain
beyond 64 entries. Archenemy GameWon ignore precedes ACTIVE/history validation, matching source ordering;
ordinary creatures retain full owner checks. Same-object normal and sanitizer
dispatch controls fail with the prior helper and pass with this correction. The
winning World is declared after a real paid-impact C30 producer, not a
naturally replayed FUSE victory.

For non-Chaos WANDER/APPROACH reactions whose first reaction roll is zero,
a bounded F0209 path now follows source movement tests until the party blocks
movement. It performs F0181 cleanup and descending F0205/F0179/F0208
attack-entry publication. Preview copies RNG; actual per-slot
failure preserves its completed prefix. GROUP.Direction and raw ACTIVE-slot
alias remain independent. Other semantic/terrain branches keep their existing
fallback and remain open. Normal and sanitizer pressure components verify four
quarter-size Skeletons with a full queue: two per-creature events publish,
then the third publication fails after its direction/aspect/RNG changes,
leaving the final creature untouched. Two/three-resident success controls
start with a real resident on the incoming projectile cell. A NOT_SELECTED
input-classifier check does not verify the legacy fallback's behavior.

Actual paid-cast/action component tests pass with ASan/UBSan and matching normal
builds, including partial death, off-party and full-heap source prefixes. The
same test objects distinguish published behavior from the correction. All
37 selected registered normal tests pass against the final libraries, including
the source-corrected SWING sound assertion. One older compact C37 test is
excluded after exact public-baseline and candidate controls produced identical
failures. It remains open; this is not a full-suite pass. That older fixture lacks a proven
APPROACH target and puts the party on a wall, so mandatory south movement is
not a source invariant. Local in-memory decoding verifies all 35 rows in the English PC34 program
sound table against source constants. The compact original-data HoC recruitment,
bones pickup and Vi altar input route also passes locally in 4.73 seconds with
its unchanged gameplay log. SDL dummy video/audio verifies transport, not
physical presentation. These are bounded port corrections, not native
startup or a fresh complete DM1 campaign. ReDMCSB already contains the behavior.

## Paid PC34 projectile birth (2026-12-12)

Paid Lo/Mon Ful Ir now reaches source F0212 instead of asking the flight
continuation scheduler to create a projectile. This applies to strict native
PC34 and compact English PC34 admitted by the existing program-MD5 check.
Unknown compact profiles retain their previous path. Public-input tests check
rune costs13/47, source energy72/192, attack90, step2, C14/C48 ownership,
XP/C11 and actual retirement. Weak Lo Des Ven separately verifies energy24→27,
step9→8 and poisonAttack27 at birth; native C75 aftermath remains open.

A valid full source pool with no eligible reclaim still pays XP/C11 and sets
source movement gate4 (3 after End's periodic decrement). Native preflight
checks joint C14/C11 capacity on a private World without mutating borrowed
records. It distinguishes this legitimate NoBirth from malformed ownership,
eligible reclamation and a full host projection with free raw records.

The same final test object fails against published `9b8eb4e08` and passes
under ASan/UBSan with leak detection and halt-on-error. The registered normal
test passes after a dependency-aware rebuild. All 27 focused normal cases
pass in 18.35 seconds, including the twelve terrain cases and projectile,
group, door, allocator, shield/status and compact antivenin regressions.
The broader probe remains
byte-identical: 485 passes, 115 existing failures and 31 skips. The compact
original-data altar route passes locally in 4.17 seconds with its unchanged
log. These are component checks; native startup, eligible reclamation and a
fresh complete campaign remain open. ReDMCSB already contains this behavior.

## Native PC34 projectile damage publication (2026-12-12)

Surviving projectile damage now publishes raw C04 health before the actual
CM2 reaction. The local damage writer preserves a native party-map group's
actual ACTIVE source-slot alias in byte5, including the final F0191 burst
publication. Compact and off-party groups retain packed cells. Invalid
explicit source-slot mappings never fall back to a host-row index here;
the existing admission/fault policy and general map-transition writer remain
separate.

The final constructed regression fails against published `e6169e5b7` and
passes with the correction. It verifies native, compact and off-party hits,
actual C15/C25 creation, C14 retirement, retained C37 history and two invalid
source-slot boundaries. Twelve registered normal tests and one standalone
terrain case pass. The new regression plus twelve focused ASan/UBSan checks
pass with leak detection and halt-on-error. The broader probe is byte-identical
to the baseline: 485 passes, 115 existing failures and 31 skips. The compact
original-data altar route passes locally in 4.98 seconds with its unchanged
gameplay log.

The fixture explicitly supplies raw byte5's constructor-boundary
postcondition after genuine F0195 ACTIVE creation. Actual F0183/F0195
projection, ordinary native startup, complete death/drop coverage and a fresh
full campaign remain open. No Fireball observation subsystem or campaign
controller changes are included.

## Native PC34 C73/C74 and WINDOW components (2026-12-11)

Paid Lo/Mon ThievesEye and PartyShield casts now publish physical C73/C74
with genuine C11 joint admission. A real charged Conduit offers WINDOW in
its source menu; pointer selection uses the real stamina/RNG/charge path.
Pre-cost WINDOW preview advances only a local RNG copy, then checks the
actual source publication and C11 on a heap World copy.

C73 preserves the source byte wrap and opaque current Priority/B/C. The paid
spell increments before publication; WINDOW publishes before incrementing.
C74 preserves signed16 defense and B, opaque Priority/C and source quartering
when old defense exceeds 50, while keeping the original unreduced duration.
Mandatory STATUS-output capacity is checked before expiry pop. Same-tick
partial failure retains completed source effects, with no fabricated rollback.
Actual status requests preserve C71 icon material and unrelated C14/C25/C72
and consumed Fluxcage histories.

The 69-case cohort has 68 passes and one original-media skip, plus standalone
terrain. That compact original-data altar route passes locally in 4.58 seconds.
Seventeen focused ASan/UBSan cases pass with leak detection and halt-on-error
in 32.17 seconds. The broader probe remains byte-identical: 485 passes,
115 existing failures and 31 asset skips. These are source/component results;
ThievesEye raster/original pixels, remaining status families, native startup
and a fresh complete campaign remain open. Ordinary M11 stays compact.
See [C73/C74 boundaries](docs/dm1/dm1_pc34_native_timeline_integration.md#native-c73c74-and-window-events-2026-12-11).

## Compact PC34 antivenin regression (2026-12-11)

A test-only regression verifies existing F0323 behavior through genuine
F0322 poison chains, paid Lo VI BRO and another hero's public mouth input.
Both recipient C75 deadlines disappear while another hero's exact payloads
remain. Real compact C14 raw/runtime indices rebase and C25 ownership stays
intact. Subsequent source phases damage the still-poisoned control hero
without poisoning or damaging the cured recipient.

The normal case passes in 1.03 seconds and ASan/UBSan with leak detection
and halt-on-error passes in 1.25 seconds. The shared runtime archives are
byte-identical before and after the test-only sanitizer build. No engine
behavior changes or failing baseline are claimed. Native physical F0323
and the source death-at-zero-byte-count exception remain open.

## Native PC34 C72 potion shield components (2026-12-11)

Actual paid Lo/Mon YA BRO creates a real potion; public inventory and mouth
input then applies its shield to another hero and publishes that recipient's
physical C72. The native mouth route checks profile, raw/decoded potion,
future deadline and queue space before flask mutation. Later publication
failure stops audible and hash tails without inventing rollback of earlier
source effects. Empty-flask identity, power and do-not-discard survive.

Expiry uses signed16 B.Defense, including zero/negative current payloads and
wrap, preserves opaque C and rejects missing STATUS-output space before
source owner removal. Successful expiry emits the targeted STATUS request.
Same-tick partial failure retains the first completed expiry.
Sparse C14/C25 and consumed C24 owners survive. M11's actual border renderer
and material gate now use source F0659's partyShield>0 OR championShield!=0,
including negative champion shield. The component swallow check uses owned
synthetic PCM, not an original-sample or physical-playback claim.

The 67-case cohort has 66 passes and one original-media skip, plus standalone
terrain. That compact original-data altar route passes locally in 5.08 seconds.
Fifteen focused ASan/UBSan cases pass with leak detection and halt-on-error
in 17.46 seconds. The broader probe remains byte-identical: 485 passes,
115 existing failures and 31 skips. Ordinary M11 stays compact; native C73/C74,
remaining status families, startup and a fresh complete campaign remain open.
See [C72 boundaries](docs/dm1/dm1_pc34_native_timeline_integration.md#native-c72-potion-shield-events-2026-12-11).

## Native PC34 C71 invisibility components (2026-12-11)

Paid Lo/Mon OH EW SAR casts publish real physical C71 owners together with
source C11 admission. The invisibility byte and lifecycle mirror wrap at 8
bits; the byte is deliberately not equated with pending-event count. Current
opaque Priority/B/C fields, sparse C14/C25 owners and consumed C24 history
survive expiry. Missing output space rejects the mandatory zero transition
before popping its owner.

Actual M11 inventory/leader/facing requests own each hero's icon material.
Paid 255→0 and expiry 0→255 preserve the preceding material. Two genuine
same-tick expiries 1→0→255 retain the first source redraw's zero value instead
of sampling the phase's final 255. Renderer fill, material admission, palette
remap and formation pickup use the retained material. This is component
state/render-path coverage, not an original-pixel or complete pointer proof.
A real sparse C37/F0209 fixture observes Screamer visibility returning after
expiry across an open-pit barrier; Black Flame sees through invisibility.

The 66-case cohort has 65 passes and one original-media skip, plus standalone
terrain. That compact original-data altar route passes locally in 5.33 seconds.
Fourteen focused ASan/UBSan cases pass with leak detection and halt-on-error
in 9.75 seconds. The broader probe remains byte-identical: 485 passes,
115 existing failures and 31 asset skips. Ordinary M11 remains compact;
remaining status families, native startup and a fresh complete campaign
remain open. See [C71 boundaries](docs/dm1/dm1_pc34_native_timeline_integration.md#native-c71-invisibility-events-2026-12-11).

## PC34 invisible-party awareness random bit (2026-12-11)

Both F0818a and the loaded-core F0200 path now use the source one-bit
random result when checking invisible-party awareness. ReDMCSB
`GROUP.C F0200:1398`, `DEFS.H:4` and `BASE.C:1710–1718` distinguish this
from modulo-one, which always returned zero while still advancing the RNG.
The correction preserves the existing source LCG and draw count.

An independent literal-LCG oracle fails against the preceding published
runtime and passes with the two corrected calls. Actual F0195/C37/F0209
history covers both bit values, physical ownership and descending attack
fan-out. The unchanged visible-party control also passes. The 65-case cohort
has 64 passes and one original-media skip; standalone terrain and thirteen
focused ASan/UBSan cases pass with leak detection and halt-on-error. The broader
probe is byte-identical: 485 passes, 115 existing failures and 31 asset skips.
These component results do not establish full native startup or campaign
parity.

## Native PC34 C70 light components (2026-12-11)

Actual charged LIGHT pointer input and paid Lo/Mon Light, Darkness and
MagicTorch casts publish physical source C70 events. Signed16 decay and
wrap, opaque current Priority/C, fresh successor fields, overdue deadlines
and current party-map selection are checked. Zero-power expiry still emits
the source palette refresh. A real presenter on an owned synthetic image
establishes a known cache, then actual M11 idle phases invalidate it through
the C70 consumer; this is component presentation evidence, not original
pixels or a full Draw capture.

Combined C70/F0330 preview checks both mandatory events with genuine source
new/update operations on a heap World copy. It handles exactly one free slot
and existing physical C11 reuse without touching borrowed Things or floor
links. Actual native C11 failure stops the C70 action/cast tails and clocks.
The same public EnterRune fault oracle passes on the corrected frontend and
fails on a hybrid with only the preceding frontend replaced; the current
core, headers and selector remain identical. This is a hybrid control.

The optimized 62-case cohort has 61 passes and one media skip, plus standalone
terrain. The final expanded C70 target passes separately. The skipped compact
original-data altar route passes locally in 4.87 seconds. Twelve focused
ASan/UBSan cases pass with leak detection and halt-on-error in 4.26 seconds.
The broader probe is byte-identical to the preceding snapshot: 485 passes,
115 existing failures and 31 asset skips.

Ordinary M11 remains compact. Remaining status families, C60/C61/C65,
capacities, native startup and a fresh complete original-media campaign
remain open. See [C70 integration boundaries](docs/dm1/dm1_pc34_native_timeline_integration.md#native-c70-light-events-2026-12-11).

## Native PC34 checked C04 allocation prerequisite (2026-12-11)

The native allocator now distinguishes unused, reclaimed, exhausted and
faulted outcomes. It follows source F0165 map/square/Thing order and I34E/I34M
protection/possession rules, then uses actual F0189 cleanup before the F0166
full-row clear. Constructed actual F0195/C37, sparse C14, C25 and consumed
GameWon C24 history verifies that reclaim retires the chosen group without
combat drops, RNG, sound or unrelated owner changes.

A genuine allocation receipt keeps the zeroed row transient. Exact unlinked
cancellation and initialized single-floor-owner completion are checked;
party completion verifies unique ACTIVE and its raw source index. Linked-row
cancel, duplicate floor/ACTIVE, wrong raw index and malformed bounds reject.
The positive party fixture explicitly constructs the F0185 boundary after
actual F0514/F0195 history; it does not claim that constructor is integrated.

The optimized cohort passes 60 registered cases with one media skip among
61, plus standalone terrain. The skipped compact original-data altar route
passes locally in 5.55 seconds. Eleven focused ASan/UBSan cases pass with
leak detection and halt-on-error. The broader probe is byte-identical to the
preceding snapshot: 485 passes, 115 existing failures and 31 asset skips.

F0185/C65 wiring, killed/deferred C60/C61 completion, the existing F0183/F0195
raw ACTIVE-index projection, capacities, native startup and a fresh complete
campaign remain open. See [integration boundaries](docs/dm1/dm1_pc34_native_timeline_integration.md#checked-c04-allocation-boundary-2026-12-11).

## Native PC34 Fluxcage creation and expiry components (2026-12-11)

F0224 now creates real cell0 C15/C24 owners with source T+100 expiry. M11
profile checks precede source action costs, while legitimate wall/stair/raw-full
no-ops retain those costs. Actual complete-Firestaff pointer input selects the
offered Fluxcage row and verifies publication, time, stamina and ownership.

F0261 now distinguishes ordinary unlink/free from GameWon consumption, which
retains the field. Durable consumed-owner receipts support physical EVENT-slot
reuse, stable hash/clone, later F0267 movement and unrelated floor Next changes.
The old M11 frontend fails the same indexed-action oracle against the current
core, while the corrected frontend passes; this is explicitly a hybrid control.
Four-direction/exactly-two-other-cages Chaos reactions use genuine F0195/CM3
producers. Raw/source identity is tested independently from runtime slot index.

The final cohort has 59 passes and one media skip among 60 registered cases,
plus standalone terrain. The skipped compact original-data altar route passes
locally in 10.14 seconds. Ten focused ASan/UBSan tests pass with leak detection
and halt-on-error. The broader probe remains 485 passes, 115 existing failures
and 31 asset skips, byte-identical to the preceding source snapshot.

These are constructed component/input results. Moved C24 expiry without
GameWon still rejects before the unsupported BUG0_23 transition. Runtime32 C15
pressure, remaining event families, native startup and a new full campaign
remain open. See [integration evidence](docs/dm1/dm1_pc34_native_timeline_integration.md).

## Native PC34 damage-hide and Vi altar components (2026-12-11)

F0889 now produces source-timed C12 damage-hide events at open T, with
same-physical-owner repair, opaque-byte preservation, dead-owner retirement
and frame-independent M11 graphics. Native altar pointer input binds its
PC34 profile before hand/F0267 mutation, then genuine C13/C15/C25 events
perform the source 2/1/0 sequence and F0283 revival. The unknown-profile click
has a behavioral failing control and passing corrected production path.

The optimized cohort passes 58 registered cases with one original-media skip,
plus standalone terrain. The skipped original-data compact altar route passes
locally in 5.23 seconds. Nine focused ASan/UBSan cases pass with leak detection
and halt-on-error. The new frontend fixtures now perform production shutdown;
the sanitizer exposed audio leaks in their earlier repeated initialization.
The broader probe remains byte-identical to ced2f3736: 485 passes, 115 existing
failures and 31 asset skips. Native original-world exports are rejected rather
than inventing compact EVENT/free-list history; compact controls still pass.

These are component results, not ordinary native startup or a fresh complete
campaign. C15 runtime pressure, other families, expanded capacities and moved
Fluxcage expiry remain open. See [integration evidence and gaps](docs/dm1/dm1_pc34_native_timeline_integration.md).

## Reusable campaign verification procedure (2026-12-11)

Documented the DM1 test workflow for reuse with CSB and DM2 in
[the campaign test procedure](docs/testing/campaign_parity_procedure.md),
including reference/edition locks, actual input routes, assisted versus
unassisted evidence, concurrent CAST phases, verification commands and an
evidence-record template. Replaced the obsolete DM2 stub/extraction guide.
Added a per-edition acceptance checklist and route ledger for CSB/DM2 reuse,
and made historical END evidence explicitly snapshot-specific.
Named registrations and local links were checked; this documentation does
not add campaign or platform parity evidence.

## Native group continuation and deferred-move blocking (2026-12-11)

F0180 loaded-chain wandering, F0401 frightened cleanup and F0209 attack fanout
now stage source C29-C41 events in the private physical queue. Actual F0195
bootstrap tests verify sparse/LIFO slots, unchanged raw/decoded/live C14 owners,
full-queue and malformed-owner rejection, and the two-creature descending
F0179/F0208 attack fanout with exact source events, aspects, RNG and heap history.

The ordinary F0252 C60/C61 consumer now checks the EVENT destination before
teleporter/pit processing. Blocked non-Chaos groups consume no RNG or sound;
retries retain EVENT time+5, including overdue events. C61 requests its mode1
buzz at the admitted EVENT/Chaos-adjacent square before F0267 transformation.
A real F0267-created detached C60 reproduces the previous blocker bypass;
the corrected runtime passes both C60 and source-shaped C61, repeated retry,
clear C61 sound order and Chaos random-gate failure/success cases.

All 44 selected registered regressions and the standalone F0209 terrain test
pass on TRV2. The broad M11 comparison is byte-identical to the preceding
published component batch: 485/631 passed, 31 skipped, 115 existing failures.
These are constructed component/runtime proofs. Ordinary M11 still uses the
compact queue. Full native C60/C61 ownership/insertion, remaining event families,
source capacity migration and an asserted-native original campaign remain open.
The detached-teleporter ACTIVE alias in ReDMCSB is a separately documented
source finding with original-binary behavior unverified.

## Native queued-projectile impact ownership (2026-12-11)

F0266 now authenticates still-queued C48/C49 owners against physical EVENT,
raw/decoded C14, live runtime and floor links before collision RNG or mutation.
Queued impact checkpoints remain distinct from the current popped event.
F0215 retires the projectile while its EVENT is still occupied; F0214 then
removes that exact event. Actual F0267 group-move tests verify source and
destination impacts, C48 whole-square skipping, C25 slot reuse and exhaustion
of the C15 pool without damaging an existing explosion.

World-aware floor-link transactions preserve authenticated C14.Next changes
and restore active checkpoints on rollback. Native input boundaries stop on
latched faults and active transactions. Successful native empty ticks advance
world, timeline and EVENT-pool clocks together; malformed future projectile
owners reject the end-of-input clock advance. This does not claim that an
arbitrary input prelude is read-only before discovering a malformed future owner.

All 41 selected registered regressions and the existing F0209 terrain executable
pass on TRV2. A fresh public-source-only ASan/UBSan build also passes the three
current/queued projectile tests with leak detection and halt-on-error enabled.
The broad M11 candidate output is byte-identical to the preceding
current-projectile batch: 485/631 passed, 31 skipped, 115 existing failures.
These are constructed component/runtime tests. Ordinary M11 admission,
remaining event families, larger custom-dungeon C14 capacities and an
asserted-native original-media campaign remain open.

## Native current-projectile dispatch and C25 slot reuse (2026-12-11)

The opt-in F0887/F0219 path now uses physical C4 extraction and a by-value
current-event checkpoint. Constructed tests exercise actual C48-to-C49
motion, C49 decay, strict owner/profile/SFT rejection and requeue binding.
An actual fireball wall hit reuses the popped slot for C25; retiring C14
preserves that new event and the original stale EventIndex. F0215 frees the
current C14 last, after Slot movement, while authenticated link checkpoints
allow C15 publication to update its preceding C14.Next.

A synthetic full-SFT failure verifies rollback of both floor writes and the
popped EVENT/C4/free history/RNG. Stable hashing rejects invalid empty pools,
in-flight receipts and dispatch faults; a live sparse C25 hashes through its
real source authority without flattening native state into a save format.
All 38 selected source-shaped regressions and the existing F0209 terrain
executable pass on TRV2. These are synthetic component/runtime proofs, not a
native-backend original-media campaign. Queued F0218, remaining families,
startup admission and main-loop fault propagation remain open.

A source-audio probe assertion now checks MARKER_NONE and original door-rattle
index 2 instead of a legacy host DOOR marker. Compared with isolated 8c38,
this is the sole broad-probe change: 485/631 passed, 31 skipped, 115 failed.
The side-panel stub and minimap/asset-fixture problems are documented for
further reference audit; their failures are not accepted as renderer proof.

## Source EVENT.C.Ticks byte-width runtime regression (2026-12-11)

ReDMCSB 2021 DEFS.H:913 declares EVENT.C.Ticks as one unsigned byte. The
F0887/F0209 bridge now reads only that byte while retaining the complete raw
C word in the event receipt. In the constructed same-map C04/ACTIVE fixture,
0x0022 and 0x8522 must produce identical F0208 continuation time/state and
remainder; 0x0023 must increment the remainder by one. The unchanged 8c38
runtime fails behaviorally with remainder 34081 instead of 33 for 0x8522;
the corrected runtime passes, including exact source timing and WANDER guards.

All 37 selected native-backend, C11, C14/C20/C25, group and F0248 regressions
pass on TRV2, as does the existing F0209 terrain executable. The broad M11
probe produces byte-identical 633-line output to the isolated 8c38 baseline:
484/631 passed, 31 asset skips and 116 existing failures. These component
checks do not establish native-backend admission or campaign parity.

## Native PC34 projectile birth and C11 lifecycle components (2026-12-11)

Native F0212 now allocates the first C48/C49 in the physical EVENT pool and
binds F0238's returned slot to both raw and decoded C14.EventIndex. The
constructed TRV2 regression passes for sparse-slot ownership, LIFO reuse,
source four-bit StepEnergy, preservation of existing owners, full-pool
rejection and failed floor-link rollback.

The shared native C11 lifecycle preserves physical slots, source half-distance
rescheduling and opaque B/C bytes when marking the action hand after a throw.
Its constructed TRV2 regression passes for actual F0212-created owners,
sparse slots, timing branches, stale-owner rejection and removed champions.
These are component proofs. Ordinary M11 still uses the compact backend;
native startup, in-flight F0219 continuation and a native campaign remain open.

## Opt-in PC34 pool/heap components and producer bridges (2026-12-11)

Added an explicit native EVENT pool/C4 backend with physical-slot payloads,
MEDIA707 ordering, source LIFO reuse and physical F0652 merge traversal.
C01/C05–C10 effect updates and replacements, C02 conflict retirement,
source-controlled placement repair and structural pool/heap/free-list
validation are transactional. Legacy scheduling and wire APIs do not silently
flatten a native queue. Hashing includes C4 and allocator history, so empty
logical queues with different next allocation slots remain distinguishable.

The native bridge now admits actual F0230 delayed hurt sounds with source
B.Location/C.SoundIndex and F0195-generated C37 with source C.Ticks and
creature-derived priority. Non-projectile transactions preserve physical
C48/C49 owners and validate raw, decoded and live C14 in both directions.
Native F0181/F0182 cleanup scans physical slots, preserves actual C14 records
and changes only the four Aspect bytes; its regression also guards the next
active-group record against overwrite.

The focused backend, transactional C14/C20/hash and group/F0195 tests pass
on TRV2. These are constructed component/producer checks, not original-media
campaign evidence. Native startup admission, remaining producer/consumer
migration and the in-flight projectile receipt are still open; ordinary M11
continues using the compact backend. The 31 selected existing M10 regressions
also pass. The broad M11 probe now starts under the default stack limit after
moving its large one-shot view fixtures out of automatic storage, but reports
116 failed invariants with the existing staged DATA set. An isolated build of
main `8c38eee60`, with the same probe storage fix, produces byte-identical
633-line output: 484/631 passed, 31 asset skips and 116 failures. This batch
introduces no observed probe invariant differences; the broad M11 gate remains
non-green and complete gameplay/presentation parity remains open.

## PC34 physical merge scans and unused-slot chain (2026-12-11)

The explicit PC34 event-helper profile now follows the I34E/I34M
F0652 physical-slot scan and the F0237/F0238 LIFO unused-slot chain.
Default MEDIA203 consumers retain their previous allocator and traversal.
Two API-driven regressions failed against the old helper: the C01/C05/C10
collision returned slot 1 instead of slot 0, and deleting slots 0 then 1
left slot 0 rather than slot 1 at the allocation head. With the correction,
the focused TRV2 helper test passes all 21 cases.

The helper wire omits PC34 free-list history and source capacity. Profile
import preserves C4 for inspection/extraction but cannot continue PC34
allocation without that history. It does not reconstruct a guessed chain;
full native save integration remains deferred. The live M11 pool/heap
integration remains open.

## PC34 event-helper ordering policy (2026-12-11)

The standalone F0234/F0236–F0239 event helper now selects the MEDIA707
comparison explicitly per queue. Its address clause applies after equal time
and type even when priorities differ. MEDIA203 remains the default for
existing consumers. Nonempty queues reject policy changes; profile-aware
import preserves the serialized C4 heap without rebuilding it.

The physical-slot reuse regression failed against the previous helper
(18 passing cases, one failure). The focused TRV2
`dm1_v1_event_timer_source_lock` check now passes, including continued
insertion after importing both profiles. No original media was transferred.
This verifies the helper only: M11 still uses the compact queue, and
[live integration](docs/dm1/dm1_pc34_native_timeline_integration.md) remains open.

## PC34 wall object types and projectile property preservation (2026-12-11)

Wall predicates, storage lookup and exchanger transfer checks now use
F0032 ObjectInfo.Type. F0033 remains the presentation icon. This matches
MOVESENS.C F0273:1224 and F0275:1414,1466–1493: compass direction and charge
variants must not change which underlying object a wall sensor accepts.
Compact-SFT M11 pointer tests exercise compass base0/icon1, charged weapon
base23/icon24 and waterskin base8/icon9. Pickup/deposit preserve the exact
object, raw properties and unique ownership. All twelve affected checks
fail against the previous engine and pass with the correction.

The legacy dense-table projectile attachment also preserves the complete
raw property word instead of rebuilding subtype/cursed alone. A normal
pointer throw across open floor into a wall checks `0xcf88` before and
after impact. Both dense and original compact-SFT variants run: the compact
F0514 path already preserved the word before this fix, and only the dense
control failed. This is not evidence of flag loss in the original-media
campaign. The full constructed M11 suite reports 1937 passed / 13 failed
before these fixes and 1950 passed / 0 failed afterward.

## PC34 wall-sensor retirement and HOLD predicates (2026-12-11)

After a successful non-head C017 unlink, M11 now writes raw and decoded
Next=FFFF as MOVESENS.C F0275:1425 requires. Head and failed-unlink branches
retain their record. The compact Amalgam fixture verifies both clicks,
then F0516 reuses exactly the freed sensor535 and clears its payload.
Before this fix the fixture reports five failures; afterward the full M11
suite reports 1895 passed / 0 failed.

F0726 also uses F0275's pre-HOLD predicates for implicit rotation: C011
applies the object/revert condition and C012 requires an empty hand.
A later HOLD-to-CLEAR resolution does not retroactively request rotation.
The regression covers matching, mismatching and reverted C011 inputs,
occupied/empty C012 hands and explicit local SET precedence. Three checks
fail before this fix; afterward the sensor suite reports 439 passed / 0
failed. These are source comparisons and constructed runtime tests;
they do not establish complete campaign or edition parity.

## PC34 Zokathra allocation preserves live objects (2026-12-11)

Zokathra now uses the shared F0516 implementation of ReDMCSB DUNGEON.C
F0166 (2077–2137), including the existing F0165 discard callback. Only raw
Next=FFFF records are free; allocated FFFE tails remain live, and the final
three Junk records are reserved for champion bones. The previous private
scan accepted allocated tails and missed container children and cell aliases.

Before the fix, the updated M11 test reported seven failures and the
orchestrator's occupied-pool assertion failed. After the fix, M11 reports
1859 passed / 0 failed. Four focused CTests pass: the orchestrator skill
query suite, F0510/F0516 raw-list/allocation coverage, F0165 discard policy
and CSB F0166 allocation. The new cases preserve a container child, a
protected cell-aliased floor tail, and the reserved pool during exhaustion.
They also check actual Zokathra type 197 and ready-hand placement. This does
not establish the entire Amalgam route or full-pool sensor-effect parity.

## PC34 Level 10 Door125 button behavior (2026-12-09)

Focused real-media tests cover Door125's button and a route to it. They use a
test-only pose at the southern Zoooom rim `(22,19,d2)` and a test-only zero-HP
combat cheat for Wizard Eye group125, then exercise native group-death cleanup,
the rendered button, and ordinary movement across the opened door to `(6,23)`.
The local pass previously recorded for these tests is not currently accepted
as runtime evidence: an ABI audit found that the test binary linked against
`libfirestaff_m11.a` built from commit `138061b9aa`, while the test source came
from a later tree that changed `M11_GameViewState` layout. Rebuild and rerun
against current libraries before claiming this behavior verified. Natural
Zoooom departure, ordinary combat against group125, and the onward route remain
open in `TODO-dm1.md`.

## PC34 Level 10 Skeleton Key possession and pickup (2026-12-09)

Original PC34 group101 at `(23,6)` is a Wizard Eye with the Skeleton Key in
its possession slot (`0x28a5`, Junk subtype 16). This matches the MOCAGH FTL
hintbook's Level 10 treasure #20. A focused real-media CTest is implemented
with an explicit test pose and lethal-HP cheat to check native group-death
cleanup and ordinary rendered pickup. Its previously recorded local pass also
needs rerunning against current libraries because of the stale M11 ABI noted
above. Natural travel and combat to group101 remain open.

The same test is written to follow the key through original C004 sensor47 at
`(19,22)`: icon183 is required to open the fake wall at `(19,23)`. From the
test-only approach pose `(20,22,d3)`, rendered input uses the key and M11 input
descends the central stair at `(18,24)` to map index10 `(18,24,d2)`. Its local
runtime result needs rerunning against current libraries because of the stale
M11 ABI noted above. Natural travel to group101 and combat remain open.

## PC34 Level 10 Snake corridor and Key of B branch (2026-12-08)

Two focused real-media CTests cover the Level 10 Snake approach and combat
through the north branch's second Key of B drop. The corridor test uses a
test-only map8 pose and hostile clear, then takes the original map8 stair and
follows the S-shaped corridor using
ordinary M11 input to `(4,11)`, directly west of the original Skeleton group126
at `(3,11)`. The decoded map has no sensor on the tested S-route corridor. The
combat test recruits authentic CHANI and IAIDO, then uses test-only party
positions and HP/mana/Fire-skill boosts. For the Skeleton, it restores the
original group HP and defeats its source HP82 with two accepted native Lo
Ful Ir projectiles (`82→41→0`). The source group slot is empty
(`THING_ENDOFLIST`), but the native death path drops its original Wooden Shield
onto `(3,11)`. The test picks it up and stores it in authentic IAIDO's backpack,
then reaches the original Key of B (`0x2851`) at `(3,12)` with ordinary M11
input and picks it up through the rendered floor-item lane. The test does not
verify the natural Level 9 route or Snake reset fields. Holding the key, an
ordinary rendered keyhole click opens the original north branch door at
`(2,10)` and ordinary M11 movement enters it. The original north-branch Wizard
Eye (group79, HP164) carries the second Key of B (`0x2853`). A separate test-only
combat pose, HP/mana refill and native Lo Ful Ir projectiles defeat it; its
original key appears on the floor with one owner. Ordinary travel through the
Wizard Eye corridor is not yet verified. From a test-only pose on the key's
actual death square, an ordinary rendered floor-item click picks it up and
leaves exactly one owner. A test-only pose at the final lock then uses the
ordinary rendered keyhole click; it consumes the key, opens the original door
at `(20,12)`, and ordinary M11 movement enters it. Natural travel to the key
and final door, the rest of the eastern exit route, the south branch and floor
completion remain open. From the test-only final-door setup, ordinary M11
movement reaches Zoooom pad `(22,14)`, which resolves to `(23,18,d1)`. The next
east pad `(24,18)` resolves to `(23,14,d0)` through the original teleporter
data. Tick-controlled ordinary M11 inputs then reach east pad `(24,17,d1)` and
step onto its adjacent safe square `(25,17)`. The original square contains
Stormring, Flammitt and a Dagger; the rendered floor-item click picks up the
Dagger. A separate focused test-only pose at `(22,19,d2)` verifies that ordinary
M11 movement follows the authentic PC34 south-rim corridor through `(21,19)`,
`(20,19)`, `(19,19)`, `(19,18)` and `(19,17)`. It confirms movement beyond the
candidate square, not a natural Zoooom step-off. The natural ring exit,
Door125's button route, and the onward route remain open. The focused real-media
tests pass against the local original PC34 archive.

## PC34 Level 9 Door132 stair handoff (2026-12-08)

The full original-data campaign still reaches map8 / Level 9 naturally and
verifies Door97, the Lightning scroll pocket and Level 9 recovery. From the
south, ordinary movement and a rendered button click open Door122 at `(3,22)`.
With Door122 open, the live planner cannot reach Door132 at `(7,12)` from the
reachable corridor. The test then restores party HP/mana and forces a pose east
of Door132 at `(8,12)`; its original rendered button opens the door. The
group-aware planner then finds stair `(10,5)`, and 19 ordinary movement inputs
plus the source F0705/M11 handoff arrive at map index9 `(12,0,d2)` with 22 live
groups. Door133 remains closed behind Ruster.

A separate explicitly cheated continuation sets an approach pose at each
remaining stair and uses the original F0705 resolver and M11 handoff. It
verifies map index9→10 via `(4,0)`, 10→11 via `(18,26)`, 11→12 via `(8,18)` and
12→13 via `(3,10)`. These checks establish runtime stair links, not natural
playability, puzzles, combat or the ending on those floors. No game data is
changed.

## PC34 Level 9 west pocket and Lightning scroll (2026-12-08)

The unbroken original-data replay reaches map8, crosses the original imaginary
wall at `(8,30)`, opens Door97 through its D1C button and crosses into the west
pocket. It picks up Thing `0x9c0d`, reads the source text
`LIGHTNING BOLT\n\nOH KATH RA.` through the live inventory eye, and stores the
same object with one party owner. Natural Level 9 Lo Vi recovery raises CHANI
from HP4 to 18. At the scroll checkpoint the party has Air skill `4/1/1` and
mana `10/8/22`; Lo-power Lightning needs Air 5 and 17 mana, so no Lightning
cast or damage is claimed. One natural WUUF Lo Des Ven attempt passes F0412 at
Water1/Wisdom47 and pays 11 mana. F0327 now mirrors C14 kinetic energy as the
runtime poison payload. F0412 yields KE21; F0327 raises it to 24. The replay
measures KE24→19→14 at stepEnergy5. F0216 calculates attack1 at Ruster, and
Defense100 scales that to zero damage. The test asserts KE14, impact attack1
and unchanged Ruster HP. A post-cast path survey finds Door133's west approach
reachable when groups are ignored but unreachable with living Ruster group57
in its corridor. The party survives. The complete original DOS PC34
replay exits 0. A bounded natural pursuit uses WUUF's ordinary War Cry at
tick31365 and follows Ruster through its vacated squares. It reaches `(17,31)`
after renewed War Cry actions, but occupies Door133's button square; a rendered
button click from `(16,31)` fails and Door133 stays shut. Party HP is
`21/40/42`. From `(16,31)`, a source-accepted Lo Ful Ir from CHANI (Fire5,
mana13) creates a real Fireball and reduces Ruster HP `194→192`; this spends
all her remaining mana and does not provide a sustainable kill route. Map8
teleporter `(2,30)` loops on itself and `(23,21)` returns to map7 `(15,18)`.
Door133, gem/pit sequence, natural descent, later floor play and ending remain
unverified. See
[campaign evidence](docs/dm1/dm1_pc34_private_map5_campaign.md).

## PC34 Time resource-trip Apple lifetime (2026-12-07)

Validate the actual finite Apple as consumed or uniquely carried after
feeding, preserving its payload and exact raw/typed ownership contract.
The original-data caller proves another source ration was eaten and the
Apple remains in one inventory; the resource trip completes. The full
campaign still fails G68's Trolin lure at T24275, HP53/0/40. See
[evidence](docs/dm1/approach_target_rng.md).

## PC34 Creature Cavern recovery route (2026-12-07)

Use the existing trained-primary-caster recovery policy earlier and prefer
live unoccupied recovery routes in the original executing planner. Native
generator, C14, combat/death/drop and item-ownership guards remain active.
The original-data Release caller passes Creature Cavern, Gem and Ra pickup
with HP53/68/40. The full campaign still fails Time's finite-Apple nutrition
proof at T23983. See [evidence](docs/dm1/approach_target_rng.md).

## PC34 live Copper corridor (2026-12-07)

Replan the original Copper maze before every public-input movement edge.
A Screamer entering the corridor after the initial check is handled through
the existing native combat/death/loot proof. The original-data Release run
verifies four Screamer153 deaths, source food drops, the fountain/gate, map2
descent, central chest and Matrix Gold/first exit. The whole campaign remains
under verification: Creature Cavern loses champion0 at T9877. See
[evidence](docs/dm1/approach_target_rng.md).

## PC34 APPROACH direction (2026-12-07)

Restore the source F0228 call for a creature walking toward its last seen
party position, and restore the second F0228 call when the party remains
visible. Cardinal direction RNG and diagonal tie selection now precede
the continuation delay. Focused controls fail against the preceding source
and pass after correction; the behavior suite passes 2,915 Release assertions; the behavior/helper translation unit also passes
ASan/UBSan with leak detection (prelinked dependencies remain Release).
This does not prove the natural Bow route or ending. See
[evidence](docs/dm1/approach_target_rng.md).

## PC34 native map4 arrival (2026-12-07)

The original-data public-input campaign passes the northern Worm continuation
and the actual downward stairs at commandT27153 -> T27154, map4 `(1,8,W)`,
HP53/41/40 and no poison. All four released Worm groups remain alive. The
full existing entry census validates 12 active groups, raw/typed links,
source slots, C37 owners and 26 retained original items. No actor, health,
RNG or timer state is installed by the controller.

The same Release run continues through the upper Bow shortcut's real button
and stops at a living Worm33 on `(6,10)`, party `(5,10,E)`, T27214. The full
campaign test returns1 at its next requirement; no map5 or ending pass is
claimed. See [evidence](docs/dm1/prisoner_antivenin_native_campaign.md).

## PC34 EUDATA END companions (2026-12-07)

Authenticated virtual and loose EUDATA graphics resolve END from their own
installation parent. New path controls fail with the preceding player and
pass strict C11 Release and leak-enabled ASan/UBSan after correction. Five
local original-byte controls exercise the compiled production admission
helper, including invalid/ambiguous children and neighboring-install rejection.
RAR archives and RAR-based SFX are outside scope. Full French playback with
supported media sources remains unverified. See
[evidence](docs/dm1/f0446_native_runtime_updates.md).

## PC34 timed F0446 and END transport (2026-12-07)

The working runtime sequences 43 F0445 updates through timeline, draw,
pending sound and PIT wait, then hands off to authenticated native END.
The ordinary action tail stays suspended. Seven focused checks pass in
Release and leak-enabled ASan/UBSan, with current main-loop integration links.
Local original END playback completes 900 RGBA-checked frames and 43 queued
PCM cues through SDL dummy transport. Natural full-campaign handoff and
original-binary presentation parity remain unverified.
See [evidence and limits](docs/dm1/f0446_native_runtime_updates.md).

## PC34 F0446 raw group preparation and morphs (2026-12-07)

Native Chaos preparation synchronizes Health[0] and uses the party-map
F0146/F0148 active overlay once. Subsequent Type changes synchronize raw
C04, decoded and active owners while preserving health and storage fields.
The protected preceding engine fails both new trapped cases; all eight
fresh Release/ASan/UBSan controls pass. Full timed ending remains open.
See [evidence and scope](docs/dm1/f0446_native_group_preparation.md).

## PC34 F0446 native group retirement (2026-12-07)

Admitted I34E/I34M FUSE now uses source F0189 to delete other groups:
clear all four raw/decoded health words, remove the floor owner, free Next,
retire the current-map active row and delete coordinate C29..C41 events.
Held possessions remain attached to the freed record; this is not a combat
kill or F0188 loot drop. The party-destination cleanup shares the same tail.

Both editions pass HNM/escape and trapped-cleanup controls in Release and
leak-enabled ASan/UBSan (eight cases). Startup placement, movement pipeline,
group ownership and all 23 native F0266 movement cases pass in both builds.
This does not correct F0445 timing, legacy final600/F0444 or native END playback.
See [remaining ending gap](docs/dm1/f0446_runtime_ending_gap.md).

## PC34 real antivenin and living Worm contact (2026-12-07)

Real original-flask Lo Vi Bro and mouth input cancel IAIDO's two native C75
chains without HP gain, tick/RNG change or changes to other recipients.
The living lure reaches the northern ring with HP53/37/40.
See [evidence and limits](docs/dm1/prisoner_antivenin_native_campaign.md).

## PC34 Door55 and prisoner release (2026-12-07)

The original-data controller now passes simultaneous native Door55 Worm
deaths, four source-predicted meals and the prisoner release. Real transport
checks preserve all four resident groups and native owners. See
[evidence and limits](docs/dm1/door55_prisoner_native_campaign.md).

## PC34 western food continuation (2026-12-07)

The original-data controller completes the western food route and validates
both generated Worm deaths, four source-predicted Rounds and genuine food
consumption. The current stop is a champion death during the prisoner route
at T25557. See [evidence](docs/dm1/west_food_native_campaign.md).

## PC34 Teowand and Ghost32 (2026-12-07)

The original-data controller completes Teowand using ordinary Wasp combat,
reachable Worm loops and Des Ew. It verifies native Ghost C25 death and the
whole smoke lifetime. The permanent caller matches the tested snapshot.
See [evidence and remaining boundary](docs/dm1/teowand_native_ghost_campaign.md).

## Native projectile movement impacts (2026-12-07)

The original-data controller also completes Cavern's original Gold pickup
and lock, Gem and Ra after handling genuine linked floor loot through real
pickup/storage inputs. Ordinary War Cry and following the guard ahead now
continue through Time's fourth Gold and map3's first Gold/gate. The current
stop is a blocked southern Worm approach at T23888, HP53/64/40.
Full campaign/ending verification remains open.

The moving-group source path now uses authenticated F0216/F0217 impact
handling before C14/event retirement. The strict F0225 producer-composition
HP100 assertion is restored. Twenty-two focused source scenarios pass in Release
and leak-enabled ASan/UBSan: source/intermediary HNM and Open Door impacts,
C48 preservation, non-material Fireball passage, last/partial creature
kills, retained sharp weapons and floor drops. Checks include raw HP,
preserved unused HP words, cells/directions/aspects, source-square smoke,
projectile-square C15/C25 and synchronous thuds after damage but before
retirement. Two sequential source/destination impacts also re-resolve the
surviving creature after F0190 compaction. Fireball/Lightning pairs have
identical initial damage and RNG at source/destination impacts while their
C15/C25 placement remains distinct. A party at the projectile square retains
HP1000 in both families; damage belongs to the moving group's source square. These are synthetic PC34 checks;
the complete campaign and
remaining verification are listed in TODO-dm1.md.
See [baseline, correction and limits](docs/dm1/f0266_source_impact_gap.md).

The merged Q6 item sampler and fresh M11 also pass 25 synthetic executable
runs in each of Release and leak-enabled ASan/UBSan. Before the later
War Cry controller update, a fresh local original-data replay had exactly
the same complete log and Time failure as the preceding burst-target
implementation. See the current route evidence below.

## 2026-12-07 — Recover Time's fourth Gold with a live eastern lure

The earlier native event-order snapshot `9cfbb81ce` uses the eastern corridor
loop and live-owner path search to reach the original Gold pickup pose.
It retains the 512 attempt budget and every subsequent Time puzzle,
resource, ownership and survival check. The real-data Release replay
completes Time at T21979, then map3 arrival, first supplies and first Gold.
The full test still exits1 at a blocked southern Worm approach at T24650,
map3 (9,28,N), HP53/64/40; no complete campaign or ending is claimed.
See [route evidence and scope](docs/dm1/time_eastern_lure_campaign.md).

## 2026-12-07 — Continue the native-order campaign through Creature Cavern

The permanent original-PC34 controller now completes Creature Cavern's
second Gold exit at T12069, HP47/64/40, then Room Of The Gem and the Ra key
alcove. It counts deaths during recovery/retreat, plans retreat after the
real movement gate, and handles the actual creature on the Gold cell before
pickup. Original ownership, key/lock, resource and survival checks remain.
The current permanent caller reproduces the candidate trace exactly.
The full test still fails on IAIDO's later death in the northern Time Is Of
The Essence lure; this is not full campaign or ending completion.
See [evidence and remaining boundary](docs/dm1/cavern_event_order_campaign.md).

## 2026-12-07 — Restore native PC34 FUSE and mixed-event ownership

Admitted English and multilingual PC34 FUSE now creates native HNM C15/C25,
reads physical cage/Chaos owners, draws per untried source escape and uses
F0267/F0180 instead of direct relocation. Native C48/C49 and C25 participate
in source type/priority ordering; sorted queue insertion preserves reciprocal
C14 indices. Shared E/M sound binding and pending-volume reset follow the
original source. Baseline-distinguishing and existing regressions pass
Release and leak-enabled ASan/UBSan, including actual M11 next-tick drains.
The real-media throw/material test also passes locally. These controls
originally proved ownership/order rather than native F0266 damage. The
[source-impact correction](docs/dm1/f0266_source_impact_gap.md) and restored
strict HP100 regression are recorded above. At that revision the natural
campaign stopped on a Creature Cavern champion death after the corrected
source-order fork; current campaign progress is recorded in TODO-dm1.md.
Complete ending verification remains open.
See [contracts, evidence and limits](docs/dm1/f0225_native_escape.md).

## 2026-12-07 — Publish C15 after long physical object lists

C15 publication receipt validation now scans through the native END marker
instead of stopping at 64 links. The real producer can allocate and publish
an explosion after 70 existing objects; repeated physical records, cycles
and NONE terminators reject. The focused permanent producer regression
fails on the unchanged receipt in Release and ASan/UBSan; the fixed producer
and existing C15 layout control pass with leak checking. The public M10
link closure and CMake target are verified. Full native event/ending and
original-media lifetime verification remain open. See [source and scope](docs/dm1/c15_long_publication_chain.md).

## 2026-12-07 — Remove native fluxcage owners during PC34 FUSE

The admitted I34E/I34M FUSE path now unlinks and frees native C050 records
on both the party and Chaos squares, then retires runtime mirrors without
assuming matching pool indices. C15 payloads, pending C24 events and C14
EventIndex owners survive cleanup. Four synthetic controls pass in Release
and leak-enabled ASan/UBSan, including the public M11 FUSE case that fails
on the unchanged baseline in both modes. Existing action-stamina, ending
clock and C24 expiry suites also pass without skips in both modes. Full
original-media ending and other editions remain open. See [scope and source](docs/dm1/f0446_native_cage_cleanup.md).

## 2026-12-07 — Test full action-menu material admission

Replaced two obsolete source-string dimension checks with original-PC34
Draw cases. A cached C010 with a height of 33 or width of 96 leaves the
action area black; restoring its 87x45 metadata restores SLASH/PARRY without
spending a game tick. Original IAIDO pointer/REST and Wand charge/HEAL
checks still pass. The repaired source check passes after the unchanged
baseline fails. Existing menu cropping is unchanged; its old comment is
corrected. Full campaign and other-edition rendering remain open.

## 2026-12-07 — Keep sensor diagnostics from blocking group updates

A full eight-entry host diagnostic list no longer rejects a valid F0267
creature move after F0268 publishes its events. A bounded original-media
capture identifies the erroneous flag store. Active same-map C37 regressions
pass Release and leak-enabled ASan/UBSan; real queue, sound-owner and C14
failure controls retain their behavior. A controlled original-data replay
shows the fixed group retains C37 after REST, where the baseline loses it.
The automated route still needs replanning after prisoner contact; full
campaign parity remains open. See [evidence and scope](docs/dm1/f0276_diagnostic_receipt_saturation.md).

## 2026-12-07 — Resolve equipment icons in skill queries

The shared F0303 query resolves raw object subtypes through the existing
F0033/F0141 resolver. Seven bonus items receive their intended modifiers;
ordinary weapon subtypes 27/28 no longer receive false Firestaff bonuses.
Coherent raw/decoded fixtures exercise M11 and F0888. Six focused suites
pass Release and ASan/UBSan; the new regression fails with the unchanged
helper in both modes. Full campaign and authentic XP/item provenance remain
open. See [evidence and scope](docs/dm1/f0303_equipment_icons.md).

- 2026-12-06: Correct authenticated F0219 projectile requeue timing to use

## 2026-12-07 — Preserve original shield HIT completion

Replaced damage-factor-based F0407 admission with the original 17 melee
cases. Shield HIT now performs its common defense, stamina, XP and cooldown
work without a melee attempt. Original dispatch proof and the public shield
menu regression distinguish this behavior from the old routing. Release and
ASan/UBSan pass the new case and existing action/stamina regressions. See
[evidence and limits](docs/dm1/f0407_hit_common_completion.md).


## 2026-12-06 — Preserve partial-death HP tail

Corrected F0738 partial compaction to preserve the unused last HP word, as
required by GROUP.C F0190. The baseline mismatch is captured in an authentic
UM replay and distinguished by 42-check Release/ASan regressions. Original
RAM instruction tests cover 72 cases. See
[evidence and limits](docs/dm1/f0190_partial_hp_compaction.md). Corrected
authentic Release, ASan/UBSan and read-only debugger replays match all 14,154
ordinary log lines; the independent source oracle verifies HP and food/RNG.
Full campaign verification remains open.


## 2026-12-06 — Partial-death event cleanup

Corrected M11 timeline compaction to retain its reduced count after clearing
the tail. Added exact I34E C37-to-C36 partial-death repair while preserving
legacy policy and unrelated event bytes. Release and strict ASan/UBSan pass
the baseline-distinguishing count regression, public C37 controls, the full
1,851-check M11 action/stamina suite and F0247 frame gate, without skips.
See [evidence and limits](docs/dm1/f0190_partial_death_event_cleanup.md).

  the source map restored by F0267, preserving destination event ownership
  and direct legacy scheduling. The old helper fails 60 of 108 source-matrix
  cases; the fix passes all 108 in Release and strict ASan/UBSan. These are
  helper checks; existing source-phase, off-party runtime and legacy advance
  checks also pass both modes. Complete dispatcher and campaign parity remain
  open. See
  [evidence](docs/dm1/dm1_projectile_source_map_cadence.md).
- 2026-12-06: Correct the unused F0845 compatibility helper to decrement
  excess mana by exactly one, matching CHAMPION.C F0331. The corrected
  source oracle fails eight checks against the old helper and passes all
  150 against the fix in Release and strict ASan/UBSan. Needs kernel and
  composition checks also pass; M11 already had the correct behavior.
  See [scope and evidence](docs/dm1/dm1_f0845_excess_mana.md).
- 2026-12-06: Verify actual public-engine map4 arrival at T26573 with all
  four released two-Worm groups alive and 26 retained original inventory
  lifetimes. Ordinary paid Fireballs, ready-Vi healing, retreat and fresh
  one-edge approaches open a living bypass of resident36. Release and strict
  ASan/UBSan match all 3,972 lines without diagnostics or changed inputs.
  Overall replay still exits1 at T26633 on the upstairs Bow route, blocked
  by living resident34. No engine change or complete-campaign claim. See
  [evidence](docs/dm1/dm1_pc34_public_time_and_worm_food.md).
- 2026-12-06: Establish real prisoner-Worm sight contact through ordinary
  empty-floor movement to `(0,6,E)`, keeping the ATTACK/APPROACH predicate.
  Group33 enters ATTACK at T25739 and follows the northern loop. Release and
  strict ASan/UBSan match all 3,875 log lines without diagnostics. Full replay
  still exits1 at T26492, map3(4,6,E), behind other living Worms; no map4 or
  complete campaign claim. See [evidence](docs/dm1/dm1_pc34_public_time_and_worm_food.md).
- 2026-12-06: Verify the public-engine real-input G68 lure, fourth Gold,
  map3 descent/Teowand/western food, prisoner death and four resident releases.
  Independently clone current F0191/F0186 predeath RNG for both two-Worm food
  lifetimes; keep exact material/cell/unique-owner and cleanup checks and eat
  the three genuine prisoner Rounds through ordinary input. Release and strict
  ASan/UBSan match all 3,808 log lines without diagnostics. Overall replay
  remains RED at T25762, map3(0,4,S), awaiting live Worm contact. No private
  native engine is promoted. See [evidence](docs/dm1/dm1_pc34_public_time_and_worm_food.md).
- 2026-12-06: Fix transactional sole-owner floor unlinking to compact the
  source row and restore rejected movement by coordinates with full cell bits.
  Structural Release/strict ASan/UBSan controls distinguish fixed and unfixed
  source; 243 broader public-source cases pass in both build modes without
  skips or diagnostics. A separate original
  PC34 private replay verifies the formerly rejected paid Fireball, without
  claiming a complete campaign. See [evidence](docs/dm1/dm1_pc34_floor_row_compaction.md).
- 2026-12-06: Verify a private frozen PC34 native-runtime/controller route
  through actual map4 Slime41 death, Door60 and stairs to map5 at T29995.
  Original Bow49/BlueGem129/Mirror134/GoldCoin127 retain unique carried owners.
  Actual riddle placements, native countdown zero latch, item recovery and
  Iron68 passage also pass. A subsequent real backward-input/door tactic passes
  the northern grave, consumes the original coin and recovers Iron282F at
  T30220. Release/strict ASan/UBSan match all 5,615 log lines without
  diagnostics; the replay exits1 at the later southern-grave Eye frontier. This is an unpublished experiment, not public
  campaign parity. See [evidence](docs/dm1/dm1_pc34_private_map5_campaign.md).
- 2026-12-06: Integrate English DOS PC34 source movement audio with the
  actual M11 World/pending owner. Preserve source map/listener snapshots,
  C00 versus C01 ordering, F0065 before damage/time, and post-commit off-party
  delivery without generic movement replay. Implement bounded resident SND3
  borrowing and pre-resample Sound Blaster byte attenuation, including volume
  -1, with explicit pack compatibility. Release and strict ASan/UBSan each
  pass 19 focused checks (one media skip) and 79 wider checks (one viewport-data
  skip), with overlap. Local original PC34 checks verify 35 payloads and 175
  independent source-byte hashes. A 65-hop transaction delivers 66 ordered
  requests; the old 64-entry control fails without publication. See
  [scoped evidence and remaining gaps](docs/dm1/dm1_pc34_source_movement_audio.md).
- 2026-12-06: Remove undefined signed left shifts from M11 random floor/
  wall ornament coordinate arithmetic when a viewport sample has negative X.
  Preserve coordinate values and existing random-stream policy by multiplying by 32.
  Original PC34 baseline reports UBSan X=-1; isolated fixed M11 Release and
  strict ASan/UBSan runs retain all 4,748 baseline log lines without sanitizer
  diagnostics. Both still stop at the later map4 portal audio guard; no full
  campaign or public-controller promotion claimed. See
  [arithmetic evidence](docs/dm1/dm1_ornament_coordinate_ub.md).
- 2026-12-06: The authentic IIGS HoC stair-torch test now pins the live
  ornament cache to original Map 1 metadata bytes for both software 2.0 and
  2.1: wall selector slots 7 and 8 resolve to 38 and 46. This prevents a
  pixel comparison from passing only because its expected graphic was chosen
  from the same potentially misaligned cache. The full IIGS startup real-media
  test passes both original versions.
- 2026-12-06: Added native Apple IIGS D2 wall ornaments for all five G0205
  views. ReDMCSB DUNVIEW.C F0107 selects D1L/D1R/D1C source frames, shrinks
  them with F0129's 1/1024 nearest-lower sampling, applies G0199's D2 palette,
  preserves 16-pixel packed-row alignment, and crops/flips with the source
  offsets before transparent F0132 composition. The original HoC real-media
  test locates authentic wall sensors for D2L/D2R side and D2L/D2C/D2R front
  views, avoids closer-wall occlusion, and compares every visible opaque pixel
  against the original IIGS graphics. D3 views and other renderer layers
  remain open.
- 2026-12-06: Initialize the F0190 local damage plan before publishing
  melee miss receipts. A real hit followed by independent miss fixtures
  reproduced HP2->0 in the journal while raw/decoded HP stayed2. Fixed
  receipts retain HP2, exact source RNG and real damage. Release baseline
  fails; fixed Release and ASan/UBSan pass. The sanitizer baseline happened
  to pass, so it is not claimed as a reproducer. Existing native owner/death/
  partial-death and auto-target regressions also pass in both cohorts.
  See docs/dm1/dm1_pc34_native_melee.md; campaign completion remains open.
- 2026-12-06: Added native Apple IIGS D1 front and side wall-ornament
  rendering from authentic HoC wall sensors. ReDMCSB DUNVIEW.C F0107
  (MEDIA009) selects the D1L/D1R/D1C G0205 views, the side/front bitmap-pair
  members, and the D1R horizontal flip; source color C10 remains transparent.
  The original-media test compares every opaque ornament pixel and verifies
  transparent pixels preserve the direction-mirrored base wall for D1C and
  both D1 side faces. Map0 party (13,3) facing east and (15,3) facing west
  see wall (14,2) on the left and right respectively, local ordinal 10/global
  ornament 16. The HoC stair route still picks up and equips the wall torch
  and descends while retaining light. Eleven available IIGS-tagged CTests
  pass, including startup, action, rest, audio, assets, dungeon and graphics;
  the optional alcove route is skipped by its test gate. D2 verification is
  recorded above, and all five D3 views now pass the original-media pixel
  check recorded below. Full IIGS rendering parity remains unverified.

- 2026-12-06: Integrated source off-party F0209/F0202/F0267 movement,
  independent 20-hash timing/address/endian policy, bounded stale G0380 reads,
  M11 same-process numeric identity retention and actual party/cold G0385
  producer history. No cold ACTIVE allocation, Freeze Life/aspect/facing
  substitution or arbitrary remembered creature Type. The merged explosion
  sensor/runtime snapshot passes 265 registered cases against Release and
  ASan/UBSan cohorts; four optional original-save media branches internally
  skip, so no complete save/corpus evidence. Public renamed registrations
  plus the explosion test pass 75 cases; 16 targets compile, including a
  manual-only original-pool media executable. The combined original PC34
  replay passes Ra but remains RED at T22157, map2(16,0,E), IAIDO0/group68.
  Optional full-HP Vi preparation is a verified no-op; weak-remnant attacks
  use real source SLASH input and retain physical death/drop guards. See
  docs/dm1/dm1_offparty_movement_and_session.md. Native provider, full AI,
  campaign, presentation and ending completion remain open.

- 2026-12-06: Preserve MOVESENS.C F0267:893 BUG0_29: moved C15 reaches
  destination F0276 even when levitating; source departure still follows its
  authenticated edition policy. The bounded pure C15 evaluator retains floor
  weight and wall-cell distinctions, C14 exclusion and physical/C25 expiry.
  Actual constructors/movement pass 16 source-shaped controls in Release and
  ASan/UBSan, including a 65-text prefix, empty compact square and cycle
  rejection without mutation. All 39 additional registered movement/owner/
  object-sensor regressions pass in both builds without skips. Three old CSB
  fixture sensors now compare F0032 Arrow object Type51 rather than raw
  subtype27; runtime CSB rules are unchanged. Frozen source and archive audits
  pass. These are bounded engine controls, not original-media campaign or
  native C4/ACTIVE/C15 provider completion. See
  docs/dm1/dm1_pc34_explosion_sensor_movement.md.

- 2026-12-06: Integrated EN PC34 source melee at the actual M11 command
  boundary: F0311 load/rest/RNG, unsigned gate, real hand weight/icon and
  native wound bit2, then F0190 death/drop/fear before XP and stamina/C31.
  Other editions retain their compatibility path. AUTO group lookup and C31
  ownership now accept complete bounded chains and reject empty compact
  squares instead of borrowing their insertion neighbour. Actual source
  short/65-text command receipts agree in damage, RNG, stamina and C31.
  Movement binds an independent graphics-hash policy (20 DM1 +8 CSB),
  preserving early C15 falls/later levitation; native CSB_BOOT resident C15
  remains a separate gap. C25 movement retains independent physical/runtime
  identity, packed cell and lifetime through expiry. Delayed hurt C20
  insertion preserves live C14 raw/decoded EventIndex; real creation/flight
  precedes both positive and malformed-owner RED-to-GREEN controls.
  Added separate bounded END control/resource APIs and permanent tests.
  The combined snapshot passes 181 Release and 159 ASan/UBSan cases with
  no skips, preserving all 9207 code/test input and executable hashes.
  Original EN PC34 first-monster combat passes in 1.63s; END decoding passes
  in 0.05s (900 frames/43 sound commands). Full natural replay is still RED:
  the dynamic Copper blocker is genuinely defeated and the prefix reaches
  map2 Matrix Gold, but CHANI dies on the map1 resource trip at T7990.
  This is no complete campaign, native ACTIVE/C4 or rendered/audible ending
  claim. See docs/dm1/dm1_pc34_native_melee.md and
  docs/dm1/dm1_i34e_end_animation_component.md.

- 2026-12-05: Fresh native F0224 Fluxcages retain source Attack0/Centered0/
  cell0, following F0166 clear and F0224 Type-only initialization. Actual
  prior-constructor legacy export/import preserves old payloads; fresh
  birth/multiple/expiry controls pass without changing serialization.
  F0221 presence, viewport visibility, C24 snapshot and expiry now traverse
  complete bounded chains. Four long-chain baseline failures are corrected;
  two additional raw-cycle failures require raw/decoded Next congruence
  before retirement. All fourteen chain and two birth controls pass.
  The older action-tail fixture's 255/Centered1 expectation was incorrect
  and now checks raw/decoded/runtime zero fields. The integrated snapshot
  passes 159 selected Release and 128 ASan/UBSan checks without skips on
  844 frozen relevant source files, with source/executable hashes unchanged.
  The permanent original-PC34 replay also passes three real Iron-lock
  consumptions, timed Solid pickup, four-sensor clock shutdown, door
  reopening and original Corn2890 consumption (IAIDO223->823). It reaches
  map5(17,6,N), T30269, HP64/56/42 without wounds/poison in 88 seconds.
  All 88 campaign source and executable/media hashes match; old owners
  are preserved except proven consumptions. Original-media Fluxcage,
  complete native melee and the natural ending remain open. See
  docs/dm1/dm1_fluxcage_birth_and_chain_ownership.md.

- 2026-12-05: Native F0267 unlink/movement and F0266/F0218 projectile
  contact now traverse the bounded representable Thing chain instead of
  imposing four independent 64-node limits. A real F0212-created C14 is
  advanced through actual F0219 before contact behind 64 text records;
  the old kernel fails both contact and authentication. Fixing unlink,
  the preliminary scan and authentication still leaves the separate
  actual-impact loop failing. The full correction gives byte-identical
  short/long damage, RNG, raw/typed/runtime owners, AI and queue receipts.
  Cycle rejection and typed-only/raw unlink controls pass independently.
  All 143 selected Release and 112 ASan/UBSan checks pass without skips on
  842 frozen relevant source files, with source/executable hashes unchanged.
  Complete early-impact and original-binary parity remain open. See
  docs/dm1/dm1_long_floor_chain_collisions.md.

- 2026-12-05: Permanent original-PC34 replay continues through the southern
  grave to map5(21,21,N), T30117, HP63/55/42, no wounds or poison. Current
  Skeleton44 retirement is observed independently of its earlier live sample;
  raw/typed Count and all health slots agree without inventing a requirement
  that unused source slots be cleared. Actual Door73 return, a zero-tick
  backpack transfer preserving Armour62 payload and two paid LoVi casts
  precede the real Door72 entry. Correct wall Thing cells activate distinct
  AND166 bits; raw/typed 3->2->0 and the precise C07SET20,21 output pass.
  Third Iron282E/icon176/payload0089 has a real floor/cursor/inventory
  lifetime. All three Iron keys and previous carried owners remain unique;
  Eye43 is still alive. The initial 86-second run passes on the unchanged
  published kernel with 83 source and executable hashes unchanged. A final
  98-second replay on the long-chain-corrected kernel gives the identical
  endpoint and owner receipts, with all 84 source and executable hashes
  unchanged. Later branches, levels and the ending remain open.

- 2026-12-05: CSB timed C005/C006 wall effects now remain silent, matching
  TIMELINE.C F0248 and MOVESENS.C F0272. Switch requests belong to the
  separate F0275/F0276 input/movement paths. The previous nearby-listener
  fixture incorrectly expected F0248 sound; its corrected silence oracle
  fails both old wall cases, while the actual F0276 staircase control stays
  audible. All 133 selected Release and 102 ASan/UBSan checks pass without
  skips on 840 frozen source files, with executable hashes unchanged.
  The permanent original-PC34 replay also reaches the northern grave's
  original second Iron282F after genuine Coin282D consumption in Once164,
  verifying raw/typed coin retirement, lock disable and exact C07 deadline.
  Bounded actual Door73/Skeleton play admits a free route without a claimed
  Skeleton death/drop. The 110-second replay reaches map5(21,16,N), T29975,
  HP62/55/32, no poison/wounds, preserving every other carried owner and
  both Iron keys. All 79 source hashes, the separate CSB dependency hash
  and executable hashes match. Further branch doors and the ending remain open.

- 2026-12-05: Extended the permanent original-PC34 replay through actual
  Iron2911/JUNK273/icon176 pickup and Door68 passage to map5(14,20,E),
  T29872, HP70/90/42 with no poison or wounds. Rendered alcove input follows
  the exact raw/typed549/550 rotation; floor-to-cursor-to-inventory preserves
  the key's payload0089 and unique owner. Native Door68 is genuinely open,
  buttonless and nondestructible, retaining raw0020 across ordinary passage.
  All earlier carried lifetimes and recovered riddle items remain owned.
  The 103-second replay preserves all 78 source and executable hashes.
  This is a test-only continuation on the unchanged countdown-corrected core;
  the remaining branch doors, later dungeon and ending remain open.

- 2026-12-05: Native C006 wall countdowns now synchronize decoded and raw
  Type_Data, resolve the actual remote event/cell and retain the zero latch.
  C005/C006 remote publication plans the real F0721 queue permutation and
  affected C14 owners before counter/mask/once-only writes; failed admission
  preserves that sensor. F0180/F0181 reuse the factored planner, and F0272
  disables raw/decoded Type without losing Data. Thirteen genuine projectile
  controls cover insertion, malformed ownership, full capacity and once-only
  state; the preceding countdown-only candidate failed eleven of them.
  The corrected launcher fixture passes against the prior published core.
  The CSB fixture was brought within hearing range; the later source audit
  above corrects its separate, erroneous timed-event sound expectation.
  All 132 selected Release and 101
  ASan/UBSan cases pass without skips on 826 frozen source files.
  The strengthened permanent original-PC34 campaign solves all four Riddle
  alcoves and retrieves the same Bow/Mirror/Gem/Coin, reaching map5(12,18,N),
  T29863, HP70/90/42 with no poison/wounds. It proves countdown135's C10SET
  and countdown616's C06CLEAR destinations/deadlines, raw/typed zero after
  pickups and all earlier carried owners. The 102-second replay preserves
  all 77 source and executable hashes. Iron-key/Door68 passage, later levels,
  off-party AI and the ending remain open. See
  docs/dm1/dm1_wall_countdown_transactions.md.

- 2026-12-05: Extended the permanent original-PC34 public-input campaign
  to map5(6,20,E), T29761, HP70/90/42, with no poison or wounds. Real Bow,
  Blue Gem, Mirror and Gold Coin have unique carried owners; all 26 carried
  lifetimes at map4 entry survive. Actual shortcut, live Worm/Screamer lures,
  Mirror teleporters, closed-Portcullis Poison Bolts/Couatl death, source
  lever rotation and delayed plate/pit toggles, Axe/C02 doors and native
  map5 handoff are exercised. Each accepted projectile has complete raw/
  typed/runtime/physical/C48/C49 retirement; each single portal requests one
  BUZZ14. The strengthened replay passes in 87 seconds with 75 source and
  executable hashes unchanged. A first run correctly rejected an unsupported
  inventory-count assertion before any map4 input; the corrected test counts
  actual owners without changing gameplay. Engine sources remain unchanged.
  The Riddle Room and later dungeon/ending remain open.

- 2026-12-05: Native C25 and continued C49 now retain consumed EVENT
  time during an overdue due-drain. New F0217 ZO commands and impact
  creations keep current GameTime; legacy unbound APIs keep caller time.
  Ten C25 controls and a genuine C25/C49 interleave plus late-ZO contrast
  pass, including exact independent RNG and raw/typed/runtime/physical/
  timeline retirement. The coupled baseline consumed only five of six due
  steps; corrected flight consumes both real C49 advances104/107 and leaves
  exactly C49T110. All 112 selected Release, 79 ASan/UBSan and seven selected
  original-media tests pass without skips; 31 host and 69 media source
  hashes match. The full campaign still reaches T28462, map4(1,8,W),
  HP70/71/42 with no poison/wounds. A naturally overdue original-media
  producer remains unverified; this does not establish C13/ending parity.

- 2026-12-05: Extended the permanent original-PC34 public-input campaign
  through Door55 and the prisoner puzzle to actual map4(1,8,W), T28462,
  HP70/71/42 with no wounds or poison. Real sight contact and a bounded
  two-square leash lure the living released Worms into the northern room;
  the test never installs NPC poses or accepts an occupied edge. It proves
  the genuine plate121/C05/generator118 lifetime, separate Door55 death/
  Round births and nutrition, paid Star144a Mummy38 death, complete C14
  retirement, seven delayed effects and raw Once184/Text59 synchronization.
  The actual F0705/F0364/F0284/F0003 transition verifies all destination
  floor-chain/raw/typed/AI/source-slot/timer owners, plus retained inventory
  and both distinct Stars. All four released two-Worm groups remain alive.
  The strengthened permanent replay passed in 86.20 seconds without skips;
  56 frozen source files and original-media hashes match afterward. The
  unchanged engine is the resident correction from 7c9ffe237. Later dungeon,
  off-party AI and the ending remain open; no new engine parity is implied.

- 2026-12-05: Resident F0249 teleportation now uses the real F0267 source
  path instead of detached insertion. Same-party-map transport preserves
  the active owner and source history; actual arrivals/departures update
  ownership appropriately. F0180/F0181 queue changes rebase authenticated
  C14 indices, F0401 commits its final replacement queue once, and F0003
  privately stages raw/typed C14 pools for late-failure rollback. All 13
  new permanent source-shaped controls and 87 existing Release checks pass;
  67 ASan/UBSan checks and all seven selected permanent original-media
  CTests pass without skips. A separate original-media map3
  prisoner replay proves unique owners and genuine subsequent movement.
  The former stationary-prisoner route is correctly blocked by live Worms;
  this does not extend the permanent campaign or fix off-party F0209.
  See docs/dm1/dm1_resident_teleporter_ownership.md for source scope and limits.

- 2026-12-05: Native C25 births and continuations now rebase affected
  live C14 EventIndex owners in the compact host queue. The actual RED
  sequence uses F0212 launch at T100, PC34 off-party F0219 at T101 to a
  real C49T104, then C25T102 insertion. The exact raw/typed index now moves
  0->1 with the unchanged projectile event/runtime/physical owner. Native
  continuations stage their mandatory RNG draw until affected owners admit;
  malformed raw/index/owner/sentinel cases reject before C15, damage, RNG
  or sound publication. Genuine popped/free C14 states and equal/later
  insertion retain their source behavior. Fourteen focused cases pass,
  including source-native poison requeue and actual wall-impact retirement.
  All 87 selected Release cases, 54 ASan/UBSan cases and seven original-media
  regressions pass without skips. The 25 frozen core files match both host
  builds; the local campaign uses 53 frozen core/test files and still reaches
  T26957, HP60/54/34, with Ghost/smoke and five-food lifetimes proven.
  This is scoped C25 queue ownership, not general F0190/fullqueue atomicity,
  C13 ordering/adoption, original-executable or full-ending parity.

- 2026-12-05: Restored the permanent continuous original-PC34 campaign
  on the corrected native C25 runtime. Actual wall512/Door163 access and
  the genuine Falchion open Door21 for four finite Screamer deaths; the
  remaining original Apple supplies real nutrition. Fresh Cavern movement
  planning preserves indestructible Door26. Full native rest, F0070
  formation and an ordinary corridor loop bypass the living Worms; a paid
  FF83 cast kills Ghost32 only through its actual C15/C25 and completes
  the named smoke lifetime. The exact plate129/C05/generator122 chain
  creates its first-free C04, followed by two real Door57 deaths, separately
  proven full retirement and five genuine Worm Rounds (3+2). At 6,18,N,
  T26957, all three champions survive at HP60/54/34 with no poison events;
  CHANI consumes original ration2828 for exactly990 food. Keys, gear,
  Teowand, Star and living original Worm30/31 owners remain congruent.
  The route uses public input and bounded real waits, preserving all
  death/food oracles. Small late helpers reuse existing paths/casters;
  scoped policies restore on failure. This proves a native-engine prefix
  with original media, not later map3, full ending or optional-loot RNG parity.
  All seven selected original-media CTest regressions pass without skips
  on 52 frozen core/test files, including the permanent campaign.

- 2026-12-05: Corrected explicitly owned native C100/C101 rebirth effects.
  F0213's initial delay remains five ticks; F0220 now updates the exact
  raw/typed/runtime Type to C101, preserves Centered and packed Thing,
  requests prioritized strong-explosion sound and continues at +1. C101
  then retires its raw/typed/physical/runtime/timer owners. Four independent
  source-shaped cases are RED on the preceding runtime and GREEN with
  the correction. The integrated revision passes 40 selected Release and
  40 ASan/UBSan checks without skips, on 24 matching frozen source files.
  These synthetic results do not prove an original-media altar lifecycle.
  C13's ownerless creation, F0213 creation sound and overdue-event timing
  remain separate integration work; legacy unbound effect behavior stays
  unchanged.

- 2026-12-05: Verified a real original-PC34 Lo Des Ew encounter against
  Ghost32. The source F0327 low-energy launch adjustment gives KE24/step5;
  raw/typed FF83 C14 ownership remains congruent. C14 retirement leaves
  Ghost HP1 unchanged. Its exact type3 C15/C25 then kills the Ghost in the
  next source phase, retiring C04/physical/AI/event owners and the original
  harm explosion. The actual first-free type40 smoke completes Attack
  110/70/30/free with native C25 ownership throughout. This proves one
  active, current-map native-engine encounter using original media, not
  inactive/off-party behavior or original-executable/full-ending parity.

- 2026-12-05: Native Fireball/Lightning C25 door attacks now use the
  existing source F0232(TRUE,0) checks: MagicDestructible, target-map door
  defense and exactly CLOSED, with immediate state 5 and no invented C02.
  The actual raw 0060 RED queued C02 at T101 and destroyed an indestructible
  door at T102; the corrected runtime preserves it. Fourteen door cases
  cover wood defense 42 equality/41 rejection, states/flags, event-map
  defense, one Lightning halving, malformed raw C00 preflight and legacy
  ownerless behavior. F0217 retains its separate FALSE/melee flag.
  All 69 selected Release checks and 39 ASan/UBSan checks pass without
  skips on 23 frozen source files. Six companion original-media tests also
  pass on this revision (IIGS menu/rest/startup and PC34 teleporter/floor/
  possession sensors). The continuous original-media campaign is still
  being reverified; these checks alone do not prove that route or full ending
  parity.

- 2026-12-05: Restored explicit native C25 C15 ownership from ReDMCSB
  PROJEXPL.C F0213:158-165 and F0220:876-877. The existing receipt int
  carries the exact packed Thing separately from the runtime slot and low-byte
  priority; aux2 remains Attack and the static four-byte fingerprint is
  unchanged. Nineteen focused Release cases cover real Rock append,
  identical staggered births, independent raw/runtime indices, all four
  cells, centered publication, persistent poison-cloud decay/requeue,
  legacy strict receipts and malformed metadata. Existing original-save
  export/import/quick-resume passes with priority 7/cell 1 after a legitimate
  append. C24 snapshot admission now shares its canonical owner fingerprint.
  Its new public two-cage snapshot assertion is RED with the old full-row
  snapshot check and GREEN with the existing canonical C24 helper; ordinary
  expiry and live cage behavior are unchanged from the published fix.
  The current 69 Release/39 sanitizer selection above includes these owner
  and snapshot checks. These are synthetic source-shaped results, not
  original-media ending evidence. Cross-square duplicate-owner census
  remains a separate limit.

- 2026-12-05: Repaired ordinary native Fluxcage C24 lifetime after list
  appends. C24 retains its exact packed Thing while its content receipt
  excludes mutable Next; static raw-layout fingerprints remain unchanged.
  Import, export and expiry validate congruent source/runtime owners.
  Source-bound viewport presence follows this C24 policy and scans occupied
  slots across holes, so the later cage stays visible when the earlier one
  expires. Two public synthetic FLUXCAGE actions plus a real Rock append
  reproduce the old expiry failure and pass after the correction.

- 2026-12-05: Restored F0163 append order for compact native C04 movement.
  Existing Door/Sensor/item prefixes remain intact instead of being hidden
  by a prepended creature. The original PC34 replay proves Door57's button
  remains usable with the Worm group on its square; two genuine deaths
  create four Worm Rounds. The extended campaign reaches original food2828
  at (6,18,N), tick25850, HP46/55/33, with exact recipient-only +990 food.
  Original Worm30/31 and Ghost32 remain alive. The companion native fixture
  checks three prefix shapes and a real button's one-phase/C02 deadline.
  Route oracles retain exact material properties and check actual raw/typed
  links rather than incorrectly requiring mutable Next bytes to stay fixed.

- Validation for that snapshot: 36 distinct Release targets, six serial
  ASan/UBSan targets and seven original-media regressions pass without
  skips on 17 frozen runtime source files. Existing original-save C75 tests
  now verify F0321 pending damage followed by F0320 HP commitment; the
  runtime poison implementation itself was unchanged. This does not close
  ordinary C25 exact-Thing ownership or the remaining FUSE/endgame gaps.

- 2026-12-05: Connected regular native C48/C49 flight to raw F0216 impact
  attack/poison calculations and edition-specific behavior. Champion and
  creature spell constructors preserve the encoded magical Thing in both
  native Slot and runtime projection; allocated source C14 never falls
  through to frontend-only flight. Original-media tracing reproduces and
  removes the stale floor owner caused by that fallthrough. The continuous
  campaign passes to map3 first Gold at (23,30,E), tick24218, HP64/65/43,
  including genuine reserve-caster practice and actual gated disengagement
  around living creatures. Focused source fixtures cover candidate damage,
  poison bolts, delayed current-cell encounters, door attack timing and
  native physical ownership. Early F0266 source impacts, complete binary
  parity and original-media Worm combat remain open. The subsequent
  continuous Teowand replay reaches (20,18,N), tick25308, HP64/65/43,
  after ordinary safe-corridor rest and real combat with returned Wasp25;
  both Worm groups and Ghost retain their living native owners. This
  verifies Teowand progression without claiming a Worm kill or Des Ew hit.

- Validation for the projectile/Teowand snapshot: 31 distinct Release
  regression targets, five native projectile ASan/UBSan targets and the
  separate packed-direction/negative-LOS/empty-square ASan/UBSan fixture
  pass. The extended campaign and six other original-media regressions
  pass without skips on the same twelve frozen runtime source files.

- 2026-12-05: Adopted the native F0230/F0321 continuation for actual DM1
  creature melee and connected F0307-adjusted poisoning to source F0322.
  The authenticated native Worm fixture resolves melee26 plus initial
  poison1 as pending27, then creates its independent C75 chain. NORMAL
  poison stages HP until F0320, adds no wounds, consumes no defense RNG,
  does not wake a resting survivor and emits a silent HUD receipt instead
  of inventing a hurt sound. The native byte42 projection is the byte-sized
  PoisonEventCount, not an attack sum; remaining attacks belong to separate
  C75 events. Focused source fixtures verify accepted attack0 wrap, actual
  dispatch-time/current-map requeueing, candidate exclusion and real
  inventory-mouth antivenin clearing only the recipient's two chains while
  preserving another champion, unrelated timers and already staged damage.
  Those checks did not prove the then-unplayed map3 continuation or complete
  native projectile impact parity. Teowand progression is now verified above;
  original-media Worm combat and Des Ew impact coverage remain open.

- 2026-12-05: Corrected the generic C04 removal sensor context used by
  F0190 final creature death and occupied-group deletion. Original-media
  tracing caught Mummy23 dying on map2(20,14), scheduling a false pit SET
  despite the real Star1462 remaining on HOLD96. Both removal paths now
  share the existing rich F0276 census, preserving remaining objects and
  other groups (MOVESENS.C:1615-1641/1665-1668). The source-shaped retained
  weight regression reproduces the failure before the fix and passes after
  it; its empty-floor control still schedules the genuine opening event.

- 2026-12-05: Reverified the public continuous PC34 campaign on the native
  damage/poison and retained-weight runtime: First Gold287c escape now ends
  at map3(23,30,E), tick21434, HP28/68/40. A genuinely failed Fireball attempt
  pays13 mana, grants exact source partial XP, clears runes, creates no C14
  and leaves the input phase open. When Copper navigation genuinely bypasses
  Screamer153, the later resource trip follows its actual physical owner
  and kills all four original creatures through ordinary input. Six finite
  source-proven Slices are recovered from those deaths, without assuming
  earlier kills or renewable food. The campaign, five additional original
  media regressions and original GS startup pass without skips; the latter
  also exercises the corrected integer-width F0312 wall-bump path. Focused
  native poison and retained-weight checks pass, as do twenty-six relevant
  Release fixtures and two ASan/UBSan fixtures for native poison and final
  group floor weight. Motor source hashes agree across those checks;
  earlier validation counts below belong to historical source snapshots.

- 2026-12-05: Added an opt-in F0230 damage continuation that completes its
  supplied F0321 owner before the poison coin and Vitality adjustment,
  preserving accepted zero poison separately from an absent poison result.
  The source wound helper consumes the native RNG draw even with an empty
  wound mask. Existing compatibility APIs and serialized CombatResult remain
  unchanged. The combat fixture passes 47 checks, including ASan/UBSan
  instrumentation of the changed combat module and its new API contracts.
  Native runtime adoption and original-media Worm playability
  remain separate work; this preparation does not establish those claims.

- 2026-12-05: F0407 closed-door completion now uses an authoritative
  per-command TickResult receipt instead of scanning a sorted timeline by
  its old count. A weak genuine CHOP with twelve existing timers previously
  queued C20 before that count and incorrectly returned FALSE, kept input T
  open and used the failure cooldown. Native branch ownership now preserves
  TRUE, END(T) and the original six-tick lock even without C02 destruction.
  The receipt is independent of bounded emission/timer insertion, clears on
  new/rejected/NONE commands and is outside World/save/hash state. Exact
  source RNG, stamina, original actor-facing targeting and unrelated-thud
  negative controls pass. Twenty-one relevant Release fixtures, nine
  ASan/UBSan fixtures and six original-media fixtures pass without skips
  on this runtime.

- 2026-12-05: The continuous original PC34 campaign now obtains map3's
  first Gold287c and returns to (23,30,E), tick20129, HP54/32/40. Genuine
  finite Screamer rations, fountain trips, formation, source-followed guards
  and verified safe-room tactics restore the complete Cavern/Gem/Time
  prefix on the corrected scent runtime. Actual REST restores the Axe
  wielder's stamina245->533/694. The first CHOP at20032 is genuinely weak
  but performs; the second at20039 queues C02@20041. TP33 at20059 moves
  the real party to (15,30,S), with exact destination BUZZ, source HOLD
  switch and both CLEAR@T+2 events. Original C013 storage352 disables
  OnceOnly, yields the actual Gold184 and grants no Steal XP; the return
  wall rotates locally and toggles the real gate. Door48 remains destroyed,
  TP33 inactive and Door65 closed after escape. Original Katana, Ra, flask,
  finite skin, chest contents and the legitimately left Star retain their
  native ownership. Source coins127 remain distinct from Gold184. Full
  dungeon/ending, later map3 encounters and other editions remain open.

- 2026-12-05: Native party floor effects now admit corridor C05 and wall
  C06 targets through the existing actuator kernels, with matching timeline
  capacity preflight. Wall text visibility updates both raw C02 and decoded
  state. Native M10/public M11 regressions verify T+Value, priority, canonical
  non-wall cell0 versus selected wall cell2, OnceOnly raw/typed disabling,
  delayed effects, untouched other wall cells and preserved chains. A full
  presentation ledger cannot suppress gameplay. Two actual source sensors
  requiring two slots are refused when only one is available; single-source
  cases preserve the existing per-floor-pass capacity policy without claiming
  whole-move rollback. Seventeen relevant Release regressions and nine
  ASan/UBSan fixtures pass; five separate original-media fixtures pass without
  skips. The extended campaign and full dungeon/ending remain open.

- 2026-12-05: F0003 map entry now re-enters the same party F0267
  environment kernel as C08 before committing scents and floor addition.
  A source-only native cross-map/self-target teleporter regression reproduces
  the missing extra rotation and immediate BUZZ before the correction; both
  M10 and public M11 now preserve the exact extra hop, two movement scents
  and one deferred destination event. GAMELOOP:62 clears the entry request
  before timeline dispatch. Nine relevant Release regressions, eight
  ASan/UBSan fixtures and five separate original-media fixtures pass without
  skips on this runtime. This
  boundary proof is constructed, not an original-dungeon route claim; full
  native fall injuries, party text and remaining actuator parity stay open.

- 2026-12-05: Restored source F0249/F0267 party departure/arrival floor
  sensors for timed movement, including held-hand context, occupied landing
  retirement and deferred cross-map floor entry. Native ordinary and timed
  movement publish bounded champion scent records synchronously before later
  creature events. Audible teleporter hops use immediate destination audio;
  pressure switches retain their source square. Nineteen relevant Release
  regressions and eight ASan/UBSan fixtures pass. The original-media campaign
  is being replayed with genuine scent-following tactics; previous campaign
  endpoints below describe their recorded source snapshots, not proof on
  this new runtime. Full dungeon/ending parity remains open.

- 2026-12-05: The continuous original PC34 campaign now reaches the first
  map3 supply floor (24,31,W), tick19648, HP71/68/40. Rockpile29 genuinely
  wanders clear; its original HP132, raw/typed count, cells, possessions and
  unique live owner are preserved, with no kill claim. Actual F0115 pickups
  recover Axe141e, Waterskin282a and Cheesea887. The finite skin consumes
  exactly three charges, raw c081->8081->4081->0081 and weight9->7->5->3,
  giving source +800/cap2048 to each selected recipient and leader load-2.
  A fourth empty attempt changes no water, load, audio, time or RNG. Cheese
  gives exactly820 food and load-8, four presented native frames/36 blanks,
  one swallow and raw/typed retirement. The next awake F0331 at19648 uses
  that actual food (1239->1231), compared with a separate non-rest source
  calculation. Earlier Ra, Katana, flask, chest and legitimate map2 Star
  owners remain preserved. The full extended media replay passes without
  skips; no production change was needed for this segment.

- 2026-12-05: The same original PC34 campaign now completes Time Is Of
  The Essence, obtains the fourth Gold and reaches map3 (30,31,N), tick19572,
  HP71/68/40. Ra190 remains uniquely carried. The source-timed Hit And Run
  fakewall, persistent return pad, scope0 TP30, real C14-to-Slot landing,
  both pit crossings, CLEAR0/SET7 and local-list reset all pass. The same
  Star1462 remains uniquely on (17,4); floor90 triggers only after landing,
  with one switch, one metal impact and no silent-TP buzz. A genuine stair
  trip recovers water and surviving source-born food, preserving raw gear
  owners and native C37 re-entry. Fourth Gold281d is consumed only by
  OnceOnly46/Door32; actual stairs rotate every champion and activate
  exactly 13 original map3 groups, each with one C37 at commandT+1.
  The full extended original-media campaign passes without skips on the
  previously verified engine. No new runtime patch was needed. Map3's
  subsequent encounters/resources and the full ending remain open.

- 2026-12-05: Replayed the complete original PC34 Gem/third-Gold prefix
  with the corrected input clock: map2 (26,30,E), tick16927, HP71/68/40.
  The same CHANI/IAIDO/WUUF party uses actual source cooldown waits,
  native Vi HP clamping and positive healing, both Fireball casters,
  safe-door recovery and exact F0070 formation swaps. Genuine southern
  and Copper-gate Screamer fights retain every native death/food receipt;
  consumed Copper can become a new Slice record with a distinct lifetime.
  Wall/drop and movement deadlines use actual pre-command T+Value.
  Weight, TP31, source-square sounds, C14 reuse, Gem129 and Gold2821
  ownership/consumption remain exact. Six original-media fixtures pass
  without skips on this source snapshot. Fourth Gold/map3 and the full
  dungeon/ending remain unverified.

- 2026-12-05: Public input time T now closes through F0261(T), pending
  damage/F0319, then GameTime++. Genuine triggered wall clicks close input;
  blocked/gated movement and unsuccessful native spell/action results do not.
  Zero-delay remote effects use the native timer queue, equal-deadline order,
  square occupancy retry and nonwall cell0. Newly allocated bones have matching
  raw/typed Next=END and equipment/bones use F0267 before the clock increment.
  Paid practice failure retains mana/RNG/partial XP and publishes a fresh hash
  without advancing time. Keyboard pickup/drop now share that source boundary;
  map-arrival emissions have one consumer. Two public-boundary regressions
  reproduce the previous defects. Fifteen focused Release fixtures pass;
  the frame, zero-delay, action and death fixtures also pass ASan/UBSan
  (leak detection disabled). These checks do not prove the
  full dungeon, all editions or a matched original-binary trace.

- 2026-12-05: The same original PC34 party completes the natural Room Of
  The Gem branch and third Gold exit lock at map2 (26,30,E), tick13821,
  HP62/68/40. A real Throwing Star holds the pit, TP31 moves that same
  object, and an actual throw across the open pit returns it. Both switch
  sound receipts retain sensor (20,14), not the teleport destination. The
  genuine Blue Gem129 opens Door45 through sensor100's delayed effect;
  Gold2821 is picked, carried and consumed by lock13 exactly once before
  Door31 passage. Source F0186 birth receipts distinguish consumed food
  and first/second Gold handles from later Rockpile Boulder generations,
  preserving raw/typed payloads and unique physical ownership. Genuine
  under-practised Fireball acceptance also proves C14 slot0 retirement
  and reuse; paid failures retain their full source mana/XP checks. Updated
  prefix tactics use real rest, food, Vi, spellcasters, source movement
  gates, live creature frontiers and F0070 input. No gameplay state was
  injected. Six local original-media fixtures pass without skips.

- 2026-12-05: F0401 now draws RNG for immunity15 and commits authenticated
  ATTACK -> F0182/F0180 -> raw FLEE with durable ACTIVE_GROUP delay. Queue
  capacity and stale raw owners cannot partially publish that transition.
  F0209 preserves the byte across dispatches (1->0 expires, 0->255 wraps),
  follows the visible/stored/home branches, and orders physical movement,
  F0206, deadline RNG, F0179 and F0208. Native transport fixtures prove
  blocked TP/C61 retry, off-map handoff and TP/pit/disallowed-map retirement
  with the real possession drop. Ordinary nonlevitating group moves now
  perform source/destination F0276 and retain existing floor weights.
  F0180 also synchronizes the active behavior projection after C61 insertion.
  F0201 runs only for hidden C37/WANDER, looks up the group's trail square,
  uses that post's strength and follows the next source post. Missing next
  posts fail bounded validation. Eleven focused source fixtures pass both
  Release and ASan/UBSan. Full off-party-map AI/reentry, Chaos's separate
  special path and every edition remain separate requirements. These source-
  present behaviors need no new ReDMCSB patch; the report records that boundary.

- 2026-12-05: F0249 ordinary object moves now consume their F0267
  presentation/local-effect receipts. Sound receipts carry the actual sensor
  pass map and square through M10/M11, preserving departure sound location
  across teleports. The original Gem prefix reproduces the former missing
  sound and now observes exactly one switch receipt at map2 (20,14), tick11370,
  while the same physical weight arrives at (20,12). The loaded-chain
  fixture distinguishes departure and final squares, and runtime relocation
  checks pass Release and ASan/UBSan. Five object/sensor/IIGS original-media checks pass
  without skips. The full Gem combat route remains incomplete.

- 2026-12-05: F0266/F0218 early impacts now restore ordinary thrown
  weapons to the real impact square through F0215's CM2 move, unless
  GROUP.Slot retained a sharp weapon. A native C29/F0212 regression proves
  Rock cell2 remains on floor (1,1) while the group moves to (1,0), raw and
  decoded C14 retire, and the same slot is reused. Packed-runtime and C38
  aftermath fixtures pass Release and ASan/UBSan. This establishes weapon
  floor ownership, not complete potion/explosion impact parity.

- 2026-12-05: Early F0266/F0218 impact retirement synchronizes raw C14
  before native F0212 slot reuse. Empty compact-SFT destinations now use
  canonical F0511 occupancy, allowing authentic creature movement.
  DM1-PC34 connects real formation dragging to source F0070, including
  cell-relative icon placement, living champion projection, held cursor
  rendering and SDL cursor suppression, with no world-time or RNG change.
  The current natural original-media campaign completes Creature Cavern
  and second Gold sensor12/Door30 at map2 (24,30,E), tick10277, HP65/58/40.
  Actual combat, Screamer154 death/drop ownership, meals and later F0331
  consumption, two Trolin generators with exact C65 +960, source doors,
  Gold281c pickup and one-time lock consumption pass. Lock13/Door31 stay
  closed. Seven source fixtures pass Release and ASan/UBSan; six media
  fixtures pass without skips. This does not establish full dungeon parity,
  associated Rock floor/group materialization, or successful F0401 fear.

- 2026-12-04: Ordinary C29 danger movement now follows GROUP.C F0209's
  physical F0267 move, F0206 turn, F0182 old-square cleanup, movement-delay
  RNG and whole-group F0179/F0208 continuation, in that order. Blocked and
  half-movement-throttled reactions retain their existing behavior event.
  Exact native seven-tick handoffs, unrelated event controls and a four-
  creature direction/RNG clone pass; C29 producers also explicitly mark
  Firestaff's existing zero C.Ticks policy and source priority. ReDMCSB
  BUG0_68 leaves that field uninitialized, so zero is not claimed as an
  original stack value. CM2 and Lord Chaos remain separate open paths.
  F0338 additionally drains held charged torches without an extra Lit gate,
  matching PANEL.C:459-473; both held states retain exact light/palette,
  raw charge and retirement checks. Five source fixtures pass Release and
  ASan/UBSan, including the complete F0303 orchestrator and broader M11
  action fixture. Their older fixture prerequisites now authenticate held
  C05 records, reserved allocation slots, compact SFT and retained retired
  C04 Slot values without removing damage, drop or cleanup assertions.
  The original-media Matrix prefix remains at tick7479, HP59/58/40.
  The source-gap report now distinguishes this Firestaff work from proposed
  ReDMCSB patch H for deterministic reaction C.Ticks initialization; that
  upstream-target proposal has not been applied or binary-verified.

- 2026-12-04: The same original PC34 campaign now completes the natural
  Matrix branch and first exit Gold lock at map2 (22,30,E), tick7479,
  HP59/58/40. The actual button opens Door23; one real south-wall click
  disables OnceOnly sensor600 and rotates its raw/typed chain behind79.
  Local.Multiple=1 grants no XP; sensor79 queues the exact delayed SET
  opening fakewall(0,9). Real floor input obtains Gold Key280d among its
  original equipment pile and retains unique ownership back to the central
  room. The same key is then consumed by source C004/OnceOnly sensor11,
  opening Door29 through its real animation and passage. The two later
  Gold locks/doors remain unchanged and closed, with original chest contents,
  Katana and WUUF flask retained. Tactical recovery/combat uses ordinary
  retreat, rest, Vi potions and source-validated Fireball clicks, including
  paid underpractice outcomes. Freed Iron slot reuse as a genuine Screamer
  Slice is tracked separately from the already-consumed key's lifetime.
  No party, AI, item or RNG state is installed. Other branches and the
  full dungeon/ending remain open.

- 2026-12-04: Repaired the synthetic F0190 killed-all regression's missing
  SFT column bases and inconsistent raw/decoded ownership records. Its
  original exact drop order, sounds and cleanup now pass Release and
  ASan/UBSan again.
  The retired C04 retains its source Slot payload (GROUP.C F0188:724-736,
  F0189:759-766); Next=FFFF retires the owner rather than clearing Slot.
  The former missing-chain failure also reproduced on unchanged main,
  independently of the Matrix timing correction. This is a fixture repair,
  not new original-media or whole-combat parity evidence.

- 2026-12-04: Source regression now verifies a single C37 continuation after
  a physical F0267 move, preserving the moved C04 owner and original behavior
  deadline. The natural Matrix probe exposed 256 queued AI events before
  Door23 (202 for group22); the physical bridge had copied each C37 while
  F0209 also inserted its continuation. F0209 now owns that scheduling.
  A separate existing F0179 oracle exposed incoming aspect-event C.Ticks
  being added to both deadlines; GROUP.C:2458-2463 adds them only to the
  behavior deadline. Exact C33-C36 aspect/behavior handoffs, packed group
  directions, generator lifecycle and C38 projectile aftermath pass three
  Release and three ASan/UBSan source checks. The broader action/stamina
  source fixture also passes both builds. These source results complement
  the separate natural Matrix replay; other reaction families and the
  full dungeon/ending remain open in TODO-dm1.md.

- 2026-12-04: Continued the same original PC34 party from the actual first
  descent through the live map2 corridor to central Chest1/Thing6401 and
  back to (14,17,N), tick6521, HP30/45/40. Actual rendered pickup and
  action-hand chest UI expose its exact six source contents: Apple28d2,
  Cheese28d1, Scroll1c05/text41, Scroll1c04/text39 and Gold Coins2819/2818
  (canonical127, not keys). F0334 closing preserves raw/typed content links,
  container fields and unique ownership. All six original branch button
  doors remain closed and unchanged; original Katana and WUUF flask stay
  uniquely owned. Movement replans against live occupancy without changing
  party pose, AI, statistics, items or RNG. This establishes the central
  arrival/chest interaction, not a completed map2 branch or Gold Key puzzle.

- 2026-12-04: The natural original PC34 campaign now reaches the first
  genuine map2 arrival at (1,30,E). Four Screamers, the original button door
  and live western Mummy blockers are handled through ordinary input,
  observed rest, real Vi healing and CHANI's actual Lo Ful Ir rune cast.
  The accepted Fireball pays 1/5/7 mana and owns original raw FF80/C14;
  no statistics, AI, items, formation or RNG are installed by the replay.
  The actual first descent reproduced a source F0364 failure: party facing
  changed N->E while every champion cell/facing stayed unchanged. Both
  core and direct M11 stairs commits now use F0284, preserving relative
  champion formation with exactly one rotation. The replay then passes
  all three actual deltas, real map-offset handoff, living party and original
  gear at tick6263, HP28/43/40. Optional Screamer154 remains alive; western
  Mummies need not all die once a genuinely unoccupied route is available.
  Source units cover forward entry, backward-on-stairs and turn-on-stairs.
  Twelve local checks and three source checks in both Release and
  ASAN/UBSAN pass without skips; the final source-cloned rune/campaign
  replay also passes. SDL dummy and stack-use-after-return detection stay
  enabled; leak checking is outside this diagnostic scope. The accepted
  Fireball is validated from the actual after-Draw RNG snapshot, including
  XP sampling before practice validation, without a low-skill heuristic.
  This proves one natural descent, not all map2 puzzles or the ending.

- 2026-12-04: The same unbroken original PC34 replay continues through
  three actual Mummies, creatures-only TP17, original Copper280a and the
  reusable fountain gate10. WUUF's actual flask fills to water15, drinks
  through the selected recipient with source water cap2048, and returns as
  the same empty type20 with matching raw payload, load and cursor. Filling
  does not generate a Copper event; consuming the real canonical125 coin
  opens door17,26. Actual passage reaches map1 (16,26,W), tick4978,
  HP47/48/40. Existing pressure-plate weights and original equipment retain
  unique ownership. Western rooms, map2 descent and full ending remain open.

- 2026-12-04: Continued the natural original PC34 campaign through local
  Vi healing, reusable Iron49 and Key Of B50 locks, actual Screamer4,
  Mummy5 and two Screamers160, source51 and both AND55 switches. Source
  C005 now writes its nine data bits back to raw Type_Data, preserving the
  remaining fields, and F0272 outputs use exact GameTime+Value, including
  zero-delay consumption in the same dispatch pass. The original gate
  reaches raw/typed30->31->33 and opens its real door after both inputs.
  The continued natural route then passes creatures-only TP18, uses a real
  food object through scope0 TP16/CLEAR56 to close and cross pit13,15,
  collects Gold2817 and opens reusable sensor57, reaching map1 (23,21,E),
  tick4439, HP46/48/40. All original equipment and earlier HOLD weights
  retain their actual unique owners.
  A CLEAR on an already closed door correctly produces no animation;
  the positive SET produces the first opening step in the same pass.

- 2026-12-04: Native hand/keyboard drops now use the shared F0267 detached
  object path before final linking, resolving teleporters/pits/stairs and
  the actual final F0276 sensor pass. Ordinary objects and C14 admit source
  scope0/2/3 and reject creatures-only scope1; party scope remains separate.
  Object census is shared with the existing adapter, including party and
  existing weight, canonical F0032 types, wall-cell C001/C002/C003 semantics
  and source sensor-prefix ordering. Container records use their eight-byte
  stride. Source-only fixtures retain their explicitly diagnostic coverage.
  Original controlled IAIDO/Katana tests verify pointer and keyboard TP16,
  a TP7 negative, actual C14 transport without a levitating sensor trigger,
  and real wall-impact retirement followed by F0215/CM2 floor admission,
  one CLEAR56 event and actual pit closure. CM2 avoids applying relative
  object-cell rotation twice. Remote effects and rotations dispatch once;
  source sound/local-XP receipts use their final destination.
  Twenty local checks pass without skips, followed by the extended natural
  Copper/fountain replay. Six source checks pass in both Release and
  ASAN/UBSAN, including the 1553-assertion runtime fixture. SDL dummy and
  stack-use-after-return detection remain enabled; leak checking is outside
  this diagnostic scope. The local-rotation fixture now uses source F0032
  Dagger32 rather than subtype7, retaining its exact rotation/chain checks.

- 2026-12-04: Bind native DM1 F0407 stamina to one actual F0028 RNG bit
  before action-specific dispatch, rather than tick/champion/action parity.
  The explicit pure source Begin API propagates that bit through all F0325
  cost/underflow/HP/flash fields; diagnostic entry points retain their stated
  compatibility model without changing input structs. M11 commits the copied
  master RNG only after a valid full plan and still applies stamina after
  action resolution, preserving pre-action melee strength.
  A clean frozen-bfb original TIGGY/Yew Staff DISPELL proves cost3 versus2
  at tick1->2 after the preparatory Draw. Rendering can itself consume RNG;
  the earlier pre-Draw tick33 cost receipt is superseded. Current original
  tests verify three real casts, exact source costs/mana/charges, raw C14
  owners, and candidate/invalid-row/cooldown rejection without input RNG.

- 2026-12-04: Original DISPELL flight exposed a second native compact-SFT
  bug: its first square-crossing linked C14 into an unrelated square, then
  formed a self-loop; retirement left raw C14 allocated and the next cast
  rolled back despite paying mana/charges. Native tail linking now uses
  F0163/F0514, matching existing F0164/F0515 unlinking and preserving column
  offsets, insertion and square flags. Actual repeated DISPELL and Arrow
  regressions pass; the source fixture preserves a separate real weapon
  owner while the projectile crosses an initially empty compact square.
  The natural PC34 campaign with corrected RNG still reaches (24,6,S),
  tick3207, HP23/47/40, through genuine IAIDO Vi healing and ordinary pickup
  of two actual death-floor food weights. No stats, AI, items or RNG are
  installed to retain the earlier route result.
  Thirteen local checks and four source checks in both Release and
  ASAN/UBSAN pass without skips (SDL dummy and stack-use-after-return
  detection enabled; leak checking excluded). Three pre-existing kill-XP
  fixture failures were reproduced against frozen bfb and corrected to the
  source presentation-only notification; positive strike-XP assertions stay.

- 2026-12-04: Continued the original PC34 campaign through two real food
  weights, the dynamic corridor Mummy, party TP3/TP4, original Gold283a,
  sensor4 and the inverted HOLD pit, reaching map1 (24,6,S), tick3193,
  HP47/48/40. Actual TP3 first reproduced unchanged champion cells/facing
  despite the party's E-to-N rotation. Pipeline and direct environment,
  rope and startup commits now call source F0284, preserving relative
  formation and each present champion's individual facing delta.
  The next actual sensor140 drop reproduced an extra delay1 CLEAR while
  the party already occupied its plate. F0276 now receives the real party
  map/coordinates; C001 suppresses that object pass while C004 retains its
  separate object-type semantics. The same replay now leaves zero extra
  events, both genuine floor weights uniquely owned and the real pit safely
  crossed. Source units cover formation deltas and both HOLD polarities.
  The three source checks pass in Release and ASAN/UBSAN, including the
  existing 1553-assertion runtime fixture. SDL dummy and stack-use-after-return
  detection stay enabled; leak checking is outside this diagnostic scope.
  Original-media regressions retain the separately documented intermittent
  IIGS route rejection rather than claiming universal seeded-route parity.

- 2026-12-04: Original TIGGY recruitment and real Yew Staff pickup/equipment
  admit DISPELL through the genuine skill/charge menu. Actual action input
  publishes named FF83 raw/decoded C14 with one native movement owner,
  source mana cost and retained staff ownership. This controlled approach
  proves magical action publication, not natural staff acquisition, every
  magic family, rune concurrency or complete-Firestaff INVOKE.

- 2026-12-04: Restored native IIGS action icon/row dispatch and rendering
  from C111/C010, native icon201/font557 and the full G0498 palette lookup.
  Original G20/G21 ELIJA and IAIDO sessions verify exact pixels, available
  rows, PASS, inventory-primary admission, PUNCH and KICK cooldown behavior.
- 2026-12-04: Publish fresh native player projectiles atomically through
  F0212 with raw C14/SFT/runtime/C48 ownership, rollback and raw event-index
  rebasing. An original PC34 Arrow thrown through ordinary UI retains the
  live Screamer on its first tick and reaches its real impact two ticks
  later. Source fixtures cover pool/queue failures and earlier-event insertion.
- 2026-12-04: Fix F0177 reading supplied int cell order as bytes. The original
  campaign now defeats the four-creature and two-creature Screamer groups,
  collects source-ranged food through ordinary pickups/stows, consumes Gold43
  and reaches map1 (22,3,N), tick2924, with all three champions alive. The
  actual creature-only teleporter does not transport the party. This is a
  continued original-media route, not a complete dungeon or ending replay.

- 2026-12-04: Corrected the large action/runtime source fixtures against
  ReDMCSB without changing production to satisfy invalid inputs. Single
  centered creatures use FF, not cell3's 0F; fixed-drop worlds supply actual
  compact SFT and raw C04 ownership. Wall impacts retain the pre-commit
  projectile square, centered F0190 smoke uses cell255, and MEDIA720 poison
  bolts remain C006/KE-quarter rather than becoming C007 clouds. Exact
  damage/reaction/death/drop/raw/cursed/ownership assertions are retained,
  with explicit wrong-cell/wall/cloud negatives. DISRUPT UI fixtures now
  meet source AIR4 admission using only the relevant Wizard/Air XP; the
  unbound FUSE fixture verifies no music request while retaining its C2
  source plan. The same unchanged b7dbfe226 runtime then passes 1553 source
  assertions, instead of the prior 36 failures. This establishes corrected
  fixture contracts, not an original-media projectile or ending replay.
  ASAN/UBSAN with SDL dummy and stack-use-after-return detection reproduced
  an actual asynchronous CDDA callback reading an expired fixture state.
  Static-duration fixture owners, closing audio before reinitialization and
  final cleanup remove that lifetime error without disabling the backend;
  the same instrumented b7 runtime passes all 1553 assertions afterward.
  The actual new champion ABI then passes the same four source checks in
  Release and ASAN/UBSAN: all 1553 runtime assertions, needs/worldhash,
  native export and candidate gate. SDL dummy and stack-use-after-return
  detection stay enabled; no sanitizer diagnostics or skips occur. Leak
  checking was explicitly outside this diagnostic scope.

- 2026-12-04: Continued the unbroken original PC34 campaign through the
  Iron/Solid locks, two independent Screamer deaths, next Gold44 and the
  three-pad TOGGLE puzzle to map1 (20,1,E). All inputs are ordinary movement,
  inventory and action-row clicks; the planner reads live occupancy and
  accepts source misses/cooldowns without installing pose, statistics, AI,
  items or RNG. Each death leaves one or two new raw/typed Junk33 food items
  with unique real floor ownership and eligible source free-pool provenance.
  The actual REST/attack prefix reproduced M10 waking both world flags while
  M11 stayed resting (1/0/0). M11 now mirrors that source wake before F0390
  and needs processing; original replay verifies 0/0/0 and survives to the
  same puzzle endpoint with the original Katana/flask ownership retained.

- 2026-12-04: Restored source GROUP damage-facing production, per-loop
  MENU F0390 consumption and passive CHAMPION F0331 facing recovery. Actual
  F0230 return plus one is compared before byte truncation, including misses
  and ties, without extra RNG. Leader/actor exceptions belong only to F0390;
  the quiet-time reset retains the source unsigned-time comparison. The
  candidate adapter uses the party ordinal, including portrait zero. Both
  source bytes initialize on recruitment, clear correctly on death, affect
  the world hash and round-trip through legacy reserved238/239 and native
  PC34 bytes40/41 without format-size changes. Tests caught and corrected
  the separate F0796 import reader in addition to the main handoff reader.
  Fourteen local checks pass without skips, including the expanded original
  campaign, PC34/native menus and needs, IIGS/A20/F20/Atari lifecycle, native
  export, source candidate gate and actual SONG.DAT/F0741 C2 admission.
  Candidate audio ownership cleanup passes its focused follow-up. Complete
  original FUSE ending, native-frame and all-edition parity remain open.

- 2026-12-04: Restored live F0331 needs/statistics processing after accepted
  idle/action, movement, spell and door ticks. Ordinary idle previously
  omitted the callback; the IIGS REST branch separately repeated downstream
  creature/death work while missing MEDIA388's second needs pass. The new
  shared cadence owner preserves S10/S11's 64-tick gate, later awake64/rest16
  and G20/G21's two complete adapter passes only inside the resting due gate.
  Early Atari also retains its distinct mana/stamina cost, resting and
  movement-delay recovery, health/Cross gain and statistic drift. Existing
  PC helper APIs keep their default contracts. Diagnostic ByIndex action
  costs remain isolated; live post-tick hashes include the resulting needs.
  Source anchors: GAMELOOP.C:124-143 and CHAMPION.C F0331:2331-2476.
  Frozen-HEAD original PC34 WUUF/Lo Vi reproduces missing mana, food/water
  and temporary-XP decay at REST16/awake64/128. The new runtime passes exact
  source gain/drain and intervening-tick invariants after ordinary UI mana
  expenditure. Original G20 and G21 reproduce one resting pass instead of
  two, then pass exact food-4/water-2 at tick16 with unchanged initial XP0.
  Positive temporary-XP decay is proven by PC34, not the native IIGS case.
  Ten rebuilt original-media regressions pass without skips, including the
  natural PC34 campaign, action menus and Atari/A20/F20/IIGS checks. The old
  IIGS potion fixture also failed on frozen HEAD because its one-hero setup
  required a distinct recipient. It now walks three real HoC steps and
  recruits original ZED normally; the leader/recipient and potion oracles
  are retained, and the complete original startup test passes.
  Five source-only needs/clock checks pass on the build host. The large
  action/runtime fixture still reports 1467 passing assertions and 36
  failures, identical byte-for-byte to exact HEAD c2dfd2afb; these existing
  discrepancies remain in TODO. Early Atari formulas are source/fixture
  evidence only. Passive actor-facing and full native gameplay remain open.

- 2026-12-04: Bound live DM1 action menus to source F0383/F0389 skill and
  actor-hand charge filtering, preserving a single compacted snapshot for
  rendering and pointer execution. Corrected fifteen G0489 charge properties
  that had lost their nonzero minimum skill. REST invalidates the menu and
  wake requires a fresh snapshot. F0387 validates the full selected C010 owner
  while bounding its selected one/two/three-row crop. Atari reads its own
  selected C560 G0489/G0496 banks and G0499/G0500/G0501 menu boxes:
  its full C010 is 96x45 at x224, versus PC34's 87x45 at x233.
  Unknown native layouts have no PC fallback.
  Original PC34 IAIDO/Katana reproduces and now rejects unearned MELEE;
  its remaining SLASH/PARRY labels and pointer gates match the actual font.
  The original TIGGY Wand is transferred through normal inventory input,
  depleted by fifteen legitimate shields with real priest skills/mana, then
  exposes HEAL in the compacted row and dispatches that same action. No
  stats, XP or charge records are installed. Original ST1.2 EN IAIDO uses
  its own C560 banks, visible M653 labels and normal PARRY pointer input.
  Seventeen rebuilt focused tests pass without skips, including the natural
  PC34 campaign, Atari fountain/lifecycle, A20/F20 lifecycle and action-area
  rendering contracts. These controlled menu checks do not prove complete
  native-frame or all-edition action-menu parity; live idle regeneration
  remains a separate documented gap.

- 2026-12-04: Restored Atari fountain classification from the selected
  original MEDIA007 C558 G0193 singleton (BE16 at offset3206). The later
  compiled DUNVIEW initializer is not Atari's owner. Native metadata has
  independent validity/reset semantics; unrelated object rendering remains
  usable when a fountain index is unavailable, with no PC constant fallback.
  Original ST1.2 EN reproduces the former refusal and passes after the fix:
  WUUF's actual waterskin is drained through mouth input, filled to raw/decoded
  charge3, gains the real weight/load delta and cursor9, and is drinkable.
  The same original flask fills/drinks with preserved power/flags/identity
  and cursor163/195. Early bare-hand drinking stays disabled with unmodified
  initial water below2048. Five rebuilt original regressions also pass for
  PC34 campaign/fountain, Atari12, A20 EN and F20 EN. These are controlled
  fountain approaches, not a natural route or all-edition fountain parity.

- 2026-12-04: Continued the unbroken original PC34 campaign through the
  paired C003 SET/CLEAR pads, Emerald lock and actual Solid/Iron acquisition.
  The replay observes one source-delay SET before idle processing, verifies
  no pad retrigger on turn/leave, bypasses the CLEAR pad through real corridors,
  consumes the original Emerald with exact raw/decoded NextNONE and OnceOnly,
  and crosses its animated door. Solid is picked up and stored through normal
  inventory UI; Iron is taken from its real shared pile while preserving the
  trousers. The original-data CTest passes without skips, ending at (14,10,E)
  with Iron in G4055, Solid in inventory, living champions and all earlier
  equipment/flask/mummy invariants intact. A mistaken proposed wall crossing
  at (13,10) was replaced by the actual corridor via y11; no live pose, item,
  stat or RNG edits were introduced. Further locks/combat and map2 remain open.

- 2026-12-04: Extended the unbroken original PC34 campaign through
  Topaz pickup/consumption, its door, both real levers, the actually closed
  pit crossing, the next Gold Key/door and Emerald acquisition at (7,5,E).
  The earlier mummy, WUUF flask, Vi healing and equipment-restoration prefix
  remains intact. Every action uses ordinary movement or pointer down/up,
  fresh rendered hitboxes and actual pile pickup/inventory transfer. The
  planner rejects unmodeled open-pit/active-teleporter transitions; no live
  pose, statistics, items or RNG state are injected. Exact delayed events,
  raw/decoded consumption and lever rotation, living party and retained
  equipment ownership are asserted. The Emerald lock and remaining map1
  puzzles still need a continuous replay; this is not full dungeon parity.

- 2026-12-04: Corrected SENSOR.Local.Multiple to source bits15:4, with
  reserved low4 preserved. The real first Gold-route lever reproduced
  raw0x0010 being decoded as16 instead of1. Shared LE/BE loading and the
  source-binding comparison now agree; native export selects one local or
  remote union projection from actual sensor geometry, including decoded
  fallback chains with no raw banks. Local wall effects retain the clicked
  source coordinates/cell instead of defaulting rotation to (0,0). The
  nine-case local batch passes, including the full natural route, native
  export, LE/BE decoding, square-state guards, C006, C004/C008 and Vi Altar.
  Original A20 EN, Atari12 and F20 EN lifecycle regressions also pass.

- 2026-12-04: Restored the original PC34 Green Gem floor gate. The
  F0276 item-floor path now compares canonical F0032 object types for both
  changed objects and the existing-floor census. The old subtype comparison
  missed the authentic gem (28 versus 131). Wall/floor classification reads
  validated local map coordinates, rather than a global compact SFT index.
  An original-media test uses ordinary pickup, chest UI, transfer and drop
  from disclosed controlled approaches: the real scroll is ignored, the real
  gem queues exactly one delayed SET, both source sensor representations
  become disabled, the original door opens, and retrieving the same gem
  creates no duplicate event. Pure fixtures isolate local-index/CELL_ANY,
  last-same-type removal and HOLD behavior without changing original records.
  The C008, PC34 natural-progression, Vi Altar and sensor-unit regressions
  pass. A natural route to the map8 chest and full wall-sensor parity remain
  open; no authentic out-of-bounds execution is claimed.

- 2026-12-04: Restored source C008 Firestaff possession sensors through
  the canonical movement pipeline. F0274 now uses F0032 object types, all
  living-champion slots, one level of chest contents and the separate G4055
  mouse hand. The former subtype comparison missed the authentic Firestaff
  (7 versus 27). Leader-hand context now reaches leave, enter, stair and
  turn passes; the extra M11 possession pass is removed. Source-owned
  receipts preserve map/local targets, OnceOnly and Audible, suppressing
  later receipts after the first trigger consumes its owner. Original PC34 tests
  recruit IAIDO, pick up the actual Firestaff and transfer it through normal
  inventory clicks. The no-staff control and five positive scenarios verify
  exact delayed events, source order, ownership, and raw/decoded disabling.
  PC34 natural progression, Vi Altar and Amiga/Towns regressions pass. These
  controlled late-dungeon approaches do not prove a natural Firestaff route
  or the ending. IIGS pending-sound timing is source-compared; no new IIGS
  original-media result is claimed.

- 2026-12-04: Restored FM Towns map-ornament metadata from the same
  authenticated EN/JP dungeon body used at startup. Its pseudo member path
  could not be reopened as a direct ZIP entry after the CUE-selected ISO
  bytes were discarded. M11 now retains only the small dungeon body and
  releases it on relaunch/shutdown; cache reads copy that owner without
  repeatedly inflating the CD image. Original F20 EN/JP lifecycle checks
  verify the real fountain and visible floor-chest pickup. The F20 torch
  route and natural PC34 campaign pass. Native-frame parity remains open.

- 2026-12-04: Bound F0377 bare-hand fountain drinking to the exact
  registered PC34/A36 graphics identities, retaining container filling and
  ordinary wall-sensor touch for early editions. The pure policy covers all
  registered DM1 identities and rejects unknown identities. Controlled
  original PC34/A36 fountain clicks reach water 2048; Amiga 2.0 EN/FR/DE
  clicks preserve original recruitment water. Food, HP, load and empty-hand
  ownership remain unchanged. No water values were injected. This is not a
  natural route to the fountain room.

- 2026-12-04: Restored explicitly selected French/German Amiga 2.0
  flat ZIP/ADF admission while retaining exact graphics/dungeon/title tuple
  gates. The bounded single-ADF directory parser rejects ambiguous members,
  unsupported flags, multidisk/ZIP64 records, oversized members and mismatched
  local headers. Its EOCD selection stays bound to the subsequent ZIP reader.
  ReDMCSB STARTUP2.C F0462 loads Graphic558 only for Atari; these Amiga
  editions instead own their native rendering tables in the dm executable.
  All wall, floor and object metadata is now copied from the exact selected
  disk program after full tuple, program size and MD5 validation. Both
  original FR/DE packages pass the complete controlled mirror lifecycle,
  including visible floor-chest pickup, canonical ownership and C161. This
  does not establish general localized text or full campaign parity.

- 2026-12-04: Fixed DM1 fountain filling to commit canonical C10/C07
  bytes together with decoded charge/type fields. F0140 now sees the filled
  weight and the live mouth transaction can actually drink the contents.
  Charge-independent bits, potion power/flags and hand identity are retained;
  failed load updates restore both records. A shared F0296 presentation helper
  refreshes held icons/names without changing ownership or panels. F0377's
  subsequent F0372 wall-sensor pass is retained. The controlled original-PC34
  fountain at map 1 wall (18,25), approach (18,26,N), reproduces the old
  waterskin raw/load/drink failure and passes after the fix. Waterskin and
  empty-flask fill/drink paths verify canonical bytes, weights and cursors.
  The natural PC34 healing campaign remains green. These are controlled
  fountain approaches, not a complete natural route to the fountain room;
  direct drinking is restricted to the source MEDIA720 editions.

- 2026-12-04: Bound the authenticated Amiga playable-demo graphics identity
  to the source MEDIA029 recruitment policy. Newly supplied SGT/WOW disk
  variants both pass the original-data demo lifecycle test. Their real demo
  dungeon contains five C127 candidates; the checks use HALK, SYRA and IAIDO,
  verifying all seven raw statistics, Luck minimum 10, skills, two food/water
  RNG draws, free cells and original equipment ownership through cancel and
  accept. HALK retains zero mana and source C161 preserves vitals, clears all
  twenty skills and applies the exact twelve RNG increments. These are
  controlled original approaches, not a complete natural demo playthrough.

- 2026-12-04: Extended authenticated DM1 mirror recruitment to retail
  Amiga 2.x/3.6 and FM Towns identities using explicit MD5-to-policy data.
  Statistic floor, Luck minimum and Rabbit's Foot chest behavior are separate
  fields: early Amiga/F20 keep raw statistics and Luck minimum 10 without
  Atari's chest bonus; A36 uses the late floor/minimum 30. Real Amiga 2.0 EN,
  newly provided hash-matched Amiga 3.6 and F20 EN/JP media pass controlled
  BORIS/HALK recruitment, original skills,
  food/water RNG, equipment ownership, zero mana and exact C161 statistics.
  Canonical chest close/reopen verifies that the foot gives no chest bonus.
  Existing Amiga 2.0 and F20 first-combat and HoC torch routes pass. Atari
  ST1.2 and PC34 Boris regressions pass with the shared policy resolver.
  The newly provided A36 packages also pass the existing natural first-
  combat route, with actual creature damage and repeated attacks. A21 still
  needs matching media. Demo candidate data is now available for a separate
  bootstrap check; the native IIGS route is unchanged. F20J's English
  champion records do not establish Japanese text or complete game parity.

- 2026-12-04: Completed the tested PC34 healing resource loop by returning
  WUUF's same emptied flask through inventory input, restoring IAIDO's
  original weapon and walking back down the original stairs through the open
  Gold Key door. The natural-input test preserves single item ownership,
  healed party health, the first mummy's death and cast-cooldown expiry.
  This is one continued-play loop, not a complete campaign run.

- 2026-12-04: Extended the authentic PC34 ordinary-input campaign beyond
  the first mummy and Gold Key door. The party returns through the original
  stairs, discovers WUUF from his actual approach-square champion text and
  recruits him through C127/C040. Normal inventory clicks transfer his
  original empty flask to IAIDO while retaining IAIDO's original weapon.
  Pointer input enters Lo/Vi, pays exactly 1+3 mana and fills the same flask.
  CHANI, naturally injured in the earlier fight, drinks through her inventory
  while IAIDO remains the leader/caster. Exact source healing, unchanged
  IAIDO health, canonical potion/empty-flask bytes, unique item ownership
  and the refreshed cursor are checked. The focused real-media test passes
  without pose, statistic, item or RNG injection. This proves one campaign
  resource/healing loop, not the complete dungeon or other editions.

- 2026-12-04: Fixed retained DM1 drink presentation after F0349. The
  mouse-hand icon and cached source name now refresh after the canonical
  potion/waterskin bytes change, following PANEL.C F0349:1938-1942 and
  CHAMDRAW.C F0296:1215-1223, without reassigning the object or closing panels.
  A controlled authentic PC34 KU-potion pickup/mouth probe failed before the
  change only at the retained empty-flask cursor assertion and passes after
  it; the original potion effect and same-Thing retention are also checked.
  The same controlled probe drains the authentic HoC waterskin's three
  charges and checks that its cached cursor follows the source icon.
  This controlled evidence does not establish native mouse-rendering parity. The additional IIGS
  cursor assertion remains media-skipped locally because its original corpus
  is absent.

- 2026-12-04: Added an explicit authenticated Atari S1.x mirror policy
  alongside PC34. ReDMCSB REVIVE.C F0280 MEDIA029 preserves raw statistics
  and Luck minimum 10; F0282 preserves vitals and uses twelve real RNG
  increments during reincarnation. Skills20, original equipment ownership,
  facing-relative cells and food/water draws now reach the source runtime.
  Authentic ST1.0a EN, ST1.2 EN/DE and ST1.3 FR tests verify BORIS
  Luck25 plus his original Rabbit's Foot, HALK zero mana, cancellation/
  acceptance and exact C161 RNG/statistics.
  Original floor-chest pickup and normal slot clicks verify early Atari's
  MEDIA006 Rabbit's Foot bonus in chest slots, with unique item ownership
  through close-time canonical container commit and reopening.
  This covers the modifier delta, not the original BUG0_37 redraw/repacking
  side effects or a complete campaign. The policy is bound only to the six
  registered S1.x graphics identities; PC34 retains its distinct stat floor.
  ST1.0b and ST1.1 were not media-tested in this batch.

- 2026-12-04: Restored authenticated DOS PC34 F0280 mirror recruitment:
  all twenty skills, seven lifecycle statistics, original wall-owned starter
  equipment, carried weight, facing-relative free party cells, and two real
  food/water RNG draws. C162 retains wall ownership; C160/C161 unlink only
  accepted equipment. C161 now preserves PC34 vitals, clears all skills and
  uses twelve world-RNG increments across all seven stats. Real-media checks
  cover original HALK zero mana, BORIS Luck clamping and Rabbit's Foot, and
  candidate cancellation/acceptance. Ordinary inventory changes and F0319
  death now balance equipment modifiers; Boris follows Luck 40/30/40/30
  across equip/remove/reequip/controlled death without repeated subtraction.
  The PC34 input campaign recruits CHANI and IAIDO, wins the first mummy
  fight and passes the Gold Key lock. The Vi-altar route stores overlying
  authentic death drops through inventory input before picking up bones.
  These are focused original-media tests, with controlled approach/death
  probes explicitly distinguished from the natural campaign prefix. Other
  editions' recruitment and a complete campaign remain unverified.

- 2026-12-04: Enabled generic FMTowns F20 D0C F0115 floor-item drawing for all
  180 authenticated G0237 object-info rows. ReDMCSB `DUNVIEW.C:F0115`
  (4820-4939, 4946-4949) resolves each row through G0209/M612; the runtime
  painter now uses that native bitmap mapping and its right-cell flip flag
  instead of accepting only a few selected objects. The real-media regression
  compares every final 320x200 pixel for both D0C cells, including C10
  transparency and native bitmap dimensions, for all rows against original
  F20E and F20J libraries. Center D2C/D3C coverage was subsequently extended
  to the same full table; live HoC pose coverage remains open in TODO-dm1.md.

- 2026-12-04: Fixed C006 fresh-group F0262 rotation when the generated C04
  reaches the party map before F0183 creates an ACTIVE_GROUP row. Rotation now
  reads the new group's C04 direction/cells and persists the rotated raw C04
  before link; existing admitted-group paths retain F0145/F0147/F0148. The
  C006 aggregate regression verifies relative and absolute rotation against
  the zero-rotation source route, as well as C37 timeline ownership and
  authenticated C14 impact/event cleanup. Corrected stale synthetic fixtures
  to carry matching raw C01/C04/C05/C14 records and live C14 state. The focused
  aggregate passed. This is bounded source-backed local evidence; the original
  runtime capture for generated-group teleporter rotation remains open in
  TODO-dm1.md.

- 2026-12-04: Added a focused M11 C75 regression for poison death after the
  party changes maps. The event fires from its old map, kills the poisoned
  champion, runs F0319 cleanup, removes that champion's follow-up poison
  event, and leaves the other living champion playable. The focused test passed
  (9 assertions); original-runtime cross-map evidence remains open in
  TODO-dm1.md.

- 2026-12-04: Added the Atari ST v1.0 C1 ACTIVE_GROUP materializer. It reads
  the independently authenticated 16-byte source rows, validates C0 live and
  maximum counts (including sparse removed slots), applies them against the
  decoded F0434 GROUP table, and mirrors compact group indices into source
  Thing records. A local save-disk image under `.firestaff/data/atari` passed
  the focused receipt test with four live groups; a checksum-corrupt C1 part
  was rejected without publishing partial groups. C2 champions, C3/C4 queues,
  and atomic M11 resume publication remain open in TODO-dm1.md.

- 2026-12-04: Added an Atari ST v1.0 C2 champion source receipt. It authenticates
  and decodes all four 800-byte champion records, 20 six-byte SKILL entries,
  30 inventory THING values, party info, and the 464-byte planar portraits.
  The local nested save passed the focused receipt and corruption checks
  (41 assertions total). This is source parsing only: runtime-party
  publication, full skill persistence, champion shield-defense mapping, and
  C3/C4 queue import remain open in TODO-dm1.md. The following entry adds the
  separately tested portrait conversion.

- 2026-12-04: Added the Atari ST F0516 portrait conversion into the packed
  32x29 4-bpp bitmap used by the M11 champion panel. A synthetic all-colors
  pattern verifies all 928 pixels and in-place conversion; the authentic save
  focus remains green (45 assertions). The following entry verifies champion
  party publication; Atari C3/C4 event queues and M11 adoption remain open in
  TODO-dm1.md.

- 2026-12-04: Added Atari C0/C2 champion-state materialization into a loaded
  world. It maps all 20 source skills into the already serialized lifecycle
  skill rows, converts portraits, restores champion vitals/attributes and
  PARTY_INFO status, and converts all 24 packed Atari scent locations into the
  runtime scent receipt. The authenticated local save validates all scents and
  all 20 skill rows. The C3/C4 reader now authenticates and materializes the
  source event table plus heap ordering; it rejects active events omitted from
  the heap. C2's poison-event count is kept separate from poison dose, and C0
  movement cooldowns are restored (82 focused assertions total). Neither
  materializer is wired into M11 save resume yet; semantic timeline adoption
  and atomic M11 publication remain open in TODO-dm1.md.

- 2026-12-04: Extended `test_csb_v1_f0267_loaded_chain_pc34_compat` to carry
  fresh F0186 worm drops through an object teleporter, an open pit and
  descending stairs to a landing floor sensor. The fixture retains two
  ordinary C10 slots plus the three F0166 bone reserves, so each worm round
  can trigger the landing sensor while the I34E F0165 filter protects that
  sensor-owned square. The test verifies raw/decoded ownership, two delayed
  remote pit events and exact F0186 RNG through the following draw. This is
  bounded synthetic route evidence; original-media death captures and
  failure-side-effect atomicity remain open.

- 2026-12-02: Rebuilt from current `main` source (`e5b73977`) and passed
  the authentic DM1 no-game picker routes. `test_m12_main_menu_dm1_only_real_media.sh`
  detected only the installed FM Towns archive, reached the original first
  runtime, and returned to the game card before a successful reselection. The
  focused `test_m12_main_menu_game_selection_real_media.sh` run also reached
  DM1's authentic PC 3.4, Atari ST, Amiga 2.0, and Apple IIGS 2.0/2.1 selector
  handoffs, including the incomplete-root/complete-root IIGS case. The real
  source archives were hash-checked. These SDL dummy-input checks establish
  menu selection and the explicitly checked IIGS/DM1-only runtime routes; they
  do not prove physical input, native display, or visual parity.

- 2026-12-02: Re-ran the mixed authentic-media M12 launcher matrix on current
  source. With DM1 Towns, PC34, Atari, Amiga, and IIGS media installed,
  automatic selection chose FM Towns; bare `--game dm1` reached the same
  original start route. Direct launches reached the authentic Atari ST, Amiga
  2.0, and PC3.4 startup states, and explicit platform selection from M12
  reached Atari, Amiga, and PC startup. From the default FM Towns route,
  keyboard selection also reached the PC route. These checks cover media
  routing and startup handoff, not full gameplay or visual parity.

- 2026-12-02: Built the current `main` source for Apple Silicon and passed
  `dm1_v1_pc34_native_cli_boot` against the installed authentic PC 3.4 media.
  Direct CLI, `--game` default selection, clean-config AUTO menu, source-owned
  I34E title/selector/Entrance handoff, missing optional SWSH fallback, and
  issue #13's mixed-root dungeon pairing all reached the expected runtime.
  The regression also passed selector key/mouse Resume, Enter, Credits and
  Quit routes, HoC C040 presentation and click handling, and pointer/action
  debug receipts. The title test recorded 53 original ANIM/TITLE frames over
  2,886 ms; the selector door used 32 source-sized steps at 70 Hz over
  520 ms, followed by a 317 ms audio drain. `--debug-full-redraw` reported
  measured full-redraw FPS, CPU/frame-time data, and explicit GPU availability.
  This verifies the tested PC34 startup and input routes on the current source;
  SDL dummy presentation is not native-display or full visual-parity evidence.

- 2026-12-02: Added `dm1_v1_fmtowns_incomplete_root_fallback_real_media` for
  the native launcher cross-root case. The test removes `TMENU.EXP` from an
  isolated copy of the authentic first root and keeps a second complete copy
  intact. On Linux, direct `--game dm1 --platform fm-towns` and the no-game
  launcher both selected the second root and reached the first runtime frame.
  The original loose media was not modified; this verifies Linux source
  selection and does not establish Windows native-file staging or visual
  parity.

- 2026-12-01: Extended authentic Amiga 2.0 German and French direct CLI
  regressions with fresh source C200 mouse input at F0441, dungeon runtime,
  and Return to Menu exit. Each test extracts and hash-checks its original ADF
  from the installed DMWeb software archive; the test-only ZIP preserves those
  exact ADF bytes. Both full original-media CLI/M12 suites passed, including
  the German Hall handoff and French no-game picker route. Along with Amiga
  2.0 English, all three language editions now cover the direct C200 route.
  SDL dummy input does not establish physical mouse behavior or visual parity.

- 2026-12-01: Extended the authentic DM1 Amiga 2.0 English CLI test to send
  fresh source mouse C200 at F0441, enter the dungeon, then confirm Return to
  Menu with Back. The direct process exits without reopening the launcher or
  rescanning. The full Amiga 2.0 original-media CLI, M12, save/resume, title,
  entrance-cadence and runtime suite passed. The same source-mouse route also
  passed for Atari ST English v1.2, German v1.2 and French v1.3. SDL dummy
  input does not establish physical mouse behavior or visual parity.

- 2026-12-01: Extended authentic DM1 Atari ST direct CLI coverage for English
  v1.2, German v1.2 and French v1.3. A shared real-media test injects fresh
  source mouse C200 at F0441, enters the dungeon, then confirms Return to Menu
  with Back. All three authenticated graphics identities reached runtime and
  exited without opening the launcher or rescanning. The full English Atari
  ST CLI/M12/input suite also passed. SDL dummy input does not establish
  physical mouse behavior or visual parity.

- 2026-12-01: Extended the authentic DM1 Amiga 3.6 original-media CLI test to
  run an interactive direct launch, inject Return through the source-owned
  F0441 entrance, enter the dungeon runtime, then send Back and confirm the
  return action. It asserts the direct process exits without reopening the
  launcher or rescanning game data. The test passed against the installed
  original `Dungeon-Master_Amiga_36.zip` (graphics MD5
  `7f9458e4a3972d06e649a6fa85a7f34b`). Input injection uses SDL's dummy driver;
  physical Amiga input and visual parity remain unverified.

- 2026-11-27: Corrected Apple IIGS rest keyboard dispatch from ReDMCSB
  `COMMAND.C:G0460-G0461` (Return/C146 wakes; Escape/C147 freezes and
  Escape/C148 unfreezes). Ordinary input remains suppressed while resting,
  and the three rest-state mirrors clear together on wake. The focused M11
  regression passes and covers movement/rest-toggle suppression, both Escape
  transitions, Return wake, G0450/G0451 mouse bounds, and the frozen idle-tick
  gate. GitHub Actions
  `45984447876` has passed its unit verification and build checks other than
  the still-running macOS build at the time of this entry. Native IIGS runtime
  verification remains outstanding; this is not full IIGS parity.

- 2026-11-27: Replaced the Apple IIGS F0437 title zoom's exact-ratio
  nearest-neighbour sampling with ReDMCSB `BLTSHRNK.C:F0129` MEDIA351's
  10-bit quotient promoted to a 16.16 source step, starting at source phase
  zero on both axes. The changed translation unit compiles with the configured
  DM1 build flags. This closes the source sampling algorithm gap; overlay and
  palette-fade follow-ups are recorded below. Original G20/G21 framebuffer
  comparison and native hardware parity remain open.

- 2026-11-27: Restored the live Apple IIGS F0437 C001 PRESENTS and MASTER
  crops around the 18 zoom blits using ReDMCSB `TITLE.C` and `DATA.C` source
  rectangles. Both changed translation units compile with the configured
  flags. The F0436 palette fade steps and original-frame comparison remain
  open; this is not full IIGS title parity.

- 2026-11-27: Added ReDMCSB `PALETTE.C:F0436` MEDIA351's sixteen per-channel
  RGB4 steps at the source 60-Hz host cadence for all four G20/G21 F0437 fade
  phases. The current M11 palette is the starting palette because Firestaff
  does not own the IIGS hardware's pre-title registers. Both changed
  translation units compile with the configured flags; exact original
  initial-palette and framebuffer comparison remain open.

- 2026-11-27: Added F0437 MEDIA008's extra post-F0436 VBlank before handing
  off from the IIGS title, using the same active-time 60-Hz schedule as the
  title animation. Source: ReDMCSB `TITLE.C` F0437 line 250.

- 2026-11-26: Tightened the Amiga 3.6 Multilanguage boot-probe exception.
  ReDMCSB `STARTUP1.C:162` and `STARTUP2.C:1444` include A36M in the
  source-owned F0441 entrance call even though its title route bypasses F0437.
  The selected-game receipt now accepts that bypass only when M11 reports
  `dm1StartupEntranceConsumed` from the runtime handoff. The regression covers
  both a missing and a consumed entrance receipt. C syntax checks passed and
  GitHub Actions `45896555520` passed all Linux, macOS, and Windows builds,
  unit tests, and contract checks. No original-media visual parity claim is
  made by this boot-probe gate.

- 2026-11-02: Verified the incomplete DM1 PC34 diagnostic with authentic
  `GRAPHICS.DAT` from the original DOS v3.4 archive in an isolated partial
  data root. `--menu --debug --verbose` identified `pc34-en`, reported the
  graphics file present and `DUNGEON.DAT` missing, and kept DM1 unavailable.
  This verifies the incomplete-data diagnostic and fail-closed gate only.
  The authentic shared-catalog CTest also passed for installed DM1 editions.

- 2026-11-01: Fixed PC 3.4 save restoration so source C04 ATTACK, APPROACH and
  FLEE behavior rebuilds the active-group AI state instead of defaulting every
  restored monster to WANDER. The focused group-state test and the authentic
  DOSBox-X save combat/shield regression passed; all 15 active groups restore
  source behavior and group 169 attacks. The shared import routine is used by
  the Amiga save loader as well, but this regression was verified only with
  the PC34 save. A new real-save framebuffer assertion now draws that same
  authentic four-champion PC34 save and compares each HUD icon pixel-for-pixel
  with the selected GRAPHICS.DAT strip; each source icon contributes 197
  non-transparent pixels. The report was not reproduced in this SDL
  dummy-driver run; it does not establish native-display HUD parity. `--debug`
  reports DM1 world/AI changes and PC34 top-row HUD success or rejection stage
  only when the diagnostic snapshot changes. This does not establish full
  combat parity.

- 2026-10-30: `dm1_v1_fmtowns_archive_cli_boot` passed on the current M4
  build in 202.56 seconds against the installed authentic Japanese/English
  FM Towns archive. This covers the tested menu and CLI startup routes only;
  it does not establish physical-display or complete DM1 platform parity.

- 2026-10-30: Rechecked the two reported DM1 PC 3.4 combat/object symptoms on
  current `main`. `m11_dm1_pc34_first_monster_combat_real` passed against the
  installed original archive and recorded creature damage on the covered
  HoC-to-group-169 route. Built the missing
  `m11_dm1_real_object_names` executable and ran it against the authentic PC34
  dungeon and graphics data; it passed all 605 valid item-cursor pixel cases.
  These results verify the exercised Firestaff paths only. Exact damage/RNG
  matching to the original executable and other-edition cursor parity remain
  open.

- 2026-10-30: Added and ran an authentic no-game M12 startup regression for
  DM1 Amiga 2.0. An isolated data root containing only the original nested
  ZIP → ZIP → ADF preservation package was scanned and selected from the game
  and Amiga platform menus. The log identified `amiga20-en`, authenticated
  `Graphics.DAT` MD5 `6a2f135b53c2220f0251fa103e2a6e7e`, and completed the
  original SWSH, F0437 title, F0441 Entrance, and first HoC runtime frame. The
  runtime receipt matched map 0 at `(1,3)`, and the archive hash was unchanged.
  CTest: `m12_main_menu_dm1_amiga20_runtime_real_media`. This verifies local
  macOS arm64 startup only; visual/audio and other-host parity remain open.

- 2026-10-30: Added an authentic-media M12 pointer regression for selecting
  DM1 PC34 while the deferred startup scan is running. The first platform
  click is recorded as safely deferred in `--debug`; after scan publication,
  retrying the same card reaches the original PC34 launch handoff. The test
  verifies the source archive is unchanged. This verifies a bounded menu
  route, not automatic click resumption or complete DM1 parity.

- 2026-10-29: Fixed a DM1 Atari ST preservation-archive receipt mismatch. The
  launcher selected the authentic ST 1.1 member from the original multi-edition
  7z, but the shared required-file rows still described the earlier ST 1.0
  member. Those rows now use the same authenticated AUTO edition selector as
  launch admission. The focused 7z receipt test passed; rebuilt-app CLI/menu
  tests passed for ST 1.1, 1.0b and 1.0a, and the Apple IIGS original-media
  startup test passed. These headless checks verify discovery and startup
  ownership, not native display or complete gameplay parity.

- 2026-10-28: Fixed the authentic PC34 HoC pressure plate at map 0 (6,9),
  which the viewport omitted because its 62x21 source bitmap is smaller than
  the 64x25 G0206 D1C zone. The renderer now clips the original C10-transparent
  bitmap at native size, matching ReDMCSB `DUNVIEW.C` F0108/F0791. The
  real-media regression compares the presented viewport with only the plate's
  sensor ornament suppressed. The combat part of that authentic-media CTest
  now retries ordinary source-timed attacks after genuine misses, avoiding
  false failures from PC34's random combat outcomes. The Linux build and PC34
  CTest passed. This verifies the plate's contribution from the authentic
  approach pose (7,9), not full DM1 platform or viewport parity.

- 2026-10-24: Rebuilt the DM1 combat test targets from current source and ran
  `ctest -R '^m11_dm1_.*first_monster_combat_real$'`; all five passed against
  installed original media: PC34, Amiga 2.0, Atari ST 1.2, FM Towns and Amiga
  3.6. These tests verify their startup-to-first-monster combat scenarios, not
  native rendering, every input path, full campaign or complete platform
  parity.

- 2026-10-24: Restored the DM1 FM Towns entrance-door correction for fast
  computers. ReDMCSB `ENTRANCE.C:F0438` documents BUG0_71: one VBlank per door
  step can make the doors open too quickly. The 31 visible frames now use
  three 60 Hz VBlank intervals per step, about 1.55 seconds total. The
  original FM Towns archive test passed its English and Japanese M12 routes
  and measured 45–60 ms between frames (1.45–1.80 seconds overall). The later
  gameplay-input matrix in that long script was stopped after these relevant
  checks passed; this verifies startup cadence, not all FM Towns input or
  visual parity.

- 2026-10-21: Atari ST v1.2 authentic first-combat coverage now distinguishes
  a legitimate first attack miss from a broken damage path. The HoC regression
  waits for a later source group-169 attack and requires actual party HP loss;
  three consecutive runs passed against the original archive. This does not
  establish full combat RNG or damage parity.
- 2026-10-20: Added and ran an authentic Amiga v2.0 combat regression through
  the production M12 menu handoff. It verifies the selected original
  GRAPHICS.DAT identity, starts the original Amiga dungeon, recruits C127
  through pointer input, follows the real Hall/HoC route and first door, then
  observes group 169 enter attack behavior and damage the party. A production
  pointer action also dispatches PUNCH and checks its matching Ninja/Fight XP
  awards against the live encounter. The focused CTest passes with the
  installed original archive. Exact damage/RNG and original-emulator timing
  remain unverified; this is bounded Amiga 2.0 combat coverage, not full
  Amiga gameplay parity.

- 2026-10-22: Extended the authentic PC34 HoC wall-torch regression through
  the original stairs input path. The original torch at (3,14) is clicked
  from the adjacent party position, moved into the C508 action hand, and kept
  across the real down-stairs transition at (3,15); the original F0337 light
  calculation then reports level 100 on map 1. This verifies the critical
  torch route into the first dark level, not full campaign parity.

- 2026-10-23: Connected `m11_dm1_hoc_wall_material_receipt_pc34` to the
  configured original PC34 archive in CTest. Before this change, the test had
  no media path and returned success when its environment variable was empty,
  so CTest could report a false pass. It now reports a skip when the archive is
  unavailable. The rebuilt CTest passed against the installed original archive,
  checking the wall material, C080 pickup, C508 equip, source stairs transition
  and positive F0337 light on the first dark level.

- 2026-10-19: Fixed the shared startup intro scan meter ending below 100% and
  disappearing when the scan worker finished. Its total now matches the three
  shared phases and three phases per game, and the intro keeps the final
  completed or cancelled snapshot visible for the remaining intro frames. The
  scan completion contract now checks the exact step count. This is launcher
  progress feedback, not game-platform parity evidence.

- 2026-10-18: Re-ran the authentic Amiga 2.0 French and German CLI/menu
  startup tests plus the French F0437/F0441 media receipt test against the
  original software archives. All four CTest cases passed. French and German
  ADF bytes are hash-checked before test-only ZIP repacking; M12 selects each
  original edition and reaches its paired dungeon. Updated the public platform
  matrix to include both languages. This verifies startup handoff, not wider
  gameplay, native audio or presentation parity.

- 2026-10-18: Ran `dm1_fmtowns_late_startup_rejection_real` against the
  original Amiga 3.6 and related platform media. Its A36 language coverage
  reaches the exact authenticated French and German dungeon from both loose
  files and the original ZIP through M11 direct runtime and M12, and rejects
  a mismatched world. The original-media CLI regression also passes with
  `--lang fr` and `--lang de`, selecting the corresponding original A36
  dungeon from the specified ZIP. Source-language graphics, hardware output
  and wider parity remain open.

- 2026-10-18: Extended the isolated DM1 PC selector test input to send one
  fresh Enter through the ordinary SDL event path after the original closed
  selector is presented. The authentic offline-root diagnostic now exercises
  the complete PC34 fallback through runtime and one accepted movement, while
  preserving the user's unavailable selected root. The full real-media startup
  diagnostics pass for DM1, CSB and DM2. The complete authentic PC34 CLI/menu
  startup, source-animation, selector-input, HoC capture and debug-performance
  matrix also passes. This is test coverage, not a change to interactive
  selector behavior or a claim of full platform parity.

- 2026-10-18: Fixed the authentic Amiga HD start being rejected because the
  retail Amiga 2.0 SWSH companion is absent from that installed-disk image.
  The launcher now exempts only the exact nested `[HD]` ADF owner with the
  authenticated A20 graphics/world pair; ordinary A20 media still follows
  ReDMCSB's `STARTUP2.C:1384,1444-1447` title/entrance path and requires its
  matching SWSH. The Amiga HD CLI/M12 menu/input matrix, standard Amiga 2.0
  SWSH/title/entrance matrix, and authentic missing-companion rejection matrix
  all pass against original media. This does not claim visual/audio parity.

- 2026-10-16: Extended the authentic PC34 HoC C127/C162 test with two living
  champions admitted through distinct original mirror sensors. Ordinary left
  clicks on both DM1 PC status boxes select champion 0 then champion 1 through
  the production pointer dispatcher. The real PC34 archive test passes. This
  verifies source-space hit routing and champion selection; it does not yet
  reproduce a native-window click on the user's machine or establish general
  mouse-coordinate/HiDPI parity.

- 2026-10-15: Reproduced offline selected roots being silently replaced in
  saved settings. Preserve the durable selection separately from admitted
  runtime roots; default recovery no longer overwrites it. Saved /dm1 leaves
  can recover original default media, and return-menu rescan retries a
  reconnected selection, including genuine PC34 ZIP::DATA locators.
  Original FM Towns/PC34 tests pass for display-token repair, unrelated setting
  saves, physical/virtual reconnect and unchanged permission recovery. Desktop
  absence/reconnect tests also pass. No readiness or hash gate is relaxed.

- 2026-10-15: Reproduced the launcher recreating a missing selected data root
  while showing its no-data message. Restricted bootstrap to the built-in
  default root, without a FIRESTAFF_ORIGINALS_DIR override, and normalized
  separators for Windows. Desktop CLI/CTest regression passes for missing
  selected directories, archive paths and process overrides, while ordinary
  default-directory creation still works. No synthetic game media is used:
  these are filesystem absence checks. Catalog validation also passes.

- 2026-10-15: Deferred startup/return-menu scans now publish access-denied
  and no-data explanations on the UI thread after completion/join, reusing
  the existing startup policy. Incomplete/cancelled scans stay quiet.
  Original DM1 archive tests pass for denial beside playable media, granting
  access, renewed denial and removing the last staged archive link. The
  regression also verifies that RunDeferredScan itself does not open a modal.
  Original-PC keyboard and mouse return/close during rescan still pass.
  Catalog validation passes; refreshed catalogs change reference lines only.

- 2026-10-15: Bounded the uppercase DM1 menu-leaf regression to selected
  authentic DM1/CSB/DM2 archives instead of every installed edition. The
  complete original-media startup diagnostic suite passes in 167.34 seconds;
  the isolated optional-media case also finds DM2 beside an empty DM1 leaf.
  Increased the suite timeout from 180 to 240 seconds to allow slower media
  I/O without weakening its timed-intro or game-selection assertions.

- 2026-10-15: Refreshed startup-menu catalog source references after the
  diagnostic/runtime edits. Verified all 21 changed POT/PO files differ only
  in source-reference lines; translation text is unchanged. po/update.sh
  --check passes, addressing CI run 38798285559's stale-catalog failure.

- 2026-10-15: Added opt-in --debug DM1 source-outcome/Draw/Present-return
  stage diagnostics. Fresh outcome identity prevents stale pipeline results
  from masquerading as movement; accepted moves, turns and blocked commands
  remain distinct. No timestamp is captured when diagnostics are disabled.
  Original PC34/A20/demo/ST material tests pass, including the new outcome
  serial/timestamp assertions. The original-media CLI regression also passes:
  repeated full redraws preserve unique movement/turn/block outcome reports,
  stage durations add up, and ordinary runs emit no motion diagnostics.
  Physical input/FIFO/scanout latency is unmeasured.

- 2026-10-15: Removed per-frame diagnostic RGBA hashing from ordinary DM1
  presentation and startup tracing. Full capture requests remain fresh;
  lightweight/full receipt regression and original-media RGBA oracles pass.
  DM1 launcher capture clear/reimport and original-PC keyboard/mouse return
  during the queued originals rescan pass; close completes in both cases.
  The complete original-media startup diagnostics suite passes for DM1, CSB
  and DM2, including FM Towns defaults and uppercase menu data leaves.
  Native Metal CPU fell from about 90.5 to 31.7-32.1 percent of one core
  at 62.5 fps. This does not establish physical Retina or visual parity.

- 2026-10-15: Verbose/debug startup diagnostics now query the actual SDL
  renderer name, VSync interval and drawable/window scale after saved settings
  and CLI overrides are applied. Native Metal checks with isolated settings
  report VSync 1, then 0 with --no-vsync, and a 1x drawable. The complete
  original-media startup diagnostics suite passes for DM1, CSB and DM2;
  its ordinary PC route also requires the renderer diagnostic fields.
  Renderer identity does not measure GPU utilization or physical Retina
  behavior, and the existing viewport-dirty counters do not measure latency.

- 2026-10-15: Reuse the completed RGBA row when nearest CPU upscaling
  repeats a source row. This is an intra-call optimization; palette state,
  sampling, alpha, output dimensions and screenshot contracts are unchanged.
  Authentic PC34 HoC frames pass every RGBA byte at 640x400, 1920x1080,
  853x479, 157x93 and 3840x2160 against independent floor-sampling/palette
  oracles. The full original PC/early Amiga/Atari suite also passes without
  skips. A matched Cocoa full-redraw run at the actual 1920x1018 drawable
  reduces CPU from 96.6-96.8 to 90.5-90.6 percent of one core, with mean
  compose/present cost reduced from 15.09-15.15 to 13.97 ms. The 4K buffer
  check is not physical HiDPI evidence; GPU load remains unmeasured.

- 2026-10-15: Correct host-loop pacing on SDL 3.2+ by measuring the
  remaining frame interval in nanoseconds and using SDL_DelayPrecise.
  The original source tick and startup VBlank policies are unchanged.
  A matched original PC34 HoC full-redraw run at 640x400 with SDL dummy
  output improves from 54.29 to 62.50 rendered/presented frames per second
  against the unchanged 62.5 target; CPU rises from 28.3 to 30.9 percent
  of one core. The five-second corrected window has zero over-budget loops.
  This proves host-loop pacing, not physical HiDPI/GPU scanout or complete
  input-to-display latency. Older SDL headers retain the existing wait path.

- 2026-10-15: Inspected ScummVM's current DM engine at pinned revision
  5eefba1a2cd412016e83a89eaae31376a95c9367 as a secondary reference.
  Detection, graphics-format endian/version branches, separate material
  banks, dungeon decompression and per-square D0 drawing corroborate the
  corresponding original-source rules. Recorded targeted comparison work
  and known non-original approximations in TODO-dm1.md. This was a source
  audit, not a ScummVM runtime or cross-engine parity test; no third-party
  implementation was added to Firestaff.

- 2026-10-15: The PC C127 front-mirror backing now follows the same
  selected C696/F0635/F0791 material path as ordinary wall ornaments.
  F0107's D1C branch uses native C346 at 48x43, centered at (88,29),
  without the host's former 64x43 stretch or invented D2 palette remap.
  The independent original-data test follows real inputs to (14,3,N),
  selects original C127 ordinal 5 and checks the native frame and C026
  portrait at (96,35), including VGA-bank ownership. Other editions'
  front-mirror paths and the legacy shared plan/query API remain separate
  work; this does not establish complete HoC or emulator parity.

- 2026-10-15: Correct F0107 wall-ornament material selection: G0190
  addresses derived cache entries, not native side/front graphics; D1 uses
  the unscaled bitmap. PC34 resolves all nine coordinate sets through the
  selected original C696 records and F0635/F0791 clipping. Early A20E/ST12
  use their native 121-based bank, selected G0194/G0205 frames and palettes,
  with the original padded-row shrink/flip rules. Independent original-data
  raster checks pass 120 PC and 104 cases per early native edition. A real
  recruitment/pickup/throw replay at HoC (4,15,N), tick 301, verifies PC
  graphic 323 at 16x19 and native graphic 197 at 32x48, including every
  visible opaque source pixel and original program RGB. This is original
  media/source evidence, not frame-aligned emulator or full viewport parity.
  The explicit PC inscription test also resolves selected C696 geometry
  for original map 1 text at wall (30,2): view 3 draws graphic 260 at
  (95,71), 39x13. Preserve side/depth receipts through the final readable
  text repaint; frame entry still clears both surfaces before every turn.

- 2026-10-15: F20 wall materials now use native G2002 aliases and G3019
  zones, mirroring the complete bitmap before selecting source columns.
  Remove the nonexistent F20 D2-outer fallback. C255 follows its nine-wall
  F0128 order, including D0/D3 outer panels, opaque floor and the source's
  even-parity mirrored ceiling. Both authenticated EDM/JDM owners pass all
  30,464 C255 indexed pixels against an independent source oracle. Full
  gameplay Draw at the real HoC start and one accepted step verifies D0's
  full 136 rows, exposed D2L aliases, both parities and original program RGB.
  Native JDM C007 is presented at y31, ending before C015 at y167; EDM
  retains y33. JDM viewport clicks alone translate to the internal working
  page: original boundary rows, a real C127 mirror's top-edge click and the
  debug control strip pass; native pointer/HUD coordinates stay intact.
  Other gameplay materials, inventory, native F20 throw-zone selection and
  original-emulator alignment still need separate verification.

- 2026-10-15: Early Amiga/Atari F0108 floor ornaments now use native
  M616=247, the selected graphic 558's coordinate/frame selectors and
  original padded-row blits. Expand compressed dungeon metadata in bounded
  RAM before reading ornament lists; compressed bytes previously selected
  unrelated graphics, producing the cyan/orange floor rectangle. Each
  original A20E/ST12 passes 180 independent full-raster ornament cases;
  actual recruitment/pickup/throw replays verify all 217 opaque native
  puddle pixels in the affected rectangle. Previous object/projectile,
  door/stair, owner-rebinding, Hall-walk, demo and PC wall checks pass.
  Native wall/door ornament banks and complete viewport parity remain open.

- 2026-10-15: A36 C255 now follows the original F0797 map and F0128
  wall order, including outer panels and terminal D0L/D0R, without the PC
  diagnostic walker's global bitmap dependency. Floor/ceiling are opaque;
  walls retain C10 transparency. The original-media regression compares all
  30,464 indexed pixels and the admitted native record mask 0x1eb78003.
  Archive CLI, installed-directory CLI and M12 checks complete the 64 door
  steps and fifteen original driver fades. This verifies the entrance scene;
  original-emulator frame alignment and full gameplay parity remain open.

- 2026-10-15: Early Amiga/Atari positive F0142 thrown-object aspects
  now bind to their selected owner's G0209/M612=360 material at admission,
  use G0218 set0 X visibility, and render through the shared native F0115
  object raster with Y47. Projectiles apply no floor pile shifts and publish
  neither floor/alcove receipts nor clickable floor targets. Each original
  A20E/ST12 suite now checks 900 full-raster floor/alcove/projectile cases
  (including source scaling, flip, palette changes and C10), plus same-state
  owner rebinding. Actual original-world replays recruit champion ordinal5,
  pick up waterskin Thing0x280b, and throw it into live C14 slot0 at (4,14),
  cell3, tick301. The resulting native graphic367 is 48x13 at (53,68), with
  exact source pixels and original RGB4/RGB3 row0 colours. Final bank1 is
  host compatibility transport, not an Atari hardware-bank claim. Previous
  native door/stair, real Hall-walk and PC wall checks remain green. This
  verifies positive object aspects; the separate native G0210 projectile
  family, energy-dependent scaling and original-emulator frame parity remain
  open. A separate cyan/orange lower-floor rectangle remains in the actual
  Amiga cast capture outside the verified projectile. No party/map fixtures
  or projectile-physics changes were used.

- 2026-10-15: Replace PC34 TITLE's borrowed PC98/Towns five-unit minimum
  and 70 Hz scheduler with its default IBMIO contract. ANIM assigns each
  raw EN/DL counter before decode; IBMIO subtracts three on the BIOS/PIT
  cadence (65536/1193182 seconds). The bounded rational deadline helper
  resets each frame, includes decode/presentation overrun, and uses the
  focus-paused active clock without accumulating negative counter debt.
  The authentic TITLE has all 53 raw attributes equal to one. Original
  TITLE/IBMIO CTest, zero/max-counter, IRQ-boundary, overrun, active-clock
  pause and overflow checks pass. A completed original CLI startup presents
  all 53 frames in 2890 ms, keeps the exact previous final RGB image and
  retained palette, and reaches SELECTOR/runtime. Historical initial IRQ
  phase and original CPU decode costs remain unmeasured; this is default
  driver scheduling fidelity, not frame-aligned emulator timing parity.
  Original driver -D polling behavior is not implemented by this scheduler.

- 2026-10-15: Correct PC34 TITLE's `-ah -as` lifecycle. The original
  IBMIO launch table selects a start erase and retained final palette;
  the previous terminal wipe incorrectly treated S as E. Run the source
  LFSR erase before TITLE and retain its final presentation until SELECTOR.
  The authentic TITLE/IBMIO regression checks 53 frames, exact program
  identity and both original TITLE/END flag strings. Presented CLI captures
  compare the final and retained TITLE image byte for byte. This does not
  establish PC34 callback/decode timing: the existing pacing remains a
  documented host model pending original-program calibration.

- 2026-10-15: Early Amiga/Atari F0115 floor and alcove objects now use
  their original M612=360 bank, six-byte G0209 aspects, G0218 coordinates
  and G0213/14 palette changes from the selected owner's graphic 558.
  Native F0132 uses original byte widths, centre sampling, mirrored padding,
  cell-specific pile shifts, clipping and C10 transparency. Metadata is
  invalidated on every new launch; original A20E -> S12E -> A20E starts
  reuse one state and recheck its native tables. Each retail original passes
  500 isolated full-raster object cases across five object aspects, ten
  view squares, floor/alcove cells and two pile phases. The shared G0237
  object-aspect lookup was compared with all 180 ReDMCSB source entries.
  Real 35-step walks from both original starts reach (4,15,W): the floor
  waterskin is now graphic 367 (48x13), drawn at (137,149), replacing the
  unrelated creature 505 (64x89) previously projected as a cyan rectangle.
  Original hashes and prior native door/stair, PC wall and demo controls
  remain intact. These material and actual-world checks do not establish
  full viewport parity. The positive thrown-object route was subsequently
  verified as described above; the native G0210 projectile family remains open.

- 2026-10-15: Apply native PC34 C710/C711 D2 geometry to the real
  catalogue startup route as well as direct-dungeon starts. The previous
  format guard only covered the latter; its isolated endpoint test missed
  the real catalogue route's old 75x71 crop. Original full Draw now verifies
  the exposed D2 wall strips at the real start and after accepted movement,
  through both launch routes, with native 78x74 material, y19 and VGA bank
  ownership. The existing endpoint test covers both C710/C711 parities;
  the initial D2R square is a corridor, so it is not falsely asserted as a
  wall. A20E/Atari original regressions pass. The CLI start viewport now
  matches all 30,464 RGB pixels of emulator image0004, whose pose remains
  unproven; this is diagnostic image equality, not complete runtime parity.

- 2026-10-15: Restore F0125/F0126's terminal D0L/D0R wall material
  callbacks in their source scheduler transactions. The original PC34 Hall
  start (1,3,S) and one accepted forward step (1,4,S) each draw both native
  C716/C717 rectangles, including all opaque pixels, both wall parities,
  VGA bank 16 and the current source G9010 RGB palette. Remove the unrelated
  host poison-label fallback clear that erased viewport rows
  33..43. CLI captures confirm both real poses. Original A20E/Atari 1.2
  material and interaction regressions also pass. The old emulator image0004
  has an unproven pose: diagnostic RGB overlap is now 29,805/30,464 viewport
  pixels, with the 659 differences confined to x60..77,y52..123. This is not
  a parity claim. New Towns/A36 live D0 execution evidence remains open.

- 2026-10-15: Desktop A36 readiness and preparation now require the
  authenticated VDEO.FTL driver beside the selected graphics and dungeon,
  preserving the exact loose directory or nested virtual disk. Missing or
  wrong drivers cannot borrow an original from another installation; an
  incomplete first graphics copy cannot hide a later complete copy. Original
  media tests verify scoped/unscoped inventory, exact selected-file rejection,
  duplicate-owner rescue, all three original English/French/German dungeon
  payloads in the existing DUNGEON.DAT role, and missing default files beside
  DungeonF/G.dat. The native receipt test and CLI archive, CLI directory and
  M12 startup routes pass after the final deadline fixes. Low-level media
  APIs retain their documented contracts. Native source-filename language
  switching remains open; localized filenames alone are not marked ready.

- 2026-10-15: Early Amiga/Atari production stairs, door frames and door
  panels now use MEDIA009/020 native records and original G0110..G0187
  frames, padded strides, crops and transparency. Wall sets use their
  separate 13-record wall and 18-record stair families; active map DoorSet0/1
  selects the 108-based three-record door family. Native F0111 composes
  ornaments and masks before state clipping, retains native G0196 lock
  coordinates, and consumes the two original Random(2) animation decisions.
  A20E retail and Atari ST 1.2 each pass 484 isolated full-raster original-media
  cases covering stairs, frames, all four map-owned door sets, states 0..5,
  both opening directions and both D0 axes. Original decoded pixels and
  graphics hashes remain unchanged. The shared DM1 scheduler now reads the
  raw square's facing axis instead of Door.Vertical, which controls opening
  animation. Original PC34/A20E/ST12 worlds each reproduce the mismatched
  axes behind the initial position; two real turns now invoke the expected
  F0111/frame callbacks. Separate A20E/ST12 production-world command replays
  walk 42 original squares, capture the stair view and open the actual button
  door at (1,14) by clicking from (1,15,N), changing its state from 4 to 0.
  These are targeted material and interaction checks, not complete viewport
  parity. The cyan rectangle then observed in the MEDIA009 stair view was
  subsequently identified as a floor-object bank error and corrected above.

- 2026-10-15: A36M entrance now consumes its authenticated C696 layout
  and same-owner VDEO.FTL DATA palette increments. Native 105x161 / 128x161
  doors open in 64 two-pixel steps, with two VBlanks between presentations;
  the older A20 31-step schedule is not used. C011 uses C435/C436, and the
  dedicated F0797 map uses original A36 floor, ceiling and wall pixels,
  independently of the loaded gameplay dungeon. Fifteen-step driver fades
  and exact RGB4 presentation preserve the source colours. The original
  regression verifies exposed native C255 scenery and all 65 closed/opening
  pages against an independent crop oracle. CLI archive, CLI directory and
  M12 routes pass; all twelve captured phase images agree across routes.
  The original archive SHA256 is unchanged. Frame-aligned original-emulator
  comparison, native audible output, complete runtime palette ownership and
  full dungeon viewport parity remain open.

- 2026-10-15: Early Amiga runtime presentation now uses authentic RGB4
  palettes instead of VGA fallback. One shared source table preserves CSB's
  existing values; UI bank zero remains immutable and dungeon banks 1..6
  own the six G0021 rows. The full-width copper middle strip (31..169) is
  tagged before source-frame publication; inventory/champion views use the
  UI palette. Original demo executable bytes verify every RGB8 bank entry,
  all light rows, band boundaries and inventory switching. All activated
  original-media wall/background/control/PC regressions pass. A completed
  same-pose demo capture preserves geometry while correcting 26,342 RGB
  pixels. A36 driver-band ownership, creature replacement colours and full
  palette lifecycle parity remain separate open work.

- 2026-10-15: The entrance HiDPI regression now retains drawable dimensions
  through production mouse mapping, Original 320x200 conversion, hit-testing
  and command dispatch for all five entrance actions. Existing display and
  entrance tests pass at logical 1512x982 -> drawable 3024x1964, plus separate
  X2/Y1.5 scaling. These are geometry tests, not a physical Retina capture.

- 2026-10-15: Early Amiga/Atari production wall endpoints now consume
  native MEDIA009 compounds and G0163 pixel strides, not separate PC wall
  records. F0096-derived buffers preserve shifted D3/D2 flips, D1 flips,
  D0 source swaps, C10 side transparency and opaque center walls. A bounded
  host-owned 53,872-pixel allocation admits cache capability; allocation
  failure consistently retains native walls, without claiming original
  hardware heap accounting. Shutdown and fresh launch release ownership.
  Original demo and Atari 1.2 regressions pass eleven complete wall rasters,
  both parities and both capability states, with immutable source hashes.
  Their completed dungeon captures contain real walls, background and
  controls. Native 28-pixel turn-button dead strips are also corrected;
  original center/outer-strip clicks pass on both editions. Other editions,
  native palettes and complete frame parity remain open.

- 2026-10-15: Restore early Amiga F0098 floor/ceiling records 75/76 and
  their native 224x70 / 224x29 parity regions; A36 keeps its later order.
  Restore the MEDIA009 C013 movement panel at (224,124), 96x45, for early
  Amiga and Atari instead of rejecting it against PC's 87x45 dimensions.
  The production original-data test passes both complete A20E background
  rasters, every Amiga-demo and Atari 1.2 arrow pixel, and the existing PC34
  D2/F0107 checks. No generated game raster or fixture map is used. Legacy
  wall-compound composition and native Amiga runtime palettes remain open.
  A completed original-demo capture at the same (7,1,S), tick 120 changes
  from a black page to visible background and controls (17,790 nonblack
  viewport pixels). This does not verify missing wall layers.

- 2026-10-15: `--debug-full-redraw` now performs source Draw work each host
  frame, rather than presenting a retained page. Debug telemetry separately
  counts source draws and successful presents, and compose/present timing
  includes preceding source composition. The existing original PC34 perf
  block passes: dummy SDL samples contain 275/276 real draws and equal
  presents per five-second window (54.94/55.08 draws per second), with
  source ticks near 5/s. This verifies instrumentation, not physical-display
  60 FPS, GPU utilization or full gameplay performance parity.
  A subsequent native Cocoa run on Apple M4 passes three stable 60.00
  source-draw/present FPS windows with original PC34 media, including
  301 draws and 301 presents over 5.017 s. Its actual 1920x1018 drawable
  uses density 1, so this does not verify HiDPI 2x or GPU utilization.

- 2026-10-15: Fresh accepted DM1 keyboard steps can close the source
  input wait immediately instead of waiting for its idle deadline. A
  read-only preview uses copied command-core state, preserving blocked
  steps, cooldowns, existing pending commands and held-repeat scheduling.
  The original PC34 launcher regression passes 343 checks with zero skips,
  including unchanged party/pipeline/world-tick snapshots after preview.
  Normal-loop keyboard turn-to-step presentation improved from 217 ms to
  16–20 ms on the same original map0 (1,3,S) -> (1,4,S) route. This measures
  command admission and presentation, not GPU utilization or full-render FPS.
  All 20 existing original PC34 startup/ownership cases pass; the corrected
  320x200 motion tail passes keyboard 20 ms and native-pointer 19 ms, with
  original installation hashes unchanged. Atari original startup/forward
  captures remain visible; the Amiga-demo visual limitation is open in TODO.

- 2026-10-15: Repeated loose graphics copies no longer hide a complete
  original installation behind an earlier orphan. Bounded ordinary-file
  enumeration selects a complete same-directory owner before publishing
  DM1 readiness; selected loose files remain terminal even beside canonical
  original ZIPs. Atari and Amiga retail candidates use the existing original
  dungeon catalog within that parent, with the original Amiga SWSH pairing
  (and A22G four-file tuple); demo and PC34 English retain exact dungeon
  hashes. PC34 also retains uniquely hash-identified renamed dungeons in the
  same directory, without recursive neighbor fallback. Original Amiga demo,
  Atari 1.2 English and PC34 English regressions pass CLI/M12 duplicate-owner
  and explicit-orphan cases. The PC34 case-sensitive matrix now passes
  twenty routes, including renamed-dungeon positives, duplicate renamed
  payloads, invalid native filenames and subdirectory rejection. Existing
  Amiga case/ambiguity and Atari unscoped full-startup checks still pass;
  final demo/Atari runtime probes also pass on the latest app. Original
  archive and installation hashes remain unchanged. This verifies media
  ownership and startup, not display/audio parity across platforms.

- 2026-10-15: Correct PC34 D2 side-wall material placement using authentic
  I34E C696 zones C710/C711 and ReDMCSB F0635/F0104/F0105: full 78x74
  images at (0,19)/(146,19), including 77-x horizontal mirroring. The old
  75x71/y20 Atari frame geometry remains on legacy paths. An original-data
  production-endpoint regression checks every framebuffer pixel for both
  sides and parities, including 5,523 opaque pixels and 249 C10 holes per
  image. All four cases pass. This is a specific wall-material correction,
  not a claim of complete dungeon viewport parity.

- 2026-10-15: Restore authentic PC34 TITLE/SELECTOR startup for loose
  installations whose DATA directory or program filenames use other case.
  Before the fix, a byte-identical `data` copy skipped native TITLE and then
  SELECTOR while still reaching runtime; the canonical DATA baseline played
  53 TITLE frames and 32 SELECTOR frames. One selected-graphics companion
  resolver now admits unique actual-case names in that directory or its
  DOS DATA parent. Invalid or ambiguous local programs never fall through to
  another directory, and arbitrary graphics folders cannot borrow a parent's
  SELECTOR. Ten original-media HFSX cases pass canonical/lowercase and direct
  selected-file CLI/M12 routes plus wrong-program, neighbor and ambiguity
  rejection. The original installation's SHA-256 manifest is unchanged.
  The existing uppercase/wrapped archive regression also passes all four
  CLI/M12 routes after the loose-source change.
  These are functional source-startup checks with SDL dummy drivers, not
  native display/audio or timing-parity evidence.

- 2026-10-15: Preserve the unscoped Atari ST 1.2 start-menu route as an
  original-media regression. With no `--game` or `--platform`, isolated
  configuration and unchanged lowercase loose graphics/dungeon files, the
  normal title and entrance finish before active runtime: the source handoff,
  full graphics and first Hall receipts are consumed at map 0 (1,3), with
  positive gameplay ticks and drained scripted input. The complete existing
  case-sensitive HFSX regression passes uppercase/lowercase CLI admission,
  lowercase M12 handoff, denied incidental DM2 inventory, unscoped continued
  runtime and ambiguous-dungeon rejection. SDL dummy drivers establish
  functional startup only. The temporary image was detached and removed;
  the earlier two-second launch failure has no proven cause.

- 2026-10-15: Admit renamed loose Amiga graphics by their recorded original
  identity, rechecking the exact selected file before same-parent companion
  resolution. Archive member naming policy remains unchanged. The authentic
  demo named Maze-art.dat failed M12 before the fix; its new original-media
  matrix now passes directory/file selection through CLI runtime and M12
  SWSH/title/entrance, retaining exact alias ownership and unchanged original
  ZIP/staged bytes. Original A22G renamed German-art.dat also passes four-file
  identity and selected-file M12 into loaded runtime. The A22G archive CLI/menu
  regression passes in 7.10 seconds. Locale catalogs are current. These are
  functional checks with SDL dummy drivers on one Mac, not native platform
  or visual/audio parity proof.

- 2026-10-15: Reuse one private same-directory case resolver for Amiga
  startup companions and Atari/Amiga loose dungeons. Before the fix, unchanged
  original Atari 1.2 DUNGEON.DAT booted but dungeon.dat failed on case-sensitive
  HFSX. The authentic regression now passes both CLI spellings, lowercase M12
  handoff, ambiguous-filename rejection and unchanged input SHA-256s. It also
  verifies that a denied incidental DM2 directory does not hide DM1 in the
  production scan. Original A22G files with GRAPHICS.DAT/Dungeon.dat/DM/Swoosh
  pass four-file identity, source title/entrance and loaded runtime; original
  demo mixed/ambiguous Swoosh regression and A22G archive CLI/menu regression
  pass after the shared refactor (archive CTest: 7.12 seconds). The temporary
  HFSX volume was removed. Other original editions and native Windows/Linux
  runtime, physical input and display/audio parity remain unverified.

- 2026-10-15: Resolve loose Amiga startup companions by their actual
  filename case within the admitted graphics parent. The authenticated demo
  with Swoosh failed to launch on a case-sensitive HFSX volume before the fix;
  it now completes source SWSH/title/entrance through M12. Adding the identical
  original as both Swoosh and swoosh rejects the ambiguous owner and --debug
  reports wanted/parent/reason=ambiguous. The two-case original-media regression
  passes. Archive paths retain their existing readers; other retail loose-file
  tuples and native Linux/Windows runtime remain unverified. The temporary
  test volume was detached and removed after retaining diagnostic logs.

- 2026-10-15: Shared explicit-file scanner regression: unscoped M12 with
  the original nested Amiga 2.0 ZIP keeps its selected outer archive even
  beside other DM1 editions. The source SWSH, all 18 F0437 title frames and
  31-step F0441 entrance complete before the Amiga runtime handoff. The
  ownership filter retains all matching editions from that ZIP and discards
  sibling-package rows. This SDL-dummy check does not establish native
  presentation/input or visual parity.

- 2026-10-15: Fixed loose original Amiga startup: scanning admitted the demo
  graphics/dungeon, but M11 bypassed compressed Motorola dungeon intake and
  required virtual paths for SWSH/title/entrance. Loose admitted media now
  uses the existing bounded memory loader, and runtime preserves the exact
  hash-verified graphics filename. The original demo passes CLI and M12 from
  both ZIP and loose files; M12 requires authenticated SWSH, F0437, F0441 and
  runtime handoff. The regression compares every staged original file against
  its archive after launch. SDL dummy drivers on one Mac do not establish
  native display, audio or cross-platform filename behavior. Existing A22G,
  A36 and PC34 selector original-media regressions passed 3/3 (48.93 seconds).

- 2026-10-15: Admitted the original A22G startup through an explicit four-file
  identity: graphics, dungeon, dm and swoosh from the selected volume. The
  legacy pair gate remains strict. Same-container sibling lookup loads the
  additional files only for the explicit path; debug records A22G tuple
  admission. Original UAE-1ADF tests validate title/entrance and rejection of
  changed dm, missing dungeon and insufficient pair provenance. New direct
  CLI and M12 tests preserve the complete original disk in ZIP transport,
  run F0437/F0441 and reach runtime. Existing original Amiga title/entrance
  checks also pass (four tests, 7.83 seconds total on the Mac host with SDL
  dummy drivers). No game files are replaced or tracked; visual/audio timing
  and original executable state comparisons remain open.

- 2026-10-15: Fixed I34E selector lookup using a case-sensitive .zip search
  and discarding the authenticated member's wrapper directory. An unchanged
  original archive named DM1.ZIP reproduced a selector-skip receipt before the
  fix despite reaching runtime. Lookup now retains the exact graphics locator
  and its final container/member directory. The new real-media regression
  passes uppercase flat ZIP direct/menu and wrapped-folder ZIP direct/menu,
  requiring the 32-frame selector Enter completion and loaded runtime. Original
  member payloads are unchanged; wrappers stay untracked. This is startup
  routing verification on SDL dummy video/audio, not visual/audio parity.

- 2026-10-15: Reverified the original A22G UAE-1ADF file reader. It visits
  12 OFS files and authenticates the same-volume graphics, dungeon, dm and
  swoosh identities. Updated the stale reader-blocked TODO: title/entrance
  admission still needs an edition-bound complete startup tuple. No A22G
  support is claimed merely from successful file extraction.

- 2026-10-15: Fixed I34E title lookup in the authentic nested DM1 DOS ZIP.

- 2026-10-15: Removed duplicate FM Towns entrance wall-source and zone
  tables. The C255 entrance now uses the same source/zone lookup as the
  dungeon host path, preserving its existing floor/ceiling and crop handling
  while removing 34 net source lines. Both entrance-viewport and layout-crop
  tests pass; a rebuilt binary reaches authenticated EDM runtime using the
  original FM Towns archive. No visual parity claim is implied.

- 2026-10-15: Reverified direct `--game` exit on source `8939e58fe` with
  authentic FM Towns media and an isolated configuration. DM1, CSB and DM2
  each reached runtime and exited after Return to Menu without reopening
  the launcher. The shared-library M12 session also launched DM1, rescanned,
  launched CSB, returned and rescanned again; both scans rediscovered DM1,
  CSB and DM2. These SDL dummy-driver checks verify launch/exit/rescan
  behavior on the Mac host, not native display, audio or visual parity.

- 2026-10-15: Restored F20 entrance-door waits to one 60 Hz VBlank per
  step, matching ReDMCSB ENTRANCE.C F0438:230-240. The 31-step unit
  contract is 517 ms. Both English and Japanese original-media startup
  timing probes pass; the complete CLI/menu, EDM/JDM input matrices and
  Hall-of-Champions regression also pass. Scheduler tolerance is distinct
  from source timing.
  Front and side wall host handoffs now use the native F20 layout-696
  route/crop instead of PC34 rescaling. Route/crop tests pass, the app
  builds, and an authentic 720-frame boot reaches a loaded runtime and
  a nonblank presented frame. Remaining wall routes and visual parity
  are tracked in TODO-dm1.md.
  Firestaff now derives the sibling `dungeon-master/dmaster/TITLE` archive
  member from the authenticated `GRAPHICS.DAT` path instead of checking only
  the ZIP root. The original 12,002-byte title played all 53 frames and 265
  source VBlanks in 3,786 ms; the nested-ZIP regression passed. This verifies
  this archive layout's title handoff, not full platform intro or viewport
  parity. See `TODO-dm1.md`.

- 2026-10-15: Fixed PC entrance-door source sampling. ReDMCSB prepares shifted
  C002 left-door frames but cancels the C003 right-door source offset;
  Firestaff samples the raw source images. The raw-frame mapping now uses
  `4 * animationStep` for C002 and zero for C003. The focused composite
  regression passed, including the step-5 source offsets. This closes the
  identified frame-strip coordinate mismatch, not native presentation cadence
  or full title/entrance visual parity; see `TODO-dm1.md`.

- 2026-10-15: Corrected the authentic mixed-library platform test contract for
  PC 3.4. Its I34E DOS route uses SWOOSH/TITLE/SELECTOR and reaches FIRES; it
  does not emit the shared F0437/F0441 Hall-of-Champions receipt. The boot
  probe intentionally skips I34E's visible startup chain, so this platform
  matrix now checks the selected PC34 source identity and loaded runtime while
  retaining the Hall receipt checks for Atari ST and Amiga. The full I34E
  title/selector path remains independently covered by
  `dm1_v1_pc34_native_cli_boot`. The mixed AUTO/CLI/menu matrix passed with
  authentic FM Towns, PC34, Atari ST, and Amiga media (93.61 s). This fixes a
  false test failure. The remaining I34E items are legacy selector interaction
  and first-runtime visual comparison, as tracked in `TODO-dm1.md`.

- 2026-10-14: Restored the I34E PC 3.4 two-bank VGA viewport presentation.
  ReDMCSB `DRAWVIEW.C:F0097` selects the active dungeon palette for VGA
  entries 16–31, and `VIDEODRV.C:F8161` ORs `0x10` into each 4-bit C007 pixel
  while leaving the surrounding screen on entries 0–15. Firestaff had copied
  host brightness bits as if they were VGA color indices and resolved the
  viewport and HUD through one 16-color bank. The presenter now writes the
  source color nibble into bank 16–31, and a tested palette builder maps that
  bank to the selected `G8151`–`G8156` row while preserving the screen bank.
  The F0097 regression, authentic `dm1_v1_pc34_native_cli_boot` (365.44 s),
  `dm1_macos_real_data_boot`, and PO catalog validation pass. These checks
  establish the code path and original-media boot, not a native Retina color
  capture or geometric viewport parity; those remain open in `TODO-dm1.md`.

- 2026-10-13: Closed a PC 3.4 startup-media mismatch in the M12 catalogue.
  The launcher previously admitted original GRAPHICS.DAT and DUNGEON.DAT as
  a playable PC release even when its required SWSH intro file was absent;
  M11 then rejected the launch later. ReDMCSB `APPA.C:51-68` loads SWOOSH
  before TITLE. The scanner now exposes PC 3.4 English and Multilanguage only
  when the authentic SWOOSH hash is found in the same media tree. A negative
  case derived from the retail ZIP removes only SWOOSH and confirms that PC
  3.4 is not matched and direct launch is refused before runtime. The complete
  original-media `dm1_v1_pc34_native_cli_boot` regression passes, including
  loose/default-root startup, M12 launch, all 23 C001 title steps, Entrance,
  Hall recruitment and the native input matrix. No altered or synthetic media
  was used as positive startup evidence.

- 2026-10-13: Re-ran the authentic French Atari ST 1.3
  `dm1_v1_atari_st_fr_archive_cli_boot` CTest four times (65.26, 65.23,
  65.18 and 65.19 seconds). All four passed through direct CLI boot, explicit
  M12 selection, C001 quit, Hall recruitment and first gameplay movement.
  Current source initializes `menuRequested` to zero and documents the
  fallback caused by an uninitialized value, a plausible explanation for an
  earlier no-output incident. The first repository commit is an imported
  source snapshot, so the historical corrective change cannot be verified;
  the incident remains open in `TODO-dm1.md`. SDL dummy drivers do not verify
  physical Atari input or pixel parity. The separate French Atari SND1
  source-index-1 audio rejection also remains open there.

- 2026-10-13: After the shared M11 frame-pacing change, the authentic FM Towns
  test `dm1_v1_fmtowns_archive_cli_boot` passed on the Mac mini M4 in 240.77
  seconds. It exercises original-media CLI startup, title and entrance flow,
  menu selection, and
  movement assertions; this headless CTest result does not verify physical
  display output.

- 2026-10-11: Made the issue #13 mixed-edition case unconditional in the
  authentic PC 3.4 CTest path when the Atari ST v1.2 archive is staged. The
  existing STX reader exports the original Atari `DUNGEON.DAT` for the
  regression, verifies its known hash (`050fb2cfded1b502ec2c53956b94c5bd`),
  and places it before the matching PC dungeon while the PC graphics are at
  the mixed root. The full `test_dm1_v1_pc34_native_cli_boot.sh` passed with
  original PC34 and Atari media, including this selection check and the CLI,
  start-menu, title, entrance, Hall and input routes.

- 2026-10-11: The published v3.0.376 Linux x86_64 AppImage passed direct
  `--game dm1 --platform pc` and M12 New Game against the authentic PC 3.4 EN
  ZIP in a Linux/amd64 userspace under QEMU on an ARM64 Linux VM. Both routes
  loaded the original `GRAPHICS.DAT`/`DUNGEON.DAT` pair and reached runtime; the
  M12 receipt confirms `levelLoaded=1`, `dm1StartupHandoffExecuted=1`, and
  `dm1StartupHoCFirstFrameReady=1`. The v3.0.376 tag predates the later mixed-
  edition fix, so this run does not verify the issue #13 fix. It does not
  establish native x86_64 hardware or physical mouse behavior.

- 2026-10-11: Rebuilt the current macOS source and passed the full
  `test_dm1_v1_pc34_native_cli_boot.sh` regression against the authentic DOS
  3.4 archive. It covered installed loose files, missing-SWSH rejection, bare
  CLI AUTO selection, M12 launch, all 23 C001 title steps, distinct C001 zoom
  frames, C004 Entrance opening, Hall input/C127, C040 and C007 presentation,
  1920x1080 rendering, and the native input matrix. The physical-card route
  reached `DM1 READY`. SDL dummy input verifies the scripted event path, not
  physical mouse behavior or Linux x86_64 issue #13.

- 2026-10-11: Fixed the mixed-installation path behind issue #13. M12 could
  select PC 3.4 English `GRAPHICS.DAT` while M11 independently chose an Atari
  ST `DUNGEON.DAT` found earlier in the same root. M11 now restricts dungeon
  resolution to the PC 3.4 EN hash for that verified graphics edition and
  binds the verified graphics path even when the matching pair is in separate
  directories. The regression uses authentic PC34 and Atari files, removes
  the nested PC34 graphics copy, and confirms both selected paths and a loaded
  runtime. The full `test_dm1_v1_pc34_native_cli_boot.sh` suite passes.

# Firestaff DONE — DM1

- 2026-10-18: Refreshed the POT/PO source references after earlier startup
  edits so `po/update.sh --check` and the required localization CI job pass.
  The 21 changed catalogs retain identical message IDs and translations; only
  source line references moved.

- 2026-10-18: M12 Quick Resume now recognizes ReDMCSB's Amiga automatic
  backup when the selected `DMGAME*.DAT` member is absent. The M11 and M12
  paths share a `::`-aware sibling resolver; M12 authenticates the backup with
  the same complete F0435 header/body/tail receipt and only tries it after the
  primary cannot be read. A real Amiga v2.0 save disk test hides the primary
  by changing its directory-entry name in an in-memory-derived ADF copy, then
  verifies that the M12 Continue row keeps the missing-DAT locator for the
  existing M11 loader. A separate original-media M11 test loads the unchanged
  authentic BAK and reports backup use. The test removes its temporary ADF.
  `m12_quick_resume_gate` passes with original media. This proves the menu
  admission and loader fallback boundary; it does not expand coverage to other
  Amiga save formats or Atari/PC multilingual backup variants.

- 2026-10-13: Corrected the English/Japanese FM Towns title zoom palette from
  ReDMCSB `TITLE.C:362-367`: the original installs both C13_DUNGEON and
  C14_MASTER before drawing any zoom frame. Firestaff had left color index 15
  at C12's white value during zoom; the source-combined zoom/master palette
  now makes it red from the first zoom frame. The authenticated English and
  Japanese FM Towns startup/palette tests and the title-frame selection test
  pass with original media. A native Cocoa capture on the Mac mini M4 froze
  original-media zoom frame 10/20 after its debug receipt; the corrected red
  title details are visible. The connected display reports 1920x1080, so this
  does not verify Retina/HiDPI output. See
  `parity-evidence/dm1_fmtowns_title_zoom_m4_20261013.md` and its capture.

- 2026-10-13: On a Mac mini M4, a native Cocoa run of the current main build
  with bare `--game dm1 --debug` selected the hash-matched English FM Towns
  `GRAPHICS.DAT` by default. The trace presented all 20 original title frames,
  held the final title for 1,200 ms, and completed the title phase in 1,616 ms.
  After a fresh Return input, all 31 entrance-door frames were presented at
  16–18 ms intervals and startup reached `dm1-runtime`. This verifies the
  title and door pacing change in `907363f93` on M4 and the default FM Towns
  CLI route. The trace records palette stages but does not prove the displayed
  RGB colors or physical HiDPI behavior.

- 2026-10-12: Rebuilt current `main` and passed
  `dm1_v1_pc34_native_cli_boot` in 252.18 seconds with original PC 3.4 English
  and Atari ST 1.2 data. Coverage includes the mixed-root wrong-edition
  dungeon case, CLI and M12 startup, title/entrance/Hall flow, input, and
  1920x1080 presentation. Fix `1cf2b7565` is included in v3.0.377. This local
  macOS SDL-dummy run does not establish behavior on the reporter's Linux host
  or physical input/display parity.

- 2026-10-12: Extended the authentic mixed-media M12 platform regression to
  start with AUTO and select PC 3.4 using keyboard navigation without a
  `--platform` override. The test confirms the PC34 graphics identity and
  reaches the source-owned first runtime frame. The full authentic mixed-root
  matrix passes with FM Towns, PC 3.4, Atari ST 1.2 and Amiga 2.0 archives.
  Re-ran the issue #13 PC 3.4 regression on the current main binary; loose-file,
  archive, CLI, M12 and native-input startup checks all pass. These are local
  SDL-dummy startup checks, not native M5 Retina or physical-input validation.

- 2026-10-11: Added authentic DM1 Amiga v2.0 German startup support. The
  A20G SWSH hash uses the independently verified 5088-byte HUNK_DATA layout;
  the original German GRAPHICS.DAT/SWSH pair now passes the F0437 title and
  F0441 entrance receipts. The source route recognizes the German A20 edition
  alongside English/French. The real-media regression streams the original
  German ADF from the supplied 7z, verifies GRAPHICS.DAT, SWSH and DUNGEON.DAT
  identities, and reaches runtime through direct CLI and the M12 start menu.
  `dm1_v1_amiga20_german_archive_cli_boot` passes. This verifies startup
  acceptance and source-owned choreography; it does not establish visual
  parity or native-display/input behavior.

- 2026-10-11: Re-ran `test_dm1_v1_amiga_v20_archive_cli_boot.sh` against the
  authentic English A20 game and save archives using both the local v3.0.375
  build and packaged v3.0.376 app. Both runs passed the complete CLI, M12 New
  Game, M12 Quick Resume, and movement sequence. Direct and menu resume restore
  the original F0435 state at map 0, party `(4,15)`, direction 2, four
  champions, tick 292. The earlier local failure was not reproduced. Headless
  runtime evidence does not verify native M5 display/input or visual parity.

- 2026-10-10: Added authentic DM1 Amiga 2.0 French launch support. M12 now
  admits the original A20F dungeon checksum, and the runtime preserves the
  complete FTL-decoded map body before adding its parser checksum. The French
  SWSH, F0437 title and F0441 entrance assets are paired by their original
  hashes. Real-media checks prove the French dungeon initializes a playable
  world, crossed/modified media are rejected, and direct CLI plus M12 New Game
  reach the first runtime frame. The English A20 route and Atari ST v1.2 full
  M12/input matrix also pass after the size fix. This is startup/functionality
  evidence; physical HiDPI presentation and pixel parity remain unverified.

- 2026-10-10: The authentic return-to-menu regression now runs normal game
  returns separately from live media mutations. DM1 PC and FM Towns both
  passed their return scans alongside the CSB and DM2 routes; the mutation
  suite passed removal and addition of authentic CSB while DM1 was running.
  Test scratch now remains in the external build directory instead of the
  user's game-data parent.

- 2026-10-10: `dm1_v1_dos_fr_zip_cli_boot` and
  `dm1_v1_dos_en_archive_cli_boot` both passed against their installed
  authentic DOS archives. These regressions verify CLI and start-menu launch
  paths; they do not claim cross-desktop rendering parity.

- 2026-10-08: Rebuilt the local launcher binary, then
  `dm1_v1_amiga_v20_archive_cli_boot` passed in 50.49 seconds against the
  authentic Amiga v2.0 ZIP -> ZIP -> ADF archive. It verified direct CLI,
  M12 New Game, authenticated SWSH/title/F0441 entrance, native save resume,
  and movement. An initial run against a stale local binary lacked the current
  entrance receipt; the rebuilt-binary run passed.

- 2026-10-08: With the current launcher freshly linked,
  `dm1_v1_pc34_native_cli_boot` passed in 248.73 seconds against the authentic
  PC 3.4 ZIP. It covered the real title sequence, M12 AUTO menu discovery, the
  first runtime frame, and rejection of a private archive copy with its
  required SWSH prelude removed. This is headless startup evidence; it does not
  establish physical M5 rendering or visual parity.

- 2026-10-08: The authentic Atari ST 1.1 `.7z` startup test passed in 63.42
  seconds. It verified direct CLI media selection, M12 handoff, the first
  runtime state and the C127 Champion Hall route using the original archive.

- 2026-10-07: All 14 installed authentic DM1 CLI-start CTests passed in the
  multi-edition startup matrix, including DOS English/French, Atari ST
  English 1.0a/1.0b/1.1/1.2, German 1.2, French 1.3, Amiga HD/v2.0 and
  FM Towns. Each available route passed its registered startup/menu assertions;
  this does not establish physical M5 rendering or visual parity.

- 2026-10-07: Extended the authentic return-to-menu rescan regression with
  DM1 FM Towns. The M12 route reaches the first original HoC runtime frame,
  returns to the launcher, and confirms that installed DM1, CSB, and DM2 media
  are rediscovered. The combined DM1/CSB/DM2 CTest passes against original data.

- 2026-10-07: Corrected the M12 no-data regression fixture to use the English
  PC 3.4 identity, whose required startup pair matches the files the fixture
  provides. Its authentic CSB Atari companion test now verifies native bundled
  7z discovery instead of expecting an external-tool prompt. Both focused M12
  CTests pass, including the authentic CSB preservation archive.

- 2026-10-07: Added an authentic multi-platform M12 AUTO regression with the
  PC 3.4 and FM Towns archives together in one installed data root. The test
  confirms that both editions are discovered, AUTO chooses the documented FM
  Towns default, EDM.EXP and its source hash are selected, and the first
  runtime frame starts at the authentic initial pose. The focused CTest passes
  against the supplied original archives; this verifies menu routing, not
  physical-display parity.

- 2026-10-07: Ran the full authentic English Atari ST v1.2 CLI/M12 startup
  and input matrix against the installed
  `Dungeon-Master_Atari-ST_EN_Version-12.zip`. It contains STX directly, so
  its route is ZIP→STX; the historical CTest name incorrectly called it
  nested. Both direct CLI startup and the M12 path reach the real Hall,
  confirm C127 ordinal 14, and accept the
  native input matrix without external archive tools. The CTest case and script
  now identify it as an Atari ST preservation archive rather than a nested ZIP.

- 2026-10-07: M12 Atari ST discovery now continues through all candidate
  preservation archives after admitting an edition. A persisted root that
  contains both the nested v1.1 archive and the authentic v1.2 ZIP-to-STX
  archive now exposes and launches both; direct v1.2 archive admission and
  the persisted-root M12-to-M11 handoff pass against the original media.

- 2026-10-08: Restored the isolated DM1 Amiga v2.0 ZIP→ZIP→ADF New Game route.
  The selected `swoosh` Hunk executable is admitted against four exact A20
  hashes; its source-owned four-plane logo, 27 palette events, and 9,078-byte
  PCM sample are read from the selected ADF in memory. A direct `--debug`
  M12 launch records the A20E profile, all 10 SWSH frames and 30 source
  VBlanks, the selected ADF path, all 23 C001 title steps, and the complete
  DM1 startup-phase receipt. The isolated authentic-media script passes the
  M12 no-save first-Hall handoff, Quick Resume and movement checks. This
  corrects the earlier failure report: it predated the native SWSH route and
  is no longer current. SDL dummy-driver evidence verifies startup state, not
  physical M5 rendering or visual parity.

- 2026-10-06: Fixed DM1 Amiga ADF admission by keeping the Amiga graphics
  decoder's big-endian legacy-layout flag separate from the little-endian F0434
  `DUNGEON.DAT` fields and checksum. The installed `[HD]` image uses the
  direct IMG2 runtime route. The Amiga HD, DOS English, Atari ST v1.2, and FM
  Towns JA/EN original-media checks listed at the time remain separate
  evidence; SDL dummy-driver evidence does not establish physical M5 rendering
  or visual parity.

- 2026-10-06 (corrected 2026-10-14): The earlier rule that blocked PC 3.4
  English when `SWOOSH` was missing was incorrect. ReDMCSB `APPA.C:51-68`
  ignores the `FTL_SWSH` load result and continues to `FTL_ANIM`; Firestaff now
  follows that behavior, logs the skipped optional prelude under `--debug`,
  and loads the original graphics/dungeon pair. The authentic startup
  regression now covers this case. The separate French multilingual EUDATA
  row still requires its English startup-media companion.

- 2026-10-06: Re-ran the authenticated FM Towns English/Japanese startup and
  launcher matrix against the local bilingual ZIP. Direct launch, default
  `--game dm1` platform selection, version selection, normal M12 title/Entrance
  handoff, first runtime frame and initial party are verified. A natural
  original-media `--debug` run now logs all 20 FM Towns title frames, the 21
  source VBlanks and total elapsed time (about 480 ms on this local host).
  A second natural launch against the original PC34 DOS archive logs all 17
  SWSH palette frames, 30 source VBlanks and its elapsed time (about 3.6 s).
  These SDL dummy video/audio checks do not verify physical Mac M5 HiDPI
  output, window/compositor timing or visual parity.

- 2026-10-05: Corrected the FM Towns text-rasteriser evidence against the
  executable's SYM1 names and opcodes: `TEXT_SIZE` is the measurement routine,
  `TEXT_PIC` at `0x29344` owns the raw font pointer, and the `CHAR_*` fields had
  been mislabeled in the prior report. The standalone text-geometry helpers
  now exclude the final horizontal/vertical spacing pixel, matching the
  source metric pitches; overflow returns zero. This is a source-bound helper
  correction and does not by itself claim a new menu-rendering or visual-parity
  result.

- 2026-10-04: M10 F0207 now emits a source-positioned attack sound request
  after a committed melee or projectile attack, including melee misses.
  This retains the event's map/coordinates at dispatch instead of looking
  up a possibly moved C04 group after the tick. F20 M11 folds the request
  into F0065's existing per-sample PCM queue and applies F0064's distance
  volume. English/Japanese original media checks PCM for a real C04 type
  and square using constructed F0064 emission receipts; a live F0207 attack
  through the full original-dungeon tick remains unverified. The generic
  F20 movement cue no longer bypasses source-issued sound requests.

- 2026-10-04: FM Towns F20 M10 sound emissions now use the authenticated
  source coordinates and DATA.C loud/soft distances. SOUND.C F0064/F0065's
  integer volume steps and loudest request per native sample index are
  applied at each tick flush. Original English/Japanese media passes the
  local, distant, cross-map and duplicate-sample regressions. Physical M5
  output and non-emission sound callers remain to be checked.

- 2026-10-04: M10 gameplay tick sound requests now use retained FM Towns F20
  PCM instead of PC SND3 when the authenticated FM Towns runtime is active.
  An original-media test passes for English and Japanese F20 with an
  EMIT_SOUND_REQUEST through M11 and no loaded SND3 bank. It verifies the
  source PCM handoff, not distance arbitration or audible M5 output.

- 2026-10-03: Bare `--game dm1` with a persisted collection root now scans
  its DM1 leaf directly while retaining the root for the game menu. The
  original-media scan selects the authenticated FM Towns edition by default.
  This check covers selection and startup scanning, not physical audio or
  dungeon presentation.

- 2026-10-03: DM1 Atari ST sound events now use authenticated GRAPHICS.DAT
  retained after startup. ReDMCSB SOUND.C F0060 consumes resident graphics;
  reopening nested ZIP/STX media on every effect diverged from that route.
  Original English 1.2, German 1.2 and French 1.3 media passed the SND1
  source-byte and SDL dummy-queue checks. The live scroll event still selects
  its source sound when the archive path is blank after startup. A subsequent
  original-media check in all three editions measures the SDL queue directly
  before and after an in-game food swallow and requires one queued effect.
  This does not verify audible M5 playback, overlapping-event arbitration or PSG
  waveform parity.

- 2026-10-03: The original-media FM Towns CLI regression now also launches
  bare `--game dm1` with no platform override. The published macOS arm64
  v3.0.355 binary selected the authenticated EDM program and reached the
  first runnable Hall frame; the complete English/Japanese ZIP startup script
  passed. This does not prove physical M5 HiDPI or audible playback.

- 2026-10-02: Restored the F0345 FOOD/WATER inventory page after releasing
  Eye with an empty or ordinary action hand. PANEL.C F0353 calls F0347 for
  that selection; the native held-scroll path had cleared the page and left
  1,523 C101 pixels changed after release. An authentic PC 3.4 Hall test now
  captures the panel before, during and after Eye, checks C023 source pixels
  and M653 text ink, and requires exact panel restoration. The original-media
  test and 140 champion-panel assertions pass locally.

- 2026-10-02: The original PC 3.4 entrance observer now verifies a fresh
  C407 click, the initial door image and all 31 distinct opening steps,
  the Hall handoff to map 0 (1,3) facing south, and its first nonblank
  presented frame. The real-media test passes with SDL dummy video, both
  with and without an audio device. Native Mac M5 input and HiDPI output
  remain unverified.

- 2026-10-02: Preserved each decoded PC 3.4 GRAPHICS.DAT SND3 effect when an
  optional sound pack is empty or replaces only selected events. An incomplete
  original bank no longer loses valid samples during pack discovery. A
  real-media DM1 regression loads the retail SND3 bank, simulates one missing
  event, applies an empty pack and a single source-derived WAV, and confirms
  every unaffected original buffer remains bound. Shared SDL audio lifecycle,
  DM1 object-name audio, and CSB source-audio tests also pass locally.

- 2026-10-02: Re-read the authenticated start square in all six Atari ST
  editions in Motorola source order. Every map 0 (1,3) square has an inactive
  teleporter followed by the same two item-27 party-possession sensors; an
  empty fresh party triggers none. This corrects a prior C04 claim in TODO
  without changing runtime behavior.

- 2026-10-02: Restored the authentic PC 3.4 D0C floor-item route. ReDMCSB
  DUNVIEW.C F0127/F0115 uses C2500 cells 0/1 for objects on the party square;
  the materialization gate had required cell 2 and withheld the rendered
  C080 pickup target. The original-media HoC regression now reaches map 0
  `(4,15)` from the archive bootstrap, clicks the rendered WATER `0x280b`,
  transfers it to backpack slot 1, clicks the exposed scroll 0, and reads
  its source text 33 while holding Eye. The ordinary source mouse route is
  used for both pickups, with no save or pose override.

- 2026-10-02: Added an authentic PC 3.4 CLI mouse-movement assertion. A click
  in ReDMCSB COMMAND.C's C070 forward-arrow box at source point `(275,135)`
  advances the retail ZIP's fresh party from map 0 `(1,3)`, facing 2, to
  `(1,4)`, facing 2. The original-media run uses a native 320x200 window so
  the scripted click follows the production pointer hit route. The same
  original-media test now replays the Hall path with 28 movement-arrow clicks,
  opens C127 ordinal 5 by clicking its portrait, and resurrects that champion
  through C040. It verifies map 0 `(14,3)`, facing 0, one champion, and a
  closed candidate panel without keyboard input, a save, or a pose override.

- 2026-10-01: Extended the authentic PC 3.4 HoC source-placement regression
  through a live production-input route. Starting from the archive bootstrap,
  it replays keypad movement, clicks C127 ordinal 5, confirms the candidate
  through C040, and walks to map 0 `(4,15)`. It verifies the source pile's
  closed scroll 0 -> text 33, picks up the pile's top WATER (`0x280b`) through
  its rendered C080 mouse target, opens C007 and places WATER in backpack slot 1.
  The test then picks up scroll 0 through C080, holds Eye with a separate
  production press,
  confirms the source panel decoder returns the same text as scroll 0/text 33,
  and releases Eye to verify panel cleanup while retaining the scroll. The
  test passes against the original PC 3.4 ZIP without a save or pose override.
  This proves runtime selection and decoding of source text 33; an eye-held
  presented-frame capture and authentic DOS pixel parity remain open.

- 2026-10-01: Strengthened the authentic PC 3.4 normal M12-to-M11 startup
  regression with the retained source-owned handoff receipt. The runtime probe
  now reports whether SWSH, C001 TITLE, ENTRANCE, and the complete graphics
  sequence were consumed; both the public `--game dm1` CLI route and the
  normal M12 menu route require all four plus the first HoC runtime frame.
  The opt-in startup capture also stores the actual post-present C001 first,
  mid-zoom and full-zoom frames, closed C004 Entrance and first door-opening
  frame from original media. Checks require visible non-flat frames and frame
  changes, without pixel-parity claims. This does not verify Mac M5 HiDPI
  presentation.

- 2026-10-01: Extended the authentic FM Towns M12 test to use its Version tile
  to select Japanese data without `--dm1-fmtowns-ja`. The runtime probe now
  reports the bound GRAPHICS.DAT and source-owned `JDM.EXP` hashes; the real
  ZIP test asserts both and the first live dungeon frame. The complete
  `dm1_v1_fmtowns_archive_cli_boot` CTest row passed with separate expected
  Japanese graphics and executable hashes. This proves the tested menu route,
  not Japanese visual, sound or broader gameplay parity.

- 2026-10-01: Added an autotest-only host-quit injection after the first
  rendered Atari ST C001 title frame and exercised it with the authenticated
  French v1.3 archive through the normal M12 launcher. The check requires the
  injected quit receipt, a clean process exit, and no launch-failure message;
  the same full original-media test then verifies ordinary M12 startup,
  C127 recruitment and live movement. The complete CTest row passed in 65.57
  seconds. This covers the Atari close-event path, not PC/F20 event timing or
  native HiDPI behavior.

- 2026-10-01: Re-ran the production CLI boot probe against the authenticated
  PC 3.4 archive on the macOS host. The source title completed all 23 steps,
  loaded the dungeon, and published `phase=dm1-runtime` after 120 runtime
  ticks. The same probe reached runtime from authentic Atari ST 1.2, Amiga
  2.0 and FM Towns Japanese/English archives. FM Towns selected its source
  TMENU `EDM.EXP` program and published the CDDA track-5 receipt. These are
  direct CLI boot checks; they do not verify physical-device sound or visual
  parity on MacBook hardware.

- 2026-09-29: Corrected the live PC/F20 M11 title selection to use the
  ReDMCSB `TITLE.C` F0437 `GRAPHICS.DAT` C001 sequence even when the separate
  canonical loose `TITLE` animation is installed. The authentic PC3.4 normal
  launcher regression now asserts that C001 was selected and all 23 source
  steps completed before the runtime handoff.

- 2026-09-29: PC/F20 startup now marks the title handoff complete only after
  all 23 C001 source steps (or all 53 TITLE.DAT frames plus the final guard)
  finish presenting. Decode, presentation and event-pump interruptions no
  longer count as a completed intro or allow the Entrance handoff. The
  post-launch contract regression confirms that partial title playback closes
  its receipt and stops before Entrance; authentic-media startup coverage is
  still needed to prove the full sequence on each PC/F20 host.

- 2026-09-29: PC34 DM1 Credits now waits for input without inheriting
  the ENTRANCE.C 1800-tick timeout, matching SELECTOR.C:1002-1004. Other
  entrance media keep their existing timed wait. Authentic runtime coverage
  holds Credits for over 37 seconds before sending Return, then checks the
  same score owner and a prompt return to the entrance. The long scenario
  and both normal/no-device selector scenarios pass through CTest.

- 2026-09-29: Restored PC34 selector-owned SONG playback after 60 VGA
  retraces, with bounded refill, source-requested 11126 Hz and the authentic
  sequence-index-1 loop. Credits preserves the stream; exits stop it.
  Fixed a nullable Credits result write and a total-timeout/per-tick mixup
  that blocked input and refill for 36 seconds. Authentic selector tests
  pass Credits/Quit, Enter, Resume and early Quit with and without a device.
  DM1 transport checks pass 332 assertions, including PCM across two loop
  seams; CSB Amiga passes 48 and DM2 DOS passes 60 launcher assertions.
  The authentic live SONG probe passes 11 invariants. Dummy SDL verifies
  transport and event flow, not physical sound or Retina presentation.

## 2026-09-29 — Preserve platform selection when returning from presentation

- Returning from presentation cards restores the selected platform card.
- Verified the back-and-reselect path using the authentic Amiga v2.0 ZIP
  package in `test_dm1_v1_amiga_v20_archive_cli_boot.sh`. The complete script
  passes, including native menu handoff and the first runtime frame.
- Corrected the required-media launcher test to compare its ready message
  in the selected UI language; the test passes on the local macOS host.
- Removed the new synthetic Amiga fixture extension in favor of this
  original-media regression. Refreshed startup-menu catalog source references.

## 2026-09-28 — Launch authentic Atari ST 1.1 directly from the DMWeb 7z

- Firestaff now reads the selected original STX and its required files from the
  multi-member DMWeb archive in bounded memory. When that collection also
  exposes an earlier cracked MSA image, Atari ST fallback selects the
  authenticated English 1.1 STX instead of the neighboring image.
- Authentic-media verification confirms the CLI boot reaches
  `dm1-runtime`, loads the level and reports graphics MD5
  `5095a13692702235d2e74f6b2b1367a9`. The ordinary M12 start-menu handoff
  reaches the Atari ST DMCSB1 runtime using the original archive path. The
  complete authentic 1.1 menu/startup/Hall/gameplay route and virtual-member
  selection regression pass; this does not claim full campaign or visual
  parity.

## 2026-09-28 — Resolve party-possession floor sensors with live inventory

- Connected ReDMCSB MOVESENS.C F0276 C008 to the live party-enter paths.
  The runtime now checks living champions' inventory, closed chests through
  F0274, and M11's separate G4055 leader-hand object before emitting the
  remote effect. The legacy context-free wrapper safely skips C008.
- Regression coverage verifies absent and carried icons, HOLD set/clear, and
  the separate leader hand. The focused sensor test and native program build
  pass; the full PC-34 scripted input matrix remains unverified because its
  later `down` movement probe did not move the party in this run.

## 2026-09-28 — Ignore creature-only floor sensors on party entry

- Aligned party enter/leave processing with ReDMCSB MOVESENS.C F0276
  (C007, lines 1703-1705): the floor-creature sensor does not trigger for the
  party. The focused runtime regression passes. Group movement remains handled
  by its separate F0267 path.

## 2026-09-28 — Do not fire floor group generators on party entry

- Aligned `F0710_SENSOR_Execute_Compat` with ReDMCSB MOVESENS.C F0276:1704-1705:
  C006 group-generator sensors are skipped by the floor addition/removal path.
  Their timed generation path remains independent. The focused regression now
  guards against spawning a group merely because the party enters a square.
  Initial-campaign sensor coverage remains open in TODO-dm1.md.

## 2026-09-28 — PC-34 AUTO start-menu route

- The ordinary DM1 start-menu AUTO route discovers authentic PC-34 media in
  the installed data root with a clean configuration and no `--platform`
  override. It reports `handoff=pc-img3` and reaches the first source-owned
  runtime frame with the expected zero-champion Hall-entry party state. The
  DM1 PC-34 real-media CLI test now asserts this discovery and runtime receipt
  in addition to its platform-forced route.

- 2026-09-27: The fresh Atari startup-party handoff now preserves ReDMCSB
  MOVESENS.C:F0276's C003 guards: an empty party does not fire a floor-party
  sensor, and a data-coded sensor fires only when its facing matches the
  party's direction. Focused fixtures cover empty, mismatched and matching
  cases; the rebuilt game also passes the authentic English Atari ST v1.2
  M12 first-Hall route. That media route confirms startup only; it does not
  claim that its initial square contains C003 or prove the full campaign
  sensor sequence.

- 2026-09-27: Added an authentic first-runtime assertion for the fresh-game
  Atari ST party handoff and ran it against English v1.0a, v1.0b, v1.1 and
  v1.2, German v1.2, and French v1.3 original media. All six full CLI/menu
  regressions pass with the first Hall frame at map 0 (1,3), facing south,
  zero champions, and `dm1StartupHandoffExecuted=1`, before their separate
  Hall-selection and gameplay-input checks. The campaign-square sensor effects
  remain open in TODO-dm1.md.

- 2026-09-27: Corrected stale downward-movement expectations in the authentic
  Amiga, nested Atari ST, and FM Towns English/Japanese launch regressions.
  Each original-media route moves from the initial party coordinate (1,3) to
  (1,2) on `down`; the tests had incorrectly expected no movement. The complete
  Amiga, Atari ST, and FM Towns CLI/start-menu matrices now pass against the
  original archives. No runtime or visual-parity claim changed.

- 2026-09-26: Extended the authentic Amiga v2.0 M12 New Game mouse route
  through its normal IMG2 handoff to the first Hall runtime frame. The probe
  requires the source startup handoff, a loaded runtime level, and the original
  zero-champion pose at map 0 (1,3), facing south. Together with the separate
  authentic Amiga M12 Quick Resume assertion, this covers both New Game and
  saved-game start-menu paths. A playable campaign party remains unproven.

- 2026-09-26: Extended the authentic FM Towns M12 mouse-launch regression
  beyond its launch receipt. Both English EDM and Japanese JDM now complete
  their original title and Entrance sequence through the ordinary launcher
  and reach `dm1-runtime` with the first Hall frame ready. The original ZIP
  supplies the selected executable and graphics; only the headless Entrance
  input is bounded by the test harness. The source start has zero champions,
  so this confirms the menu-to-runtime route, not a playable campaign party.

- 2026-09-26: Extended the authentic Amiga v2.0 save-disk regression through
  M12 Quick Resume. The ZIP → ZIP → ADF `DMGAMEG.DAT` member now reaches the
  same `dm1-runtime` receipt from the actual launcher row as from direct CLI,
  restoring map 0 at (4,15), facing south, with four champions and game tick
  292. The check exits at launch so elapsed host time cannot change the saved
  tick; the original archive stays unmodified and no save is extracted. This
  supplied save has zero active groups, so the route does not prove a living
  Amiga group or complete save parity.

- 2026-09-26: Corrected Atari Hall regression tests that treated opening a
  C127 candidate panel and provisionally incrementing `championCount` as a
  completed recruitment. The normal M12 route now clicks the source C040
  confirmation, asserts that the candidate panel closes, and sends a keypad
  turn to verify gameplay input in the same session. Authentic media tests
  pass for English ST 1.0a, 1.0b, 1.1 and 1.2, German ST 1.2, and French ST
  1.3. The separate German CLI check also confirms C040 and the subsequent
  turn. This proves Hall choice and immediate runtime input on these editions;
  it does not claim the complete F0441/F0435/F0462 campaign-start transition
  or visual parity.

- 2026-09-26: Fixed scripted keypad keydown events to include their SDL
  scancode. The live PC-34 input router selects movement commands by scancode,
  while direct boot-probe scripts translate key names themselves; scripted
  `key:kp*` events therefore failed to exercise the ordinary M12-to-M11 input
  path. Added an authentic PC 3.4 regression that starts from the M12 menu,
  follows the Hall route, confirms C127 ordinal 5 through the C040 choice, and
  sends a keypad turn in the same M12 session. The test asserts the candidate
  panel closes, the party count is one, and facing changes from north to east.
  The full PC-34 native CLI test passes, including the C040/C007 presentation
  checks and input matrix. This proves the tested PC 3.4 route, not campaign
  start, visual parity or other DM1 editions.

- 2026-09-26: Fixed the fresh-start native save rejection for F0195/F0180's
  initial C37. When there is no imported C3/C4 save receipt, export now accepts
  only the source-shaped `C37`, `C.Ticks=0` event whose group resolves exactly
  once through the original square Thing chain. Other generated C29-C41 events
  remain fail-closed without their save receipt. Corrected the regression's
  dungeon column/SFT base setup, then verified G0377 plus GLOBAL_DATA and
  ACTIVE_GROUP round-trip, negative C36 rejection, and the broader original
  save handoff test. The local original-data directory has no staged
  `DMSAVE.DAT`/`DMSAVE.BAK`, so no authentic save/resume claim is made. The
  authentic English DOS archive CLI/menu and first-input regression also
  passes with the changed build.

- 2026-09-25: Extended the authentic German Atari ST 1.2 CLI regression to
  follow the source map to C127 ordinal 14, click it through the normal host
  pointer-coordinate mapper, and assert that the candidate panel opens and the
  champion joins the party. The probe uses a clean default window profile so
  the pointer location is stable across developer settings. Corrected the
  campaign-start notes: ReDMCSB LOADSAVE.C uses `DUNGEON.FTL` for an optional
  custom dungeon; it is not required to start the built-in Atari campaign.
  The same authentic C127 ordinal 14 recruitment now passes through normal
  M12 startup for English and German v1.2, French v1.3, and English v1.0a,
  v1.0b and v1.1. The nested English ZIP→STX test also retains its complete
  native input matrix. Repeat on any other admitted Atari profile.

- 2026-09-25: Re-ran authentic Atari ST archive launch tests for English
  1.0a/1.0b/1.1, German 1.2 and French 1.3. All five passed their CLI and M12
  start-menu checks against original STX files. The receipts still start
  without a recruited champion; this does not close the documented playable
  Atari campaign-start gap.

- 2026-09-25: Fixed the authentic Amiga HD regression's command matrix. It
  previously requested `--boot-probe` together with `--menu`, a combination
  that the CLI rejects, and expanded an empty Bash array under `set -u` on the
  supported system shell. The menu launch is now checked in its normal M12
  route, while all three presentation probes use direct CLI launch. Both the
  Amiga HD and nested Amiga v2.0 original-media tests pass.

- 2026-09-25: Completed authentic Atari ST 1.0a/1.0b/1.1 `DUNGEON.DAT`
  admission. ST 1.0b's missing MD5/SHA256 identity was authenticated from its
  original 1987-12-11 STX; ST 1.0a's already admitted M12 profile also needed
  its dungeon MD5 added to M11. All three original-media regressions reach
  `dm1-runtime` through the normal launcher route. They currently start with
  zero champions. The clean STX
  roots for v1.0a/v1.0b and v1.1/v1.2/v1.3 lack `DUNGEON.FTL`; v1.0a/v1.0b
  STX roots also lack `DMGAME.DAT`. This closes data/runtime recognition for
  two editions, not playable Atari campaign startup.

- 2026-09-24: Fixed the all-black Atari ST runtime presentation by binding
  MEDIA020 floor/ceiling graphics 75/76 and the six Atari RGB3 dungeon
  palettes from ReDMCSB `DEFS.H` and `DATA.C` to M11. The authentic German
  Atari ST v1.2 menu route now presents 17,773 nonblack pixels across six
  colours in its 320x200 first runtime capture. The integration test checks
  only for a visible multicolour frame, not visual parity. The campaign still
  reaches M11 with no recruited champion (`championCount=0`); the Atari
  Champion Hall/new-game flow remains open in `TODO-dm1.md`.

- 2026-09-24: Fixed the Atari ST startup handoff so the authentic C001 title
  frame and source zoom sequence execute before the entrance sequence in both
  direct CLI and M12 launches. The runtime receipt now records title
  consumption only after an original title frame was presented. All six local
  `dm1_v1_atari` CTest cases passed with authentic DE/FR Atari media and the
  nested English archive. Champion selection and Atari pixel parity remain
  open.

- 2026-09-24: The authentic English Atari ST v1.2 preservation archive now has a
  normal M12 start-menu regression that continues through the source-owned
  title/entrance input and asserts the first `dm1-runtime` frame. This closes
  the previous gap where the menu test stopped at the M12→M11 handoff and
  only a separate `--boot-probe` reached runtime. Verification used the
  supplied ZIP→STX original media; broader Atari editions and pixel parity
  remain open.

- 2026-09-24: Authentic German Atari ST v1.2 and French Atari ST v1.3 now
  follow their normal M12 start-menu selection, source-owned title/entrance
  input and M11 runtime handoff. Their receipts bind the selected original
  STX and report the source start pose `(map=0,x=1,y=3,direction=2)` with no
  selected champions. This verifies edition-specific runtime admission, not
  a playable party; continue with the source Champion Hall flow before
  claiming that boundary complete.

- 2026-09-24: Extended the authentic PC 3.4 launcher regression to inspect
  M11's source-owned startup receipt after the actual game-card → PC → Original
  menu route. It now proves that launch handed off to `dm1-runtime` with the
  game active and level loaded, instead of stopping at the menu's `DM1 READY`
  diagnostic. The runtime-probe JSON exposes the same startup receipt for
  local autotests; no gameplay or menu behavior changed. This covers the PC
  3.4 route only; other DM1 editions and all other titles remain open in
  `TODO.md`.

- 2026-09-18: Re-inspected a private DOSBox-X run of unmodified retail PC
  3.4 data after the HoC resurrection route. Three distinct 320×200 frames
  show the source FOOD/WATER inventory panel, an object in the action hand,
  and that object placed in a backpack slot. The raw frames and game media
  remain private and are not repository artifacts. This confirms the visual
  reference set for those poses only; it does not claim a floor pickup,
  object-bearing Eye-scroll read, cadence parity, or full HoC parity.

- 2026-09-16: Revalidated the authentic PC 3.4 Entrance-to-Hall checkpoint
  with DOSBox-X and the original game data. The two-frame route produced a
  healthy, non-duplicate 320x200 Entrance frame followed by a healthy,
  non-duplicate dungeon frame; the semantic classifier identified them as
  `entrance_menu` and `dungeon_gameplay`, respectively. This closes the
  capture-harness handoff check only. It does not establish a recruited C127
  pose, inventory/pickup behavior, Eye-scroll behavior, or pixel parity, all
  of which remain explicitly open in `TODO-dm1.md`. Original captures remain
  operator-local and are not part of the repository.

- 2026-09-08: Corrected the source binding for the authenticated PC 3.4 Hall
  C127 route. `MOVESENS.C` supplies C127's C026 `SensorData` solely as the
  portrait selector; `REVIVE.C F0280` then walks the party's current Hall
  square for its `TEXTSTRING`, which owns the candidate identity and encoded
  values. Firestaff had incorrectly treated the portrait selector as a global
  TextString catalogue ordinal, allowing the wrong champion to be recruited.
  The native C127 → C040 → C160 → C007 route now recruits `CHANT SAYYADINA
  STHAYA` with the source record's C007 name/title and vital values. The
  archive-backed CLI regression passes in Original, scaled Original and
  Modern; the local source-derived C007 frame is deliberately not committed.
  This fixes the documented Hall-open/recruit route, while item transactions
  and full same-state pixel/cadence comparison remain open.

- 2026-09-08: Completed the next source-owned C007 paint phase on the
  authenticated PC 3.4 HoC route. `PANEL.C F0355` now supplies its fixed
  HEALTH/STAMINA/MANA labels and `CHAMDRAW.C F0292/F0290` supplies the
  recruited champion's M653 name/title, health/stamina/mana and load values
  after C160 → C007. The renderer uses the active archive's M653 font and
  fails closed without it; it neither substitutes host typography nor an
  invented panel. The real-media CLI regression passes through
  C127 → C040 → C160 → C007 in 320x200, Original 16:9 and Modern 16:9.
  A same-state original C007 pixel/cadence comparison and a real item
  transaction remain open.

- 2026-09-08: Corrected the real PC 3.4 HoC C160 → C007 continuation. A
  champion with an empty action hand now immediately selects PANEL.C F0347's
  F0345 FOOD/WATER page (C020/C030/C031), instead of exposing a bare C017
  background until a later mouth click. The archive-backed CLI route now
  requires both the C007 inventory and its source FOOD/WATER panel. The full
  976-record PC3.4 object/slot corpus still passes in Original and Modern.
  This restores the first post-resurrection inventory panel; same-state
  pickup, scroll and complete C007 pixel/cadence parity remain open.

- 2026-09-08: Compared the valid local original PC 3.4 C127/C040 capture
  against a native 320x200 frame driven by the same archive, route and C127
  click. The C040 rectangle at `(80,85,144x73)` matched 10,409 of 10,512 RGB
  pixels (99.02%). The main non-source difference is the captured original
  mouse cursor at the C127 click location; the remaining small set is limited
  to C040 transparency over the C017 backing panel. An experimental direct
  Hall backing reduced the match to 91.65%, confirming that this PC3.4 C040
  path retains C017 rather than permitting a guessed Hall-underlay renderer.
  The images remain operator-local under `.codex-scratch`; this is a
  same-state composition measurement, not a claim of full HoC pixel/cadence
  or inventory-interaction parity.

- 2026-09-08 correction: the operator-local images in
  `dm1-original-hoc-c040-20260908` labelled C040 are three bit-identical Hall
  frames, not validated source-modal frames. That set must not be used as
  C040 pixel/cadence evidence. This does not invalidate the separate
  `dm1-original-hoc-recruit-inventory-20260908` route, which visibly records
  C040 followed by C007; the outstanding work is an explicit same-state
  native comparison. The native C127/C040 input regression remains valid.

- 2026-09-08: Extended the authenticated PC 3.4 Hall capture through a real
  C040 resurrection and C007 inventory open. After the source C127/C040 route,
  C160 at `(130,115)` recruits Chani Sayyadina Shaya and C007 at `(54,14)`
  opens the retail FOOD/WATER inventory panel. The source frame remains local
  under `.codex-scratch`; it establishes the correct state and hit geometry
  for later pickup/eye comparisons, not item-transaction parity by itself.

- 2026-09-08: Captured the authentic retail PC 3.4 Hall C127/C040 route with
  DOSBox-X/Xvfb using the existing read-only local original stage. The working
  input sequence is mouse-mode launch (`DM -vv -sn -pm`), Entrance click
  `(260,84)`, keypad-Enter (the PC 3.4 `0x001c` command), approximately eight
  seconds for the door animation, the documented 28 keypad movements, and
  C127 click `(112,83)`. The final original C040 frame is stable across three
  captures (SHA-256 `b534f397…b04856`) and remains only in `.codex-scratch`.
  This establishes route state, not a copyrighted-pixel comparison or full
  inventory parity.

- 2026-09-08: Locked the archive-derived PC 3.4 Hall route into the native
  CLI regression for both Original and Modern. In Firestaff, the sequence
  reaches `(14,3,N)` and physical `(744,464)` in a 1920x1080 16:9 window maps
  to C127 at source `(112,83)`, opening C040 for champion ordinal 5. The test
  uses the supplied archive in place, makes no save or graphics substitute,
  and verifies the Original-mode C040 raster is materially visible before the
  normal RESURRECT route consumes the candidate. This is a native regression,
  not an original-emulator route claim; the separate retail mouse route remains
  open until its DOSBox-X capture reaches the same C127 pose.

- 2026-09-07: Implemented the source-locked PC 3.4 Hall C127 mirror path in
  the native runtime. Candidate selection reaches F0280; a rendered C026
  portrait click opens C040, C160 resurrects, and C161 rename/reincarnate
  applies the original vital-halving rule. The recruited source portraits and
  rename survive the native quick-save/load boundary.
  `m11_dm1_hoc_c127_resurrect_reincarnate_full_pc34` and
  `m11_dm1_hoc_real_mirror_viewport_material` pass against the supplied media.
  This closes the native champion-mirror implementation only. Original
  emulator capture, composite viewport, inventory, and natural-play work stay
  in `TODO-dm1.md`.

- 2026-09-07: F0179 now records the source-gated I34 sound request when an
  idle Couatl flips a frame (movement sound) or an already-attacking Animated
  Armour flips a frame (combat sound), following GROUP.C:235-243 and 267-281.
  C32-C41 reaction and staged attack-entry dispatch publish the receipt only
  after their timeline/group transaction commits; Couatl requests retain
  F0514's rest suppression. Focused F0179 and packed-direction runtime tests
  pass. F0183 map-entry initialization and original live arbitration traces
  remain explicitly open.

- 2026-09-07: F0209 attack-entry fanout now preserves the popped source event
  when its private C38-C41 queue transaction cannot fit. It restores the
  pre-decision RNG and requeues the original record on the next game tick,
  avoiding both partial publication and same-tick re-admission loops. The
  full-capacity regression proves retained group state, RNG and source-event
  identity. This does not establish the remaining C32-C36 branch coverage or
  original-emulator timing.

- Implemented F0205's G0395/G0396 half-square owner as a transient stable
  ACTIVE_GROUP source-slot identity instead of the compacted host AI row or
  C04 group index. Admission chooses the first unused source slot, compaction
  carries the slot with its owner, and F0194/F0195 map rebuilding retains the
  last-owner memo while repopulating slots. C38 retry, F0206 and attack-entry
  fanout share the transactional memo. ReDMCSB GROUP.C:414-435, 1602-1636
  and 1954 are the source reference. Six focused DM1 tests pass, including a
  same-tick cross-dispatch regression and one real DOS-media test. This is
  source-derived native evidence; an original emulator trace remains open.

- Authenticated the local English DOS ZIP against the creature-capture
  contract directly through streamed archive members: GRAPHICS.DAT SHA-256
  2c3aa836925c64c09402bafb03c645932bd03c4f003ad9a86542383b078ecf8e and
  DUNGEON.DAT d90b6b1c38fd17e41d63682f8afe5ca3341565b5f5ddae5545f0ce78754bdd85.
  Prepared an unchanged, untracked emulator-only copy under
  .codex-scratch/dm1-original-en-capture. The older dos-raster stage has a
  different graphics hash and cannot support this revision's capture claim.
  No original screenshots or new parity claims result from staging alone.

- Removed the viewport capture launcher's implicit .firestaff game-stage
  selection and updated its help/printed HoC diagnostic. The explicit
  DM1_ORIGINAL_STAGE_DIR override and existing repository-local fallback
  remain. Shell syntax, help and diagnostic printing checks pass. No
  emulator was launched or capture evidence generated by this path cleanup.

- Removed obsolete .firestaff/external-volume source lookup from the
  creature-chain original-capture gate. It now discovers the repository
  ReDMCSB copy first, retains the explicit environment override, and supports
  a .firestaff/reference fallback. Source discovery/audit and check-only
  validation pass. The gate correctly remains blocked on original images;
  no captures or parity claims were fabricated and no reports regenerated.

- Strengthened the 128-seed half-pair attack-entry test with independent
  F0209/F0205 RNG accounting and exact packed direction comparison. It
  confirms turn-delay draws still occur after a suppressed pair turn and
  includes the original I34 type-five F0179 draw count (GI=0x539D).
  The runtime target passes; expectations do not invoke production F0179.
  This remains bounded source-derived evidence, not an emulator trace.

- Prevented a half-square pair from turning twice inside one attack-entry
  fanout, following F0205's same-time suppression (GROUP.C:1606-1620).
  The caller still draws its F0209 turn delay after a suppressed turn.
  An I34 type-five two-creature regression across 128 seeds fails before
  the guard and passes afterward; the first eight seeds alone missed it.
  Verified in the packed-direction runtime target. Cross-event same-tick
  suppression remains separate from this within-fanout fix.

- Added four seeded mixed-direction C37 attack-entry regressions. A bounded
  I34 type-zero fixture starts one creature facing the party and three
  opposite. Independent source-ordered RNG accounting checks packed turns,
  each behavior deadline and remaining aspect ticks (GROUP.C:2114-2128).
  The packed-direction runtime target passes all four seeds. This extends
  already-facing coverage; it is not emulator evidence or half-square pair
  synchronization verification.

- Rechecked the rebuilt public executable (runtime 537ca520c) against
  authentic Atari ST nested ZIP/STX, Amiga nested ZIP/ADF and FM Towns
  Japanese/English archives. All three CLI/menu/input scripts pass without
  missing-media skips; FM Towns covers both EDM and JDM handoffs. Extended
  Amiga with six explicit Original/Filtered/Upscaled CLI/menu checks, all
  passing with the expected original graphics hash. These remain headless
  startup/input tests, not original pixel/audio or campaign parity evidence.

- Post-attack-entry integration recheck at runtime revision 537ca520c:
  rebuilt the public executable and passed the authentic English DOS ZIP
  CLI/menu test in Original, Filtered and Upscaled modes, including native
  movement and original IMG3 graphics hash binding. The test explicitly
  disables external archive tools. Also rebuilt/passed F0182 stop-attacking,
  group-map lifecycle, LoS move rollback and C38 projectile-aftermath tests.
  These bounded checks add startup/regression evidence; they do not prove
  campaign, rendered-pixel, audio or original-emulator timing parity.

- Integrated C31 attack entry with staged F0181 removal of the source
  square's C29-C41 events (GROUP.C:2007-2013,340-371). The queue-removal
  primitive is shared with existing world callers without staging an entire
  world. A regression failed before integration and now verifies four
  continuations, exact already-facing RNG, replacement of old C37 and
  retention of a non-group event. All 21 selected runtime/source tests plus
  the F0182/F0195/F0196 lifecycle helper test pass. Five use original DOS
  media; this is not original capture or full attack-sequence proof.

- C37 attack entry now uses the staged per-creature fanout too. Unlike
  C32-C36, GROUP.C:2094,2123 omits the incoming-event delay draw/addition.
  The already-facing four-creature regression failed before integration;
  it now verifies C41-C38 at now+1 and exactly 25 RNG draws, versus 29 for
  the tested aspect-entry path. Added C32 entry and C37 partial-capacity
  coverage; all 21 selected tests pass, including five original-DOS tests.
  Turning, C31 entry and failure retry remain distinct open verification.

- Added C32-C36 attack-entry fanout from GROUP.C T0209044: descending
  per-creature F0205/delay/F0179/F0208 processing, without immediate F0207
  damage. Queue/RNG/group publication is staged together. Four-slot runtime
  tests cover each incoming C33-C36 type, all continuation slots, exact
  29-draw already-facing I34 sequence, and no partial publication when only
  one queue slot remains. All 21 selected tests pass, including five original
  DOS-media tests. The outer dispatcher still consumes scheduling failure;
  C31/C37 entry, turning pairs and original traces remain separate work.

- Consolidated C32-C36 behavior deadlines in the pure F0209 decision:
  incoming C.Ticks is retained even when zero, and approach entry adds one
  before retaining that delay (T0209054/T0209136). Removed the duplicate M10
  override. A 20-case event/ticks/transition matrix exposed ten failures
  before the fix and passes afterward. All 21 selected tests pass after
  relinking, including five original-DOS-media tests. This does not complete
  the separate attack-entry fanout or original-capture verification.

- Reordered C32-C36 continuation animation after the visibility decision
  (GROUP.C F0209:2051-2088,2452-2463). Existing attack updates its selected
  slot; near nonattack updates the whole group; distant nonattack skips
  F0179 and uses the fixed cadence. Actual aspect and behavior deadlines
  reach F0208 separately, and a zero-delay event is no longer discarded.
  Four-slot runtime checks verify whole-group versus selected scope and
  exact distant RNG (one F0228 draw, no F0179 draws). I34 type-zero timing
  verifies +5 animation and 15 remaining ticks from a +20 behavior deadline.
  All 21 selected tests pass, including five original-DOS-media tests.
  Earlier nonattack sibling-preservation checks have corrected attack-mode
  preconditions: they were byte-conversion evidence, not source branch parity.
  Attack-entry fanout, full transaction rollback and original captures remain
  outside this completed continuation change.

- Restored I34 AttackTicks=255 admission guards for C31, C32-C36 adjacency,
  and the shared wander/approach range decision (GROUP.C F0209 MEDIA720,
  lines 2009, 2057, 2104, 2240). Fourteen boundary cases cover 254 versus
  255 across C31-C37; seven failed before the fix and all pass afterward.
  All 21 selected tests pass after rebuilding runtime targets, including
  five original-DOS-media tests. This is not proof of attack-entry fanout,
  blocked-movement attack admission or pre-MEDIA720 edition behavior.

- C33-C36 aspect updates now retain the selected creature's attack flag
  when its group is already attacking (GROUP.C F0209:2070-2073), instead
  of unconditionally applying the non-attack animation branch. Regression
  fails before the fix and passes for all four slots afterward. Rebuilt
  runtime-linked targets and passed all 20 selected tests, including five
  original-DOS-media tests. This does not prove the entire F0209 visibility,
  distance, animation timing or sound decision tree.

- Expanded the bounded Freeze Life regression to every C32-C41 timed
  aspect/behavior event, following GROUP.C F0209:1962-1968. Frozen groups
  preserve their complete active/dungeon group structures, RNG, and nonzero
  source timing payload while retrying four ticks later. All 20 selected
  tests pass, including five original-DOS-media tests. The new event matrix
  is a constructed runtime fixture, not an original emulator capture or
  proof of cross-edition parity; C29-C31 admission remains separate work.

- Added the source F0209 victory gate for Lord Chaos before aspect/RNG work
  (GROUP.C:1946-1949). Timed events are consumed without mutation or retry.
  The C33-C36 regression fails before the guard and passes after it for all
  four slots; the ordinary/frozen/immune/victorious matrix is now 16 cases.
  All 20 selected tests pass, including five original-DOS-media tests. This
  is a bounded event gate, not proof of the complete fusion/ending sequence.

- Extended C33-C36 Freeze Life checks with original Lord Chaos attributes:
  all four selected slots continue updating and consuming RNG while ordinary
  groups defer. The 12-case ordinary/frozen/immune matrix passes. Read-only
  audit also confirms the outer LoS admission previews a copied RNG rather
  than changing the caller's stream; no speculative change was made there.

- M10 timed reaction handling now applies the PC34 Freeze Life gate before
  visibility RNG and F0179 aspect work (GROUP.C:1962-1968). Non-archenemy
  events retain their payload and retry at gameTick+4. All four C33-C36
  runtime regressions preserve selected/sibling aspects and exact RNG while
  frozen, and update normally when unfrozen. Outer C29-C31 admission and
  edition-specific original traces remain separate verification work.

- Public native Amiga startup/input recheck passes for both
  Dungeon-Master_Amiga_EN.zip and Dungeon-Master_Amiga_EN_Version-20.zip.
  Ran `test_dm1_v1_amiga_hd_archive_cli_boot.sh` against each original archive
  (second via FIRESTAFF_DM1_AMIGA_HD_ARCHIVE override), covering CLI, menu,
  IMG2 graphics hash, first movement and fresh-launch seven-command matrix.
  No extraction or external archive helper is enabled. The separate v2.0
  save-resume suite was not run; savegame work remains deferred. These headless
  checks do not establish original pixel, sound or simulation timing parity.

- Current public executable (runtime code at a8ada3b50) passes authentic
  `test_dm1_v1_fmtowns_archive_cli_boot.sh`: CLI/menu EDM and JDM paths bind
  distinct original program/graphics hashes, pointer-only card selection works,
  and both seven-command input matrices reach expected positions. CDDA track-2
  playback state is asserted, not independently audible playback parity.
  `test_dm1_v1_atari_st_archive_cli_boot.sh` also passes original English
  v1.2 ZIP->STX CLI/menu, pointer navigation and the complete initial
  input matrix. Both run natively in memory with external archive tools disabled.
  Headless probes do not establish pixel, timing, audio or all-edition parity.

- Rebuilt the public firestaff executable at 6224744ad and reran
  `test_dm1_v1_dos_en_archive_cli_boot.sh` against the authentic English DOS
  distribution ZIP: passed CLI/menu launch in Original, Filtered and Upscaled
  modes, native IMG3 fingerprint binding and the expected first dungeon move.
  External archive tools were disabled; the archive stayed in memory. These
  headless boot/input checks do not prove visual, audio or full gameplay parity.

- Expanded post-admission regression run: F0195 add-all, group-state bundle,
  group-sensor bundle, F0182/F0195/F0196 lifecycle, LoS move rollback and
  C38 projectile aftermath all pass after rebuilding against a8ada3b50.
  The seventh selected test (G0377) fails at deferred save export and is
  recorded in TODO-dm1.md. This batch is explicitly 6/7, not a green suite.

- Runtime F0180 resets nonpersistent C04 behaviors (>=4) to wander after
  successful event publication, retaining valid attack/approach/flee states.
  Map-transition staging detaches shared raw C04 storage and publishes decoded
  C04 changes to raw bytes only after all destination groups are admitted.
  Lifecycle tests cover decoded/raw reset and failure after a first group's
  staged reset, with no leaked raw writes. All 21 selected tests pass,
  including five original-DOS-media cases; original traces remain required.

- Expanded the aspect adapter regression across all four original C33-C36
  selected-creature events in a four-creature group. Each event changes its
  selected aspect and preserves the other three byte values. Reintroducing
  the old int-sized memcpy import also fails sibling preservation; restored
  per-slot import passes. Together with the earlier writeback mutation this
  detects both transfer directions. Negative-control changes were removed.

- Strengthened aspect-width regression with a real C33 dispatch through the
  runtime adapter: selected creature changes while three sibling slots retain
  their byte values. Reintroducing the old memcpy writeback fails specifically
  on sibling preservation; restoring per-slot conversion passes. The earlier
  misfacing-C38 test alone did not detect that mutation, so it must not be
  cited as proof of the writeback fix. Negative-control code was removed.

- Replaced five M10 aspect transfers between uint8_t[4] runtime storage and
  int[4] behavior adapters with explicit per-creature conversion. The old
  memcpy sizes could combine slots, erase sibling aspects or read adjacent
  runtime fields. This covers map staging, reaction import, post-compaction
  reload, continuation publication and final writeback. The C38 regression
  pins three untouched sibling aspect bytes; 20 selected tests pass, including
  five original-DOS-media tests. Full visual parity still needs original traces.

- Aligned standalone F0180 and generated-placement event receipts with runtime
  C37 publication. The runtime now consumes the corrected plan event type;
  helper/runtime assertions distinguish original event type from AI state.
  Corrected a stale blocked-move retry assertion to retain source Y=5, not
  destination Y=4, consistent with GROUP.C F0209:2174-2185. All 24 selected
  admission, movement, explosion and original-DOS-media tests pass.

- Runtime F0180 publication now emits CREATURE_REACTION/C37 with explicit
  C.Ticks=0 (GROUP.C:332-334), rather than an AI-state-tagged legacy movement
  tick. The natural first-event regression consumes the event published by
  F0195 without replacing it or reseeding RNG, and verifies F0209 consumes RNG.
  Map-lifecycle tests pin the event fields; 21 selected regressions pass,
  including five original-DOS-media tests. Exact natural C37 outcome traces
  and original priority ordering remain unverified.

- Corrected the standalone F0183 helper's LastMoveTime to byte-wrapped game
  time minus 127 (GROUP.C:438), matching runtime admission. The registered
  active-state test pins stored value and receipt to 0xb5 at time 0x1234 and
  passes. This helper currently has test callers, not a newly proven live path.

- Extended the F0194/F0195 runtime regression to reject a second-column owner
  after the first group has consumed admission RNG and scheduled its event.
  The caller world (including RNG/aspects/timeline/history) remains byte-for-byte
  unchanged. Correcting that owner admits group 1 before group 0 in column order:
  original I34 Rockpile/Skeleton metadata yields aspects 0/1 and final RNG
  3861356397 from seed 7. The registered lifecycle test passes. This constructed
  topology verifies runtime ownership/order, not an original gameplay capture.

- F0183 admission now runs F0179 with original I34 creature metadata and the
  shared RNG, publishing per-creature aspects. Successful staged map entry
  publishes the advanced RNG; failure leaves the caller's stream unchanged.
  The Skeleton regression pins aspect 7 and RNG 3257846826 from seed 7
  (five original draws), while the first behavior deadline remains tick+1.
  All 21 selected tests pass, including five original-DOS-media tests.
  Multi-group ordering, later staged failures and all-edition original traces
  remain open; this bounded evidence is not complete admission parity.

- F0183 runtime admission now preserves C04 attack/approach/flee behavior in
  the active AI owner instead of unconditionally assigning wander. GROUP.C
  F0180:328-330 only resets behavior values >=4. The two-move C29/C37 test
  now also runs from F0195-published state, without manual sidecar receipts;
  its behavior assertion failed before the fix. Both selected events remain
  explicitly scheduled and RNG is reset before them, so this is not proof
  of the complete natural admission RNG/timeline sequence.

- Fixed F0183 runtime admission to publish packed directions and home coordinates
  together with movement history, extending contiguous source-row coverage.
  Previously F0195 map entry left SourceCount zero, causing authenticated
  reaction consumers to reject newly admitted groups. The map-lifecycle
  regression failed before the fix and passes after it, using a nonzero home
  position. All 16 selected lifecycle, packed-direction and explosion-group
  tests and five original-DOS-media tests pass. Existing source capacity is
  preserved; unadmitted legacy gaps are not promoted to authenticated rows.

- Registered and repaired the previously unregistered F0194/F0195 map-lifecycle
  regression. It verifies rejection of an invalid outgoing owner, byte-for-byte
  preservation of world/history/C04 after failed destination admission (including
  staged F0184 cell changes), and fresh F0183 position/time on successful entry.
  `dm1_v1_group_map_lifecycle_pc34_compat` passes. This is bounded constructed
  state, not an original-media or emulator parity capture.

- 2026-09-06: Direct M10 F0412 practice checks stop consuming RNG at the
  first failure and support nine missing levels. Counted receipt APIs retain
  the legacy eight-probe interfaces without widening their buffer reads.
  Potion receipts use the same probes and do not draw potion power after a
  practice failure. The runtime regression pins first- and ninth-probe failure
  RNG states, no projectile/event creation, and the failed-potion ordering.
  Reintroducing eager probe consumption fails the exact-RNG assertion;
  restoring the early stop passes again.
  Nine focused spell/potion and DOS 3.4 media tests pass; these bounded checks
  do not replace original emulator failure captures.

- 2026-09-06: Live M10/M11 skill-level queries now share defined early/late
  accumulator arithmetic. F0849 permanent XP wraps instead of saturating;
  before/after level queries use the world edition policy. Exact known graphics
  hashes bind PC34 and Amiga 3.6 late semantics; direct archive startup hashes
  its actual graphics member when launcher metadata is absent. Boundary and
  live-world tests pass, including UBSan reproduction of the original overflow.
  Five DOS 3.4 media cases and six Atari/Amiga/F20 media cases pass with policy
  assertions (Atari EN/DE/FR, Amiga 2.0, F20 EN/JP). The Amiga HD-named test
  also selects 2.0, so it does not prove 3.6. See
  `docs/parity/DM1_SKILL_ACCUMULATOR_AUDIT.md` for remaining scope.

- 2026-09-06: F0186 fixed-drop sound selection no longer depends on a
  successful allocation. Exhausted dragon junk and Trolin weapon pools retain
  the source wooden/metallic sound respectively (GROUP.C:644), with no pool
  growth. The M11 runtime regression passes both cases.

- 2026-09-06: Fresh F0186 drops now have a three-case pit regression:
  open pits transfer to the lower map, while closed and imaginary pits retain
  the item. Exact cell, existing square ownership and raw/decoded compact-list
  metadata are checked. The five original DOS 3.4 projectile/media cases also
  invoke M11 F0186 on an unchanged original empty corridor and verify one
  correctly typed raw/decoded Trolin club. All six tests pass. This proves
  bounded pit behavior and original-pool integration, not emulator death parity.

- 2026-09-06: M11 fixed-possession materialization now delegates to the same
  allocation-owned F0186/F0267 operation as M10, replacing direct floor linking.
  Compact-list regressions follow ReDMCSB F0163 tail append order, preserving
  existing floor objects before generated and subsequently carried drops.
  Eighteen relevant tests pass, including five original DOS 3.4 archive tests.
  The original-media cases cover projectile runtime regressions, not emulator
  captures of fixed-drop consequences or complete cross-platform parity.

- 2026-09-06: The bounded M10 fixed-drop regression now verifies that a newly
  allocated worm round passes through an object-only teleporter onto a floor
  plate, retaining matching raw/decoded ownership and queuing exactly one
  PIT/SET event for tick 43 at (2,0). Normal timeline dispatch opens the pit
  at tick 43, consumes the event and retains the drop's raw/decoded ownership.
  Missing raw C10 backing is rejected before any sensor effect is published.
  All 13 explosion-group cases and the existing M11 fixed-possession runtime
  gate pass. This is a source-shaped RAM fixture, not an original emulator
  capture.

- 2026-09-06: DM1 M10/M11 fixed drops now reserve before cell RNG and
  publish before the next optional decision (ReDMCSB GROUP.C F0186:610-643).
  The bounded helper matrix covers 256 seed/capacity/cell cases; the behavior
  gate passes 2,489 checks, eight explosion cases pass (including zero/one-slot
  ownership), and the M11 runtime gate
  passes 138 checks including zero/one free-slot exhaustion. Evidence scope:
  `docs/parity/DM1_FIXED_DROP_ALLOCATION_ORDER.md`.

- 2026-09-06: M10 explosion death now has direct fixed-possession coverage,
  separate from the M11 helper gate. A two-worm group with six free C10
  records produces 2-6 worm rounds (DUNGEON.C G0252:543-547), with matching
  raw/decoded links and every allocated item reachable exactly once from
  the floor chain. The source-shaped fixture passes without a runtime fix.
  Exact optional-drop RNG, cell distribution and original-media pickup
  rendering remain open; this test asserts ownership and type/count bounds.

- 2026-09-06: Whole-group explosion death with a carried sharp dagger now
  has an ownership regression: the freed group has no possession head,
  the destination floor chain contains the dagger exactly once and its
  raw/decoded Next values agree. The bounded source-format fixture passes
  without a runtime change. Generated fixed possessions and real-media
  pickup/render pairing remain separate open work.

- 2026-09-06: Exhausted C15 smoke fixtures verify F0213:129-130 admission:
  when the fireball occupies the only source slot, lethal damage creates
  neither a host smoke entry nor a smoke event and preserves that fireball.
  Both one-survivor and all-dead cases pass, alongside the available-pool
  smoke lifecycle and nonlethal RNG tests (four tests total).

- 2026-09-06: C25 continuation skips unrelated co-located C15 records
  instead of rejecting the first different type/attack/fingerprint. The
  death-smoke lifecycle fixture failed before this correction and now
  verifies 190 -> 150 -> 110 -> 70 -> 30 -> freed, including raw attack
  bytes and Next=FFFF at retirement (PROJEXPL.C F0220:853-877).
  Nine tests pass, including five original DOS spell cases; executable built.
  This remains source-shaped lifecycle evidence, not original pixel capture.

- 2026-09-06: Shared F0191 death smoke uses source-first F0213 allocation
  (GROUP.C:916) instead of unconditionally creating a host-only effect.
  A three-slot C15 fixture failed before the fix and now verifies raw smoke
  type 40, half-square strength 190 and one fingerprinted C25 at tick+1.
  Nine tests pass, including five original DOS spells; executable rebuilt.
  This proves publication, not original smoke pixels or full expiration.

- 2026-09-06: A two-creature lethal explosion fixture verifies that F0191
  frees the raw/decoded C04 group, removes its active AI entry and unlinks
  the group from its square. This passes without another runtime change.
  The fixture does not provide free possession pools or source death-smoke
  capacity; drops and C15 smoke remain separate open verification work.

- 2026-09-06: Source explosion group damage now uses the shared world F0191
  transaction: descending slots, individual randomized damage and raw C04
  writeback. Its surviving active cells, directions and aspects are compacted
  with the live group. A two-worm fixture verifies exact HP and final RNG;
  a lethal-first-slot variant verifies the survivor. Raw HP and active cells
  failed before their respective corrections. Fifteen focused/regression
  tests pass, including five original DOS spells; executable rebuilt.
  Complete group death, drops and source death-smoke allocation remain open.

- 2026-09-06: Lethal half-square fixtures now assert exact surviving cell
  bytes in both decoded and raw C04: 08 when removing slot one, 0A when
  shifting slot one over slot zero. Both pass. F0190:892-904 preserves unused
  lower packed fields and does not automatically center a lone survivor;
  equality between two mirrors alone was insufficient to prove this rule.

- 2026-09-06: Projectile F0190 survivor removal shifts active packed
  directions and aspect bytes together with HP/cells (GROUP.C:892-899),
  before scheduling later behavior. The slot-zero lethal fixture now gives
  the survivor a distinct south-facing direction and aspect byte; it failed
  before the correction. Seven impact and seven broader tests pass, including
  five original DOS spell cases. Executable rebuilt. Other damage consumers,
  original ACTIVE_GROUP raw representation and capture pairing remain open.

- 2026-09-06: Projectile survivor compaction now synchronizes the normalized
  active AI cell mirror after F0190 damage. A lethal hit to slot zero in a
  two-worm group reproduced stale ai.groupCells before the fix; it now agrees
  with the surviving decoded group. Killing slot one alone did not expose
  the mismatch. Seven focused impact tests and seven broader tests (five
  original DOS spell cases plus two lifecycle checks) pass; executable built.
  Packed-direction compaction and original raw active-index parity remain open.

- 2026-09-06: Source C14 flight no longer treats C15 Fluxcage as a solid
  blocker. F0219 (PROJEXPL.C:687-764) has no F0221 call; F0221's callers
  at 997-1082 serve Lord Chaos/fusion. A raw C14/C15 Type=50 RAM crossing
  failed before this change and passes afterward. Twenty focused tests
  include five authentic DOS spells; F0221 lookup and source-owner metadata
  regressions also pass. Executable rebuilt. Those latter checks are not
  end-to-end fusion tests; original emulator capture pairing remains open.

- 2026-09-06: Extended the half-square projectile fixture to a lethal hit
  on the second creature. The survivor keeps its 1000 HP, raw and decoded
  group counts agree after removal, and the C14 carrier is freed. This
  bounded F0176/F0190 integration passes without a production change;
  GROUP.C:831-904 owns lethal removal and count reduction. It is not proof
  of original death-smoke pixels, possession drops or all platform deaths.

- 2026-09-06: Added source-shaped F0219 stair-boundary integration checks:
  corridor-to-stairs preserves the flying C14 on the same map, whereas
  stairs-to-stairs retires it without damaging the destination group.
  Both match PROJEXPL.C:723; no production correction was needed. All
  thirteen ownership/occupancy/geometry fixture cases pass. These bounded
  checks do not establish original-media or emulator stair capture parity.

- 2026-09-06: Native projectile destination digests preserve imaginary/open
  fake-wall bits (01/04), following PROJEXPL.C F0219:721-724. The omitted
  flags previously made open fake walls stop projectiles. A source-shaped
  RAM regression failed before the fix; open, imaginary and closed cases
  now pass. Sixteen focused tests include five authentic DOS spell tests;
  five shared movement/teleporter regressions also pass. Executable rebuilt.
  Original emulator comparisons and wider platform parity remain open.

- 2026-09-06: Source-backed C14 projectiles no longer collide with another
  projectile. PROJEXPL.C F0219:687-764 checks party, groups and geometry,
  not peer C14 records. A bounded two-record RAM fixture reproduced the
  erroneous despawn before the fix and now preserves both carriers while
  the first moves. Thirteen focused tests (five original DOS spell cases)
  and five shared movement/teleporter regressions pass; executable rebuilt.
  This is not an original emulator timing capture.

- 2026-09-06: Source projectile champion damage resolves the living roster
  member occupying the impact cell, following PROJEXPL.C F0217:509-514 and
  CHAMPION.C F0285, instead of treating the cell number as roster index.
  The party-landing regression failed before this correction and now proves
  unchanged HP on crossing followed by damage to champion zero in cell 3.
  Twelve focused tests pass, including five original DOS spell tests.

- 2026-09-06: Source C14 landing no longer resolves party/group collisions
  one event early. ReDMCSB PROJEXPL.C F0219:687-697,721-739 checks current
  occupants, moves and reschedules; the next event checks the landing cell.
  The native ownership fixture now asserts undamaged group and live C14
  after crossing, then removes its AI row and verifies the next-event hit
  and retained-weapon cleanup. Eleven focused tests pass, including five
  authentic DOS spell tests. Emulator timing comparison remains open.

- 2026-09-06: Projectile target selection now reuses the F0176 creature
  footprint rule (GROUP.C:88-103): only cells FF means centered, half-square
  creatures occupy facing-dependent pairs, and ordinals search last-first.
  Source-cell and movement preflight use the same selector. Four directions
  by four cells, single quarter-square and duplicate-cell cases pass; a
  bounded RAM integration hits the second worm without an active AI row.
  Fourteen distinct focused tests pass, including five authentic DOS spell
  tests and two shared CSB movement tests. These are source and native-media
  checks, not emulator capture or complete platform parity.

- 2026-09-06: Added native MEDIA009 spell composition for Atari/early
  Amiga, separate from the I34 C009-only route. Original C009 96x33 and
  C011 96x36 are required; source row offsets are 12/24, with Atari's
  interior-row copies preserved. Controls retain the selected caster and
  living tabs; legacy selected text stops at NUL. Closed panels clear.
  Five original-media tests passed (170.74 s, no skips): Atari EN/DE/FR,
  Amiga disk/HD, each with 24 independent whole-panel pixel comparisons
  across Original/V2.0/V2.1 plus closed-panel clearing. Existing source
  name/audio/scroll/object checks also passed. PC34 capture receipts no
  longer mislabel these legacy surfaces as I34 material. This is bounded
  source/data framebuffer evidence, not emulator or complete game parity.

- 2026-09-06: Rebuilt the executable and broader inventory/action/original
  object targets after restoring source HUD ownership in V2.0/V2.1. All
  three regressions pass (101.88 s, no skips), including original DOS
  inventory roundtrips and food-panel/C08 checks. This predates the separate
  in-progress bottom-anchored C009 background correction.

- 2026-09-06: Corrected caster-dependent spell tabs, living-slot iteration,
  selected-caster name drawing and source black-clear/XOR4 highlighting
  (SPELDRAW.C:87-94, VIDEODRV.C:3233-3237). Validated authentic item-696
  records against the retained layout reconstruction; name zones resolve
  to x235+14*caster, baseline48, not horizontal centering. DM1 V2.0/V2.1
  no longer select the generated V2.2 HUD. Independent original M653-bit
  comparisons pass all 24 Original/V2.0/V2.1 caster/sparse-party cases,
  plus the direct plan suite (0.21 s, no skips). Names and party state are
  bounded test fixtures. This does not prove full C009/C011 background,
  other-edition or emulator/display parity; broader regressions remain open.

- 2026-09-06: Rebuilt and reran all six selected original-media startup/
  object regressions after the shared XP and food-state changes: Atari
  English/German/French, Amiga disk/HD, and FM Towns (Japanese/English
  restart within its test). All pass in 165.76 s, with no failures or skips.
  This does not establish full startup animation or gameplay parity.

- 2026-09-06: Rebuilt the main executable and affected food/XP/melee/
  creature-projectile targets together. All eight selected regressions pass
  (8.25 s, zero failures or skips), including original package admission
  and original-dungeon Mon Light XP scaling. This is scoped regression
  evidence, not full game or all-platform parity.

- 2026-09-06: Added `m11_dm1_xp_real`: canonical original archive identity,
  fourteen map difficulties and native Mon Light rune/cast integration on
  difficulty 6. Independent source-derived expectations verify 2,556 XP
  normally and 5,112 after recent combat for Air and Wizard, a light effect
  and no duplicate mana debit (0.17 s, no skip). Party/RNG/timestamps are
  bounded RAM fixtures; no emulator or original-input capture is claimed.

- 2026-09-06: Audited ordinary defined PC 3.4 award reachability against
  ReDMCSB and independently streamed the original EN dungeon's fourteen
  map descriptors (maximum difficulty 6). Conservative melee/spell/throw/
  fear/action/heal/parry award bounds remain below 16-bit overflow even
  at format-maximum difficulty 15 with recent-combat doubling. See
  `parity-evidence/dm1-pc34-xp-award-reachability.md`. This is source and
  original-data evidence, not a fight capture; BUG0_81 and cumulative
  32-bit XP behavior remain outside the proven bounds.

- 2026-09-06: Preserved the active food panel and its pre-consumption
  displayed food during the admitted I34E pending command. Simulation food
  still changes immediately (PANEL.C F0349:1918); panel pixels update only
  after completion (1944-1949). Original-graphics/font regressions cover
  Original and Modern, mouth and UseItem, all four pending frames and
  cross-champion isolation (428 assertions, zero failures; CTest 0.58 s).
  These are source-backed framebuffer checks, not emulator captures.
  The rebuilt original DOS object corpus also passes (104.21 s, no skip):
  an allocated original food record preserves all four pending panel images,
  visibly updates the completed panel and queues exactly the original C08
  sample buffer after the final delay. The main executable was rebuilt.

- 2026-09-06: Blocked direct F5/F9 quicksave/load APIs while a food command
  is pending, preserving PANEL.C F0349 command ownership without changing
  save formats. Both consumption routes verify rejection and preservation
  of the pending command and committed food effect; the mouth regression
  passes (0.34 seconds). Before this guard, the rebuilt executable and six
  focused food/package/XP/melee tests passed (7.79 seconds, no skips).

- 2026-09-06: Verified automatic food-clock binding for the original
  top-level I34E ZIP after requiring matching GRAPHICS.DAT, DM.EXE and VGA
  identities/layout. Original object/C08 corpus passes (99.72 seconds).
  Standard VGA cadence is supported by original-driver disassembly and
  the observed mode13 emulator rate. Four original-byte package cases pass
  (0.91 seconds, no skips), including rejection of missing VGA, original EGA
  substituted for VGA, and sibling-directory executable/driver ownership.
  Complete audible/raster-phase parity remains separate verification work.

- 2026-09-06: Original DOS object corpus passes with deferred food/C08
  transport verification (109.10 seconds, no skip). The test consumes a
  real allocated food record, explicitly acknowledges each presented test
  frame, and checks zero early queueing, exactly one source-buffer enqueue
  after 36 edges and no duplicate enqueue. Startup rebinds SND3 to the same
  archive GRAPHICS.DAT used for graphics. This is bounded command-order and
  source-audio queue proof, not live raster timing or audible waveform proof.

- 2026-09-06: Built the main firestaff executable and rebuilt/reran mouth
  visual and action-runtime tests after adding opt-in food-command ordering:
  both pass (0.35/7.77 seconds). Source-edge fixtures verify pending-command
  sequencing, not live clock authentication or successful original C08
  playback. No normal launch enables the new clock; remaining integration
  is tracked in parity-evidence/dm1-consumption-timing-audit.md.

- 2026-09-06: Rebuilt the DOS PC3.4 original-object corpus test after the
  XP word-width and computed-level changes. It passes without skipping
  (101.01 seconds), reading original media in memory. This is object/runtime
  regression coverage, not a complete dungeon playthrough or timing capture.

- 2026-09-06: Extended direct F0303 threshold round trips through level 24
  (the positive signed-32-bit threshold range), plus M10/M11/F0848 runtime
  checks for levels 17-24. Added threshold-minus-one plus temporary XP=1
  cases, distinguishing ignored temporary XP from live queries. Both rebuilt
  skill suites pass. A bounded read-only caller audit found no newly unsafe
  array indexing or shifts from removing the caps; this is not an exhaustive
  safety claim or evidence for edition-specific overflow behavior.

- 2026-09-06: Removed artificial F0303 computed-level caps (live helper
  capped at 16, lifecycle at 17), following CHAMPION.C:765-770,822.
  Added non-overflow XP vectors 16,384,000 and 32,768,000, verifying levels
  17/18 through F0848, M11 and M10 F0888. The regression failed before
  the fix and passes afterward; the full action runtime test also passes.
  Display-name bounds remain separate. Edition-specific signedness and
  original-media high-XP reachability remain open verification work.

- 2026-09-06: Rebuilt original-media name/runtime tests after the F0304
  word-width correction. All six CTest cases pass without media skips:
  Atari EN/DE/FR, Amiga, Amiga HD and FM Towns (JP plus EN restart).
  Runtime: 179.81 seconds with two test workers. This establishes regression
  coverage for their asserted startup/object paths, not full visual parity
  or natural gameplay overflow reachability.

- 2026-09-06: Corrected F0849 award arithmetic to the unsigned 16-bit
  parameter/assignments in ReDMCSB CHAMPION.C F0304:834,866-889. Six
  explicit boundary cases cover input narrowing, multiplier wrap, recent
  doubling and temporary XP after a nonzero award wraps to zero. The new
  regression failed before the fix and passes afterward. These are source
  contract fixtures; natural gameplay reachability remains unproven.

- 2026-09-06: Rebuilt and reran the M11 skill-query, creature-projectile
  and Giggler-steal runtime suites after removing the kill-XP bridge: all
  three pass. These are scoped runtime regressions, not original-media
  captures or proof of full XP arithmetic parity.

- 2026-09-06: Removed the invented base-health/2 XP request from the DM1
  kill notification plan. PROJEXPL.C F0231:1533-1535 already awards
  damage-derived skill XP, with no second kill reward. Regression checks
  all 27 creature types with a living active champion: defeat logging stays
  enabled while bonus XP stays zero. Removed the obsolete M11 bonus helper
  and its notification call. The paired fatal/nonfatal action regression
  checks equal calculated damage and Fighter XP, zero remaining health and
  an actual EMIT_KILL_NOTIFY on the fatal route. Rebuilt melee-plan and full
  action tests pass. This is a bounded RAM fixture, not an emulator capture.

- 2026-09-06: Extended the C080 leader-hand dagger throw integration case
  to map ordinal zero with difficulty three. XP is independently derived
  as ((8 + 4 + (19 >> 2)) >> 1) * 3 from CHAMPION.C F0328/F0304;
  projectile energy/direction, inventory restoration, consumed tick and
  action-disable assertions remain enabled. The full action suite passes.

- 2026-09-06: FM Towns original-media startup checks now assert the
  PROJEXPL.C:5 attack-time sentinel in both Japanese startup and subsequent
  English restart. The names/font/audio test passes with both assertions.
  DOS PC 3.4 startup also asserts the sentinel, and its original-object
  corpus test passes (94 seconds); missing media was not skipped.

- 2026-09-06: Authentic Atari EN/DE/FR and Amiga/Amiga HD startup tests
  now assert the -200 attack-time sentinel immediately after M11 Start.
  All twenty death/leader/living-caster combinations pass with this check,
  proving propagation beyond default-world initialization for those media
  paths. This does not cover DOS/FM Towns startup or imported saves.

- 2026-09-06: Reproduced the zero initial attack clock and restored
  PROJEXPL.C:5's signed -200 bit pattern in F0859 initialization. Both
  direct no-party initialization and F0881 default-world initialization
  assert the sentinel. No serialized layout or save import was changed.

- 2026-09-06: Reproduced Giggler's live empty-inventory attack leaving the
  XP timestamp unchanged. Its F0207 entry now records the attempt before
  F0193, and cannot fall through to ordinary F0230 damage (GROUP.C:1691,
  1790-1793). Live creature checks pass 69/69 and Giggler checks 18/18.
  This does not establish full Giggler cadence/target-selection parity.

- 2026-09-06: Reproduced ordinary M11 melee leaving the XP attack clock
  at zero on tick 28. The live-creature path now records F0207 entry before
  target selection/damage (GROUP.C:1691), matching ranged attack timing.
  Creature runtime and the 1390-assertion action suite both pass after the
  fix. Initial state and Giggler-specific handling remain separately open.

- 2026-09-06: Corrected the Lord Chaos adjacent-retry test oracle from
  east to south. ReDMCSB BASE.C F0029:1765 advances seed 2 to 1988217957
  and 1387506636, giving two-bit values 0 and 3; TIMELINE.C F0252 maps
  the latter to Y+1. Active-state position and C37 destination now pass.
  No gameplay change was needed. Later cross-map teleporter cases fail,
  so the encompassing C006 suite is not yet verified.

- 2026-09-06: M10 C38 projectile test now supplies the complete bounded
  C04/ACTIVE_GROUP/free-C14 fixture and verifies F0207 attack time at tick
  300 (before the orchestrator's final increment). Its projectile receipt
  and timestamp checks pass. The enclosing C006 suite remains failing on
  two later Lord Chaos random-adjacent movement assertions; not a suite PASS.

- 2026-09-06: Reproduced missing live ranged attack timestamp (0 instead
  of tick 28) and connected the M11 F0207 entry to lifecycle XP time per
  GROUP.C:1691. Tests cover successful launch, failed scheduling retaining
  the timestamp, and rejected C04/position/sight routes leaving it unchanged.
  This is ranged M11 evidence; initial state and melee/M10 paths remain open.

- 2026-09-06: Restored the standalone lifecycle probe's repository-relative
  source/include paths and decompressor/FM Towns/reincarnation link inputs.
  Its executable and reports now stay in the selected output directory
  (default .codex-scratch/champion-lifecycle). Missing dungeon media now
  fails K3 instead of passing, and K3 explicitly distinguishes authentic
  header loading from its RAM party fixture. Verified authentic French DOS
  header acceptance and missing-file rejection; three separate legacy
  size/serialization assertions remain failing and are tracked in TODO.

- 2026-09-06: Reviewed F0304-dependent action XP assertions against ReDMCSB
  CHAMPION.C:866-895 and F0328:2170-2183, plus MENU.C F0407/F0412.
  The local action suite passes all 1390 assertions: hidden magic skills
  receive the recent-attack bonus; startup unsigned stale halving precedes
  recent doubling; separate throw awards round independently; parent skills
  receive no temporary XP. The throw-level fixture now starts at 492 so
  the inner eight-point compass award itself reaches 500 before the common
  action tail. This verifies the reviewed cases, not full game parity or
  live attack-timestamp propagation; remaining XP integration work is open.

- 2026-09-06: Original-media restorative casts now verify the exact F0412
  base-XP formula from the independently advanced first RNG sample, and
  exactly one EMIT_SPELL_EFFECT receipt for the correct caster/potion.
  All twenty high/low-skill cases pass (360 casts). This proves base XP
  handoff, not final F0304 map/freshness scaling; those gaps are tracked.

- 2026-09-06: Removed duplicate practice RNG consumption after the M11
  validated-cast/XP handoff. The original Atari test reproduced potion
  power 44 instead of source-expected 50 before the fix. A bounded RAM seed
  search now exercises successful skill-1 casts independently against
  F0412's wisdom threshold, practice draw count and potion power sample.
  All twenty forced-low-skill original-media cases pass; the default twenty
  cases now mix high/low skill and pass alongside three runtime regressions
  (23 tests). Media and flask contents are authentic; skill/RNG fixtures are
  RAM-only. Exact earned XP and the full failure matrix remain open.

- 2026-09-06: Replaced restorative CastSpell API calls with original C108
  mouse press/release. The independent F0027/F0412 oracle exposed an extra
  M10 XP random draw after M11 had already supplied XP; dispatch now skips
  that duplicate. Exact potion power, paid mana and retained spell controls
  pass in twenty original Atari/Amiga cases (360 casts), repeated with V2.1
  selected (720 total). Open Door and action-runtime regressions also pass.
  This covers high-skill input/state, not low-skill double validation or
  final Modern framebuffer parity; those remain open.

- 2026-09-06: DM1 top-row inventory open/switch/close now preserves the
  spell controls, selected caster and paid rune chain (PANEL.C F0355).
  Twenty original Atari/Amiga cases verify five inventory transitions,
  including both press and release, without mana or symbol mutation.
- 2026-09-06: Broader verification at b0043799a passed all thirteen tests:
  original DOS/Atari/Amiga object coverage, DOS PC3.4 native startup, and
  thirty-six CLI/menu launches across six original-media profiles and
  V1/V2.0/V2.1. Both FM Towns languages pass, with JDATA/JDM.EXP provenance
  checked for Japanese. These probes prove loaded-level/mode selection,
  not emulator-equivalent palette, cadence or final pixels.

- 2026-09-06: Corrected F0370/F0408 cast UI lifecycle. A lone power rune
  now reaches F0410's meaningless-spell feedback through mouse, keyboard
  and API, clearing symbols without a refund or practice RNG draw. Successful
  and source-feedback failed DM1 casts retain the caster's spell controls.
  Twenty original-media cases and four focused runtime tests pass (24 total).
  This is input/state evidence, not a final-frame visual parity claim.

- 2026-09-06: Corrected native DM1 F0399 rune charging and modulo-four
  SymbolStep, including fifth-rune replacement. F0412 now uses a separate
  paid-rune validation entry point, retaining legacy callers and serialized
  request layout. Twenty Atari/Amiga original-media cases enforce exact
  rune costs and selected-caster ownership for 360 restorative casts.
  Focused tests cover insufficient-mana rejection, no refund on recant/
  practice failure, and successful casting at zero remaining mana.
  Five additional runtime/legacy magic regressions pass; no emulator or
  final spell-panel pixel parity is claimed.

- 2026-09-06: Restored DM1 spell mouse routing with inventory open.
  PANEL.C:2445 changes the secondary list, not COMMAND.C's primary C100.
  Twenty original-media Atari/Amiga cases now create MON/EE/VI at all six
  powers through rune mouse press/release (360 casts); symbol ownership and
  unchanged non-caster mana are checked. Cast itself still uses the API.
  The strict opt-in rune mana/step oracle exposed separate failures tracked
  in TODO; this result is not mana timing or rendered spell-panel parity.

- 2026-09-06: Audited the compact spell workbench reachability and removed
  the ineffective DM1 caster change and its release claim. The enclosing
  draw guard excludes both DM1 and CSB. Passing inventory/skill tests did
  not prove a DM1 visual fix; the actual source spell renderer needs its
  own rendered evidence.

- 2026-09-06: Reran all twenty original-media inventory/death/consumption
  cases with presentationMode V2.1 using the explicit
  FIRESTAFF_VERIFY_UPSCALED_INVENTORY=1 test option. All pass. This exercises
  the source-layout input/state paths with that mode selected, not the
  separately composed Modern HUD or final upscaled framebuffer parity.

- 2026-09-06: Verified VI's ten-retry exhaustion using source RNG seed 321
  and wound bit 1 with a runtime-created Lo VI in an original flask. The
  wound remains and the final seed matches ten draws; all twenty cases pass.
  RNG state is controlled in RAM, not substituted potion data.

- 2026-09-06: Added failure-only Atari sound-load diagnostics recording
  errno and an independent read from resident original graphics bytes.
  Forty French Atari test repetitions passed without reproducing the
  intermittent failure. This is diagnostic coverage, not a stability fix.

- 2026-09-06: Extended VI's independent wound/final-seed checks to six
  individual wound bits through alternate UseItem; combined wounds retain
  mouth coverage. MON/EE also exercise both routes. Full twenty-case rerun
  passes; an earlier French original-audio setup failure remains tracked.

- 2026-09-06: Fixed VI's premature generation of unused wound-retry random
  values. Both callers now stop generating masks when F0349 would stop.
  Original-flask VI consumption reproduces the old seed mismatch and now
  matches independently computed wound bits and final RNG seed across six
  powers and twenty Atari/Amiga cases. MON/EE do not advance RNG on drinking.

- 2026-09-06: Added spell-created VI health recovery at all six power runes
  with wounds disabled, covering deficit and maximum clamp. The complete
  twenty-case MON/EE/VI matrix passes (360 cast/consume sequences). One
  earlier French Atari run exited without output; three isolated repetitions
  and the full rerun passed. The unexplained early exit remains open.

- 2026-09-06: All 240 MON/EE cast sequences additionally satisfy the
  independent MENU.C F0412 power bound: ordinal*40 through ordinal*40+15.
  This verifies scaling/range, not exact RNG draw identity or ordering.

- 2026-09-06: Extended original-flask spell/consumption coverage to MON
  and EE at all six power runes: 240 creation/consumption sequences across
  twenty Atari/Amiga cases pass. Checks include raw subtype conversion,
  stamina clamp, EE over-maximum diminishing gains and the 900 mana bound
  before reduction. Formula checks use runtime-generated potion power;
  independent RNG/power provenance remains open.

- 2026-09-06: Created MON through OpenSpellPanel/EnterRune/CastSpell (Lo Ya)
  in an original flask, then consumed it through mouth input. Twenty
  Atari/Amiga cases pass subtype creation, source-derived stamina recovery,
  maximum clamp and empty-flask conversion. Party skill/mana/placement are
  controlled RAM fixtures; potion type/power are produced only by runtime
  spell execution. This is not emulator or complete spell parity.

- 2026-09-06: Extended original antivenin tests to require accepted C08
  swallow transport and no generated-marker fallback for both consumption
  routes. All twenty Atari/Amiga cases pass; waveform/timing remains unproven.

- 2026-09-06: Rebuilt and reran the broader thirteen-test original-media
  suite after the consumable changes: PC3.4 native boot, six edition launch
  profiles through CLI/menu in v1/v20/v21, and six original object corpora
  all pass. No missing-media skips. These checks do not prove emulator
  pixel/timing parity or complete gameplay.

- 2026-09-06: Connected successful mouth and alternative consumption to the
  edition-owned C08 swallow sound transport. Twenty original Atari/Amiga
  cases pass, asserting accepted C08 for food and alternative water use and
  no sound request for an empty waterskin. This is transport acceptance,
  not emulator waveform/timing parity. Rebuilt after the RAM build was lost.

- 2026-09-06: Removed non-source skill XP from DM1 alternative potion use
  per PANEL.C F0349. Original antivenin reproduced the XP mutation before
  the fix; twenty Atari/Amiga cases now preserve all recipient lifecycle
  skill records through both consumption routes. Other games are unchanged.

- 2026-09-06: Verified alternative UseItem with original charged waterskins:
  decremented raw charges, water cap, empty rejection, recipient isolation
  and retained equipment object across five Atari/Amiga editions. Twenty
  original-media cases and the live-transaction unit test pass. Controlled
  equipment placement does not prove pickup/load or swallow-sound parity.

- 2026-09-06: Routed DM1 alternative junk consumption through the original
  inventory transaction instead of legacy placeholder amounts. Original-food
  tests also exposed missing raw-record release; both consumption routes now
  mark consumed food free per F0349. Twenty Atari/Amiga cases pass, including
  alternate food amount, recipient isolation, slot removal and raw release.
  Sound and full input/load coverage remain separate open work.

- 2026-09-06: Fixed alternative UseItem antivenin consumption to cancel
  the recipient's pending poison events and counter via F0323. Original
  Atari media reproduced the retained-counter failure before the fix;
  twenty Atari/Amiga cases now cover both mouth and UseItem routes while
  preserving another champion's poison event.

- 2026-09-06: Fixed ROS/KU/DANE/NETA statistic gains to use F0348's
  PC3.4/S1.2+ diminishing returns above 120 and 150 and cap at 170.
  Twenty-four explicit potion/boundary cases pass alongside existing
  consumable tests and twenty original-media regressions. Original
  ROS/KU/DANE/NETA records from five Atari/Amiga editions also pass mouse
  press/release consumption at statistics 151 and 169: reduced gain,
  cap, recipient isolation, empty-flask conversion and retained hand object.
  These RAM-controlled scenarios do not establish emulator or full-game parity.

- 2026-09-06: Expanded the existing live M11 lightning impact regression
  to both party and individual recipient shield. Both reach projectile
  consumption and the expected 86 HP through AdvanceProjectilesOnce;
  the full action/stamina runtime suite passes. This controlled corridor
  fixture does not replace original-media fire-impact parity evidence.

- 2026-09-06: Added independent F0307/F0313/F0321 damage expectations
  to shield-layer tests: fire 202 with body protection versus 239 without,
  magic 118 (body-scale bypass), normal 128. The RNG fire path consumes
  six slot-defense draws. New and two existing projectile tests pass;
  live original-media builder/impact verification remains open.

- 2026-09-06: M10/M11 combat snapshots now retain separate runtime
  body-shield and elemental-subtraction layers. F0733/F0733b use the body
  layer; legacy 76-byte serialization rejects unrepresentable split
  snapshots without writing. Integrated rebuild and 21 targeted tests
  pass. Actual projectile damage comparison remains open.

- 2026-09-06: Completed a static trace of YA shield into both combat
  snapshot builders and documented their conflated body/spell shield
  representation. The repair and damage proof remain open in TODO-dm1;
  this audit does not claim the combat defect is fixed.

- 2026-09-06: Original YA tests now advance every ordinary idle tick
  through C72 expiry while inventory remains open. All twenty cases
  preserve the shield until the due processing tick, then subtract only
  the potion delta from its recipient. Leader and party shields remain
  unchanged in both normal and above-50 diminishing-return cases.

- 2026-09-06: Fixed YA potion ownership: both M11 consumable bridges
  now read/write the recipient's champion shield, not party shield, and
  C72 records that recipient as Priority. Five original editions reproduced
  the wrong owner. Twenty cases now pass, verifying source power/duration,
  reduced gain above 50 defense, unchanged leader/party shields and C72
  owner. Actual expiry and damage-defense integration remain to be tested.

- 2026-09-06: Fixed original C10 antivenin leaving pending poison and
  its counter active after drinking. PANEL.C F0346 now reaches shared
  F0323 cancellation for the displayed inventory owner. All twenty
  original-media cases pass, preserving the other champion's dose,
  counter and pending event byte-for-byte. Events are controlled RAM
  fixtures; the antivenin Things are allocated original media records.

- 2026-09-06: Original allocated C15 water flasks now pass cross-owner
  mouse consumption on five Atari/Amiga editions. All twenty cases prove
  +1600 water to the displayed champion, unchanged leader water, same
  held Thing transformed to C20 empty flask and leader-owned final weight.
  Weight comparison shares F0140; potion status effects remain separate.

- 2026-09-06: Extended original waterskin cases to uncapped +800 water
  from -1024 and rejection of an empty skin while dehydrated. This removes
  the prior capped-only blind spot, where an accidental drink on empty
  could be hidden by the 2048 cap. All twenty cases pass.

- 2026-09-06: Twenty original-media cases now drain a genuinely allocated,
  charged waterskin through mouse press/release into the non-leader's
  inventory mouth. Verified the 2048 water cap, unchanged leader water,
  one charge per click, empty-skin rejection, retained held Thing and
  leader-owned changing weight. Expected weight still shares F0140;
  the capped fixture does not independently prove the uncapped +800 amount.

- 2026-09-06: Final champion death now runs through an actual due C75
  and AdvanceIdleTick in all twenty original-media regressions, rather
  than setting zero HP and calling the death probe. Verified zero HP,
  both party-dead flags, closed inventory, cleared caster input and removal
  of the old and newly rescheduled poison chains. The controlled event
  and one-HP setup are RAM-only; full emulator/death-screen parity remains
  unproven.

- 2026-09-06: The inventory-open regression now injects a C75 into the
  real-media world's timeline and uses AdvanceIdleTick, not direct damage.
  All twenty cases verify attack 128 deals two HP only to its owner,
  keeps inventory open, and queues attack 127 for the processing tick +36
  with the original C75 tag, champion and current map. The later direct
  death dispatch also removes that actual rescheduled event. This does
  not yet prove lethal poison dispatch or emulator visual parity.

- 2026-09-06: Fixed the DM1 inventory overlay incorrectly stopping idle
  simulation. GAMELOOP.C:81-128 changes rendering while inventory is open
  but still applies damage and advances game time. Five original-media
  cases reproduced the pause; all twenty death-owner regressions now pass
  with an ordinary idle tick advancing while the owner panel stays open.
  Other games' overlay policy is unchanged; full damage/timeline and
  Modern presentation sequences still need broader verification.

- 2026-09-06: Reproduced retained C75 events after death on all five
  Atari/Amiga editions. F0319 now removes the dead champion's poison
  events using stable queue compaction, following F0323. All twenty
  death-owner tests pass, checking unrelated payloads and equal-time
  ordering as well as the cleared poison counter. Pending events are
  controlled RAM-only fixtures on original game media, not emulator traces.

- 2026-09-06: Registered twenty original-media death tests covering
  independent leader/caster ownership on five Atari/Amiga editions. All
  pass, including preserved living-caster input and final-death spell
  clearance. Final death now preserves caster selection as F0319 does.
  The preceding 13-test full object/startup regression also passed before
  this final-death-only adjustment; the rebuilt adjustment passed the
  twenty targeted cases. No emulator pixel-parity claim is implied.

- 2026-09-06: F0319 now clears the dead champion's spell input and
  independently transfers magic-caster selection to a survivor, restoring
  that survivor's pending runes instead of retaining the dead UI buffer.
  Five original Atari/Amiga media probes pass in both leader-death and
  non-leader-death variants. This is a direct death-dispatch regression,
  not an emulator or full-timeline parity claim.

- 2026-09-06: Leader-death probes now retain a third distinct original
  weapon in the mouse hand and verify its identity/weight pass to the
  survivor while the dead champion's load becomes zero. All five editions
  pass both leader and non-leader death variants; weight values share F0140.

- 2026-09-06: Reproduced missing survivor direction alignment in five
  original-media leader-death probes. F0319 now applies F0368's direction
  rule to the replacement leader. Both default non-leader death and
  FIRESTAFF_VERIFY_LEADER_DEATH=1 variants pass for all five editions.
  Held-item transfer and full tick scheduling are not covered by this case.

- 2026-09-06: Reproduced stale load 2 after two-object death drops in all
  five Atari/Amiga editions. F0319 now refreshes carried load/hash after
  drop and leader fallback. All five regressions now reach load 0 and
  retain repeat-call stability. Dying-leader held-item transfer remains
  separate from this non-leader death test.

- 2026-09-06: Five original Atari/Amiga death tests now drop two distinct
  original weapons from source backpack 13 and ready hand 0. Floor-chain
  traversal verifies each exactly once and backpack before hand, matching
  G0057/F0318 and F0163's append semantics. All 30 slots and non-compact
  diagnostic layouts remain outside this ordering proof.

- 2026-09-06: Corrected F0318's source-slot/host-slot mismatch: translate
  G0057 C00..C29 through the inventory mapping before reading host slots.
  Build and five original-media death/ownership tests pass. Those currently
  drop one weapon; multi-item list ordering still needs dynamic proof.

- 2026-09-06: Five original Atari/Amiga death probes traverse the current
  square's Thing chain and find the dropped original weapon exactly once
  with the dead champion's cell bits. Bounded traversal rejects cycles.
  Head/link decoding shares the engine helpers; full inventory drop order
  and independent original-runtime comparison remain unverified.

- 2026-09-06: Five original-media death probes verify that the dead owner's
  ready hand is emptied and a second death-handler call leaves the world
  hash and dropped original weapon's next link unchanged. This checks
  repeat-call stability, not independent full floor-chain reachability.

- 2026-09-06: Five original-media tests now invoke the runtime death
  handler after setting the separate inventory owner to zero health.
  Panel closure, cleared owner, handled-death flag and unchanged living
  leader pass. One idle tick did not dispatch death in this fixture;
  the test uses ProbeCheckPartyDeath and does not prove tick timing,
  dropped-item chain integrity or resurrection behavior.

- 2026-09-06: Corrected F0319 inventory-close selection to use G0423's
  owner rather than the leader. Close the chest cache before dropping the
  dead owner's inventory and clear transient eye panels. Build and five
  existing ownership regressions pass; actual death/drop sequence coverage
  is still open and is not proved by these tests.

- 2026-09-06: Corrected the remaining inventory damage-overlay lookup to
  use the displayed inventory owner. Five original Atari/Amiga viewport
  comparisons pass with different leader/inventory damage timers. This
  does not establish independent C016 visual parity or damage timing.

- 2026-09-06: After enabling inventory/leader separation, all 13 broad
  regressions pass without skips: six original object/scroll corpora,
  PC3.4 application startup and six legacy presentation suites covering
  36 CLI/menu launches. This is regression coverage, not full-game parity.

- 2026-09-06: Promoted inventory/leader isolation into the default five
  original-media ownership tests. Normal mouse input opens, switches,
  closes and reopens both inventory owners; every press/release preserves
  the leader and held Thing. All five pass; no opt-in isolation flag remains.

- 2026-09-06: Enabled separate DM1 inventory selection in normal panel
  input. All five previously failing inventory/leader isolation probes now
  pass, as do the default five ownership regressions. Panel close clears
  selection; owner switching closes the old chest before assigning G0423.
  Broader startup/corpus and multi-owner close/reopen checks are pending.

- 2026-09-06: Migrated DM1 top-row redraw/ownership input records to the
  explicit inventory owner; leader name-color selection remains leader-owned.
  Five original-media regressions pass. Independent top-row highlight
  pixel evidence is still required when activating normal panel input.

- 2026-09-06: Five original Atari/Amiga tests now feed an allocated original
  food item to inventory champion 1 while champion 0 leads. Source G0242
  nutrition reaches only the recipient; leader identity, remaining weapon,
  empty mouse hand and final loads are checked after release. Water and
  potion-specific recipient/effect coverage remain open.

- 2026-09-06: Migrated mouth consumption's champion lookup to the explicit
  inventory owner, preserving leader-hand object selection. Build and five
  existing original-media ownership regressions pass. These tests do not
  exercise cross-owner consumption; that verification remains open.

- 2026-09-06: Migrated inventory main rendering and food/water rendering
  to the explicit owner. Five Atari/Amiga tests compare the 224x136 C017
  viewport for the same inventory owner with different leaders. All pass;
  the comparison shares the renderer and is not an emulator pixel oracle.

- 2026-09-06: Migrated empty-hand eye selection and statistics rendering
  to the explicit inventory owner. Five original Atari/Amiga tests pass
  cross-owner eye press/release and invalid-owner rejection. This verifies
  panel activation, not independent pixel comparison of another owner's
  statistics. Normal inventory opening remains on the migration backlog.

- 2026-09-06: Migrated action-hand scroll text selection to the explicit
  inventory owner while retaining leader-hand eye inspection. Five original
  Atari/Amiga tests decode all original scrolls from champion 1's action
  hand with champion 0 still leading. Expected text shares F0509: this
  verifies owner selection, not an independent text-decoder oracle.

- 2026-09-06: Action-hand chest opening and eye-release action-hand lookup
  now use the explicit inventory owner. Five original Atari/Amiga tests
  open a real chest on champion 1 without changing leader 0. The probe
  checks opening only; cross-owner eye release and close-time chain changes
  still need dedicated coverage before activating normal-input ownership.

- 2026-09-06: Migrated inventory slot transactions to the explicit owner
  accessor. Five Atari/Amiga tests exchange distinct original weapons
  between leader hand and another champion's ready hand in both directions,
  checking identities and separate loads on press/release. The owner is
  selected directly by the test; normal panel opening is not migrated yet.

- 2026-09-06: Added a separately validated DM1 inventory-owner ordinal and
  migrated inventory icon lookup. Five original-media tests verify another
  champion's item without changing the leader, invalid-owner rejection,
  and the explicit legacy fallback. Normal input does not set the ordinal
  yet; this is migration infrastructure, not the inventory-isolation fix.

- 2026-09-06: Added an opt-in original-media diagnostic for inventory/leader
  isolation and reproduced the index conflation on all five Atari/Amiga
  editions. Diagnosis is complete; the runtime correction remains in TODO-dm1.

- 2026-09-06: Rebuilt the application after leader fixes. PC3.4 native
  startup passes, plus 36 CLI/menu launches across Atari EN/DE/FR,
  Amiga EN and FM Towns EN/JP in Original/V2.0/V2.1. These establish
  authenticated dungeon handoff and retained presentation mode, not
  complete visual or emulator parity.

- 2026-09-06: Fixed missing direction alignment when selecting a different
  DM1 leader (CLIKCHAM.C F0368:67). All five Atari/Amiga regressions failed
  with deliberately divergent champion facing before the fix, then passed
  two-way keyboard and original-layout mouse selection afterward.

- 2026-09-06: After the leader-selection fixes, all six complete original
  object/scroll corpus tests pass: PC3.4, Atari EN/DE/FR and Amiga EN/HD.
  No media skips; this supplements the five targeted load regressions,
  not full gameplay or emulator parity.

- 2026-09-06: Fixed DM1 leader selection admitting zero-health champions,
  following CLIKCHAM.C F0368:55. Five original Atari/Amiga tests reproduced
  the keyboard defect before the fix and now verify both keyboard and
  mouse rejection without transferring held weight. Health is controlled
  in RAM; this does not verify the complete death/resurrection lifecycle.

- 2026-09-06: Fixed DM1 source-layout champion name clicks opening inventory
  instead of selecting the leader (CLIKCHAM.C F0367). Five Atari/Amiga
  original-media regressions now pass two-way mouse selection, checking
  immediate load transfer on press and stability on release, without
  opening inventory. Modern composed-HUD geometry remains separate.

- 2026-09-06: Reproduced stale held-object load after keyboard leader
  cycling in all five Atari/Amiga editions. Leader selection now publishes
  a refreshed load/hash immediately, following CLIKCHAM.C F0368. All five
  original-media tests pass a two-way keyboard leader switch before the
  floor drop, preserving the second champion's separate inventory weight.
  Direct mouse selection uses the same refresh but needs input-level coverage.

- 2026-09-06: Five original Atari/Amiga floor-drop load regressions now
  retain a distinct original weapon on a second champion. Normal leader
  pickup/drop/release preserves that champion's ready hand and load.
  This checks isolation, not leader switching or cross-champion exchanges.

- 2026-09-06: All five original Atari/Amiga floor-drop load tests now
  verify the explicit release event as well: load remains zero and the
  dropped Thing does not return to the hand. All five tests pass.

## 2026-09-06 — Carried-load transaction refresh

- Before publishing a DM1 transaction's world hash, recompute carried load
  from inventory and the active leader's held Thing using F0140. Open
  chests use live G0425 slots rather than stale linked contents. CSB's
  separately owned runtime is excluded. Invalid weight data prevents a
  partial load publication.
- The previously failing original Atari drop now reaches load 0. Five
  named `dm1_*_floor_drop_load_real` tests pass for Atari EN/DE/FR and
  Amiga EN2.0/HD, checking conserved slot-to-hand weight and its removal
  after a successful normal-input floor drop.
- Multi-champion, full weight-table and every-mutation coverage remain
  open; this corrects the reproduced defect, not all encumbrance parity.

- 2026-09-06: Added an opt-in original-media load diagnostic and reproduced
  stale load after normal Atari floor-drop input. This is diagnosis only,
  not a completed fix; reproduction and remaining work are in TODO-dm1.

- 2026-09-06: Audited original hand/slot load-update ownership against
  M11's direct hand bridge and recorded the missing dynamic verification
  in TODO-dm1. Existing identity tests do not establish load correctness.

- 2026-09-06: Documented the exact local legacy inventory test selection,
  media/skip requirements, oracle dependencies and public CI exclusion in
  `parity-evidence/dm1-legacy-inventory-verification-scope.md`.

## 2026-09-06 — Legacy occupied action-hand exchanges

- Each of the 606 allocated original objects now exchanges with a distinct
  allocated original weapon in the action hand, then exchanges back.
  Tests check both held and slot Thing identity after press and release.
- All five Atari/Amiga editions pass in Original/V2.1 together with the
  full existing all-slot corpus. Controlled resident placement is in RAM;
  no original archive is modified and no substitute objects are generated.
- Scope is occupied action-hand ownership, not occupied equipment-mask
  rejection, full drag gestures, rendering, load accounting or save parity.

## 2026-09-06 — Independent F0141 equipment-oracle indices

- The Atari/Amiga equipment oracle now decodes each object-info index
  directly from the normalized Thing bytes using DUNGEON.C F0141's
  category offsets, rather than calling the runtime index/subtype helper
  to choose the expected G0237 row. The runtime index is also compared
  explicitly to that independently computed value.
- All five original-media tests pass, including the complete all-slot
  placement/rejection corpus. Archive ingestion, dungeon normalization
  and slot coordinates remain shared dependencies; this does not prove
  complete original-runtime parity.

## 2026-09-06 — Legacy equipment-slot acceptance and rejection

- All 606 allocated original object records now visit all 30 inventory
  slots in Original/V2.1. Acceptance is computed from the selected
  archive's G0237 AllowedSlots word and DATA.C G0038:320–350 slot masks,
  independently of the runtime admission helper.
- Accepted placements are picked back up. Rejected placements must leave
  the original Thing in hand and the slot empty. Identity is checked after
  the press and after explicit release in both cases.
- All five Atari/Amiga editions pass: 61,580 input transactions each,
  307,900 total including rejected placements. Source geometry and
  object-to-info indexing remain shared; occupied swaps, drag sequences
  and complete original-runtime parity remain unproven.

## 2026-09-06 — Original legacy equipment-mask verification

- Read G0237 from each selected Atari/Amiga archive's original graphic
  559 into memory. Require exactly one complete table matching the
  source-defined Scroll/Chest/Mon Potion prefix; missing or ambiguous
  matches fail rather than selecting an arbitrary byte sequence.
- DEFS.H:1683–1688 defines the six-byte OBJECT_INFO layout. Its big-endian
  AllowedSlots word is compared against the runtime mask for each of the
  606 allocated original object records per edition. All five editions pass,
  together with the full hand/backpack transfer corpus.
- Object-to-info indexing remains shared. This verifies original mask
  values, not independent type decoding or body-slot input rejection.

## 2026-09-06 — Real-media read-error reporting

- Atari/Amiga media tests no longer convert every fopen failure into a
  missing-data skip. Only an unset/empty path or ENOENT returns 77;
  other open errors report failure and return 1.
- Rebuilt both binaries and verified missing-file and ENOTDIR paths.
  No game media was created, extracted or modified for these checks.

## 2026-09-06 — Legacy original-object hand/backpack corpus

- Extended the five original-media tests beyond scrolls to every allocated
  weapon, armour, scroll, potion, container and junk record (606 per
  edition). Unused records marked by a 0xffff next pointer are excluded.
- Each record visits the two hands and all 17 backpack slots in Original
  and V2.1 through pointer input. Held and resident Thing identity is
  checked after each placement/pickup press and explicit mouse release.
- Atari EN1.2/DE1.2/FR1.3 and Amiga EN2.0/HD each pass 46,056 transfer
  transactions: 230,280 total. Original archives remain unchanged.
- Scope: empty-slot transfers and release idempotence. This does not
  establish body-slot restrictions, occupied swaps, independent slot
  geometry, item pixel parity, save persistence or full gameplay parity.

## 2026-09-06 — Legacy scroll action-hand ownership

- Extended the five Atari/Amiga original-media tests to place and pick up
  each of the 35 original scrolls through action-hand pointer input before
  eye inspection. Both the held Thing and action-hand slot are checked
  after press and after the explicit left-button release API.
- All editions pass in Original/V2.1. This covers 700 transfer transactions
  and their releases without modifying the original archive. Other item
  classes, occupied exchanges and other slots still need equivalent
  original-media coverage on these platforms.

## 2026-09-06 — Legacy inventory border regression coverage

- The real-media Atari/Amiga checks now compare all 30 inventory slot
  borders against the original C033 32-pixel-stride source, cropped to
  18x18 as specified by CHAMDRAW.C F0291. Nontransparent border pixels
  are checked separately from the 16x16 resident icons.
- All five edition tests pass in Original/V2.1. The coordinate resolver
  remains shared; this checks source pixels/cropping, not independent
  layout geometry, transparent backdrop composition or whole-HUD parity.

## 2026-09-06 — Atari/Amiga inventory and scroll rendering

- Original C033 is stored as 32x18 pixels, whereas its visible box is
  18x18. The PC-only size gate had suppressed the inventory overlay.
  CHAMDRAW.C F0291:558–559,655–658 supplies the crop, source stride and
  C12 transparency. The legacy adapter now binds that original crop;
  the PC material gate remains strict and unchanged.
- Legacy scroll Y is a baseline, not a raster top. TEXT.C F0040:413,714
  subtracts four pixels before drawing, now reflected in the renderer.
- Tests initially failed at the undrawn panel on all five original-media
  editions. After correction, Atari EN1.2/DE1.2/FR1.3 and Amiga EN2.0/HD
  each pass 35 scrolls in Original/V2.1 (350 raster checks in total).
- The oracle uses original panel/font assets and independent baseline
  arithmetic. Line counting/font decoding are shared and transparent
  background pixels are retained from the actual frame. This is not a
  substitute for full same-state emulator comparison or full HUD parity.

## 2026-09-06 — PC3.4 scroll text anchor and baseline

- Read the original archive's C696 layout in memory and verified its CRC
  and GRAPHICS.DAT SHA-256 against the recorded source table.
- C560 resolves to (163,86); F0341/F0644 place the first raster row at
  89-floor(7*n/2). The old renderer was one pixel left and three pixels low.
- The independent coordinate oracle failed on all 35 original scrolls
  before the correction. Afterward the entire real-object corpus passes
  in Original/V2.1, together with the scroll-material gate.
- See `parity-evidence/dm1-pc34-scroll-text-position.md`. This proves the
  source/data calculation, not emulator-capture or other-platform parity.

## 2026-09-06 — Source-owned scroll cell background

- Corrected scroll rendering to copy six columns with white background,
  following PANEL.C F0340 and TEXT2.C F0644:133–143. The previous five-column
  transparent renderer contradicted the original PC3.4 no-transparency blit.
- A source-corrected original-media oracle failed on scrolls 10, 22 and 27
  before the fix. The full PC3.4 Original/V2.1 object corpus and targeted
  scroll-material gate pass afterward. Vertical layout and emulator parity
  remain separate verification requirements.

## 2026-09-06 — Non-vacuous scroll font check

- The real-scroll raster test now requires a loaded original font and a
  nonzero ink-pixel count for every tested scroll. Original/V2.1 and the
  complete original-object corpus pass with these guards.

## 2026-09-06 — Original scroll text raster placement

- The PC3.4 scroll eye corpus reconstructs the C023 panel and scroll-font
  ink with a separate character-remapping and pixel-placement loop. Its
  panel-area comparisons pass in Original and V2.1 alongside the full
  object corpus.
- Text layout and M653 pixel decoding remain shared with production. The
  comparison preserves actual pixels behind transparency, so it does not
  independently prove those pixels, font decoding or full emulator parity.

## 2026-09-06 — Original scroll panel border

- Every PC3.4 original scroll eye transaction now compares the visible
  two-pixel C023 outer border with the loaded original panel at its native
  destination. Original and V2.1 pass with the full object corpus.
- This is border/material evidence only: transparent pixels and the inner
  text area are excluded, and glyph parity remains open.

## 2026-09-06 — Original scroll text ownership

- Every original PC3.4 scroll tested through the eye now requires M11's
  decoded source text to match that scroll's own C02 reference with F0341's
  SCROLL/DECODE_EVEN_IF_INVISIBLE flags. Original and V2.1 pass with the
  full original-object corpus.
- This verifies owner/reference selection using the shared text decoder;
  it does not independently validate decompression, localization or glyph
  pixel parity.

## 2026-09-05 — Three-mode legacy launch matrix

- Added V2.0 to the existing Original/V2.1 original-media CLI/menu matrix.
  All 36 launches pass across Atari EN/DE/FR, Amiga EN and FM Towns EN/JP,
  retaining the requested presentation and reaching a loaded dungeon.
- Japanese FM Towns also asserts its own program/graphics fingerprints.
  These checks do not establish full gameplay, animation timing or pixel
  parity, and do not cover every historical edition of these platforms.

## 2026-09-05 — Japanese title media failure classification

- Missing archives skip explicitly, but unreadable existing archives or
  archives without a readable BIN now fail the JDM title test. Verified
  original media passes, an existing non-archive returns 1, and a missing
  path returns 77. No new game data or extracted files were created.

## 2026-09-05 — FM Towns launch and Japanese title evidence

- Rebuilt Firestaff passes the original ZIP CLI/menu English and Japanese
  launch/input matrix, including selected program/graphics hashes and CDDA
  track status. This is not an emulator timing or full-frame comparison.
- The original JDM title-receipt test passes. Its assertions now stay active
  under NDEBUG, and unavailable media returns CTest's skip code 77 instead
  of a false pass. CMake recognizes that skip explicitly.

## 2026-09-05 — Original chest owner transitions

- The original PC3.4 corpus now refreshes the same open chest after each
  pickup, requiring holes to survive, and switches to another chest while
  holding the first resident. It verifies the held Thing, old owner's full
  remaining chain and unchanged next owner's head after close.
- Original and V2.1 pass together with the complete original-object corpus.
  Test placements are restored in memory; save/resume remains out of scope.

- Bound the stripped Japanese FM Towns `JDM.EXP` title path to its unique
  disassembly fingerprints at `0xc428`, recovered rectangle/data owners, and
  exact C12/C13/C14 RGB6 records. The native title presenter now accepts the
  Japanese title only through the real in-memory ZIP/BIN/ISO receipt; it has
  no default/VGA palette fallback. See
  `parity-evidence/dm1_fmtowns_jdm_title_palette_binding.md`.

- Fixed the native English FM Towns title palette handoff. The authenticated
  EDM.EXP P3 load image now supplies the exact C12 PRESENTS and combined C13
  DUNGEON/C14 MASTER RGB6 transactions used at their original title-frame
  boundaries; stale host/PC palettes are no longer allowed. See
  `parity-evidence/dm1_v1_fmtowns_title_palette_transactions.md`.

## 2026-09-04 — F0125–F0127 targeted D0 transactions

- Replaced the class-wide terminal D0 callback pass with three explicitly
  targeted scheduler transactions in ReDMCSB order: D0L, D0R, then D0C.
  Each side square now completes its F0104/F0115/F0113 tail before the next
  square begins; D0C retains its split around F0115 and the final F0113 field.
- The implementation continues to use the mounted PC 3.4 GRAPHICS.DAT
  consumers. No generated bitmap, extracted runtime asset, or second replay
  was introduced.

## 2026-09-04 — Removed broad post-scheduler stairs ownership

- Deleted the remaining broad D3--D1 stairs fallback after square replay.
  The authenticated-plan failure path already returns before viewport
  background composition, so that branch was unreachable; retaining it gave
  F0104 stairs a second, source-invalid ownership path.
- D3--D1 stairs are now exclusively consumed from each owning square's
  authenticated foreground callback using mounted retail GRAPHICS.DAT data.

## 2026-09-04 — F0128-owned F0104 door frames

- Split native centre and side door-frame material out of F0111 into the
  scheduler's explicit F0104 door-frame callback phase. The live order is now
  F0108, DOORPASS1, frame, optional F0110, F0111 panel, DOORPASS2.
- F0111 no longer redraws frame pixels. Open doors retain their frames, and
  the same source plan covers normal side, centre, and D3L2/D3R2 routes. The
  real PC 3.4 HoC probe requires separate frame and panel receipts.

- Modern temporal post-processing now applies movement blur, phosphor
  persistence, and the next-frame history snapshot in one full-resolution
  traversal. The operation order and idle-frame history semantics are
  unchanged, while the all-effects path no longer performs three separate
  high-resolution memory passes per presented frame. Original mode never
  enters this optional filter path.

## 2026-09-04 — F0128-owned F0110 door-button routes

- Added an explicit F0110 scheduler step only to the four ReDMCSB call sites:
  F0117 D3R and the centre F0118/F0121/F0124 routes. The callback consumes it
  between the plan's frame and F0111 steps; D3L, D2L/D2R and D1L/D1R remain
  source-authentic no-button-call routes.
- Deleted the direct D3R and centre button replay. The real PC 3.4 HoC probe
  finds retail map 0 door `(1,2)` from party `(0,2)` facing east and proves
  one callback-owned F0108, DOORPASS1, F0110 and F0111 step in that order.

## 2026-09-04 — Door-front F0108 source boundary

- Split door-front floor ornaments out of the generic post-door foreground
  phase. Their authenticated scheduler step now rasterizes before
  `DOORPASS1`, followed by the source frame/F0111/DOORPASS2 transaction.
  Corridor, pit and stair F0108 steps remain in their ordinary plan-ordered
  foreground path; no primitive-class batch or second ornament draw exists.
- The real PC 3.4 HoC test finds an unmodified retail door and requires one
  pre-door F0108 callback receipt before accepting its DOORPASS1 and F0111
  receipts. F0113 remains owned by the same square after its final F0115
  consumer.

## 2026-09-04 — F0128-owned F0107 ornament projections

- Moved the authenticated 13-row D3--D1 wall-ornament family into the
  per-square callback. D3/D2 side routes consume their side-facing F0107
  projection followed by their front-facing projection; centre and D1 routes
  consume their sole projection. The three broad hand-written ornament
  replay calls are gone.
- Corrected the scheduler's F0107 cardinality from an unconditional pair to
  the exact ReDMCSB function bodies: two calls only for D3/D2 normal side
  squares, one for outer, centre, and D1 walls. The real PC 3.4 HoC gate now
  requires callback-owned F0107 material alongside wall, D0, and foreground
  work. F0676/F0677 outer walls and F0122/F0123 D1 side walls now also ignore
  the F0107 return exactly as source does, preventing a false alcove Thing
  pass on routes that immediately return. MEDIA720 D3L2/D3R2 now use the
  separately authenticated item-696 C1004 layout anchors; they do not index
  or infer nonexistent rows from the legacy 13-row G0205 source table.

## 2026-09-04 — F0128-owned F0111 door transactions

- Moved every D3--D1 F0111 door transaction from the hand-written viewport
  replay into the authenticated per-square scheduler callback. Center, side,
  and exceptional D3L2/D3R2 routes now consume their native frame, panel,
  ornament, mask, flip and opening-state material only when the owning plan
  span emits `F0111_DOOR`; no duplicate F0111 raster path remains.
- Preserved F0110 exactly where ReDMCSB places it before F0111, including the
  exceptional D3R button; it is now owned by its explicit scheduler step.
  The real PC 3.4 HoC runtime test searches the
  unmodified mounted dungeon for a door and now requires both `DOORPASS1` and
  F0111 callback receipts from that original square.

## 2026-09-04 — PC 3.4 SND3 event-table source closure

- Replaced the guessed priority, distance and period fields in the 35-entry
  DM1 sound table with the exact ReDMCSB I34E `DATA.C` MEDIA719/MEDIA712
  rows. This includes the distinct period for entrance-door event 3 and the
  source periods for party damage, War Cry, Blow Horn and movement sounds.
- The real-media gate reads `DATA/GRAPHICS.DAT` directly inside the supplied
  PC 3.4 ZIP, proves every event maps to its source `SND3` item, and decodes
  all 35 event aliases from the authentic 33-sample bank at 6000 Hz. Invalid
  host emission indices now fail closed instead of entering the audio route.
  No game-data member is extracted and no procedural sound is accepted as
  proof.

## 2026-09-03 — Real-media startup regression audit

- Re-ran the native direct-CLI and start-menu matrix against the staged
  original media. PC DOS 3.4; DOS English and French; Atari ST English,
  German, French and nested archive routes; Amiga HD and v2.0; and FM Towns
  all reached their intended native handoff in memory. The French RAR 2.0
  package retained its explicit unsupported-format diagnostic rather than a
  false missing-media result.

## 2026-08-30 — Amiga v2.0 original save-disk provenance

- The startup menu's Continue entry and direct CLI `--save` now accept the
  authenticated `ZIP → ZIP → ADF → DMGAMEG.DAT` path. M12 validates the
  actual Amiga F0435 envelope in RAM, and M11 routes the virtual path straight
  to the format-specific loader instead of attempting `fopen`. The direct
  Amiga boot probe resumes the real save at tick 292 with no media extraction.
- Added an in-memory receipt for the ordinary save disk retained inside the
  supplied Amiga v2.0 preservation ZIP. The selected ZIP → ZIP → ADF is
  SHA-256 `5679f789655ba3f53f6275137fc80f59eb798b03b88f801e260aed352b6709c9`
  and contains the original `DMGAMEG.DAT` and `DMGAMEG.BAK`, each 49,002
  bytes; no member is written to disk.
- Its primary header verifies as a ReDMCSB-compatible original save family
  (format 5, platform 3, dungeon 10) with a valid header checksum. This
  proves real saved-session material is present, while correctly keeping
  framebuffer/Copper-palette evidence capture-gated.

## 2026-08-30 — Native Amiga RGB4 palette producer

- Recovered the exact dynamic producer from the supplied English Amiga v2.0
  `dm` program without extracting the ADF: the real executable has one
  producer at `0x14306`, copies the caller source table to its work table,
  changes each RGB4 component by one or two, and invokes the Copper-list
  builder through the original `0x14434 → 0x14140` call.
- Added a native, source-gated eight-frame implementation. It accepts only
  verified caller-owned 16-word Amiga RGB4 tables, never invents a palette,
  and is regression checked against the original executable's in-memory
  control flow.

Reviewed 2026-08-29. Completed work only.

- The supplied Amiga 2.0 ZIP→ADF `graphics.dat` receipt now decodes an
  authenticated big-endian IMG1 record into original 4-bit palette indices
  in memory. The Amiga wrapper selects the legacy decoder's big-endian path
  explicitly, preventing an FM Towns/PC byte-order fallback.
- With that original ZIP→ZIP→ADF source present, the Amiga graphics test no
  longer builds a structurally valid replacement `GRAPHICS.DAT`. Positive
  decode and format coverage comes only from the authenticated ADF member;
  compact malformed-header checks remain solely as rejection boundaries.
- The supplied FM Towns ZIP now has a RAM-only CDDA payload receipt. It
  follows the source CUE's first audio index from the MODE1/2048 data region
  into the shared raw-audio BIN, validates every track interval, observes
  PCM in music tracks, and proves documented track 20 silence.
- The supplied FM Towns ZIP also supplies the TMenu input receipt directly:
  Firestaff follows ZIP→CUE→BIN→ISO9660 to `TMENU.EXP` in RAM and validates
  the Phar Lap header plus original poll, initialization, and TBIOS entry
  bytes used by the native input schema.
- The supplied DM1 Amiga 2.0 preservation chain now has a direct real-media
  graphics-format receipt. `test_dm1_v1_amiga_graphics_dat` reads the
  selected ZIP → ZIP → ADF `graphics.dat` member in RAM through the native
  AmigaDOS OFS reader, validates the actual 575-entry Amiga layout, and
  identifies it as the known English 2.0 format. It never copies game data
  to disk. Rendering/pixel comparison remains separate active work.
- The real Amiga ZIP → ZIP → ADF and Atari ZIP → ZIP → STX start-menu paths
  now publish their admitted source decoder (`IMG2` and `DMCSB1` respectively)
  only after the original graphics and dungeon pair have both bound.
- The authentic PC DOS 3.4 ZIP start-menu path likewise publishes its admitted
  `IMG3` source decoder only after its original graphics and dungeon pair bind.
- The supplied DOS-EN archive's nested lowercase `dungeon-master/dmaster/DATA`
  layout is now covered independently.  It binds the same authenticated PC
  3.4 graphics/dungeon pair and reaches native CLI, menu, and movement without
  unpacking the original archive.
- The manually unpacked authentic French PC DOS `EUDATA` route now receives the
  same direct start-menu `IMG3` handoff check; its unsupported RAR 2.0 wrapper
  remains a separate diagnostic boundary.
- The authentic German Atari ST 1.2 and French Atari ST 1.3 packages each now
  require their direct start-menu `DMCSB1` handoff before their existing native
  movement assertions run.
- The Amiga 2.0 preservation package now has its own real-media CTest. It
  verifies the exact ZIP → original ZIP → ADF selection, the `IMG2` handoff,
  and a post-menu native movement result rather than relying on the separate
  HD package's coverage.
- The supplied Atari preservation collection now selects only its `[!]`
  original member (`ZIP → ZIP → STX`) and reads its `GRAPHICS.DAT` and the
  release-specific `DUNGEON.DAT` identity entirely in RAM. Direct CLI, the
  startup menu and a native movement probe are covered by real-media CTests;
  cracked sibling images are never admitted.

- PC DOS 3.4 authentic archive startup reaches native DM1 runtime with a
  hash-verified real-media regression.
- M12 resolves the authenticated PC 3.4 data owner and production retains
  fail-closed behavior when required source data is absent.
- DM1 Amiga 2.0 English supplied as ZIP → ZIP → ADF is hash-verified and
  read entirely in RAM. Both direct CLI launch and the startup-menu route
  reach the bounded native runtime without extracting game data to disk.
- The supplied Amiga HD package (preservation ZIP → original HD ZIP → ADF)
  is admitted using the same authenticated Amiga 2.0 graphics/dungeon pair
  and reaches native runtime through direct CLI and the startup menu entirely
  in memory.
- Atari ST original media is source-locked and read in RAM: the supplied
  English 1.0a/1.2, German 1.2 and French 1.3 variants reach native runtime
  through direct CLI and start menu. The German 1.2 protected STX uses the
  verified image identity `0eff1c902ea155f19e4a177bb2ccac7d`, graphics hash
  `2bdc5f431f84c0ece738f54dbd787c3b` and dungeon hash
  `cea11d6e9f7e1698fc95329fe3fb0899`.
- The supplied FM Towns JA/EN archive is verified through both direct CLI
  and start menu, reaching `dm1-runtime` without media extraction.  The
  boot receipt requires the source-bound `TMENU.INF` selection and selected
  `EDM.EXP`/`JDM.EXP` MD5, rather than promoting generic DM1 movement as a
  native FM Towns handoff.
- The same original FM Towns ZIP now verifies the complete public input
  matrix from independent native sessions: forward, backward, turn left,
  turn right, both strafes, and action.  Every check follows
  ZIP → CUE → BIN → ISO9660 → TMENU → `EDM.EXP` in memory and asserts the
  observed initial runtime position, level ownership, and CDDA title track.
- The DM1 V2 movement/viewport regression now reads the canonical PC 3.4
  `DATA/DUNGEON.DAT` directly from its original ZIP in RAM. It no longer
  depends on an extracted corpus for its positive dungeon decode path, and
  the verified raw-map composition is used as the real-data evidence.
- The supplied Amiga HD preservation ZIP now verifies the complete first
  input matrix from independent original ZIP → ZIP → ADF sessions. Forward,
  backward, both turns, both strafes and action all retain the native runtime
  and observed source party state without a generated save or map.
- The English Atari ST v1.2 preservation chain now verifies the same complete
  first input matrix through fresh native ZIP → ZIP → STX sessions. The
  expected party states are observed from original media; no disk image or
  dungeon replacement is synthesized.
- The canonical PC DOS 3.4 ZIP now also verifies the complete initial input
  matrix through fresh native archive sessions. Its authenticated IMG3 title,
  dungeon and party state are retained in memory for every direction, strafe
  and action check; no extracted fixture or generated save is used.
- Corrected the four authentic PC34, Amiga HD, Atari ST and FM Towns input
  matrices: DOWN at the initial party position leaves the party in place, and
  the earlier expectation of entering (1,2) was false. PC34's original
  DUNGEON.DAT identifies (1,2) as a door. Added an UP-then-DOWN sequence to
  prove backward movement from the open neighboring tile. All four complete
  original-media CLI/start-menu tests pass, including FM Towns English and
  Japanese routes.
- The complete PC34 `F0381_MENUS_PrintMessageAfterReplacements` producer set is
  now closed. ReDMCSB `MENU.C` has exactly two calls for `C005_ACTION_FLIP`;
  the bounded F0407 plan owns their exact HEADS/TAILS source strings, rejects
  values outside `M005_RANDOM(2)`, and passes the selected msgid through the
  DM1 translation domain into the cyan C015 message area with the original
  70-tick lifetime. Both outcomes, Swedish translations, the live M11 action
  tail, and the original PC 3.4 in-memory media identity are regression-gated.
- Original-mode C015 presentation is Unicode-capable without replacing its
  preservation font. ASCII cells still come from hash-identified PC34 M653;
  translated Latin glyphs are decoded once per UTF-8 codepoint into the same
  six-pixel TEXT.C advance. A real in-memory PC 3.4 ZIP regression combines
  the retail GRAPHICS.DAT/M653 owner with Swedish U+00C5 and proves its exact
  raster and single-cell placement on the bottom C015 row.
- Original-mode wall inscriptions now have the same bounded final-presentation
  boundary. F0168's packed TextString span, decoded glyph bytes, hashes and
  M648 raster receipt remain untouched and are always the fallback. A
  media-and-index-qualified gettext key may replace only the final readable
  text; supported UTF-8 Latin glyphs occupy centered 8x8 cells while ASCII
  continues to come from retail M648, using M648's own opaque palette index.
  The canonical PC 3.4 ZIP test visits all 56 visible inscriptions, then proves
  TextString 4 `HALL OF / CHAMPIONS` as Swedish `HJÄLTARNAS / SAL`, including
  the exact U+00C4 raster and retained original material receipt.
- The DM1 V2 side-by-side viewport comparison now accepts the decoded
  original PC 3.4 dungeon state and renders its actual initial composition
  into both lanes. The real-data viewport regression no longer promotes the
  old hard-coded entry fixture as positive composition evidence.
- `dm1_v2_side_by_side_seed_pc34` now uses that same native in-memory ZIP
  path for every positive lane, layout, RGBA export, and region comparison.
  It skips when the optional local PC 3.4 archive is absent instead of
  silently falling back to a hard-coded dungeon fixture.
- `dm1_v2_v1_v2_side_by_side_seed_pc34` now independently reads the original
  PC 3.4 ZIP member in RAM and verifies V1/V2 disabled-presentation framebuffer
  parity at the authentic entry coordinates in all four directions. It no
  longer uses the legacy entry-state fixture for positive pixel evidence. The
  fixture implementation and its data-free V2 screenshot probes were removed,
  so this family has no synthetic-dungeon fallback.
- The supplied authentic French DOS `DMSAVE.DAT` and `DMSAVE.BAK` (48,561
  bytes each; SHA-256 `494d081ee5175b2dccc900d5ea3f25230c8bb3b0f20828d311b8fc5bdfb82d21`
  and `a760234408bf27946b1586ecf396be72e648bd8f3d18abee90a18c2c7e94421f`)
  now pass a native backed-save roundtrip. Each source save is loaded through
  F0435 against its supplied original French `EUDATA`, staged through F0433,
  exported, reloaded through F0435, and checked for party, C03/C04 timeline,
  active-group and dungeon ownership preservation. No save fixture is used.
- DM1 PC 3.4 F0446 endgame cadence now follows `ENDGAME.C`: every ordered
  victory-message F0445 redraw owns its immediately following 780-tick wait,
  and the final 600-tick wait runs only after the last message. These waits
  freeze gameplay time. Victory music fails closed unless the selected
  installation's authentic `SONG.DAT` is admitted, and the victory path keeps
  restart disabled exactly as F0446 requires. A focused runtime test locks the
  event/delay order and the 780 + 780 + 600 total.
- The authenticated PC 3.4 F0444 victory presentation now has distinct
  source-ordered phases: champion mirrors/portraits wait for input, accepted
  input starts authentic SONG.DAT C3 and C006 `THE END`, the 300-tick hold
  freezes gameplay time, and the victory route then presents authentic C005
  credits. All phases own the full logical screen, and missing F0444 material
  or SONG.DAT fails closed instead of selecting synthetic presentation.
- The separate PC 3.4 F0444 restart request no longer escapes to a generic
  host relaunch. It invokes the native F0435-compatible quick-load consumer
  in place: a valid admitted save clears the terminal/death state and resumes
  the restored world, while a failed load clears the request and returns to
  C3/C006 `THE END` for the source 300-tick hold using retained authenticated
  endgame material. If that material is unavailable the failure path stops
  closed. Focused decisions cover load success, load failure/re-entry, and
  missing-material rejection.
- M11 DM1 status/readout localization now has an explicit extraction
  boundary. Six live pickup/drop/spell literals are marked as DM1-owned,
  included in the 578-entry template, and translated into Swedish. The CI
  gate checks catalog presence, nonblank Swedish coverage, and active-game
  domain dispatch so shared CSB/DM2/Nexus/Theron literals cannot inflate the
  DM1 completion number.
- The next explicit M11 localization group covers the source-locked DM1
  CLIKVIEW.C fountain path: `FOUNTAIN`, `DRANK WATER`, `CONTAINER FILLED`,
  and `FLASK FILLED WITH WATER`. All four runtime literals are marker-gated,
  Swedish-translated, and included in the now 581-entry DM1 template without
  importing shared-file strings owned only by another game.
- The shared required-file catalog retains the verified Amiga 2.0
  `DUNGEON.DAT` identity alongside the Atari additions.  The post-scan
  recovery now republishes a selected ZIP → ZIP → ADF source owner before
  calculating availability, so an Atari preservation scan cannot make a
  valid Amiga launch unavailable.

## DM1 PC 3.4 MEDIA720 outer-D3 wall ornaments

- Recovered all sixteen authentic D3L2/D3R2 layout records directly from
  real `GRAPHICS.DAT` item 696 and wired them into F0128's per-square F0107
  callbacks. The native route preserves record alignment types, C30/C14
  scaling, D3 palette mapping, C10 transparency, and D3R2 horizontal flip.
- Ruled out item 558 rather than guessing from D3L/D3R: the admitted PC 3.4
  file has SHA256 `2c3aa836925c64c09402bafb03c645932bd03c4f003ad9a86542383b078ecf8e`;
  entry 558 starts at `0x25eed`, is 38 bytes compressed/decompressed, has a
  16x7 header, and hashes to
  `df28c5d26e9a7b87903ac817a21675c65ad52216e5deede4148f5286f4223e23`.
- Corrected Hall of Champions mirror admission for the source-owned outer
  D3 records. Internal view indices 13/14 now admit authentic C127 mirrors
  and consume base ornament C345 at the item-696 anchors; they are no longer
  suppressed as invalid aliases of G0205 rows 0/1. The real PC 3.4 archive
  regression covers all 15 matching mirror placements without fixtures.

## DM1 FM Towns Japanese native ZIP start

- Added an explicit `--dm1-fmtowns-ja` selection backed by the canonical
  FM Towns retail disc identities. The native in-memory route now selects
  TMENU -> `JDM.EXP`, reports its exact executable and Japanese GRAPHICS MD5,
  applies the recovered JDM title/palette owners, and reaches the runtime.
- Added the source-specific F20J `JDATA/DUNGEON.DAT` reader. The authentic
  33,931-byte Japanese file ends exactly after raw map data and has no F0434
  checksum trailer; all ordinary dungeon and save readers remain strictly
  checksum-validating. Real-media tests prove both the rejection boundary
  and successful 14-map Japanese materialization without extracting to disk.
# Local PC34 spell-panel background evidence (2026-09-06)

- Original Atari English, German and French archive tests passed with new
  source geometry assertions: C009 96x33 and C011 96x36. These establish
  required legacy bitmap dimensions, not the pending legacy compositor's
  pixel parity. Existing names, source sounds, scroll and object interaction
  checks in those three tests also passed without skips (111.14 seconds).
- Expanded successful-cast pixel/XP checks to six cases across Original,
  V2.0 and V2.1. The 38-test action/spell regression selection passed,
  including action stamina and source-route checks; two obsolete textual
  assertions were corrected to match I34 C009-only painting and VGA XOR4.
- The F0344/F0658 aggregate describes source-font rune zones rather than
  C011 bitmap copies. Its direct positive/negative test and original I34E
  archive gate both passed. This aggregate is not a full paint sequence
  and currently has no live production caller.
- The live effect, command ordering, input admission and capture lifecycle
  now bind C009 plus the original font, without a C011 companion. Original
  C101-C108 click-zone identities are unchanged. Legacy companion/count
  proofs are rejected in the focused negative tests.
- A successful Mon Oh Ir Ra cast now renders the same C013 pixels as the
  original-data panel at identical state. The original I34E test covers
  both recent-attack XP branches on separate source ticks. Its new render
  assertion exposed a cooldown mistakenly selecting an unopened action
  menu; MENU.C:778-797,2036-2039 supports retaining the icon path when
  G0506 is zero. Fourteen focused tests passed, including both original-media
  tests, without skips. This does not establish every cast/failure path.
- ReDMCSB CASTER.C:75-98 (I34) draws C009 without legacy C011 copies.
  The native painter now places the authentic 87x25 image at (233,50),
  retaining the full C013 click rectangle above it.
- `m11_dm1_spell_panel_real` passed against the original DOS 3.4 English
  archive: all pixels in C013 (87x33), four casters, sparse living slots,
  and Original/V2.0/V2.1 modes (24 cases), with original bitmap/font data.
  This proves the tested static panel, not spell-effect receipt integration,
  other editions, emulator parity or full-game completion. Publication is
  pending the integration and edition-routing work recorded in TODO-dm1.md.
# F0412 potion practice boundary regression (2026-09-06)

## F0209 wander movement gate

- Added eight blocked-move cases (four directions, terrain versus occupied
  destination) asserting no unlink/link and preserved active/event source
  coordinates. The teleporter/pit test passes with this added matrix.

- Added nonserialized group prior-square/time history shared by M10/M11,
  initialized at admission and source-row publication, retained through
  compaction and cleared at retirement/staged map replacement. History reads
  preserve unrelated context. Invalid coordinates fail before publication.
  Re-admission replaces old history for the same C04. Two dispatched C29/C37
  moves verify successive prior coordinates and timestamps in bounded RAM.
- The two-move regression exposed two additional defects: physical movement
  used creature facing instead of the chosen direction, and blocked retries
  published the rejected destination as active/event position. Corrected
  both. Preserved SourceCount as storage capacity, correcting the earlier
  retirement patch's live-count interpretation. Teleporter/pit 19-case gate,
  packed-direction runtime test, group bundle and 19 explosion/original-media
  CTests pass. This is not full original-emulator movement timing parity.

- Fixed active-row retirement to compact direction/home sidecars together
  with creatureAI, clear retired tail data and update the admitted source
  count. The last-group death regression failed before the fix. Added a
  neighboring-row sentinel regression through the real explosion death
  path; it verifies retained identity, direction/home data and cleared tail.
  All 14 explosion/group CTests pass. The sentinel is a bounded ownership
  fixture, not a second naturally loaded creature or emulator capture.

- Reconciled stale packed-direction runtime fixtures with PROJEXPL.C
  F0219:720-739: source C14 projectiles pass Fluxcage, and wall-impact
  explosions are published on the source square, not inside the wall.
  Failed explosion publication compacts the remaining square-head array;
  its surviving head is index zero. Corrected these assertions without
  changing production collision logic. Both packed-direction and C38
  projectile-aftermath runtime CTests pass, including drift/full-pool cases.

- Verified the prior-square admission rule with seeds 6 and 7: both select
  west, but only the zero two-bit prior-square sample admits returning
  west; nonzero falls back north. Both consume exactly one additional
  admission draw (GROUP.C:2164-2171). AI test: 2520 passed checks. Confirmed
  production dispatcher callers in the M10 orchestrator and M11 game view;
  this caller audit is not a full runtime movement-capture assertion.

- Corrected the ordinary C37 stationary look-around path to consume the
  admission draw before the smell-distance test, then a separate direction
  draw when last-move timing permits (GROUP.C:2217-2222). The seed-1
  regression previously failed facing and final-state checks; the rebuilt
  AI test passes all 2512 checks after correction. Negative reaction events
  and original emulator traces are not covered by this C37 fixture.

- Added four blocked-direction regressions for zero through three walls.
  A fixed source seed chooses west; fallback visits north, east and south
  in that order without extra direction draws (GROUP.C:2155,2199). All
  four cases retain the same final stream state. The rebuilt AI test now
  reports 2509 passed checks. Prior-square rejection, fully blocked groups
  and original-capture movement timing are outside these four cases.

- Corrected the inverted random-movement condition in the DM1 behavior
  dispatcher: GROUP.C:2153 moves on a nonzero one-bit sample. Two source-seed
  regressions (1: stay, 6: move) both fail before the correction and pass
  afterward. The complete creature behavior test reports 2493 passed checks,
  zero failures. This covers the decision in bounded RAM, not full C37
  scheduling, look-around RNG, CSB bridge behavior or emulator parity.

- Expanded post-fix verification: spell lookup, spell duration, potion
  power, spell-casting receipt and tick-source-ownership tests all pass
  after rebuilding their five targets. Added literal BASE.C seed-1 sample
  and second-state anchors to avoid relying solely on the runtime RNG helper
  when calculating the failure-path oracle.

- M10 now rejects unknown spell-table indices before consuming the XP RNG
  sample, following MENU.C F0412:1816-1826. Added a seed-preservation
  regression: it fails on the previous implementation and passes after
  moving the sample after lookup. Both focused F0412 tests and five DOS
  original-media C15 integration tests pass; unknown-command presentation
  is not claimed as original UI parity by this fixture.

- Audited M11_GameView_CastSpell: XP uses F0732(8), and paid validation
  uses F0732(128) with immediate first-failure return before flask admission.
  Added a low-skill M10 handoff regression with HAS_SPELL_XP: exactly one
  potion-power draw, no repeated XP/practice samples, unchanged supplied XP
  (420), and matching decoded/raw C08 mutation. Focused CTest passes.
  This is a source audit plus command-boundary fixture, not an original
  UI/input capture of the complete M11 path.

- Corrected M10 F0412 XP/practice samples from raw state to `state >> 8`,
  matching BASE.C F0027:1688-1695 and DEFS.H M003. The existing multiplier
  0xBB40E62D is correct for that game routine; CEDT002 is not its replacement.
  Both focused F0412 tests and all five original DOS C15 integration cases
  pass after rebuilding their targets. Updated stream expectations retain
  first/ninth failure, all-nine-pass flask gating, and raw potion mutation.

- Extended the runtime fixture with nine passing practice draws: absent
  flask consumes no potion sample or XP; a C08 flask in hand consumes one
  additional sample and updates decoded and raw potion type/power. Focused
  CTest passes. This verifies current-stream ordering and RAM mutation only;
  original execution trace comparisons remain in TODO.

- Corrected the failure-XP fixture's Wisdom Potion table index from 16
  (Stamina Potion) to 17. Added source-shaped receipt checks for nine
  successful threshold-equality probes (115), independent potion power
  masking (0xffff produces Mon power 255), and ninth-probe rejection at 116.
  Reference: ReDMCSB MENU.C F0412:1837,1853. The focused
  `test_dm1_v1_f0412_failure_xp_pc34_compat` passes. This is bounded
  source-contract evidence, not original emulator or complete RNG-stream parity.

- Fixed a normal M12 → M11 DM1 Atari ST launch stall. The Atari title path
  already renders authenticated GRAPHICS.DAT C001, but then recursively
  searched for optional PC/F20 TITLE.DAT provenance. Skipping that irrelevant
  scan for Atari follows ReDMCSB STARTUP1.C:160-170 and TITLE.C:309-409.
  A real Atari STX title reaches `dm1-runtime` in the normal start-menu path,
  loads level 0 and accepts turn/movement input; a 60-second menu launch
  completes in under seven seconds. This verifies that authentic launch
  route and its gameplay receipt, not all Atari campaigns or editions.

- Preserved the selected DM1 data root in M12→M11 launch handoff when the
  authenticated files use the canonical `<data-root>/dm1/GRAPHICS.DAT` layout.
  The version scanner had replaced the root with the inner `dm1` directory,
  causing four data-directory cache-invalidation contract assertions to fail,
  including saved game-leaf promotion and symlink roots. A narrow normalization
  now applies only when the matched asset directory is exactly one level below
  the selected root; explicit DM1 leaf paths, other layouts, and virtual
  archives retain their own owner. The focused cache-invalidation regression
  and the `firestaff` target build pass. Its synthetic hash fixtures exercise
  path ownership only; original-media runtime behavior was not exercised.
  Follow-up original-media verification: `dm1_v1_pc34_native_cli_boot` passes
  with the retail DOS EN 3.4 ZIP through CLI, start-menu launch, and native
  runtime input. The same shared-path change leaves the CSB FM Towns RAR and
  DM2 Mac retail CLI/start-menu regressions passing.

- Added a PC 3.4 original-media combat regression from Hall of Champions
  recruitment through the first door. Production inputs reach map 1 at
  `(6,1)` facing south with champion HP 47 and original group thing `0x10a9`
  at `(6,2)`; the occupied square blocks forward movement. Four action-row
  attacks use original action indices `6,7,8`. Group `0x10a9` remains after
  the first three rounds and disappears after the fourth. Forward movement
  then reaches `(6,2)` and `(6,3)`; the next wall blocks it. The group's
  original possession slot is `0xfffe`, so this test makes no loot claim.
  Focused real-media CTest `m11_dm1_pc34_first_monster_combat_real` passes.
  This verifies the Firestaff runtime route with retail media, not XP,
  attack-roll parity, or an original-executable capture.
# 2026-10-10 — Amiga 3.6 DM1 direct runtime route

- ReDMCSB `STARTUP1.C` calls F0437 before the platform startup path, while the
  available F0437 title and F0441 entrance receipts are A20/PC34-specific.
  Previously the M12 selected-launch router sent authentic Amiga 3.6 media
  through the PC34 transaction, which rejected its native virtual ADF.
- The selected DM1 Amiga 3.6 edition now uses the authenticated generic
  runtime route. The boot-probe exception is limited to the original
  `GRAPHICS.DAT` MD5 `7f9458e4a3972d06e649a6fa85a7f34b`; other DM1 editions
  retain the existing source-visible intro requirement. The receipt reports
  `dm1-runtime-direct` and marks the intro as bypassed.
- Repacked only the original ADF from the existing archival 7z into
  `Dungeon-Master_Amiga_36.zip` under the external user data directory; no game
  data was added to the repository. `dm1_v1_amiga36_original_media_cli_boot`
  passes for both `--game dm1 --platform amiga` and the start-menu route with
  that ZIP. It checks the authentic asset hash, English/French/German dungeon
  selection, the authenticated F0441 handoff, all 64 two-pixel entrance-door
  steps, and the first runtime party position. The M12 route also confirms a
  fresh Return press reaches the runtime after launch input is drained.
- Amiga 3.6 F0437 title playback, original-frame and audio alignment, viewport
  parity, and native HiDPI behavior remain unverified in TODO.

- 2026-10-15: Final offline-selection verification passed on the exact built binary: full original-media CLI startup suite (214.31 s), both targeted CTest cases (26.02 s), and translation catalog consistency check. Physical volume unmount and macOS permission-dialog interaction remain separate manual checks.

- 2026-10-15: Fixed implicit `--boot-probe` ZIP admission. Reproduced rejection of authentic PC 3.4 default-root media before the fix; both offline preference cases now prove the exact original graphics MD5/member owner and loaded runtime, plus ordinary accepted movement. Full original-media startup diagnostics suite passed (213.97 s), including DM1/CSB/DM2 defaults, mixed DM2 platform selections and unsupported PC-98 rejection. Incremental build, shell syntax, catalog consistency and redacted Gitleaks checks passed. No visual-parity claim.

- 2026-10-15: Reproduced and fixed installation guidance overwritten after empty folder selection, in both synchronous and asynchronous completion. Original-media dialog regression now passes both empty cases followed by authenticated PC34 selection/persistence. Access-denied and missing-selected-root CTest cases passed (2/2, 25.70 s); catalog consistency and incremental build passed. Callback delivery is tested; native OS dialog presentation is not claimed.

- 2026-10-15: Fixed late cancellation of a completed-but-unpublished folder scan. A semaphore-gated real worker regression reproduced five failures before the fix (cancellation result, runtime root, selected directory and persisted configuration); it now passes, including an optional authenticated PC34 original-archive initial collection and runtime-owner preservation. Empty-folder guidance expectation is updated. The separate original-media dialog test passes. Two full five-game corpus cases were intentionally not run; the deterministic SDL interposition test is skipped on Windows, whose late-cancel execution remains unverified.

- 2026-10-15: Investigated Actions run 38804393070 Windows startup-contract failure: the only failing gate could not create its hardcoded `/tmp` scratch fixture. Its directory now uses a recursively created `.codex-scratch` under the test working directory. Targeted incremental build and CTest pass locally; this verifies the test harness path, not original-media startup or native Windows execution. Windows confirmation awaits Actions.

- 2026-10-15: Closed a DM1 virtual-graphics stale-identity gap: the loader now verifies the exact retained GRAPHICS.DAT buffer against the selected source MD5 before decoding. An original-only regression proved unchanged English startup succeeds, while the old code also launched after replacement with authentic multilingual graphics; the fixed code rejects that replacement. Repacking changes ZIP framing only, never original game bytes. Targeted real-media CTest passed (0.71 s); original Amiga 2.0 and Atari ST 1.2 probes retained their expected graphics hashes and loaded levels. Build, catalog consistency and independent source review passed. No full platform/visual parity claim; Windows symlink regression is explicitly skipped.

- 2026-10-15: Original-media version-row inputs reproduced silent substitution of missing PC Multilanguage with installed English. DM1/CSB/DM2 now preserve explicit same-platform edition choice at the launch gate/intent; AUTO and platform/version mismatch recovery remain. Completed scans recover stale saved rows before interaction, with deferred/cancelled scans excluded until inventory is known. Authentic mixed-EN/ML deferred, EN-only deferred and ordinary initialization cases pass, as do English startup and stale ZIP rejection (0.74 s). Broader original-media CLI startup suite passed (214.69 s); its ordinary noncancelled route preceded the final deferred/cancel guard refinement, separately covered by the exact final-source original-media test. Equivalent manual edition-row evidence for CSB/DM2 remains open.

Final-source verification for that batch: rebuilt app and cancellation test; selected-source/edition and missing-root CTest cases passed 2/2 (12.62 s). Deterministic cancellation with authentic PC34 initial media passed; its two full five-game corpus cases remained skipped. Catalog consistency passed; native Windows confirmation awaits the next Actions run.

- 2026-10-15: Original-data tests reproduced loose DM1 graphics replacement being loaded under the old English identity, then reproduced a rejected load leaving the partial world active. The binder now reads/authenticates/decodes the same retained bytes, keeps the exact selected pathname authoritative, and reuses previously authenticated native buffers. Canonical replacement and renamed-selected-file removal cases both reject without an active world; unchanged sources still launch. Final focused CTest passed (0.89 s). Original FM Towns English EDM handoff, Amiga 2.0 and Atari ST 1.2 loaded probes retained expected graphics hashes. Source review and catalog check passed. Windows original-media staging and full visual parity remain separate verification.

The final-binary original-media startup suite passed (213.43 s), including DM1/CSB/DM2 default discovery, mixed DM2 platform choices, unsupported PC-98 rejection and both offline remembered-root fallback cases. This remains startup/admission evidence, not full gameplay or display parity.

- 2026-10-15: Reproduced late FM Towns native-launcher rejection retaining an active world. Staged seven individual symlinks to original startup/data files, verified a complete English EDM/TMENU handoff, removed only the task TMENU.EXP link after scanning, and observed the inactive-state assertion fail before the fix. Native receipt rejection now shuts down the partial session and reports root/program; PC fresh-pool allocation failure uses the same teardown (allocation-failure branch not fault-injected). Both original-media lifecycle/selection CTest cases passed 2/2 (1.52 s), with no skips. Incremental build, catalog check and independent review passed. Native Windows staging and full display/gameplay parity remain open.

- 2026-10-15: Fixed loose FM Towns inventory advertising graphics/dungeon-only packages as ready. Existing native source receipts now filter each loose English/Japanese edition at scan time; virtual archives retain their existing intake. A same-handle 1 MiB startup-file bound precedes allocation. Reproduced missing-TMENU fresh-scan failure before the fix; original-data tests now reject both languages for missing TMENU, preserve Japanese when only EDM is absent, retain a valid PC sibling and recover restored original links. Required launcher filenames appear only when no playable edition survives. Two focused original-media CTest cases passed (1.72 s); verbose rerun had no missing-media skips. Menu cancellation and access tests passed; full five-game corpus checks in the cancellation executable remained skipped. No per-frame program hashing or original-media changes.

Final verification for loose FM Towns admission: the exact final binary passed the complete original-media CLI startup diagnostics suite (214.11 s), including both offline remembered-root cases. Actions run 38808058251 completed successfully across Windows, macOS and Linux for the preceding published batch. This does not establish complete visual or gameplay parity.

- 2026-10-15: Reproduced an incomplete first loose FM Towns launcher hiding a complete second installation of the same English edition. The scanner now considers up to 256 original hash-matched loose owners, retains ready-root order, and preserves missing-launcher diagnostics when none is ready. Shared root derivation keeps late startup checks consistent. Authentic symlink regression went red before the change and green afterward, including a loaded native menu handoff to the second owner, independent Japanese unavailability, and stale selected-owner rejection without an active world. The final expanded regression also preserves missing-launcher feedback when both copies are incomplete. The two focused original-media tests passed (1.82 s), with no skips; catalog consistency and independent review passed. Cross-root ordering is source-reviewed only; no visual parity claim.

The final duplicate-launcher binary also passed the complete original-media CLI startup suite (213.80 s). This verifies admission/default selection and diagnostic behavior, not visual parity.

- 2026-10-15: Authentic Japanese loose FM Towns startup reproduced an invalid `JDATA::JDATA/DUNGEON.DAT` handoff. Selected loose graphics now bind a case-insensitive dungeon sibling from that exact owner, and both loose/archive Towns dungeon buffers are authenticated against the selected language before dispatch to the English or Japanese decoder. ReDMCSB LOADSAVE.C F0435:2363-2367 distinguishes the original DATA/JDATA owners. Original-data tests now start both EDM/JDM worlds, reject English with authentic Japanese dungeon bytes after a stale menu scan, reject missing/wrong-language loose owners during inventory, preserve a playable Japanese sibling, reject both missing dungeons, and select a complete duplicate over a launcher-ready owner lacking its dungeon. Two final focused CTest cases passed (2.55 s), with no missing-media skips. Independent source review passed. Windows symlink staging and full gameplay/display parity remain open.

Final Towns language-owner verification: complete original-media CLI startup suite passed (214.48 s), including both offline remembered-root cases. Rebuilt menu access-denied test passed (14.08 s); deterministic cancellation passed with authentic PC34 initial media, while its two full five-game corpus checks remained intentionally skipped. Catalog consistency and redacted staged Gitleaks checks passed.

- 2026-10-15: Reproduced explicit loose FM Towns GRAPHICS.DAT selection silently changing to a complete nested duplicate when the requested owner lacked its dungeon. Both authenticated Towns languages now participate in the existing terminal loose-owner rule; native programs and language dungeon must belong to that exact file. Later Amiga/Atari publishers respect the same guard. Authentic tests cover exact-file scan/start, stale handoff rejection, and fresh incomplete-file rejection beside a complete duplicate. Two final original-media CTest cases passed (2.66 s), with no missing-media skips; independent source review passed. More specific missing-companion feedback for explicitly rejected owners remains open.

Final explicit Towns-owner binary passed the complete original-media CLI startup diagnostics suite (213.73 s), including both offline remembered-root cases. Catalog consistency and the exact final original-media tests passed. No original data bytes were modified or committed.

- 2026-10-16: Reproduced mixed loose FM Towns/PC required-file reports pairing Towns graphics with another owner's dungeon, and a second stale Towns dungeon receipt after fallback to PC. Reports now republish surviving graphics provenance and authenticated same-owner Towns or PC34 English dungeon provenance after native admission. The final validation clears a failed companion receipt instead of retaining a previous owner, and only decreases availability on missing required rows. Native PC handling is keyed to its original graphics hash; unrelated catalogue test hooks retain their existing behavior. Original-data EN→JP→PC report/availability assertions pass through both full and game-specific inventory scans. Two focused CTest cases passed (3.34 s), with no missing-media skips. Menu cancellation, access-denied and catalog consistency checks passed; two full five-game corpus cancellation cases remained skipped. Independent source review passed. Other edition report ownership and native Windows original-media staging remain open.

Final required-file report binary passed the complete original-media CLI startup diagnostics suite (213.65 s), including both offline remembered-root cases. Rebuilt access-denied CTest passed (14.12 s); deterministic cancellation passed with authentic PC34 initial media and its existing catalogue-hook cases. Two full five-game cancellation corpus cases remained skipped.

- 2026-10-16: Reproduced an explicit incomplete Towns installation reporting its valid GRAPHICS.DAT as missing. The selector now retains that exact authenticated candidate for the existing final native admission gate, which still clears rejected versions before materialization while preserving required-file evidence. Original-data tests cover missing and authentic wrong-language dungeons, missing TMENU, full/game-specific scans, and ordinary two-Accept menu input: only the affected companions are listed, no duplicate installation is substituted, and no runtime launch is requested. Two final original-media CTest cases passed (3.91 s), without missing-media skips; deterministic cancellation and independent source review passed. Broader per-selected-edition feedback and native Windows original-media staging remain open.

Final missing-companion feedback binary passed the complete original-media CLI startup diagnostics suite (214.36 s), including both offline remembered-root cases. Access-denied CTest passed (13.68 s); catalog consistency and deterministic cancellation passed. The cancellation executable's two full five-game corpus cases remained skipped. Redacted staged Gitleaks found no leaks.

- 2026-10-16: Reproduced three original-media PC34 multilingual owner bugs:
  explicit loose graphics admitted a neighboring English edition; stale starts
  borrowed its dungeon; virtual PC graphics overrode explicit dungeon paths.
  Scanner publication and runtime now retain the selected multilingual owner,
  authenticate the consumed default dungeon buffer, and honor explicit PC
  dungeon paths. The test independently compares the unchanged English and
  EUDATA standard dungeon bytes before staging them. Both scan APIs report the
  selected owner, missing/replaced standard worlds reject, renamed same-owner
  originals start, and explicit French originals start with loose/virtual
  graphics. Final targeted original-media tests passed (2/2, 3.96 s), including
  existing Towns lifecycle/feedback cases. No synthetic media or game data is
  committed; native Windows symlink staging remains skipped. Automatic language
  routing and full platform/visual parity remain unproven.

- 2026-10-16: Refreshed the read-only ScummVM DM reference audit at
  a3cf3746e44070528badfbdbb292edd9dd4e6340; gfx.cpp is byte-identical to the
  previous pinned audit. Recorded a potential unpopulated DOS D3R2 source buffer
  and a DOS creature-palette approximation as comparison limitations. Native
  original wall mapping remains intact; no speculative engine change or
  third-party implementation was introduced.

Final multilingual-owner verification: the rebuilt application passed the
complete original-media CLI startup diagnostics suite (215.37 s), including
both offline remembered-root cases. Access-denied CTest passed (13.79 s);
deterministic cancellation and catalog consistency passed. The cancellation
executable's two full five-game corpus checks remained intentionally skipped.
Independent source review found no remaining blocker in the PC path changes.
Redacted patch Gitleaks found no leaks.

- 2026-10-16: Reproduced a mixed DM1 collection reporting the rejected Towns
  dungeon after selecting a surviving loose ST12 installation. Final native
  publication now refreshes the complete same-owner dungeon path and observed
  supported hash for loose native owners, clearing stale receipts on failure.
  Reused the existing admission helper and retained its compatibility policy.
  Original PC/ST12/A20 English sibling cases pass both scan APIs through
  EN Towns -> JP Towns -> surviving sibling selection. A20 staging reads original
  nested ZIP/ZIP/ADF members in bounded memory and verifies sizes/hashes before
  writing task-owned copies; its SWSH remains required. Targeted original-media
  tests passed (2/2, 4.79 s), without missing-media skips. Independent review
  found no blocker, including fake-catalog and platform boundaries. This proves
  collection admission/report provenance, not native Windows or visual parity.

Final native surviving-owner binary passed the complete original-media CLI
startup diagnostics suite (214.55 s), including both offline remembered-root
cases. Access-denied CTest passed (14.33 s); deterministic cancellation and
catalog consistency passed. The cancellation executable's two full five-game
corpus cases remained intentionally skipped. Redacted patch Gitleaks found no
leaks. Preceding GitHub Actions run 38816079690 completed successfully before
publication of this batch.

- 2026-10-16: Reproduced ST12 graphics with unchanged PC34 dungeon bytes being
  admitted by the launcher despite incompatible native loading. Added one shared
  identity boundary for the three authenticated little-endian PC/Towns original
  dungeons. Native loose-owner validation and final report revalidation reject
  these pairings; M11 checks its retained source buffer before decompression or
  endian conversion, including stale scan receipts. Other native compatibility
  rules and explicit PC custom paths remain intact. Reused the existing original
  media test loop for ST12 and A20: both scan APIs reject each foreign original,
  runtime rejects it, and restored original worlds load again. Focused tests
  passed (2/2, 7.48 s), without missing-media skips, including the existing PC
  custom loose/virtual cases. Independent source review found no blocker. This
  is a known-original compatibility check, not a general custom-format validator
  or complete edition/platform/visual parity proof.

Final native-compatibility binary passed the complete original-media CLI startup
diagnostics suite (214.40 s), including both offline remembered-root cases.
Access-denied CTest passed (14.11 s); deterministic cancellation and catalog
consistency passed. The cancellation executable's two full five-game corpus
cases remained intentionally skipped. Runtime diagnostics explicitly confirmed
all six ST12/A20 foreign-original rejections in the focused test log.

- 2026-10-16: Reproduced a selected ST12 ZIP advertising availability after its
  original dungeon was replaced with unchanged PC34 bytes, even though M11
  rejected the consumed buffer. Also reproduced the invalid native edition
  remaining matched beside a valid PC ZIP. Reused one exact default-dungeon
  validator for final native/PC reports and each virtual edition's admission;
  native package readers apply the same original compatibility rule. Own,
  foreign and restored ST12 ZIP phases now pass both scans and runtime; mixed
  collections retain the valid PC edition and its exact graphics/world members.
  Only ZIP framing is generated; all stored game bytes are unchanged originals.

- 2026-10-16: Reproduced late native recovery substituting a neighboring Amiga
  preservation set for an explicitly selected incompatible ZIP through the
  preservation-name parent-scan branch. Scope DM1 archive rows before role
  discovery and limit late native candidate enumeration to the selected physical
  archive. Directories and nonexistent/offline selections retain their existing
  root policy. The regression deliberately varies the container name while
  retaining authentic ST12 bytes: hashes still determine edition. Explicit bad
  selections reject beside complete PC/Amiga archives; restoring ST12 recovers.
  Focused original-media tests passed (2/2, 7.94 s), without skips. Independent
  source review found no remaining blocker after the late-reader boundary fix.

- 2026-10-16: The final native archive binary also loaded original Amiga demo,
  A20 and A36 worlds through CLI while reporting each selected archive's own
  dungeon. A20 also passed a relative archive path. The demo repack's original
  graphics, DemoDun.dat and SWSH were independently authenticated before use;
  installed A20/A36 preservation archives were read directly. SHA-256 before and
  after every probe confirms unchanged source archives. These are headless
  startup/ownership checks, not original-display or physical HiDPI proof.

Final virtual-owner binary passed the complete original-media CLI startup
diagnostics suite (214.90 s), including both offline remembered-root cases.
Access-denied CTest passed (14.50 s); deterministic cancellation and catalog
consistency passed. The cancellation executable's two full five-game corpus
cases remained intentionally skipped. Redacted patch Gitleaks found no leaks.
Preceding GitHub Actions run 38818707400 completed successfully before publication.

- 2026-10-16: Fixed incomplete virtual DM1 copies hiding complete duplicate
  originals during directory discovery. Reused existing readers with a bounded,
  thread-local exact-path collection mode, preserving normal best-match APIs.
  Candidate output is sorted and distinct; capacity and path overflow fail
  without partial publication. Complete initial owners avoid extra enumeration.
  Unified loose/virtual completeness preserves Amiga SWSH, A22G tuple, A36
  driver and PC multilingual startup-media requirements. Final native publication
  reapplies completeness so late admission cannot restore missing companions.
  Original ST12 ZIP regression covers both scans, same-owner file receipts,
  runtime level loading, explicit bad-source rejection, collector overflow and
  duplicate members in one archive. Original A20 missing-SWSH admission is
  rejected. Focused final CTests: 2/2, 8.53 s, no missing-media skips. Full
  A20/A36/demo CLI probes pass with levelLoaded and unchanged source SHA-256.
  These are source/startup checks, not display or full platform parity proof.

Final duplicate-owner verification: rebuilt original-media CLI startup diagnostics
passed (215.49 s), including both unavailable remembered-root cases. Rebuilt
access-denied test passed (14.30 s); rebuilt deterministic cancellation passed
with its two full five-game corpus cases intentionally skipped. Localization
catalog checks passed. Independent source review resolved directory path-overflow
handling and found no remaining blocker. Redacted patch Gitleaks found no leaks.

- 2026-10-16: Reproduced and fixed late canonical Amiga admission overwriting
  a complete duplicate with an incomplete original demo package. The authentic
  regression failed at "late canonical admission cannot replace complete demo
  with missing-SWSH duplicate" before the fix. The complete-owner gate now runs
  before any native version/required-file publication, retaining the original
  A36 driver and other startup gates. Both scan APIs preserve the complete demo,
  actual runtime loads its original dungeon, and explicit incomplete selection
  remains unavailable. Demo/A20 subcases run independently of Atari availability.
  Full A20/A36/demo CLI probes still load worlds; source SHA-256 values remain
  unchanged. Independent source review found no blocker. Visual parity remains
  outside this startup verification.

Final late-admission CTests: 2/2 passed in 8.41 s with the authentic demo path
supplied, no missing-media skips. The wider 215.49 s CLI suite belongs to the
preceding duplicate-collector commit; this native-admission-only follow-up was
checked with both focused tests and all three original Amiga CLI probes.
Redacted patch Gitleaks found no leaks.

- 2026-10-16: Removed the outer-filename dependency for nested original Amiga
  A20 discovery. The original archive alias failed CLI startup and the focused
  test failed at "renamed nested original A20 is discovered by file and directory
  scans" before the fix. Added ADF dispatch to the existing nested ZIP disk
  visitor; no new parser or archive-name table. Both scan APIs × file/directory
  selection now pass with exact alias/hash ownership and actual world loading.
  Final focused tests: 2/2, 10.15 s, no missing-media skips. Source review found
  no blocker and confirms exact outer/inner/disk/member provenance. This proves
  supported OFS-ADF startup, not every Amiga disk representation or visual parity.

Final renamed-A20 verification: extended collector provenance checks authenticate
both original-graphics disk member paths in the preservation set. Focused tests
passed 2/2 (9.57 s), no media skips. Original renamed-archive CLI startup passed
with expected graphics/levelLoaded and unchanged source SHA-256. The rebuilt
original-media CLI suite passed (218.48 s), including both offline remembered-root
cases. Rebuilt access-denied test passed (14.16 s) and cancellation passed with
two full five-game corpus cases intentionally skipped. No full platform or
visual parity claim follows from these headless checks.

Additional current-build original-media CLI checks passed for Atari ST English
1.2, German 1.2 and French 1.3. Each required its catalog graphics MD5 and a
loaded world; each complete source archive retained its SHA-256. These are
headless launch checks, not rendering or native Windows staging evidence.

- 2026-10-16: Reproduced false missing-GRAPHICS.DAT feedback for explicit
  original ST12/A20 files after removing only their staged dungeon. A report-only
  final step now retains the exact original graphics path/hash while leaving
  version matches and availability unchanged. Focused tests cover both scans,
  normal menu refusal with DUNGEON.DAT feedback, direct runtime rejection and
  subsequent restoration of authentic bytes. Final focused CTests passed 2/2
  (9.99 s), with supplied original demo and no missing-media skips. Source review
  found no blocker. This fixes missing-world feedback, not every companion
  diagnostic or physical native-dialog behavior.

Final missing-world report verification: rebuilt original-media CLI suite passed
(217.17 s), including both offline remembered-root cases. Rebuilt access-denied
CTest passed (14.71 s); deterministic cancellation and catalog consistency
passed. Two full five-game corpus cancellation cases remained intentionally
skipped. Redacted patch Gitleaks found no leaks. This report change adds no
per-frame I/O and does not weaken native startup admission.

- 2026-10-16: Reproduced native wrong-world receipts accepting a game-wide
  PC/Towns hash despite correct native launch rejection. Reused the former
  same-owner lookup/hash/compatibility logic as default_dungeon_identity, shared
  by complete-owner admission and unavailable explicit-file reporting. Invalid
  worlds are no longer marked verified. Separately reproduced missing A20 SWSH
  having no startup role. A shared missing_startup_companion check retains the
  original table and A22G exact alternate tuple, A36 driver gate and PC ML
  parent-tree policy; it supplies precise diagnostic filenames without changing
  availability. Added authentic A36 graphics/world/VDEO staging to the existing
  real-media matrix; no synthetic payload or parser was introduced. Final focused
  CTests passed 2/2 (14.04 s), no missing-media skips, covering both scans,
  normal menu messages, incompatible runtime rejection, restoration and mixed
  surviving-owner provenance. Original A20/A36/demo CLI probes load worlds and
  preserve source SHA-256. Source review found no blocker; A22G runtime and
  virtual diagnostic expansion remain separate gaps.

Final companion-report verification: rebuilt original-media CLI startup suite
passed (217.37 s), including both unavailable remembered-root cases. Rebuilt
access-denied CTest passed (14.20 s); deterministic cancellation and PO/catalog
consistency passed. The two full five-game corpus cancellation cases remained
intentionally skipped. Positive A20/A36/demo CLI sources retained SHA-256.
Redacted patch Gitleaks found no leaks; no per-frame I/O was added.

- 2026-10-16: Reproduced explicit original A20 ZIP reporting no precise SWSH
  failure despite verified graphics/world. Added one bounded original-catalog
  lookup confined to the explicitly selected physical archive, with observed
  MD5 verification, then reused existing world/startup diagnostic policy.
  Towns archive language routing remains separate. A further full-Scan red case
  showed the generic ZIP fallback discarding DM1 failure evidence after its
  game-specific scan; a bounded four-row snapshot now retains only that report
  if no game can launch, leaving versions, availability and runtime roots alone.
  Both source changes passed independent review. Final focused CTests: 2/2,
  13.97 s, no missing-media skips with authentic demo supplied. Original A20 ZIP
  missing-SWSH receipts and normal menu input identify only SWSH; ST12 incompatible
  world ZIP retains its own graphics and rejects its world receipt. Positive
  native, duplicate, stale-source and mixed-owner tests remain covered. These
  are headless intake checks, not all archive/edition or display parity proof.

Final explicit-archive report verification: rebuilt original-media CLI startup
suite passed (217.00 s), including both offline remembered-root cases. Rebuilt
access-denied test passed (14.64 s); deterministic cancellation and PO/catalog
consistency passed. The two full five-game corpus cancellation cases remained
intentionally skipped. Redacted patch Gitleaks found no leaks. The earlier
216.16 s intermediate CLI run preceded the final diagnostic handoff fix and is
not used as its final verification.

- 2026-10-16: Reproduced direct selection of an unchanged original Amiga 3.6
  ADF starting a neighboring canonical Amiga 2.0 ZIP. DM1 now keeps the
  selected disk as the exact hash-search and admission owner; full inventory
  uses source-owned per-game file discovery without changing CSB/DM2's shared
  disk classification. Original-data regression covers same-edition and
  different-edition neighbors, both inventory APIs, graphics/world receipts,
  actual A36 runtime loading, unsupported original VDEO bytes named as an ADF,
  and collection directories with an ADF suffix. No original media is committed.
  Direct CLI confirms the selected A36 graphics and loaded original level;
  actual launcher input also hands off the selected A36 disk. The same-edition
  neighbor is an independent byte-for-byte disk copy, not a symlink alias.
  An authentic CSB 3.3 raw ADF still reaches its title, Original/Modern runtime
  movement, runtime input matrix and launcher handoff. Its separate adjacent
  AUTO/FTL-archive comparison is skipped when that archive is absent.

  Final focused original-media tests passed (2/2, 12.33 s), with no media
  skips. Access-denied verification passed (14.23 s); cancellation and catalog
  checks passed, with the cancellation test's two full five-game corpus cases
  intentionally skipped. The DM1/CSB/DM2 original-media CLI startup diagnostics
  suite passed (218.19 s). Independent source review found no blocker. These
  startup checks do not establish full platform or visual parity.

- 2026-10-16: Reproduced French PC34 multilingual menu selection silently
  loading the English standard world. Runtime now selects the original
  DUNGEONF.DAT/DUNGEONG.DAT by language within its authenticated graphics
  owner, for loose files and virtual ZIP members. The original French body
  is 33,687 bytes (82c7802122e9cfb2dc117bc9d197f457); German is 33,705 bytes
  (b9487db563ff9e89605c77ee44d17d14). Both end at raw map data without a
  checksum trailer, which ReDMCSB LOADSAVE.C F0434:2087-2088 permits.
  A separate bounded original-body reader consumes those exact retained,
  hash-verified bytes; generic/save checksum validation remains mandatory.
  The actual CLI and launcher start FR/DE worlds from the selected original
  ZIP, and DM1 READY now includes the chosen dungeon path. Original-media
  tests also cover wrong originals under expected language filenames, missing
  language worlds beside complete English/ZIP siblings, truncated buffers,
  unchanged strict save validation, renamed language files, and Swedish's
  English fallback. Explicit custom-dungeon behavior remains covered.

  Final original-media regression passed (3/3, 13.37 s), including the Towns
  Japanese checksumless-reader boundary, with no missing-media skips. The
  full scoped DM1/CSB/DM2 CLI startup diagnostics suite passed (217.10 s),
  as did all four FR/DE direct/menu CLI checks and catalog validation.
  Independent source review found no blocker. These checks establish the
  tested startup/data-routing paths, not complete visual/platform parity.

- 2026-10-16: Reproduced the ordinary PC ML menu requesting launch even when
  the selected French/German world was absent or held a different original.
  Input now blocks that request with the existing localized missing-data
  dialog and the precise original filename. The final launch intent separately
  rechecks the resolved owner; custom sources and other games retain their
  paths. Shared pure filename/hash helpers keep M11 and M12 in agreement.
  AUTO resolves its actual admitted edition, including stale saved English
  version rows. No language-file hashing was added to rendered launch gates.
  Original-data tests cover missing/incorrect FR/DE files through both PC and
  AUTO menu input, direct intent rejection and recovery using renamed originals.
  Final focused checks passed (3/3, 26.92 s), including access denial and BACK
  returning to the game options with language preserved. Catalog refresh changes
  source references only in 21 startup-menu catalogs.

  The scoped DM1/CSB/DM2 original-media CLI startup suite also passed
  (217.35 s), as did four actual FR/DE direct/menu CLI launches, deterministic
  cancellation and catalog validation. The cancellation test's two full
  five-game corpus cases remained intentionally skipped. Independent source
  review found no blocker; no original media or synthetic replacement artwork
  is committed. This is startup/feedback evidence, not full platform parity.

- 2026-10-16: Reproduced --lang fr on an original Amiga 3.6 ADF loading the
  English world. Shared filename selection now follows A36 FILENAME.C F0745;
  full original French/German compressed identities are checked before native
  decompression. Their declared body lengths are retained, matching the same
  originals in earlier French/German editions. Original-data tests cover both
  languages on direct ADFs, ZIP members and loose files, plus menu handoff,
  direct-runtime rejection of wrong/missing language files, restoration and
  precise missing-language feedback with BACK preserving the selection.
  Final expanded focused checks passed (3/3, 28.53 s), including access denial.
  This proves these world-loading paths, not full language-graphics parity.

  Eight actual A36 CLI launches passed (FR/DE, direct/menu, ZIP/ADF), as did
  the scoped DM1/CSB/DM2 startup suite (217.54 s). Additional authentic A20
  French/German CLI/title/entrance/menu regressions passed (2/2, 21.73 s).
  Their German test now expects the canonical DUNGEON.DAT report spelling and
  separately asserts the runtime dungeon path, retaining the exact archive
  prefix. The initial failure was that spelling expectation, not failed
  runtime loading; all later German steps were rerun successfully afterward.
  Catalog validation and cancellation passed; the cancellation test's two
  full five-game corpus cases remained intentionally skipped. Refreshed
  startup-menu catalogs change source references only. Independent review
  found no blocker. No original media is committed.

- 2026-10-16: Added direct original STX selection regression coverage for
  Atari ST 1.0a/1.0b/1.1. Both CLI and M12 loading retain the explicitly chosen
  uppercase-extension disk's graphics/world paths beside an independent
  identical copy and its wrapped archive. CLI also checks the edition's
  authenticated graphics hash and loaded runtime world. Final serial CTest
  passed all three editions, including the existing wrapped-media interactive
  Hall/C127 confirmation/movement route; no original-media skips occurred.
  The separate five-edition original-media Atari startup run passed 5/5
  (336.53 s), including German 1.2 and French 1.3. Direct raw-STX interactive
  entrance/Hall completion is not established by the loading-only checks.
  Independent read-only review found no blocker. No runtime change was needed.

- 2026-10-16: Reproduced the remaining PCML language-only discovery failure
  with unchanged original files and isolated CLI configurations: FR passes
  with the standard world, fails after removing only that world, and passes
  after restoration. The ordinary FR launcher also fails without the standard
  world. ReDMCSB FILENAME.C:44-52,84-104 explicitly selects DUNGEONF.DAT.
  This is diagnostic evidence for the open scan-policy fix, not a fixed bug
  or a claim of language-only support.

- 2026-10-16: Fixed the reproduced PCML/A36 language-only admission gap.
  Explicit scan options and immutable result snapshots carry the chosen
  EN/FR/DE world policy through same-owner authentication, file reports and
  runtime preparation. CLI language overrides apply before initial scanning.
  Menu language changes rescan asynchronously; pending or stale-language
  snapshots cannot launch, and outdated worker results are discarded. AUTO
  resolves consistently for scanning, final file checks and runtime intents.
  ReDMCSB FILENAME.C:44-52,84-104 defines the language-specific world names.
  Original-media focused CTest passed 3/3 (41.79 s, no missing-media skips),
  covering PCML/A36 FR/DE without English, missing/wrong worlds, exact owner
  receipts, ordinary menu input, asynchronous language switching and stale
  worker rejection. Actual CLI boot and menu launches start the original PCML
  FR/DE worlds without English; the menu checks require runtime receipts and
  exact world paths, not exit status alone. English still rejects when absent.
  The scoped DM1/CSB/DM2 startup diagnostics suite passed (222.02 s).
  Cancellation passed; two full five-game corpus checks intentionally skipped.
  Catalog validation passed; the 21 catalog changes contain source references
  only. Independent scanner/menu review found no remaining blocker after the
  AUTO export correction. Complete language/platform support remains open.

- 2026-10-16: Fixed recovery after cancelling a DM1 language scan. The
  original-media regression failed against the previous menu implementation
  at its incorrect return view (5.15 s), then passed with explicit retry.
  Cancellation retains the previous inventory and requested language; BACK
  returns to options without restarting work. Start explicitly retries the
  scan and a later Start loads the exact original French world. Resume/Load
  retries retain their original views, and catalogue-language policy does not
  affect custom DM1 entries. Independent review found no remaining blocker.
  Focused original-media CTest passed 3/3 (43.79 s, no media skips), including
  cancellation/retry, stale worker rejection, PCML/A36 worlds and access denial.
  Generic cancellation passed; two full five-game corpus checks remain skipped.
  Amiga 2.1/2.2 English and 2.2 German CLI/menu startup tests passed 2/2.
  Updated the English test's obsolete Dungeon.dat diagnostic expectation to
  the canonical DUNGEON.DAT receipt and added the exact runtime world path;
  no engine change was needed for those editions. Startup smoke investigation
  established that accepted/aborted intro transactions can set launchedEver
  without loading a world; scan-time interruptions already fail correctly.
  The suspected cleanup-guard defect was not established and no guard was
  changed. Catalog messages/translations are unchanged; source references and
  their entry ordering were refreshed.

  Final scoped DM1/CSB/DM2 original-media startup diagnostics passed again
  (220.66 s), including both disconnected remembered-root recovery cases.
  Catalog consistency and redacted patch/staged Gitleaks checks passed.

- 2026-10-16: Connected the existing authenticated Amiga format-5 save reader
  to native DMGAME/DMGAMEF/DMGAMEG DAT/BAK discovery, loose Continue validation
  and physical M11 resume. Original A20 save bytes resumed through direct CLI
  and actual Load menu for DAT and explicit BAK (four cases), preserving hashes,
  map 0, position (4,15), direction 2 and four champions. The expanded real-media
  preference test covers language-scan return views, selected physical paths,
  remembered Continue and rejection of unrelated original bytes. Automatic
  native backup selection/promotion and other save formats remain deferred.
- 2026-10-16: Reproduced and fixed missing root SWOOSH admission for authentic
  PC multilingual EUDATA installations, following FILENAME.C:45-51 and IBMIO.C
  G8102:2411-2413. Both scan APIs accept only the named layout and authenticated
  unique sibling; wrong bytes, missing media and arbitrary child names reject.
  Original French DMSAVE.DAT/BAK resumed through CLI and Quick Resume at map 5,
  position (4,18), direction 2, four champions and original tick 195221.
  Final focused tests passed 4/4 (61.90 s), without missing-media skips.
  Deterministic cancellation passed; its two optional five-game corpus checks
  were intentionally skipped. Catalog update/check passed; catalog differences
  only refresh source references. These results establish launcher integration,
  not visual or all-platform parity.
  The final rebuilt binary also passed the complete original-media DM1/CSB/DM2
  CLI startup diagnostics suite (219.61 s), including both offline remembered
  root cases. Redacted patch Gitleaks found no leaks. Independent source review
  found no blocker; the existing strict loaders and source ownership guards
  remain authoritative.

- 2026-10-16: Diagnosed Actions 38834758390's identical launcher-options
  failure on Linux, macOS and Windows. The metadata-only handoff seed selected
  German while retaining an English inventory snapshot. Rebuilt locally and
  reproduced the failure, then corrected only the test: assert stale English
  rejection before admitting a completed German snapshot and checking the
  existing runtime options. Handoff and font/artpack settings tests passed
  2/2 (0.70 s). Independent review found no blocker; production admission is
  unchanged. Original-media startup results above remain separate evidence.
  The separate cancellation CTest also passed (45.09 s) with the locally
  configured corpus. All three launcher-settings tests from the failing CI
  step now pass locally. Redacted patch Gitleaks found no leaks.

- 2026-10-16: Extended execution evidence beyond direct-STX loading for original
  Atari ST 1.0a, 1.0b and 1.1. Ran verify_dm1_atari_first_hall_handoff.sh against
  each explicitly selected uppercase-extension STX beside an independent
  byte-identical disk. All three M12 sessions reached active DM1 runtime with a
  loaded world, executed startup handoff, first Hall frame and F0267 placement
  at map 0 (1,3), direction 2, zero champions and zero sensor effects. Compared
  all six staged disks byte for byte with unchanged original preservation
  archive members. Earlier direct-path provenance checks remain separate;
  this run proves initial Hall completion, not champion confirmation, continued
  raw-disk movement or visual parity. Task logs and media remain ignored under
  .codex-scratch/dm1-direct-stx-hall-20261016.

- 2026-10-16: Verified direct original STX 1.0a, 1.0b and 1.1 interactive M12
  startup, C127 ordinal-14 confirmation and subsequent movement. Separate
  original-media sessions retained each explicitly selected disk for GRAPHICS
  and DUNGEON beside an identical neighboring disk; all reached map 0 (10,4),
  direction 1, one champion and a closed candidate panel in active runtime.
  Original disk hashes remained unchanged. Extended the existing regression
  with a two-owner loop, separate HOME/config/probe/log paths, full original
  graphics-hash assertions, exact raw-disk provenance and unchanged-copy checks.
  Unset the early-exit harness flag so inherited settings cannot replace the
  interactive run. Only the three affected test timeouts increased to 150 s.
  Independent source review found no blocker; no game runtime behavior changed.
  Other champions, routes, platforms and visual parity remain unproven.
  Final rebuilt-binary regressions passed for all three editions without media
  skips: 1.1 (111.76 s), 1.0b (107.27 s) and 1.0a (107.03 s).
  Each regression executes both archive and direct-disk interactive routes.
  Bash syntax, diff whitespace and redacted patch Gitleaks checks passed.

- 2026-10-16: Reproduced a full-inventory DM1 rejection for a selected original
  Z-selected.StX beside an identical earlier-sorted disk. The uppercase STX
  control and both selected-game CLI cases worked; full Scan alone dropped
  the mixed-case owner. The real-media regression reproduced phase 1/full Scan
  unavailable with no retained owner before the fix. DM1's explicit Atari
  admission now uses the existing case-insensitive extension predicate while
  retaining complete-file authentication and exact selected-file ownership.
  Rebuilt original-media test passed (10.33 s), with the original Amiga demo
  supplied and no missing-media skips. Both scan APIs and ordinary M12 full
  initialization retain exact original ST12 graphics/dungeon paths and hashes.
  An actual ordinary menu session without --game also reached active original
  ST11 Hall runtime at map 0 (1,3), direction 2, no champions, using the selected
  mixed-case disk for both required files. Copies contain unchanged original
  disk bytes; no synthetic game payloads or runtime disk extraction were added.
  Independent review found no blocker. Localization consistency and diff
  whitespace checks passed; redacted patch Gitleaks found no leaks.

- 2026-10-16: Strengthened the original Amiga 2.2 German startup regression.
  Its previous menu branch stopped at an accepted launch and checked source
  preflight logs. Actual ZIP and direct UAE-1ADF menu sessions now require an
  active DM1 runtime, authenticated original graphics, a loaded world, completed
  startup handoff and first Hall frame at map 0 (1,3), direction 2, no champions.
  Both routes retain the exact selected owner's graphics and dungeon paths.
  Each route has isolated HOME/config/probe paths. The original 910058-byte
  disk's SHA-256 is checked before staging and again for direct and wrapped
  copies after execution; runtime continues to read media in bounded memory.
  The existing direct CLI boot assertions remain in the same test. Independent
  review found no blocker. This proves startup integration, not champion choice,
  movement, native display/audio timing or visual parity for A22G.
  Final original-media CTest passed (32.78 s), without a missing-media skip.
  Bash syntax, diff whitespace and redacted patch Gitleaks checks passed.

- 2026-10-16: Added native read-only ProDOS intake for the authentic Apple IIGS
  2.0/2.1 logical-block images. Seedling/sapling/tree files, subdirectories,
  source-defined sparse holes, bitmap/block ownership and directory links are
  validated within explicit image/EOF/entry/path/depth limits before callbacks.
  One transient delivery buffer is allocated after preflight. An independent
  review exposed inactive directory-slot handling; an original-derived metadata
  probe reproduced the failure before the storage-nibble correction.
  Public single/batch hash discovery, distinct-path collection and memory reads
  now cover raw PO, ZIP->PO, ZIP->ZIP->PO and existing native 7z transport.
  ZIP magic retains precedence over a misleading PO suffix. The older physical
  materialization route rejects ProDOS; no runtime extractor/cache was added.
  Full original GRAPHICS.GAME, DUNGEON.GAME, SYSTEM/START and both programs are
  authenticated. Both programs match ReDMCSB Reference/Original/G20E/G21E.
  The six shared graphics/world paths in the source archive are preserved as
  distinct byte-hash results; modified historical disk labels are not new game
  admission. The two original executable/START owners remain independently
  identified. Malformed original-derived metadata, truncated raw/ZIP inputs,
  collection overflow and visitor stop are covered, with source hashes retained.
  Final public-intake CTest passed (1.06 s), without a media skip or enabled
  external runtime tool. Independent parser/integration reviews found no blocker.
  This is file intake only: catalogue admission, native graphics/palettes/world
  adaptation, audio and playable IIGS startup remain open in TODO-dm1.md.
  Final rebuilt application passed the complete original-media DM1/CSB/DM2
  startup diagnostics suite (217.15 s) and all three selected existing archive
  regressions (148.09 s combined), without missing-media skips. Localization
  consistency and diff whitespace checks passed. Redacted staged Gitleaks found
  no leaks. Native Windows/Linux original-media execution and cancellation or
  allocator-failure injection remain separate verification requirements.

- 2026-10-16: Implemented a separate Apple IIGS GRAPHICS.GAME record reader
  and indexed-pixel decoder from ReDMCSB EXPAND.C F0466:324-845. It reuses
  only the bounded 575-record little-endian table/raw access, following
  MEMORY.C F0479:1330/1361-1381. Native short/extended fills, literal pairs
  and overlapping previous-row copies retain their GS semantics; A/E commands
  consume their counts without output. Raster record 21 remains usable while
  unused font 12 and sound/text/global records are excluded from bitmap APIs.
  Output stays palette indices; no platform admission or fallback was added.
  Independent source review found no correctness/bounds blocker. A strict
  C11 warning build and direct calls against both unchanged original banks
  matched an independently derived assembly-oracle aggregate over all 532
  rasters (1,692,424 framed bytes, MD5 cf735a173ec8294f393a07c540595d6a).
  Original streams do not cover A/E commands. Palette rendering, native
  startup and runtime platform execution remain open.
  CMake-built original-media CTest passed both IIGS graphics (0.28 s) and
  existing ProDOS intake (0.89 s), with no missing-media skip. All 575 raw
  records preserve their bytes; every native raster also rejects insufficient
  output capacity and a truncated original command stream with cleared output
  dimensions and intact boundary canaries. Both source disks and their archive
  retain their original identities. Native Windows/Linux media execution is
  unverified; the module is not connected to playable runtime admission.

- 2026-10-16: Added bounded native Apple IIGS dungeon intake for original
  GAME/BONUS files. The LE 0x8104 wrapper is validated before writing caller
  output, with 1 MiB input/output limits and overlapping buffers rejected.
  Reused the unchanged MSB-first FTL decompressor and existing full LE world
  parser rather than duplicating section/Thing decoding. The native checksum
  trailer is retained and required by this original-media intake; generic
  save/dungeon checksum policies are unchanged. ReDMCSB LOADSAVE.C F0434:
  1853-1923/1937-2088, DECOMPDU.C F0455:258-392, READWRIT.C F0421:265-293,
  and DEFS.H MAP:1046-1116 establish wrapper, stream, sections and byte order.
  Both original G20E/G21E disks pass GAME/BONUS body hashes derived by an
  independent bit-at-a-time source oracle, checksum validation, full shared
  parsing of every map/Thing count, and source-owned starting coordinates.
  Main expands to 33444 bytes, 14 maps, starting (1,3), south; bonus expands
  to 6562 bytes, 3 maps, starting (4,1), south. Original-derived truncated
  streams, checksum-only bit changes, trailer omission, foreign byte order,
  oversized declared lengths and insufficient capacity reject with cleared
  outputs and intact boundary canaries. Independent source review found no
  blocker. Final CMake original-media tests passed dungeon (0.26 s), graphics
  (0.10 s) and ProDOS intake (0.88 s), with no media skip. An initial test
  incorrectly expected the world parser to retain a save-specific tail copy;
  source inspection corrected that assertion to the actual loaded extent. The
  native decode output itself remains complete and byte-hash verified.
  Runtime admission, native startup, audio and Windows/Linux original-media
  execution remain unverified. No playable IIGS support is advertised.
  The rebuilt Firestaff application linked successfully; the new reader remains
  outside runtime platform admission.

- 2026-10-16: Connected the verified native Apple IIGS bitmap decoder to an
  explicit M11 asset profile. Buffer/file initialization requires the exact
  shared G20/G21 graphics bank size and full MD5, then retains a private copy
  capped at 1 MiB. Native query/load dispatch is separate from the generic LE
  transport and PC/Amiga/Towns decoders. Record indexes are checked before
  narrowing; record 21 uses GS raster semantics and font/sound records reject.
  Loads allocate only the queried native pixel count before installing the
  existing stable cache; shutdown releases source and all cached pixels.
  Native source and independent ownership/bounds reviews found no blocker.
  Both original PO editions pass three buffer/file/reinitialization cycles
  through actual M11 query/load/cache, all 532 rasters matching the independent
  assembly oracle. Caller buffers are overwritten/freed after initialization;
  native virtual-member file reads, cache pointer stability, double shutdown,
  wide indexes and structurally valid altered-bank rejection are covered.
  Six original-media CTests passed (2.43 s): the M11 profile plus native
  dungeon/graphics/ProDOS tests, the complete PC34 713-record asset audit,
  and the FM Towns English/Japanese plus Amiga 2.0 raster corpus. No media
  skip was observed. The rebuilt application linked successfully. This
  provides the source profile only; native executable metadata/font/audio,
  edition ownership, catalogue selection and playable IIGS startup remain open.
  The complete DM1/CSB/DM2 original-media startup suite also passed with
  both original PC ZIP layouts: nested-member CTest (221.20 s) and root-DATA
  direct-script execution. The harness now binds the exact archive and full
  graphics hash while allowing the authentic member directory prefix, and
  explicitly isolates the default-HOME configuration from an inherited
  FIRESTAFF_CONFIG_PATH/USERPROFILE. Initial failures exposed those test
  assumptions, not an incorrect runtime world/source. Independent review
  confirmed the owner/hash assertions remain intact. Localization consistency,
  shell syntax and diff whitespace checks passed.

- 2026-10-16: Added original-executable-owned IIGS startup metadata and native
  interface text primitives. Exact G20E/G21E program identities gate bounded
  LE/byte reads into fixed copied metadata; no original input pointers,
  runtime extraction or peer-platform tables are retained. All 24 serialized
  fields (2493 bytes) match independently source-located originals, including
  RGB4 startup/six-light palettes, 17 UI boxes, 70 mandatory indices, object
  aspects/coordinates, native 0..15 palette remaps and 147 selected frames.
  The hypothesized Amiga M558 base was disproved by source/binary comparison;
  the reader uses actual GS program offsets. Source: DATA.C:119-244 and
  DUNVIEW.C:780-930/1042-1302/1534-1535/1593-1623.
  Native TEXT.C F0040:1094-1207 rendering uses authenticated bank record 557
  through caller-owned source authentication, six rows, five foreground bits
  plus background spacing, baseline-4 and advance 6. Explicit binding and a
  native font flag preserve generic font policies; clipping uses wide coordinate
  math and unsupported strings/colors reject before painting. LF remains glyph
  10 in this primitive. All 128 original glyphs, copied-font lifetime, odd-X
  placement, extreme/clipped coordinates and canaries pass the independent
  TEXT.C raster oracle. Generic PC/CEDT math probes use the same GS bytes
  only to check helper isolation, not to claim those platforms' media parity.
  Independent metadata/font source/ownership reviews found no blocker. Six
  original-media CTests passed (2.16 s), including all previous IIGS intake
  layers and an authentic PC34 C027 text-source gate. No media skip occurred;
  original program/bank/disk identities remain unchanged. The rebuilt app
  links successfully. Creature/projectile metadata, native audio, complete
  source-owner admission and actual GS CLI/M12 startup remain open.
  Existing DM1/CSB/DM2 original-media CLI startup diagnostics also passed
  (215.00 s). Localization consistency, shell syntax, whitespace checks and
  redacted staged Gitleaks passed. Windows/Linux original-media execution and
  complete IIGS runtime startup remain unverified.

- 2026-10-16: Added native IIGS sound-data primitives and complete installation
  ownership discovery. Both G20/G21 original programs supply 34 event specs
  and the native stereo distance table; sound records use BE sample counts,
  signed-to-DOC conversion, zero remapping and a terminal stop byte. Native
  master quantization and pending-event rules follow SOUND.C. Installation
  selection collects all graphics candidates before requiring authenticated
  program, START, graphics and main world from the exact same PO owner.
  Seven original-media CTests passed without skips (1.70 s), including both
  new tests and prior ProDOS/graphics/world/font/cache checks. The sound oracle
  covers all 34 events and 22 original zero-remap samples; installation tests
  reject missing companions and BONUS substituted for the main world beside
  complete original installations. Independent source reviews found no blocker.
  This does not provide a mixer, establish audible timing, or admit IIGS launch.

- 2026-10-16: Bound the remaining native GS creature/projectile/explosion
  metadata from exact source-matched spans in both original G20/G21 programs.
  Explicit types preserve 27 creature aspects, 14 projectile aspects, 13 RGB4
  replacement sets, native remaps and signed coordinate/shift words. Explosion
  tables have fifteen X/Y views, not ten XYZ rows despite equal byte counts.
  Native map-order palette replacement restores defaults then applies nonzero
  ordinals minus one, with the last request winning independently per color.
  The separate 1332-byte original-program oracle passes alongside the existing
  2493-byte startup oracle; all 27 authentic creature requests, reversed map
  order, negative/over-255 coordinates and invalid requests are covered.
  Seven original-media tests pass without skips. Main and bonus dungeon tests
  now also invoke the actual WORLD constructor and check native initial party
  state. This does not prove active input, native creature gameplay profiles,
  CLI/M12 startup or full rendering; those remain open in TODO-dm1.md.

- 2026-10-16: Read the native GS G0243 CREATURE_INFO table (27x26 bytes)
  from authenticated G20/G21 programs and bind copied rows/derived behavior
  profiles to each WORLD before initial active-group activation. WORLD and
  M11 consumers now select their own world profile; default PC/CSB accessors
  retain their prior values. Reset/free discard the profile, clone copies it,
  and GS-only canonical hash fields avoid changing existing default hashes.
  Original-media tests cover all native creature fields, interleaved default
  worlds, source-buffer lifetime and clone profile lifetime for both editions'
  main/bonus worlds. A separate 702-byte source oracle passes alongside the
  earlier metadata oracles. Seven original-media tests and two existing PC
  creature-info regression tests passed (1.47 s total); rebuilt CLI probes
  reach DM1 PC34 and FM Towns first worlds, while CSB FM Towns remains in its
  expected active title phase after two probe frames. An initial CSB probe
  wrongly expected gameplay after two title frames; the corrected startup
  assertion passes and does not claim Prison runtime coverage.
  Source comparison proves all 27 remaining defense, size and poison helper
  inputs equal the original GS values, so those helpers need no duplicate API.
  This does not yet connect IIGS to CLI/M12 or prove complete gameplay.

- 2026-10-16: Connected authentic IIGS 2.0/2.1 installations to actual M11
  first-world startup through CLI and M12. Both scanners require the same
  authenticated four-file ProDOS owner; explicit virtual PO/graphics locators
  retain that owner and cannot borrow another executable edition. Runtime
  preparation revalidates the selected edition without extraction/cache.
  Native startup binds the complete LE world, copied gameplay profile, fresh
  pools, graphics, font and program metadata. Native keyboard turns/steps and
  idle use WORLD; native base-wall/HUD presentation avoids PC metadata.
  Boot diagnostics report dm1-iigs-runtime with no invented title frames.
  The separate source gate requires native world/assets/font/draw ownership;
  existing PC startup validators remain intact. Eleven targeted tests pass
  without skips (13.49 s): nine original-media tests plus two existing PC
  creature-info tests. Both original editions pass actual CLI rotation and
  menu launch; M11 additionally verifies HoC forward/back steps, restart and
  double shutdown. Both public scan APIs verify exact file provenance and
  reject a missing-program disk beside complete originals. FM Towns keeps
  AUTO priority with its canonical original archive beside IIGS; a rebuilt
  PC34 CLI also reaches the first world. Catalog checks pass; 21 catalogs
  change source-reference lines only. This is basic native first-world
  functionality, not full IIGS support: intro, DOC audio, champion/UI actions,
  mouse input and remaining scene consumers are still unfinished.

- 2026-10-16: Connected native IIGS C127 mirror selection, cancel and
  resurrection to original party-square TEXTSTRING data, C026 portraits,
  C040 panel and native input zones. Hidden skill experience lives in the
  twenty-skill lifecycle owner; only four base skills occupy ChampionState.
  Native hexadecimal statistics, Luck minimum, food/water RNG and vitals
  are retained. Equipment follows original Thing order and native slot
  selection; cancellation preserves the wall chain and acceptance unlinks
  possessions and disables the source sensor. Original-media tests follow
  22 normal corridor steps to ELIJA in both editions, through raw PO and
  native 7z, and verify identity, attributes, skills and all four original
  possessions across selection/cancel/accept. This does not prove all heroes,
  equipment modifier side effects, reincarnation or full IIGS gameplay.
  Actual native modal and post-accept Draw dispatch, source pointer selection
  and pointer cancellation are also exercised. Eleven targeted tests pass
  without skips (12.77 s), including nine original-media tests and two PC
  creature-info regressions. The rebuilt PC34 CLI first-world/turn probe,
  localization catalog check and hash harmonization check also pass.
- 2026-10-16: Fixed discovery of the unchanged original FM Towns ZIP after
  renaming. A bounded physical MD5 search and explicit large-original-file
  admission locate it; existing inner media hashes still authenticate launch.
  The real mixed `towns.zip`/IIGS CLI test retains FM Towns AUTO priority.

- 2026-10-16: Applied native IIGS F0299 statistic/maximum-mana modifiers
  and F0301 equipment activation during candidate selection, in original
  Thing order. Lifecycle and visible champion fields retain modifier values;
  torch/scroll/junk activation synchronizes both raw and decoded objects.
  Original cancellation does not undo object activation. Real corridor walks
  recruit ZED, CHANI and BORIS after ELIJA, verifying the original torch,
  Moonstone and Rabbit's Foot across cancel/reselect/accept and later ticks.
  Both original editions and raw PO/native 7z transports retain coverage.
  This proves those original equipment cases, not every modifier or hero.
  Twelve targeted tests pass without skips (13.59 s), including nine
  original-media tests and three existing PC regressions. The rebuilt PC34
  CLI first-world/turn probe and localization catalog check also pass.
- 2026-10-16: Fixed the shared LE scroll icon getter to read Closed from
  property bits 10..15 instead of text-reference bits. A real IIGS scroll
  (Thing 0x1c00, text reference 33) reproduces the old wrong icon after the
  original opening operation; the corrected getter returns open icon 30
  while preserving its text reference. No replacement game payload is used.

- 2026-10-16: Connected native IIGS movement and idle to the live source
  queue instead of the observation-only generic command path. The original
  pressure plate at (6,9) now schedules its real door event, opens (5,9),
  and permits ordinary corridor movement to the level-one stairs. Native
  map changes use the existing transactional F0194/F0195 handoff without an
  extra tick; all fifteen original destination groups retain source IDs,
  positions, types and GS profiles on arrival. New C37 events run on a later
  tick rather than moving those groups immediately during arrival.
- 2026-10-16: Restored native periodic torch decay and selected the actual
  GS dungeon palette from an admitted F0337 light result. Both original
  editions, raw PO/native 7z and restarts verify first descent, torch fuel,
  a genuinely dimmer palette row, all sixteen published dungeon colors and
  all sixteen independent interface colors through the existing RGB6 getter.
  Shared F0337 admission preserves corrupt/duplicate torch rejection while
  ordinary bounded hand objects contribute zero; original unlit charged
  torch data verifies the source's charge-only calculation. Native audio
  requests explicitly remain silent until the DOC path is implemented.
  This is functional progression/light coverage, not full campaign support
  or original-screen visual parity.
  Fifteen targeted tests pass without skips (16.30 s): nine original-media
  tests and six existing PC regressions, including movement, F0195 and light
  admission. The rebuilt PC34 CLI first-world/turn probe and localization
  catalog check also pass. Build output contains no C compiler warnings;
  existing local SDL deployment/linker warnings remain environmental.

- 2026-10-16: Connected ordinary native IIGS inventory opening/switching and
  all thirty body/backpack slots to the original G0030/G0449 coordinates,
  G0038 allowed-slot masks and C042..C048 icon banks. Both executable editions
  verify complete original table spans and independently pinned digests.
  Source F0300/F0301 removal/addition preserves typed/raw activation and
  lifecycle modifiers while inventory selection remains separate from leader.
  Real ZED torch, CHANI Moonstone and BORIS Rabbit's Foot checks cover pickup,
  rejected head placement, re-equipping and occupied cross-champion exchanges;
  exact Thing ownership, carried loads, fuel and current mana are preserved.
  Held pointer movement uses the native icon; the generic PC cursor cannot
  overdraw it. Native Draw is exercised after swaps. Seventeen targeted tests
  pass without skips (16.85 s), including nine original-media tests and eight
  existing PC regressions. This does not complete inventory/gameplay: chest,
  eye/mouth, consumption, names, reincarnation and derived maximum-load refresh
  remain open, along with the previously documented native audio/scene gaps.

- 2026-10-16: Replaced the duplicated initial champion capacity formula
  with the existing complete F0309 calculation and refreshed native IIGS
  capacity after equipment/periodic effects and before movement. Authentic
  LINFLAS recruitment in both original editions reproduces Elven Boots
  capacity 490, removal 460 and re-equipment 490 through ordinary inventory
  clicks, preserving unique Thing ownership, carried weight and original
  strength/stamina. Eight later idle ticks preserve the equipped result.
  Three original-media tests pass without skips (17.55 s); four rebuilt
  PC source/inventory/movement regression tests and the rebuilt PC34 CLI
  first-world/turn probe pass. Original runtime stamina-depletion/wound
  capacity scenarios and complete native interaction remain open.

- 2026-10-16: Connected native IIGS food consumption through its original
  G0449 mouth command, G0242 nutrition table and C048 mouth icons. The bounded
  existing LE transaction retires the actual food record and updates the
  selected inventory champion, independently of the leader's carried weight.
  Both original editions recruit ELIJA and SYRA through actual corridors;
  ELIJA's BlueBox is rejected and SYRA's original Apple is consumed once.
  Food/lifecycle values, free raw/typed record, ownership and leader-load
  changes are checked. Four actual native Draw frames alternate 206/205 and
  require matching presentation acknowledgements and eight source edges each;
  input and idle cannot advance the world during those waits. Edition 2.1
  also exercises the elapsed-ms host adapter at the final edge of each frame.
  The host profile explicitly uses nominal NTSC 60 Hz. Original SetHeartBeat
  follows the machine video mode; PAL 50 Hz selection and exact hardware-rate
  capture remain open. Retained drinks, potions and the empty-hand food/water
  panel are not enabled by this food-only change. This is not complete native
  inventory or game support.
  Nineteen targeted tests pass without skips (166.55 s), including ten
  original-media tests and the rebuilt PC object corpus with deferred food
  completion. The rebuilt PC34 CLI first-world/turn probe, localization
  catalog check and staged Gitleaks scan also pass. Source review found no
  blockers; this does not establish original hardware timing or visual parity.

- 2026-10-16: Implemented source-specific native IIGS DOC stereo playback
  from authenticated original program/graphics bytes. The owned 34-sound bank
  feeds fifteen oscillator pairs with native integer channel volumes, zero
  stops, aligned 64 KB page residency, source LRU eviction and latest-pair
  replacement semantics. Rendering uses exact rational DOC scan time and the
  original accumulator order; allocation and decoding occur only at binding.
  The SDL transport is independent stereo F32 at 48000 Hz, shares device and
  user settings, locks requests/snapshots, preserves host pause ownership and
  destroys the stream before its source bank. It never uses PC decoders or
  generated fallback. Nominal DOC clock 7159090 Hz and fixed float headroom
  are explicit host policies, not claims of captured analog hardware parity.
- 2026-10-16: Connected native local, positioned and pending sound requests
  without flattening stereo/source coordinates. Shared semantic IDs translate
  to the GS bank once; native attacks use authenticated G0244 and native
  creature ordinals. Both programs verify the complete G0244 byte span and
  all 35 semantic translations / 27 creature attack and movement classes.
  Original gameplay checks cover the actual exit-door rattle at (5,9) from
  party (6,9), selected-recipient Apple completion sound 8 after its final
  wait, and silent empty-party wall collision. Generic host switch/bump cues
  are excluded until their GS source-owner/damage consumers are bound.
  Native wall-bump damage/C18 and audible-sensor C01 remain open; projectile
  impact coordinates were source-reviewed but lack authentic runtime coverage.
  Full native interaction/campaign and hardware audio parity remain unfinished.
  Final validation: nineteen targeted tests pass without skips (153.95 s),
  including ten original-media tests and the rebuilt 976-record PC object
  corpus. The SDL dummy device is enabled for this run: its PC C08 transport
  assertion correctly fails when SDL is globally disabled. A separate run
  requires the native SDL backend and verifies callbacks/pause/volume/restart
  in both original editions. The rebuilt PC34 CLI first-world/turn probe,
  localization catalog check and redacted staged Gitleaks scan pass.

- 2026-10-16: Connected native IIGS blocked-wall damage to the original
  F0286/F0321 selector order and WORLD pending combat owner. Ordinary input
  against ELIJA's original Hall mirror wall stages torso/leg self damage,
  advances the source RNG in order, plays positioned DOC sound 18 at the
  blocked destination, and applies HP damage once on the next F0320 tick.
  The original-media startup test passes for both 2.0 and 2.1 editions with
  SDL dummy audio. Audible sensor C01 and full campaign/hardware parity remain
  open.

- 2026-10-16: Routed authenticated Apple IIGS audible party floor sensors to
  native prioritized DOC C01 requests at the triggering square. The receipt
  reevaluates RevertEffect/HOLD in sensor list order for source and final
  destination passes, including pit/teleporter replay, and retains the
  correct party-square predicate for same-square turns. Both original 2.0
  and 2.1 media verify the Hall exit pressure plate at (6,9) through ordinary
  input, with one local stereo C01 trigger. Wall-click and object/group
  audible sensor paths remain open.

- 2026-10-16: Corrected the direct PC34 CLI selector boundary. ReDMCSB's
  I34E selector waits for a command after drawing its closed entrance; choosing
  `--game dm1` identifies the edition and no longer synthesizes that Enter
  command. The direct route now waits for Enter/E or a click on the source
  Enter hitbox, while the M12 New Game choice remains the explicit command.
  Close/Escape exits the wait, and a finite CLI duration does not claim that
  gameplay started. Manual Cocoa verification confirmed the closed selector
  stays visible until input and Enter reaches FIRES. The 32 door steps remain
  one VGA retrace each: 0.53 s at this 60 Hz display versus 0.46 s at the
  source's modeled 70 Hz; adding frames would diverge from I34E timing.
  Native mouse click acceptance, slower-than-source user preference, first
  dungeon pose parity and motion presentation latency remain open.
- 2026-10-19: Implemented ReDMCSB `MEMORY.C:F0608` / G2004 localized graphic
  selection for the ten shared Amiga 3.6 English indices. M11 now resolves
  them to the original French or German records selected with the dungeon
  language, before loading or querying dimensions. The authentic Amiga 3.6
  archive test checks all ten source index mappings and compares the seven
  corresponding decoded bitmap records for EN/FR/DE; the CLI test checks the
  localized entrance graphic through the production launch route. This verifies source asset
  selection, not complete translation or visual parity.

- 2026-10-21: Stabilized DM1 real-media test isolation across DOS and Atari ST.
  DOS now gets a private HOME/config path, preventing a user's saved game from
  changing the expected first-world position. The Atari ST HoC route also gets
  a fresh config so stale window dimensions cannot invalidate its scripted
  portrait click. Corrected the PC34 HoC mirror material test to distinguish
  F0107's native side/front bitmap offset from G0190's derived-cache offset,
  and bound its party/HUD probe directly to the PC34 archive instead of
  scanning a mixed-edition data directory. Verification: the 17-test DM1
  archive startup matrix had 14 passes, two profile-contaminated failures and
  one demo edition skip; isolated DOS and Atari ST reruns both passed.
  Authentic first-monster combat passed on PC34, Amiga 2.0 and
  Atari ST; the PC34 mirror material and four-champion HUD/hand-slot probes
  passed. These tests verify selected startup and runtime slices, not complete
  cross-platform parity.
- 2026-10-24: DM1 source startup waits now subtract time spent in a display
  present before waiting out the remaining source interval. This covers the
  PC34 Entrance door's 55 ms step, PC34 title frames, shared Entrance waits,
  and Atari ST/Amiga SWSH palette timing. The timing probe covers 8, 17 and
  33 ms present costs and verifies that a present past the source deadline
  adds no extra delay. A 30 Hz present remains quantized by the display's
  retrace; physical 30/60/120 Hz capture remains pending.
- 2026-10-24: Re-ran the authentic DM1 Amiga 3.6 and Atari ST 1.2 startup
  matrices on the M4 against the installed original archives. The Amiga test
  passed CLI language selection and the M12 F0441 entrance/runtime route; the
  Atari test passed the M12 Hall C127 choice, first HoC runtime state, and
  native input matrix. SDL dummy-display coverage does not prove native display
  or visual parity.
- 2026-10-25: Fixed the Apple IIGS mouth-click admission gate to follow the
  source-owned `AllowedSlots` rules for original potions and charged water
  flasks, alongside the existing validated food path. Against authentic IIGS
  2.0 and 2.1 software, the real-media test now recruits ELIJA, walks through
  HoC to the original water flask at map 0 (4,15), picks it up through native
  input, and verifies drinking adds 800 water up to the source cap, consumes
  one charge, and retains the flask in the unique hand owner. The test passed
  for both original editions. Potion discovery-to-use and complete IIGS parity
  remain unverified.

- 2026-10-30: ReDMCSB's `FILENAME.C` and `LOADSAVE.C:F0435` bind PC34's base
  `GRAPHICS.DAT` and `DUNGEON.DAT` to the same `DATA` directory. Discovery
  previously let a root graphics orphan borrow a nested installation's world
  and could accept a wrong standard `DUNGEON.DAT` when a renamed valid world
  was nearby. PC34 now accepts renamed worlds only from the selected graphics
  directory and treats a present but invalid or ambiguous standard world as a
  terminal ownership failure. Authentic tests cover a complete nested package
  beside a root orphan, renamed worlds, wrong-native worlds, and ambiguity.
  `dm1_v1_pc34_loose_startup_paths_real_media` and
  `dm1_v1_pc34_native_cli_boot` passed against original PC34 media. These
  checks verify startup ownership and runtime entry, not complete visual
  parity.

- 2026-10-30: Fixed authentic Apple IIGS floor-item drops after the first
  descent. The source map can retain a Thing-list flag with an empty compact
  SFT row; `F0514_DUNGEON_LinkThingToList_Compat` now reuses that row as the
  new head without changing column offsets. ReDMCSB `DUNGEON.C:F0163` confirms
  the flagged-square path resolves the existing row through `F0161`. The
  focused F0514/F0515 test and `m11_dm1_iigs_startup_real_media` passed. The
  authentic-media test checks that the original torch drops to the current
  floor square, is picked up again, and returns to the same champion hand
  without losing or duplicating its Thing. `--debug` also reports a single
  action-scoped floor-drop receipt (source, map square, Thing ID, compact SFT
  row, list flag, and chain head before/after); it is gated so ordinary play
  stays quiet. This is a gameplay transaction fix, not a claim of complete
  IIGS parity.

- 2026-10-31: Corrected DM1 PC34 floor version-checker C009 execution to
  evaluate the original sensor record through `F0722_SENSOR_EvaluateFloor_Compat`.
  This preserves `RevertEffect`, the DM1 V2.0 threshold, WALK_ON-only behavior,
  HOLD resolution, and the source delay when `F0710_SENSOR_Execute_Compat`
  creates the remote effect. ReDMCSB `MOVESENS.C:F0276` applies the version
  test at lines 1716-1723 and XORs `RevertEffect` in the common trigger path.
  The focused version-gate test covers threshold and inverted-trigger cases.
  C009 is not used by the original dungeon, so this verifies source logic and
  its compatibility interface rather than an original-media campaign route.

- 2026-11-01: Extended the authentic Apple IIGS 2.0/2.1 M11 real-media test
  with a source-owned KU potion transaction. It finds the original type-seven,
  power-128 KU potion in the HoC Thing lists, picks it up through M11 input and
  uses the inventory mouth hit target. Strength increases by the ReDMCSB
  `PANEL.C:F0349:1863-1865` amount (+8), the source potion becomes an empty
  flask, and the unique hand owner and empty-flask icon remain. Both original
  IIGS editions passed twice. The test controls party location to isolate the
  original item-use transaction; it does not verify the campaign route or
  complete IIGS gameplay parity.

- 2026-11-02: Tightened the DM1 PC3.4 F0179 aspect-update input contract to
  accept only `-1` for ReDMCSB `GROUP.C:2074` C32 group-wide updates; values
  below `-1` now fail before mutating aspects, RNG, or the result receipt.
  The focused F0179/F0180/F0183/F0184 regression passed with strict compiler
  warnings. This guards malformed compatibility calls and does not claim
  attack-event trace or gameplay parity.

- 2026-11-26: Routed ReDMCSB `GROUP.C:F0179` active-group sound requests into
  `TickResult` on staged `NEWMAP.C:F0003` transitions and result-bearing
  generator/deferred-F0267 arrivals. Generator arrivals request audible
  teleporter sounds before F0183/F0179 and the F0185 generation buzz after,
  matching ReDMCSB `MOVESENS.C`/`GROUP.C` order. A successful F0183 admission
  forwards Couatl movement or Animated Armour requests; a rejected staged
  handoff publishes no sound. The world-tick orchestrator and direct M11
  transition callers consume these emissions through the standard handler.
  The focused changed C source passes a C11 syntax check. The earlier staged
  map-transition path passed GitHub Actions run 45887505469; the added
  generator/deferred-arrival path is awaiting its CI run.
  Authentic sound-priority arbitration and edition metadata beyond I34 remain
  unverified.
- 2026-12-04: Corrected the ReDMCSB `GROUP.C` F0209 C33-C36 continuation
  handoff. T0209136 adds incoming `C.Ticks` to both the copied event time and
  the F0179 aspect deadline before F0208. The runtime already carried that
  delay in its event time but omitted it from the requested deadline, so
  F0208 could promote the continuation back to C33-C36. The M10 bridge now
  adds the source delay only for C33-C36 to C38-C41 handoffs; C38-C41 keeps
  the separately resolved F0179 timestamp. The focused four-slot regression
  verifies deterministic F0208 `C.Ticks` values 2, 3, 2, and 2. The combined
  M10 C006 suite later exposed a stale Lord Chaos/C37 test expectation. It
  required the legacy `CREATURE_TICK` queue kind, while the active F0209 route
  stores F0180's source C37 as `CREATURE_REACTION` with event type 37 in aux2.
  The test now verifies C37, adjacent location, due tick, group identity and
  the explicit C.Ticks marker. The generated-group F0267 resolver also now
  preserves raw C04 direction/cell state before the group is linked and
  admitted to ACTIVE_GROUP, matching GROUP.C:F0185's call order before F0183.
  Cross-map and multi-hop synthetic teleporter tests pass with authenticated
  two-record C01 fixtures; focused teleporter and pit-death CTests, the F0214
  projectile focus, and the full C006 executable pass on current main. An
  authentic PC34 runtime trace is still needed before claiming real-dungeon
  parity.
  The single-creature moving pit-death test now expects only the pit Random(6)
  draw: ReDMCSB GROUP.C:F0190 only calls F0186 in its multi-creature branch,
  and MOVESENS.C:F0267 only calls F0187 for recorded moving cells. The focused
  pit-death test passes. The complete C006 executable passes with the current
  main baseline.

- 2026-12-04: Restored the PC34 selected-install ownership guard after the
  original-media loose-startup matrix exposed a regression. A present but
  hash-invalid native `DUNGEON.DAT` now rejects the selected installation
  rather than being reclassified as missing and bypassed by a renamed valid
  world. Renamed dungeon data remains supported when the native filename is
  absent. The focused real-media conflict regression passed (8.13 s), followed
  by the full authenticated PC34 CLI/menu matrix (203.46 s). This proves the
  selected-directory startup ownership contract; it does not establish full
  DM1 gameplay or visual parity.
- 2026-12-04: Added a transactional Atari ST v1.0 session loader for the M11
  DM1 path. It joins authenticated C0-C4 state, restores saved movement and
  spell sidecars, validates queue ownership, and maps supported C11/C12, C32,
  C37, and C53 events into the live timeline. Champion runtime stats now keep
  the signed 16-bit values present in Atari saves (including negative mana),
  and the stat panel prints them as signed values. The authentic local Atari
  save regression and the champion panel/native export regressions pass after
  a clean build. An end-to-end regression now loads the authentic local save
  through M11_GameView_LoadDm1SavePath and checks the restored world, timeline,
  movement state, spell caster, and Atari runtime origin. It advances the game
  clock, accepts a turn command after resume, and advances 32 further ticks
  until the five saved events drain; it checks party direction and timeline
  state. The Atari regression passes 109/109 with the local save disk.

- 2026-12-04: Atari C29-C31 danger, projectile-hit and party-adjacent events
  now resolve their unique live C04 group owner from B.Location and require
  matching ACTIVE_GROUP state before becoming creature-reaction timeline
  events. Checksum-valid in-memory C32-to-C29/C30/C31 mutations verify all
  three mappings; the C29 case also verifies M11 dispatch through 32 ticks.
  Authentic-media coverage still has no C29-C31 record.

- 2026-12-04: Completed the FMTowns F20 floor-pit viewport route against
  authentic F20E and F20J media. The D0 scheduler now consumes F0125/F0126's
  F0104 pit step before its F0115 tail, including the mirrored D0R route.
  The runtime capture checks all 12 natural visible-pit zones in the final
  framebuffer after HUD composition, plus the three source-selected invisible
  center-depth graphics. ReDMCSB COORD.C G3016 places C007 at x=0; correcting
  the test from PC34's x=48 assumption exposed and verified the D0R pixels at
  C861. The focused real-media capture passes for both F20E and F20J, and the
  existing PC34 baseline passes. Natural invisible-pit locations and animated
  transition captures remain unverified.
- 2026-12-04: Atari C33-C36 aspect and C38-C41 behavior reaction records now
  preserve their C.Ticks payload and map to a validated active C04/ACTIVE_GROUP
  owner. Per-creature type ordinals must resolve inside the live source group.
  Checksum-valid Atari save mutations verify the accepted C33/C38 forms, and
  both M11 C33 and C38 events dispatch through 32 resumed ticks. The authentic
  save has no per-creature reaction records; C34-C36/C39-C41 require a fixture
  whose source group has the corresponding creature ordinal.
- 2026-12-04: Fixed Atari C11 resume ownership. M11 previously discarded the
  action-enable sidecars on save adoption, so the authenticated C11 reached its
  due tick but could not pass the runtime owner/ordinal gate. Resume now keeps
  C2 ActionIndex/ActionDefense when exactly one authenticated C11 owns that
  champion, reconstructs the M11 cooldown/action/ordinal sidecars, and lets the
  due C11 perform the source action-defense cleanup. A synthetic C2/C3/C4
  fixture rewrites and reauthenticates all three parts, checks lock restoration,
  advances through the event, and checks lock cleanup. The authentic local
  Atari regression passes 122/122 checks; the live save itself contains no C11.
- 2026-12-04: Added Atari C75 poison-event import using the source big-endian
  `B.Attack`, `Priority` champion owner, and C2 `PoisonEventCount`. The session
  materializer now validates active C75 ownership/counts against C2 before
  publishing. A checksummed C2/C3/C4 fixture resumes through M11, applies the
  terminal one-point poison tick, drains the count, and verifies a mismatched
  count rejects transactionally. The direct authentic Atari regression passes
  131/131 checks; the installed authentic save contains no C75 event.
- 2026-12-04: Extended the authenticated Atari C75 resume fixture to two
  poison ticks. It verifies the first hit retains the active chain, advances
  through the 36-tick continuation, then verifies a second hit and terminal
  count cleanup. The direct Atari regression passes 132/132 checks.

- 2026-12-04: Added Atari C71/C73/C79 saved counter timers for invisibility,
  Thieves' Eye and Footprints. Their zero Priority and unused B/C semantics
  follow ReDMCSB TIMELINE.C and MENU.C. Authenticated C2/C3/C4 mutations load
  through M11 and verify each saved counter starts at one and expires to zero
  in both magic and lifecycle mirrors. Direct Atari regression: 152/152 checks.
  These synthetic timers do not establish original-runtime capture parity.

- 2026-12-04: Added Atari C72/C74/C77/C78 shield-expiry import. C72 retains
  signed big-endian Defense and champion ownership; party shields require
  positive Defense and zero Priority. Authenticated M11 resume fixtures use
  distinct shield accumulators and verify that expiry changes only the owning
  accumulator (and its lifecycle mirror). C72 exercises negative Defense;
  party timers exercise 0x0102 to detect byte swapping. Direct Atari regression
  passes 176/176 checks. Authentic runtime capture parity remains open.

- 2026-12-04: Added Atari C70 light timers with signed big-endian LightPower,
  zero Priority and valid nonzero magnitudes through 15. Authenticated M11
  fixtures verify +2/-2 apply G0039's seven-unit signed light change, retain
  the native C70 continuation with weaker +1/-1 power, and reject magnitude
  16 without publishing partial state. Direct Atari regression: 192/192 checks.
  The installed authentic save contains no C70; original capture parity is open.

- 2026-12-04: Added Atari C01 door animation and C02 door destruction import.
  The adapter validates the actual loaded door square and bounded location;
  C01 accepts resolved SET/CLEAR effects while C02 requires zero Priority.
  Authenticated M11 fixtures find a naturally closed door in the original save,
  verify opening progress and continuation to fully open, verify destruction
  reaches state five, and reject invalid locations transactionally. Direct
  Atari regression: 212/212 checks. This covers synthetic saved-event payloads
  on authentic dungeon tiles, not an original runtime door-event capture.

- 2026-12-04: Added Atari C05-C10 square-event import. The mapper preserves
  Cell/Effect and Priority for the existing M10 dispatcher, validates effects
  and C06 wall cells, and binds C07 to an actual loaded fakewall as PC34 does.
  Authenticated M11 fixtures find authentic pit, teleporter and fakewall tiles,
  verify SET changes their native flag, and reject invalid effects plus an
  invalid fakewall location transactionally. C05/C06/C08-C10 retain dispatcher
  ownership of location semantics. Direct Atari regression: 243/243 checks.
  Natural saved-event captures and broader square sensor parity remain open.

- 2026-12-04: Added Atari C20 delayed sounds with native 22-row sound-index
  and priority validation from DATA.C MEDIA413. A typed runtime receipt retains
  native index/priority while mapping the semantic sound to M11's shared owner;
  M10 independently checks that mapping before emission. Native wooden thud
  priority 10 does not bypass the ordinary PC34 C20 priority-70 gate. PC34 export
  explicitly rejects these Atari receipts. Authenticated M11 fixtures verify
  native 4 -> semantic 4/priority 10 and native 3 -> semantic 23/priority 60,
  exact delayed sound location, rejection of native index 22, and no emission
  for forged runtime semantic/priority. Direct Atari regression: 269/269 checks.
  This is runtime emission evidence, not physical audio playback capture.

- 2026-12-04: Added Atari C65 generator re-enable import from B.Location.
  ReDMCSB TIMELINE.C F0246 owns the first disabled sensor in that square's
  linked list; C carries no Thing identity. The authenticated M11 fixture finds
  an actual disabled sensor in the saved dungeon and verifies re-enable to the
  floor-group-generator type. Invalid location rejects without publishing
  partial world/queue state. Direct Atari regression: 280/280 checks.
  This is synthetic saved-event coverage on authentic sensor ownership.

- 2026-12-04: Added Atari C60/C61 deferred group arrivals with big-endian
  C.Slot and zero Priority. The importer binds canonical raw/decoded C04,
  requires F0164's detached ENDOFLIST state, and rejects any group still linked
  on any map before publishing. Authenticated M11 fixtures detach an existing
  source group whose type is allowed on its map, verify a single reinsertion,
  silent versus audible buzz, and transactional rejection of an already-linked
  owner or non-group Thing. Direct Atari regression: 304/304 checks.
  The save contains other linked groups whose types fail their saved map's
  allowed list (e.g. group23/type27 on map2 list16,7,10); they are not used as
  successful arrival fixtures. Investigate that source/canonical-data mismatch
  separately. Retry and original runtime arrival captures remain open.

- 2026-12-04: Added authenticated Atari C60/C61 blocked-arrival coverage.
  An existing group blocks the target; M11 retains exactly one retry at the
  original deadline plus five ticks and emits no arrival buzz. F0164 unlinks
  the blocker while an object retains the square list; the retry inserts the
  deferred group once at the exact target and only C61 emits one buzz.
  Direct Atari regression: 316/316 checks. An empty-square F0164 variant
  exposed an SFT compaction coordinate shift and needs a separate runtime fix.

- 2026-12-04: Fixed Atari/Amiga big-endian F0434 thing-record normalization.
  The byte-order helper now preserves C04 `Type`/`Cells` and C14
  `KineticEnergy`/`Attack` at record offset 4 for every row (16-byte group,
  8-byte projectile stride). It previously skipped only the first row, so
  later authentic groups could decode to invalid creature types. The focused
  `test_dm1_v1_dungeon_data_pc34_compat` regression now loads three records of
  each type and checks every row's preserved bytes plus surrounding word fields;
  all 7 tests pass. The authentic local Atari save's 253 F0434 group rows also
  match their exact big-endian source bytes, including decoded type/cells,
  health and behavior fields. This rules out the byte-swap helper as the cause
  of the remaining map-allowed-list observations; those rows need a separate
  source-semantic review.

- 2026-12-04: Fixed group arrivals into an empty square after SFT compaction.
  The orchestrator treated an insertion index as an existing SFT entry and
  overwrote a neighboring square without setting the target's list flag.
  Both full arrival and F0249 head-only linking now use F0163/F0514 for empty
  squares and preserve head-first group order on populated squares. The Atari
  blocked-retry fixture now unlinks a sole blocker, verifies count/flag removal,
  then verifies exact target insertion, compact count/flag restoration and
  matching canonical raw/decoded C04 links. Direct Atari regression: 320 checks.

- 2026-12-04: Added Atari C24 fluxcage expiry through the shared canonical
  saved-event adapter already used by PC34. The Atari wrapper normalizes only
  big-endian C.Slot; canonical C15 identity, unique square linkage, raw-record
  fingerprint and runtime explosion ownership retain the common validation.
  A synthetic fluxcage uses an actual spare C15 slot and authenticated C3/C4
  in the original local dungeon. M11 expiry removes that exact C15 and keeps
  its former neighbor. Wrong priority, swapped-endian slot and invalid location
  reject transactionally. Direct Atari regression: 335/335 checks. The original
  local save contains no C24; original-runtime fluxcage capture remains open.
- 2026-12-04: Added Atari C25 explosion resume through the shared canonical
  adapter, normalizing BE C.Slot and requiring F0213's zero Priority. F0220
  continuation copies the event while incrementing time. An authenticated
  poison-cloud fixture restores linked C15/type7/attack128, transitions the
  party onto that controlled cloud square, verifies damage, decayed raw attack
  and one fingerprint-owned continuation retaining the source C15. Wrong
  priority, endian-swapped slot and invalid location reject transactionally.
  Direct Atari regression: 351/351 checks. These synthetic owner inputs do not
  establish original saved C25 or whole-dungeon explosion parity.
- 2026-12-04: Added Atari C48/C49 projectile resume via the shared canonical
  adapter. The Atari boundary normalizes BE B.Slot/C.Projectile, carries the
  original C3 event-pool index for reciprocal C14.EventIndex validation, and
  requires exact linked C14 cell/slot ownership and supported associated items
  or native magical slots. Authenticated M11 fixtures verify grace/motion fields,
  wall-impact retirement and a source-owned fireball, plus a kinetic scroll
  constructed in an unowned free source slot and dropped exactly once.
  Reciprocal event-index, wrong Thing and packed-location mismatches reject
  transactionally. Direct Atari regression: 390/390 checks. Original saved
  projectile captures, open-flight and every impact outcome remain unverified.

- 2026-12-04: Generalized F20 D2C/D3C center-cell F0115 floor-item rendering
  from three objects to all 180 G0237 object-info rows. The painter now uses
  the complete MEDIA508 G0209 derived-index table, and the authentic-media test
  compares all source pixels across both center cells, both depths, and F20E
  and F20J (720 draws per edition). The same comparison caught and fixed the
  Apple aspect-27 cache offset: ReDMCSB G0209 row 27 specifies 58, producing
  D3C/D2C IDs 162/163. Focused test passed; broader live HoC poses and other
  depth routes remain in TODO-dm1.md.
- 2026-12-04: Fixed FM Towns D0C floor-item pickup targets. F0115 marks these
  center-lane objects grabbable and updates G2210 from the actual F0791 box;
  Firestaff now publishes that rendered rectangle as a frame-local C080 target.
  The original-media FM Towns item transaction test failed before this change
  and now passes through pickup, inventory placement and floor drop.

- 2026-12-04: Added Atari C13 rebirth receipts using the shared source plan's
  champion/cell/step validation. M11's ordinary idle/attack/spell/door-action
  tick paths previously let F0884 consume pending C13 without F0255; those DM1
  paths now dispatch due rebirth first, matching the existing movement owner.
  The existing movement dispatch remains unchanged. An authenticated saved
  step-zero fixture revives a dead champion with F0283's health penalty, then
  accepts movement without a second health reduction. Invalid owner/cell/step
  reject transactionally. Full controlled-chain verification is recorded below;
  natural altar interaction and original-runtime captures remain unverified.

- 2026-12-04: Extended Atari C13 to a full authenticated saved 2->1->0
  fixture. A free raw C10 slot holds champion1's bones (ChargeCount bits15:14)
  linked on an original wall square; the saved pending event is the controlled
  evidence that F0374 already triggered. Idle ticks stage rebirth, consume only
  matching bones, revive with exact health reduction, and allow later movement
  without double revival. Wrong-owner bones remain linked and prevent revival.
  The shared C13 raw validator incorrectly read ChargeCount at bits10:9; it now
  agrees with DEFS.H MEDIA016 and canonical decode_junk at bits15:14.
  The PC34 synthetic regression now executes its previously unreachable live
  2->1->0 assertions with champion2's canonical bones and a missing-bones abort;
  the separate generic F0435 boundary still does not synthesize follow-ups.
  Direct Atari regression: 422/422 checks. This proves controlled saved-event
  execution on original map data; it does not prove a natural altar click or
  original-runtime framebuffer parity.

- 2026-12-04: Rearmed M11 F0319 after F0283 restores living health. The
  death guard now recognizes bones through live dungeon, hand, inventory and
  nested ownership chains instead of treating every allocated orphan as a
  current death receipt. Open chests use their live G0425 slot mirror rather
  than stale raw contents. This preserves early Atari's source BUG0_25 orphan
  behavior without preventing a later death from producing new bones.
  The authenticated C13 fixture now proves revival->second death creates one
  new bones record and repeated death probes do not duplicate it. Controlled
  resumed hand, inventory, closed-chest and open-chest ownership each suppress
  duplicate bones correctly. Direct Atari regression: 439/439 checks.

- 2026-12-04: Ran the PC34 handoff regression with the authentic local
  multilingual DUNGEON.DAT. Fixed its obsolete failure-report assertion:
  diagnostic reports may change on a rejected import, while the runtime world
  must remain unchanged. All three authenticated out-of-bounds pose mutations
  now exercise that runtime transaction check. The complete configured test
  passes; provenance-attested original PC34 saved-game corpus is still absent.

- 2026-12-04: Added an authentic PC34 hidden-pit movement regression. After
  recruiting a Hall champion, a controlled map-11 approach pose reaches the
  original C003 plate at (12,25) through ordinary M11 input. Its four sensors
  toggle the source pits at (10,26..29) from 0x44 to 0x4c. Ordinary movement
  then falls to map12 (5,16), independently checked through F0154's original
  map-offset join, and loses exactly 20 HP. The original media CTest passes;
  absent media is skipped, never counted as a pass. No dungeon fixture patches
  are used. This does not establish a natural campaign route to level 11 or
  original-runtime pixel parity.

- 2026-12-04: Added explicit transient C13 bones-reclaim policy. ReDMCSB
  TIMELINE.C MEDIA346 reclaims consumed C10 bones for PC34/A36; supported
  early Atari, A2x, F20 and GS editions preserve the documented orphan bug.
  Unknown source identity stays explicitly UNBOUND and retains prior orphan
  behavior without claiming edition parity. All 18 supported DM1 catalogue
  entries are checked against their actual immutable registry MD5 and source
  policy; no DM1 Mac/F31 entries exist in that registry. PC34, Atari Format1
  and A20 adapters bind source policy independently, authenticated M11 startup
  and every resume rebind it, and native adoption retains current source config.
  The field is omitted from native bytes/hash as executable configuration;
  serialization tests prove byte identity and no fabricated policy on decode.
  PC34 champion2 bones now become raw/decoded NextNONE after C13; Atari1 bones
  remain raw/decoded orphan ENDOFLIST. Focused PC34 and M11 C13 tests pass.
  Authentic PC34 and Atari first-combat startup tests also assert that normal
  M11/M12 launch binds the correct source policy before gameplay begins.
  The direct local Atari regression passes 466/466 checks after this policy
  batch; synthetic PC34 handoff and M11 C13 tests also pass. No BIOS or original
  media is copied or uploaded by this work.

- 2026-12-04: Fixed F0275 wall-object cell ownership in M11. C013 storage
  lookup and sensor context now require the clicked wall face; C013 storage
  and C016 exchange insert the held object with that face's cell, including
  rollback identity. C016 retains its source whole-square selection rule.
  The original PC34 HoC torch regression failed before the fix. PC34, Atari
  ST 1.2 and Amiga 2.0 now pass return/recovery with one live owner, then
  equipment, stairs and light. The fixture explicitly normalizes the held
  reference to cell 0; dungeon records and sensors stay authentic. Later
  campaign C016 interaction and full renderer parity are not established.

- 2026-12-04: Added the authentic PC34 Vi-altar input route. M11 pointer
  input recruits two original HoC champions; ordinary movement with real idle
  pacing reaches the source altar at map0 (4,18). One controlled zero-health
  fixture enters production F0319, which creates the bones. Their rendered
  F0115 target is picked up through normal pointer input, and a normal altar
  click creates C13 without event injection. Idle ticks revive the first hero
  with exact F0863 health, leave the second alive and reclaim the PC34 bones.
  The original-media CTest passes; unavailable selected media returns skip 77.
  This does not establish a combat-caused death or original-runtime pixels.

- 2026-12-04: Added a natural PC34 campaign prefix through HoC recruitment,
  torch pickup/equipment, stairs, an action-menu kill of the original mummy,
  Gold Key pickup, keyhole activation and passage through door (1,3) on map1.
  There are no pose, stat, shield or dungeon fixture changes. This exposed
  F0275 consumption leaving the key orphaned: the original-media test failed
  before the fix. C004/C011/C017 now mark consumed raw and decoded records
  NextNONE before clearing the hand, following MOVESENS.C:1527-1531. Storage
  transfers remain allocated. The natural C004 test verifies floor->hand->no
  owner, the original key's pool slot and the fully opened/passable door;
  torch and Vi-altar regressions pass. Later locks, C011/C017 natural routes
  and the complete campaign remain unverified.

- 2026-12-06: Added native Apple IIGS D3 wall ornaments using ReDMCSB
  `DUNVIEW.C:F0107/F0129` frame selection, palette, padded-row alignment and
  painter order. Fixed the lazy ornament-cache reader to recognize the IIGS
  `04 81` 8104 wrapper and its little-endian expanded size; metadata bytes
  then match both original dungeon maps and ReDMCSB's ornament ordinals. The
  authentic-media test compares visible pixels for all five D3 views on both
  IIGS 2.0 and 2.1 from original PO and ZIP sources. The focused real-media
  CTest passes. This proves these D3 ornaments only, not complete IIGS visual
  parity.
- 2026-12-08: Extended the unbroken natural PC34 campaign through map7's
  original Solid-key lock. After the ordinary map6-to-map7 stair handoff and
  Solid178 pickup, IAIDO clears the authentic three-Mummy group with ten
  Katana MELEE actions chosen from the live action menu; eight receipts deal
  damage and two record source misses. Every receipt is checked against map7,
  group18 and IAIDO. The party remains alive at HP4/40/42. Ordinary inventory
  input retrieves the original Solid key, rendered keyhole input consumes it
  at Once sensor225, and the original door at (2,12) opens after one delayed
  SET. Full replay exits 0 from original local DOS PC34 data. Safe recovery,
  map8–14 and the ending remain open; see
  `docs/dm1/dm1_pc34_private_map5_campaign.md`.
- 2026-12-08: Continued the natural PC34 replay through map7's ordinary
  down stair. The map7 planner finds the original map8 stair at `(4,20)`;
  ordinary movement reaches it after opening the Solid lock, and the actual
  F0154/F0155 handoff arrives at map8 `(12,26,d2)` on tick `31218` with 10
  live groups and all three champions alive. A second natural route reaches
  original imaginary fake wall `(8,30)` and crosses into its far-side corridor
  `(8,31)` at tick `31235`, HP5/40/42. The stair planner finds no route from
  either position, even when active groups are ignored; the map census records
  eight door states and sensor targets for the remaining Level 9 puzzles.
  Original game data stayed local, and the full replay exits 0. See
  `docs/dm1/dm1_pc34_private_map5_campaign.md`.

## 2026-12-10: campaign east Key of B lock and Zoooom treasure exit

Original DOS PC34 media passed the campaign continuation registered as
`m11_dm1_pc34_campaign_level10_east_plate_real`. After recovering the second
Key of B and defeating group71, native Lo Ful Ir defeats blocking group78.
Ordinary movement reaches `(18,10)` and original C003 sensor294 opens the
portcullis `(18,11)` from `0x9c` to `0x98`. The campaign reaches `(19,12)`,
readies its second Key of B through ordinary inventory input, consumes it at
sensor295, and enters door `(20,12)`. Timed ordinary inputs then follow the
Zoooom ring and step onto the treasure square `(25,17,d1)`.

Verified locally with the original archive after a consistent Debug build on
the build host; exit status 0. No party relocation is introduced in this
continuation. Earlier campaign setup still uses test-only HP/mana refills and
lethal-health cleanup of group125. This proves neither that group's native
combat, the southern Zoooom exit, nor full Level 10 completion.

References: [Greatstone PC34 map 10](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_10.html),
[DMWeb Ian Clark walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/),
and ReDMCSB `MOVESENS.C` F0276 (party sensor) and F0272 (delayed SET).
The test planner does not simulate future floor-sensor effects, so it must visit
the portcullis plate before planning beyond the initially closed door.

## 2026-12-10: campaign Zoooom south exit and Door125

The same original-media campaign now steps south from `(22,18,d2)` to
`(22,19,d2)`, walks to Door125's button approach `(8,23)`, activates its
rendered center button, waits for the native door animation and crosses
`(7,23)` to `(6,23,d3)`. The local original-PC34 run exited 0 after a consistent
Debug rebuild. Registered as `m11_dm1_pc34_campaign_level10_zoooom_door125_real`.
The earlier test-only resource refills and group125 cleanup still apply.
Skeleton Key recovery and Level 10 completion remain open.

## 2026-12-10: campaign Skeleton Key and Level 11 descent

The south-exit campaign now continues from Door125 through the eastern
perimeter with native Lo Ful Ir fights against live route blockers. It reaches
`(21,7)`, approaches `(22,7,d0)`, clicks sensor48's wall ornament, and waits for
the native SET to open fake wall `(23,7)`. Group101 is defeated from `(23,7)`
with five Lo Ful Ir casts, reducing its original HP from 200 to 0. Rendered
floor pickup and inventory input recover its original Skeleton Key `0x28a5`
with exactly one owner.

The campaign then clears live blockers on the return route, reaches the
central keyhole from `(20,22,d3)`, readies the key through inventory input,
consumes it at sensor47, waits for fake wall `(19,23)` to open, and walks down
the original central stair to map10 `(18,24,d2)` (Level 11). The consistent
Debug build and local original-PC34 run exited 0. This verifies the Skeleton Key central-stair
Level 10 continuation under the existing earlier HP/mana refills and group125
lethal-health cleanup; it does not prove a cheat-free campaign or whole-game
completion. The route-blocker helper only probes copied party positions and
restores them before actual ordinary-input movement and combat.

## 2026-12-10: original PC34 campaign through Clockwise

The continuous campaign now recovers the original Magnifier `0x2912` on
Level 10 and takes the northern main stair into Level 11 at map10 `(4,0)`.
Ordinary rendered pickup and inventory input recover Iron Key `0x2846`,
consume it at sensor221 to open door `(10,6)`, open the original chest
`0x2404`, and recover Solid Key `0x2847`. The key is consumed at sensor208
to open fake wall `(12,6)`. Directional teleporter input completes all four
Clockwise rooms, returns through the first two rooms, and walks through the
opened continuation to `(13,6)`.

Live Wasp groups55,39,26 enter the return route after the Solid Key also
activates their corridor teleporters. Native Lo Ful Ir combat clears them;
no creature placement or tile mutation is used for this new route. The
original-media Debug run exited 0. Registered as
`m11_dm1_pc34_campaign_level11_clockwise_real` with timeout420.
Earlier campaign HP/mana refills and group125 lethal-health cleanup still
apply. This establishes this campaign segment, not cheat-free completion,
all Level 11 branches, or whole-game parity.

## 2026-12-10: campaign Level 11 Cross Key recovery

The original-PC34 campaign continues from Clockwise `(13,6)` to the north
side of Door111 at `(19,7,d2)`, presses its rendered button, waits for native
animation at `(19,8)`, and walks to `(19,11)`. Ordinary floor pickup and
inventory input recover original Cross Key `0x2879` with exactly one owner.
The local Debug run exited 0; registered as
`m11_dm1_pc34_campaign_level11_cross_key_real`. Earlier campaign test cheats
remain as documented above. Using the key, all three choice branches, the
Magnifier/Ruby Key detour and the ordinary exit remain unverified here.

## 2026-12-10: campaign western Cross Key branch

After recovering Cross Key `0x2879`, ordinary inventory and rendered keyhole
input at `(17,12,d0)` consume it at sensor315 and open door `(16,12)`.
The continuous campaign clears live route blockers with native Lo Ful Ir
and reaches `(10,25)`, the party plate for door `(11,25)`. The combat driver
replans when a creature moves away during projectile/action cooldown;
arrival remains mandatory. The original-media Debug run exited 0.
Registered as `m11_dm1_pc34_campaign_level11_cross_key_west_real`.
Earlier campaign test cheats still apply. The southern door traversal,
Water Elemental fight, other Cross Key branches and final Level 11 exit
are not established by this run.

## 2026-12-10: campaign Level 11 main exit and Water Elemental

The continuous original-PC34 campaign now steps on sensor277 at `(10,25)`,
waits for door `(11,25)` to open, crosses it, and presses Door136's rendered
button from `(11,27,d3)`. After crossing to `(9,27)`, it pursues the original
Water Elemental group150 (C020, original HP580). Thirteen ordinary Lo Des Ew
casts reduce its HP to zero, and physical group lookup confirms removal.
The native FF83 damage resolves after projectile retirement; the combat
driver checks death after waiting for the next action deadline, before
attempting another aim. No Water Elemental health or position is injected.
Caster0, ordinary mana payments, native practice/XP and live AI are used;
existing earlier campaign HP/mana refills and group125 cleanup still apply.

Ordinary movement then reaches `(15,30)`, presses Door137's rendered button,
waits for its animation, and crosses to `(24,29,d0)`. The next ordinary step
enters the original down stair `(24,28)` and arrives at map11 `(14,18,d0)`
(Level 12). The Debug original-media run exited 0. Registered as
`m11_dm1_pc34_campaign_level11_main_exit_real`, timeout420. This proves the
western main-route segment with the documented test cheats; it does not
establish every Level 11 branch, cheat-free completion or whole-game parity.

## 2026-12-10: campaign Level 12 Materializers and Topaz room switch

The joined original-PC34 campaign continues from map11 `(14,18)` to party
plate `(12,25)` and the approach `(19,23,d0)` below Topaz room Door141.
Native Lo Des Ew defeats original Materializer133 (136HP to zero, physical
group removed). On the return route, it also defeats Materializer132
(134HP to zero, removed). These are C019 Materializers, not C021 Oitus.
ReDMCSB DUNGEON.C gives C019 the non-material attribute; PROJEXPL.C F0217
rejects ordinary Fireball against it. Native Des Ew damage and removal are
required by this run, rather than inferred from successful rune input.

The campaign revisits plate `(12,25)`, waits for sensors327-330 to toggle
the actual four targets `(10,26..29)`, and requires every pit to be closed.
Ordinary movement then reaches `(4,29,d0)`, the south face of wall `(4,28)`.
Rendered wall input presses original once-only C001 sensor381; its SET opens
buttonless Door141 at `(19,22)`. The Debug original-media run exited 0.
Registered as `m11_dm1_pc34_campaign_level12_topaz_switch_real`, timeout420.
Earlier campaign HP/mana refills and group125 cleanup still apply. The
Topaz Key itself, Animated Armour combat and the remaining Level 12 route
are not established by this segment.

## 2026-12-10: scope correction for staged Level 9–12 probes

The late-game tests above start in the explicitly controlled Ruster branch:
authentic CHANI is recruited, the party is staged on map8 with controlled
Fire skill, and two empty placeholder companions were created. Their default
cells overlap. Original-data interactions and native enemy damage recorded
by those runs remain evidence for the named mechanisms under that setup;
they do not prove an uninterrupted native Hall-of-Champions campaign or
valid three-person melee formation. Earlier HP/mana and group125 caveats
were incomplete without this starting-party limitation. See TODO-dm1.md
for the ongoing replacement with original IAIDO/WUUF recruitment and the
remaining need to join the earlier natural campaign.


## 2026-12-10: recruited-party Level 9–12 route and Topaz Key

`m11_dm1_pc34_campaign_level12_topaz_key_real` recruits original CHANI,
IAIDO and WUUF through mirror input before the controlled map8 start.
It preserves their native equipment and distinct formation cells; an
invariant rejects overlapping living cells. The test sets each hero's
maximum/current HP to 2000 and continues HP/mana refills. The controlled
starting pose, Fire skill and earlier conditional group125 cleanup remain;
this is not an uninterrupted or cheat-free Hall-of-Champions campaign.

The original-PC34 Debug run passed from that start through both Keys of B,
the east lock, Zoooom, Skeleton Key, Magnifier, Clockwise, Cross Key and
western Level 11 exit to Level 12. Movement/combat follows live blockers
rather than assuming their old scripted positions. Six original thrown
items must occupy six distinct fireball plates. A detached Skeleton126 is
accepted only with exactly one original C60/C61 deferred-move event, then
must reappear and die through native combat. This follows ReDMCSB
MOVESENS.C F0265/F0267 and TIMELINE.C F0252, rather than treating a pending
move as a missing physical group.

After Materializers133/132 and sensor381, normal movement returns to the
opened Topaz room. IAIDO uses his original Katana through the action UI;
attack receipts reduce original Armour54 to zero HP and require
physical removal. Rendered floor pickup recovers original Topaz Key
`0x2897` with exactly one inventory owner. Requested late-route endpoints
now fail if execution takes an earlier diagnostic exit. This adds native
original-media regression evidence, not a production gameplay change or
proof of the remaining Level 12 route, final game or other editions.


## 2026-12-10: original Level 12 Topaz lock and passage

The recruited-party route continues from Armour54 and original Topaz Key
recovery. Ordinary movement reaches `(5,26,d0)`; the test follows the
original wall chain at `(5,25)` and requires one south-face C004 keyhole
with data186, once-only behavior and target `(6,25)`. This matches sensor418
and buttonless Door140 in the original map and
[Greatstone PC34 map12](http://greatstone.free.fr/dm/db_data/dm_pc_34/dungeon.dat/map_12.html).
Inventory UI readies
the recovered key, and rendered wall input activates that keyhole. The
run requires native door animation to reach open, sensor retirement,
exactly zero remaining key owners and an empty cursor. Ordinary movement
then enters the opened door square `(6,25)` on map11. The original-PC34
Debug run exited 0; registered as
`m11_dm1_pc34_campaign_level12_topaz_lock_real`. The preceding controlled
map8 start, Fire skill and survival-cheat limitations still apply. This
does not establish Emerald/RA/Master Key progression or game completion.


## 2026-12-10: original Level 12 Emerald Key death/drop

`m11_dm1_pc34_campaign_level12_emerald_key_real` extends the same recruited-
party route through the Topaz door. Before combat, it requires original
Animated Armour20 to be alive and carrying original `0x2898`, rendered as
Emerald Key icon188, with exactly one owner across floor, party, containers
and monster possessions. Native pursuit and IAIDO's original Katana action
UI defeat the Armour; success requires zero HP and no physical group owner.
The original key must then appear on the floor, remain uniquely owned, and
be recovered through rendered pickup into inventory. The original-PC34
Debug run passed, including the strengthened Topaz check requiring its
passage door to be closed before the keyhole click. Controlled map8 start,
Fire skill and HP/mana cheats remain as documented above. Emerald lock,
RA Key, moving pits, Master Key and lower-level exit remain unverified in
this joined route.


## 2026-12-10: Level 12 Emerald lock and original RA alcove Key

The recruited-party original-PC34 route now continues from the Emerald Key
pickup to `(4,22,d3)`, east of wall `(3,22)`. It requires original sensor419,
C004/data188, once-only SET target `(3,21)`, and closed Door142. Inventory
UI readies the actual recovered key; rendered keyhole input consumes it.
The run requires the door to open, sensor retirement, zero remaining key
owners including monster/container chains, and an empty cursor. Native
movement enters the opened door square `(3,21)`.

Ordinary movement then reaches `(1,22,d2)`, facing the original north-facing
RA Key alcove on wall `(1,23)`. Original `0x28a8` must be physically linked
there, have icon190 and exactly one owner before input. A real alcove render
receipt supplies the click position; the exact original key must reach the
cursor and leave the wall chain. Inventory UI stows it, retaining exactly
one owner. Registered as `m11_dm1_pc34_campaign_level12_ra_key_real`; the
Debug original-media run exited 0. Controlled map8 starting pose/Fire skill,
HP/mana refills and other preceding test-cheat limitations remain. This is
not Master Key progression, return-to-Firestaff completion or whole-game
parity.


## 2026-12-10: Level 12 green toggle and moving-pit controls

The recruited-party route now handles Animated Armour with ordinary native
melee rather than repeatedly casting ineffective Fireball. Original
Animated Armour group62 is defeated on the path to the green button. Topaz Armour54
may be encountered during normal approach; its endpoint now requires an
actual lethal PLAYER_ATTACK receipt for map11/group54/original creature18,
no lost receipts, zero HP and physical group removal. The Level12 RA Key
pickup additionally requires a positive-size alcove render receipt with
actual changed destination pixels.

At `(21,6,d2)`, rendered input activates original repeatable C001 sensor115
on north-facing wall `(21,7)`. Its target `(24,9)` starts as `0xc4`, an OPEN
fake wall. The test requires the native toggle to close it to `0xc0`, keep
that square impassable and allow ordinary travel to `(24,8)` with the RA
Key. Earlier planning that this button opens the wall was incorrect.
Registered as `m11_dm1_pc34_campaign_level12_green_button_real`.

The joined route crosses initially open Door117 `(16,9)` and reaches
`(18,9,d1)`. A single rendered wall click at `(19,9)` triggers the four
original west-face C001 sensors: 332 CLEARs the gate bank `(19,11)`, 341
queues local CLEAR rotation, 342 SET-opens front Door115 `(18,10)`, and 343
CLEAR-closes rear Door117. All four once-only sensors must retire and both
doors must reach their expected final states. ReDMCSB MOVESENS.C F0276
processes all matching wall-cell sensors, not four separately selectable
visual buttons.

Sixteen consecutive native game ticks then require exactly one open pit
among `(15,11)`, `(16,11)`, `(16,12)`, `(15,12)`, all four phases and an exact
eight-tick repeat. Original C005 rows337-340 map Gray masks 0/1/3/2 to NW,
NE, SE, SW, each lasting two ticks; the runtime trace matches that order.
This follows TIMELINE.C F0248's gate processing and F0251's pit events.
Registered as `m11_dm1_pc34_campaign_level12_pit_cycle_real`. The original-
PC34 Debug run passed through the pit-controller endpoint. Controlled map8
start, Fire skill and HP/mana cheats remain. Crossing the live pits,
Master Key pickup, Level13 descent and the return to Firestaff are still
separate gaps.


## 2026-12-10: live pit crossing, Master Key and ordinary Level 13 entry

The recruited-party route initially measured four ticks between accepted
moves: IAIDO had zero stamina, foot wounds and load180/maxLoad200. Ordinary
inventory input transfers five genuinely carried backpack objects to CHANI.
Their combined load remains 241, IAIDO's original Katana stays equipped and
each transferred Thing retains exactly one owner. IAIDO's load falls to 93,
CHANI's rises to 148 and the measured native movement interval becomes three
ticks; wounds, stamina and movement timers remain source-owned.

From safe floor `(17,12,d3)`, the party waits for the start of the southwest-
open pit phase, then uses ordinary cooldown-gated west steps through
`(16,12)`, `(15,12)` and `(14,12)`. Each next pit must be closed at command
acceptance, and each actual wait/step must preserve the expected map/pose
without falling. The native trace records ticks 41481→41482, 41484→41485 and
41487→41488 for those three steps. Ordinary movement continues via `(13,12)`
to the original Master Key alcove approach `(12,12,d3)`.

Original Master Key `0x6913` (identity `0x2913`, icon191) must still have one
wall owner at `(11,12)`. Its actual alcove blit changes visible pixels;
rendered input picks up that exact Thing, removes its wall link and stows
it through inventory UI with one owner. At this checkpoint both original
later RA Keys (`0x2850` and `0x28a8`) are carried and uniquely owned.
Registered as `m11_dm1_pc34_campaign_level12_master_key_real`.

The route then walks to `(10,11,d2)`, north of original down stair `(10,12)`;
`(10,13)` is a wall, not an approach. A detached F0705 prediction checks the
original level offsets and exit direction. Actual forward input lands on
map12 `(5,2,d2)`, and a separate forward input walks off to `(5,3,d2)`.
This matches ReDMCSB CLIKMENU.C F0364:135-139: taking stairs does not itself
walk off or flip direction. Master Key and Level 12 RA Key remain uniquely
carried. Registered as `m11_dm1_pc34_campaign_level13_entry_real`. The full
original-PC34 Debug run exited 0, including every requested earlier endpoint.

The controlled map8 start/Fire skill, HP/mana refills and earlier conditional
group125 cleanup remain. This proves the exercised Level 9–13 segment with
those test assists. Natural HoC campaign continuity, the Ruby Key detour,
return to the Tomb of the Firestaff and the ending remain open.


## 2026-12-10: reusable live-state late campaign checks

The Snake and subsequent Key B-through-Level13 checks now live in
`tests/dm1_pc34_late_campaign_route_real.h`. They receive the existing
M11 state, framebuffer and actually recovered Level9 RA Thing. Entry
checks require the real Snake stair pose or the post-Snake Key B approach;
starting-party construction and the controlled map8 setup remain in the
original caller. Completed endpoint evidence is returned explicitly and
copied back before checking helper success, preserving partial progress
when a later requested endpoint fails.

The full original-PC34 Level13 run passes after extraction. Its complete
345037-byte runtime trace is byte-for-byte identical to the preceding
verified run, including all26 PASS messages, pit-cycle samples, five load
transfers, timed bridge steps and key ownership. The older registered
`campaign_level12_topaz_switch_real`, `campaign_level10_east_plate_real`
and `campaign_level10_zoooom_door125_real` variants also pass, covering the
placeholder-party path and the separate treasure/central-stair exits.
The focused TRV2 build completes without warnings.

The separate registered natural `level9_campaign_green_gem_return_real`
variant also passes after extraction (140.35 seconds). It recruits in the
Hall of Champions, preserves the earlier campaign state and reaches map8
`(10,5)` through the original F stair with Green Gem `0x2848` in hand.
This variant uses the documented later combat/resource test assists; it
does not enter the controlled map8-start branch.

This makes the verified late route callable from preserved live party
state. The natural TO_D arrival remains a different checkpoint; ordinary
travel to the real RA pickup and Snake entry still needs to be connected
and verified. This extraction is not an uninterrupted HoC campaign pass.


## 2026-12-10: mandatory natural Green Gem return endpoint

The registered Hall-of-Champions-start Green Gem return now records success
only after the actual F-stair return to map8 `(10,5,d0)`, with original
Green Gem `0x2848` uniquely owned in the leader hand and earlier original
RA Key `0x28fe` still uniquely carried. A final guard rejects any earlier
successful exit when this endpoint was requested.

The complete original-PC34 replay passes with this guard (131.38 seconds).
Its entire 350323-byte runtime trace is identical to the preceding successful
natural Green Gem replay. A separate
negative control requests both the early Hall of Champions census and
the Green Gem endpoint: the census succeeds, but the missing later endpoint
correctly forces exit1. The focused TRV2 build has no warnings. README
now distinguishes this assisted continuous route from the separate staged
Level9–13 run and the earlier scroll checkpoint.


## 2026-12-10: native Level11 Ruby detour through Level13

The recruited-party main northern stair route preserves original Skeleton
Key `0x28a5` and Magnifier `0x2912`. After the southern passage, rendered
button input opens original Door138 `(16,28)` from `(15,28,d1)` and
Door121 `(20,27)` from `(20,28,d0)`. Native C004 lock268 consumes the
Skeleton Key and opens fake wall `(19,25)`. The real Magnifier activates
Eye144 and opens `(21,23)`, then ordinary inventory input stows it before
the original Ruby alcove pickup.

Original TP138/140/141 start closed. Their C001 HOLD floor sensors queue
SET one tick after entry; F0250 opens each pad and F0249 relocates the party
without another movement input. The original-media trace follows map10
`(22,23,d1)` at tick30246, `(22,22,d0)` at 30247, `(22,21,d0)` at 30248
and `(22,20,d0)` at 30249. Rendered alcove input retrieves Ruby Key
`0x28a7`, removes its wall ownership and retires once-only sensor647.
Its removal SET starts the actual return: `(21,20,d3)` at 30251,
`(20,20,d3)` at 30252, `(20,21,d2)` at 30253 and `(20,23,d2)` at 30254.
Original TP144 sets absolute direction2; later relative-zero pads preserve
it. Ruby and Magnifier each have one carried owner at the endpoint.

Registered as `m11_dm1_pc34_campaign_level11_ruby_to_level13_real`.
The full original-PC34 Debug run exits 0 through the Topaz, Emerald and RA route,
the live pit crossing, Master Key and ordinary Level13 entry. The three
bridge steps occur at 40707→40708, 40710→40711 and 40713→40714. The staged
map8 start, Fire-skill setup, survival refills and earlier group125 cleanup
remain; this does not establish an uninterrupted Hall-of-Champions route.

The post-F-return gem/RA/stair sequence is now a separate live-state helper
in `tests/dm1_pc34_gem_return_ra_stair_real.h`. The unchanged staged variant
still exits 0 with its entire 345037-byte trace identical to the preceding
verified Level13 run. The helper can receive preserved live campaign state; the natural
continuation through the gem puzzle remains open.


## 2026-12-10: Hall of Champions through native Level10 Snake

`m11_dm1_pc34_natural_gem_return_to_ra_snake_real` now passes with the
original DOS PC34 archive (187.76 seconds). The existing campaign party
continues from Hall of Champions through its earlier maps and original
Ruster/Axe route, rather than entering the controlled map8-start branch.

After dropping the Level10 chest through E, normal input uses the E lever
a second time to close map8 pit `(9,7)` before leaving. The real chest/Gem
return through F then joins the native upper-pit throw: Green Gem lands
on the closed lower pit, original sensor253 retires and Door98 opens.
Native cooldowns expire before the party crosses that threshold. Actual
route combat clears the enemies that have roamed into this longer campaign.

At map8's fireball field, normal inventory and F0374 front-floor input
place six uniquely owned carried objects on `(18..20,3..4)`: handles
`0xa802`, `0x9827`, `0x687b`, `0x9810`, `0x1441` and `0x5455`. Every
placement verifies its exact floor link, positive floor material, new native
fireball and final ownership; the final census finds six distinct plates.
Throw strength/RNG is not altered. Native NW combat, Skeleton Key, Corbamite,
paired Skeleton stairs, Door74 and the rendered RA alcove pickup follow.

The party enters map9 `(16,12,d3)` with actual RA Key `0xa850`, then follows
the original Snake waypoints using native combat when the live Skeleton
blocks an earlier square. Group126 falls from 82 HP to 0 through seven paid
Fireballs and is physically removed. The new Wooden Shield is `0x187c` at
`(13,13)`, with one floor owner, matching raw/typed links and icon108/name.
ReDMCSB DUNGEON.C G0245:518-520 specifies Armour subtype30, while GROUP.C
F0186:610-630 obtains its record through F0166; a fixed handle `0x1879` is
only valid for the separate staged allocation history. The natural check
compares the real armour lifetimes before and after combat.

At Snake endpoint map9 `(4,11,d3)`, both RA Keys (`0x28fe`, `0x2850`) and
the original map3 Axe `0x141e` remain uniquely carried. The mandatory
endpoint guard cannot accept an earlier successful exit. Test-only HP
maximum 2000 and HP/mana refills apply after F; party positions, inventory,
Fire experience and living groups are not reset by the join. This is
campaign-state continuity with survival assistance, not cheat-free balance
or a completed game. The existing staged Level13 regression still passes
with an identical 345037-byte trace after these shared helper adaptations.


## 2026-12-10: continuous HoC campaign through Ruby and Level13

`m11_dm1_pc34_natural_campaign_ruby_to_level13_real` passes with the local
original DOS PC34 archive (216.62 seconds, exit 0). The same CHANI/IAIDO/WUUF
party continues from Hall of Champions through the previously verified
Gem/RA/Snake endpoint, both Keys of B, the east plate/lock, Zoooom,
Clockwise/Cross and the original Ruby detour, then Topaz/Emerald, the
Level12 RA alcove, live moving pits, Master Key and ordinary Level13 entry.
No controlled map8 start, assigned Fire experience, replacement inventory,
party-pose reset or direct living-group death is used by this joined route.

Native route combat follows actual next terrain edges when moving groups
block the live route. Wizard Eye79's original second Key of B drop is
mandatory. On Level12, Armour54 was legitimately detached with one C60
owner at `(24,25)`, blocked by original Oitu40 (324 HP). Ordinary combat
clears that actual arrival, native insertion restores Armour54, and real
melee produces its lethal receipt and original Topaz Key drop. Neither
waiting at the unrelated room entrance nor recreating the creature is used.
This matches ReDMCSB MOVESENS.C F0265:169-192/F0267:830-844 and TIMELINE.C
F0252:1527-1567, whose blocked insertion retries every five ticks.

Original [DMWeb walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/),
[Greatstone format](http://greatstone.free.fr/dm/d_mapfile.html) and map/item
references guide the route; actual DOS data and native receipts establish
its edition-specific coordinates and effects. The Ruby detour retains
Magnifier `0x2912` and consumes the original Skeleton Key at lock268.
Normal inventory input shares genuine F0140 weights without changing item
identity or total carried load. The late bridge's measured movement
interval is three ticks; pit phases and native cooldowns are retained.

At actual map12 `(5,3,d2)`, all three original RA Keys (`0x28fe`, `0x2850`,
`0x28a8`), Ruby `0x28a7`, Master `0x2913` and earlier Axe `0x141e` are
carried, each with exactly one owner. The natural caller copies all late
endpoint evidence and rejects missing requested endpoints or a failed
five-key/Axe census. This proves the live-state connection through Level13.

Test assistance remains explicit: later HP maximum 2000 and HP/mana refills
after F, then stamina refills from the late moving-pit approach through
exit. Wounds, item weights, native movement timers and creature lifetimes
are retained. This is assisted campaign continuity; normal resource balance,
the return to Firestaff, Winged Key, Dragon/Power Gem and ending still need
verification. The additional Skeleton Key is a source-backed plan only.

The existing staged Level13 control also exits 0 after these changes; its
complete 345037-byte trace is identical to the preceding verified control.
The natural extension and stamina assistance are isolated from that path.
Clean Debug target build and CMake configuration pass. CTest registers one
natural Ruby-to-Level13 test with all 26 flags matching the original-media
run, timeout 1800 and missing-media skip code 77. These skips do not count
as game proof; the local original-media run above exits 0.


## 2026-12-10: additional original Skeleton Key retained through Level13

`m11_dm1_pc34_natural_extra_skeleton_to_level13_real` passes with the local
original DOS PC34 archive (297.11 seconds, exit 0). It inherits the joined
HoC/Ruby-to-Level13 route and opts into the Clockwise Skeleton Key detour.
The original plate at map10 `(23,1)` is C003/data4. A real southbound entry
leaves it enabled and its target closed; after ordinary stationary melee
clears following Giant Wasp26 (20 HP), westbound re-entry from `(24,1,d3)`
produces exactly one F0276 source142 receipt, once-only SET with delay3.
Native timeline ticks open fakewall `(24,3)`.

From `(24,3,d3)`, rendered C001 switch143 on wall `(23,3)` queues its
one-tick SET and opens `(24,4)`. From `(24,4,d1)`, the actual F0115 floor
material visibly draws original handle `0x68a6` at `(25,4)`; its host
rectangle is `(77,125,16,4)`. The real screen-coordinate click moves that
item into the leader hand, removes floor ownership and normal inventory
input stows it. Its identity is `0x28a6`, Junk subtype16, icon/name183.
The host receipt already includes the viewport offset, as in the existing
native floor-recovery helper. The route returns to Clockwise `(13,6)`.

References: original PC34 data, ReDMCSB MOVESENS.C F0276 direction handling,
[Greatstone Level11 layout](http://greatstone.free.fr/dm/db_data/dm_amiga_20_en/dungeon.dat/map_11.html)
and [DMWeb walkthrough](http://dmweb.free.fr/games/dungeon-master/solutions/walkthrough-ian-clark/).
The original-media run validates the DOS records; the Amiga map is
corroborating layout evidence, not proof for every edition.

The longer live route also exercises two legitimate timing differences.
During a Des Ew cast, an incoming creature attack awards source M058
PARRY7/FIGHTER0 experience. The test now independently predicts that award
from the complete native attack receipt and original creature properties,
requires a unique matching XP emission, and still compares all 20 skills
exactly after F0331 temporary-XP decay. The caster's paid mana, FF83
raw/typed/event ownership, one-tick cast and C11 deadline remain required.
Armour20 can also be defeated during ordinary route combat before the
Emerald-specific checkpoint. Its original unique carried key and actual
positive-HP-to-zero melee receipt establish that lifetime; its real floor
drop and rendered pickup remain mandatory. No creature is recreated.

At actual Level13 map12 `(5,3,d2)`, the additional Skeleton Key is still
carried with exactly one owner, as are RA Keys `0x28fe`, `0x2850`, `0x28a8`,
Ruby `0x28a7`, Master `0x2913` and Axe `0x141e`. The final requested-endpoint
guard rejects missing pickup evidence or lost/duplicated Skeleton ownership.
HP/mana assistance and late stamina refills have the same scope as the
preceding joined campaign. The later Skeleton lock and return to the Tomb,
Firestaff/Winged Key, Dragon/Power Gem and ending remain unverified.


Clean Debug build passes. CTest registers one extra-Skeleton campaign with
27 test flags matching the local original-media invocation. The unchanged
staged Level13 control exits 0 with its complete 345037-byte trace identical
to the preceding control, including after the shared XP and melee-helper
changes. Missing-media skips are not counted as campaign evidence.

### PC34 new-game timeline capacity and Clockwise handoff

The ordinary PC34 new-game owner now derives its event capacity from the
original dungeon header and source pool reservations (`LOADSAVE.C:2040-2064`,
`DUNGEON.C:62-78`, `TIMELINE.C F0233:65-66`). The retail English dungeon
requires467 slots. Runtime admission, cleanup and hashing support the wider
queue; the legacy256 serialization format remains11272 bytes and rejects
extended-capacity export rather than truncating it.

The focused capacity regression passes all467 ordered insertions/removals,
fail-closed overflow, complete hashing above256 and the unchanged legacy
wire boundary. An original-media HoC-start campaign with the prepared Arena
shortcut confirms capacity467, passes the previously rejected Clockwise
map9-to-map10 handoff and consumes the actual Clockwise Iron/Solid Keys.
It exits1 later at tick79534 on a test's backward-step position assertion;
this does not establish a completed Tomb-return campaign. Existing test
HP/mana and late-route survival assists remain in use.

The first selected nearby core checks had 33 passes and two pre-existing
C14 ownership failures. A separately compiled pre-change orchestrator
reproduced both. The subsequent source-ownership correction below resolves
those failures; they were not caused by the capacity change.

### PC34 C14 queue-insertion ownership

ReDMCSB `PROJEXPL.C F0213:129-165` inserts C25 through `TIMELINE.C
F0238:649-660`, whose event-pool indices remain stable. The compact host
queue therefore rebases a C14 only when its queued C49 changes position.
The planner now preserves unaffected payloads and requires an affected
C14's raw/decoded EventIndex to authenticate the exact old position before
publishing its new index. A separate bounded seen array rejects duplicate
owners even when an event does not move. No test expectations were changed.

The focused 35 C25/C14, F0248 and group-timeline checks all pass, including
`unaffected-bad` and `bad-sentinel`. Another 21 layout, CSB F0248 and exact
C25-owner checks pass. The positive retired-sentinel case and rejection of
queued/mixed-next sentinels remain covered. This proves these transaction
contracts, not complete projectile parity across every edition or campaign.

The live control then exposed a separate producer defect: delayed sensor
insertion moved a C49 from queue position9 to10 without updating C14's
stored9. Non-projectile insertions and stable removals now use staged
world-aware commits, preserving the exact C49 multiset and updating only
authenticated moved owners. F0330 replacement stages its removal and new
deadline together. Projectile admission/removal retains its dedicated
F0212/F0214/F0219 owner transactions.

The expanded build passes the 35 queue/remote/group cases, 21 related
layout/exact-owner cases, the new transactional scheduler test, five
F0330/F0190/unpoison/capacity checks, the direct M11 cleanup check and four
PC34 audio checks: 67 focused checks. The new scheduler test covers full-
queue door merging, insertion/removal rebasing, overflow and rejection of
altered C49 or stale C14 without mutation. It also checks unchanged C49
payloads after later insertions and atomic rejection of clock/capacity
mismatches. Live campaign integration is
still being continued; these checks do not establish the Tomb endpoint.

### PC34 Sound Blaster sample replacement

`IBMIO.C F8120:1989-1998` replaces the active sample pointer and remaining
count even when a previous sample is still playing. The admitted PC34 SDL
transport now clears pending SFX PCM before queuing the next source cue,
and rejects the new cue if clearing fails. Sample decoding, source gain,
resampling, cumulative enqueue counters and separate music/edition streams
retain their existing behavior.

The paused-device SDL dummy regression passes five source-volume cues,
preservation of the pending cue on malformed input, partial-pack playback
and three long replacement cues. Queue depth stays exactly one cue while
the cumulative counter records every accepted cue. The PC34 source-owner
checks (including I34M) and END-PCM check also pass: four focused checks.
This establishes host replacement ownership; it does not prove original-
binary waveform timing or full campaign audio parity.


### Natural PC34 return from Level 13 to the Tomb

The Hall-of-Champions original-media route now returns to Tomb entry
`map6 (27,26,d1)` at tick68598. It uses the real Arena chest Skeleton Key
`0x28cf` during the earlier visit to open both shortcut fake walls, then
consumes the retained Level11 Skeleton Key `0x28a6` at the Level13 lock.
All six upward stair transitions are verified through normal movement.
On the Arena return, the original repeatable party plate231 changes
pit `(13,20)` from open to closed before the final stair.

The joined run exits0 after265.80 seconds with peak RSS40944KiB, with
source SDL audio enabled. Three RA Keys, Ruby, Master and the original Axe
remain uniquely carried. Existing test HP/mana and late-stamina assists
remain; this does not prove normal survival balance. No party pose,
inventory, puzzle or creature state is staged for this HoC-start route.
The staged-start Level13 regression also exits0 after native creature
pursuit and UI-based load balancing; it remains a separate controlled-start
check. The later sections extend this checkpoint through the Tomb locks,
Firestaff and Winged Key. The ending remains open. See
[the route evidence](docs/dm1/dm1_pc34_level13_tomb_route_research.md).


### Natural PC34 Tomb locks and original Firestaff

The HoC-start original-media campaign now retrieves original weapon
`0x1467` from wall `(14,16)` through rendered pickup and stores it in the
party. The endpoint is map6 `(14,15,d2)`, tick69297, with exactly one
Firestaff owner and the original Axe retained. This replay exits0
in244.79 seconds, peak RSS41628KiB; existing HP/mana and late-stamina
assists and source SDL audio remain enabled.

The native route consumes the three carried RA Keys at sensors649/201/276,
then Ruby at sensor314 without retiring its repeatable C004. It opens
Door155 `(23,1)` with its real button, presses sensor331 to open the scroll
room, and takes four original scrolls before the extra RA Key `0x287a`
through ordinary alcove clicks. That key is consumed at fourth socket149;
Master is consumed at east sensor183. All door openings, key removals,
wall-to-hand transfers and unique owners are checked in the joined run.
No inventory, party pose or puzzle state is staged for this continuation.

This verifies the unpowered Firestaff pickup; the next section adds Winged
Key. Level14, Zokathra/Amalgam, powered Firestaff, Chaos and the ending remain
open, as do
normal resource balance and broader edition/presentation parity.


### Natural PC34 Winged Key after Firestaff

The same HoC-start route now continues from the Firestaff to the original
Winged Key `0x2884`. Native clicks retire button316 and open fake wall
`(3,1)` at tick69782, then retire button396 and open `(0,2)` at tick69894.
Rendered floor pickup removes the actual key from `(0,1)` and stores it in
inventory. The final pose is map6 `(0,2,d0)`, tick69925; Winged Key,
Firestaff and Axe are uniquely carried and the leader cursor is empty.

The original-media replay exits0 in231.65 seconds, peak RSS41448KiB,
with the existing resource assists and source SDL audio. The registered
CTest inherits the verified Firestaff prefix and requires both switches
and the exact key pickup; missing-media skips are not counted as evidence.
The six downward stairs, Level14 route, powered Firestaff and ending still
require joined native proof.


### Natural PC34 return to Level14 and Winged lock

The HoC-start original-media replay now completes the six downward stairs
from the Tomb to Level13, preserving original Firestaff and Axe. It uses
Level13 stair `(3,10)` to land at map13 `(3,8,d2)`, then reaches the original
Winged lock from `(3,9,d1)`. Sensor116/`0xcc74` consumes key `0x2884`,
retires, and opens fake wall `(2,9)` from `0xc8` to `0xcc` at tick70237.
Firestaff `0x1467` and Axe `0x141e` remain uniquely carried.

The replay exits0 in216.07 seconds, peak RSS41176KiB, with the existing
resource assists and source SDL audio. The alternate Level13 stair `(6,11)`
was observed to land correctly at `(13,6,9,d1)` in a separate map component;
it does not lead to the locked passage's approach. Square Key, Amalgam,
Firestaff completion and the ending remain unverified in a joined replay.


### Natural PC34 Amalgam and complete Firestaff

The continuous original-media HoC campaign opens the active C001 bank at
map13 wall `(18,5)`, collects Ashes `0x285a` and Square Key `0x285e` by
normal floor pickup, and consumes the key at sensor287 to open Door88.
At `(24,4,d0)`, a genuine Lo/Zo/Kath/Ra cast creates Zokathra `0x2846`
(subtype51, F0032 type197) with exactly one ready-hand owner at tick70399.
The next wall click consumes it and unlinks C017 at tick70400. A second
click exchanges original Firestaff `0x1467` for the pre-existing complete
Firestaff `0x1450`, disables once-only C016 and advances to tick70401.
The complete staff is stowed through inventory input; it and Axe `0x141e`
are uniquely carried, while the base staff has one wall owner.

This replay exposed an incorrect forced TOGGLE in F0726: C017's local SET
rotated C000 behind C016, making the exchanger fail its last-sensor gate.
The fix preserves the actual local effect and the source order: implicit
C011/C012/C013 TOGGLE precedes the later F0272 local effect. MOVESENS.C
F0270/F0271 (1085–1150), F0272 (1195–1196) and F0275 (1429–1480/1539)
define the behavior. Four new regression checks fail before the fix;
the corrected sensor suite reports 430 passed / 0 failed. A compact-SFT
M11 fixture separately exercises both pointer clicks with the original
sensor metadata and verifies the exchange, final rotation, once-only
disable and unique owners; the full M11 suite reports 1889 passed / 0 failed.

`m11_dm1_pc34_natural_dragon_amalgam_real` requires all prior native route
flags and the final exchange/ownership evidence. Its 32 route flags match
the private runner. The passing replay exits0 in217.47 seconds with peak
RSS41156KiB and source SDL audio. Existing HP/mana and late-stamina assists
apply. Return to Chaos, Fluxcage/Fuse, ending and normal resource balance
remain open at this checkpoint; the later retirement checks are recorded above.


### Natural PC34 possession trap and return to the Chaos level

The HoC-start original-media replay now continues from the complete staff
through its possession plate at map13 `(24,7)`. C008 sensor539 disables,
TP80 opens, and the original protected Junk `0x28b0` moves from its isolated
Dragon tile `(23,1)` to map12 `(5,9)` with exactly one owner. That arrival
retires C001 sensors433/432 and closes both originally open fake walls at
map12 `(3,9)` and `(8,8)`. Junk subtype6 and DoNotDiscard remain intact.
The separate C003 CLEAR leaves already closed Door `(22,5)` at state4.
This proves the F0250 → F0249 → F0267 → F0276 remote mechanism; TP80 and
its destination are enclosed by walls and are not ordinary walking routes.

Normal Fireball/Axe inputs defeat original Red Dragon group97/type24.
The party then walks to `(7,9)`, faces west and takes the real up-stair at
map13 `(6,9)` to map12 `(6,11,d3)`. The actual one-tick map handoff matches
F0705's source prediction. Complete Firestaff `0x1450` and Axe `0x141e`
retain one party owner each; base staff `0x1467` retains its one wall owner.
The final game tick is 74882.

`m11_dm1_pc34_natural_staff_chaos_return_real` requires the entire preserved
prefix, possession trap and real stair handoff. Its 33 route flags and SDL
audio setting match the private runner. The passing replay exits 0 in 239.19
seconds, peak RSS 41696 KiB. HP/mana and late-stamina assists remain active;
movement, item ownership, XP and enemy health advance through native actions.
The Lord Chaos encounter, Fluxcage/Fuse, ending and normal balance remain
open. Missing-media skips do not count as evidence.


### Assisted original PC34 campaign through Chaos and native END

The Hall-of-Champions replay now reaches the actual live C23 group95 at
map12 `(14,6)`, tick74882. Normal inventory input equips the original complete
Firestaff. A bounded controller follows C23 through native movement and
rendered action-menu clicks, recounting its physical location and actual
C15 cages after every approach/action. Each cage must have a unique linked
raw/decoded C15, matching active C50 projection and exact future C24 owner
(Thing, fingerprint, slot, coordinates and priority). Orphan projections or
timers cannot establish a trapped Chaos.

The first corner-only pilot correctly failed because the live square had
three F0223-allowed neighbors. The passing controller replans as Chaos moves.
At tick76269, Chaos is at `(15,7)` with original wall `(15,6)` and three
actual cages at `(16,7)`, `(15,8)` and `(14,7)`. The real FUSE menu action at
tick76271 starts F0446; all 43 draw/sound/PIT updates reach tick76314.
The shared main-loop END player then authenticates the preserved media and
completes 900 frames,43 sounds,7 resources,2 erases and 900 counter waits.
Its receipt reports result1, queued43, presents1037, completed1,
interrupted0. Only full completion assigns phase4; a skip cannot pass.

`m11_dm1_pc34_natural_chaos_fuse_end_real` requires the entire preserved
campaign and this final endpoint. Its 34 route flags, SDL audio and dummy
video settings match the private original-media runner. The passing run
exits0 in 390.10 seconds with peak RSS 44700 KiB. A separate registered
`dm1_pc34_native_end_player_m11_rejection` test passes for null state,
wrong phase, missing authenticated media and attempted phase4 replay.
The normal TRV2 build and final dependent-header rebuild both pass.
The regenerated startup catalogs pass `po/update.sh --check`; all 21 catalog
diffs contain source-reference changes only, with identical translations.

HP/mana and late-stamina resource assists remain active; party position,
inventory, skill progression and enemy health advance through native game
actions. SDL dummy video verifies actual playback/renderer transport,
not physical display or speaker output. Normal balance, original-binary
presentation/timing comparisons, other editions and broader DM1 parity
remain open. Savegame work remains deferred. No release was created.


### Normal-resource campaign diagnostics

The optional `FIRESTAFF_TEST_DM1_NORMAL_RESOURCES` flag suppresses the
campaign's central HP/mana and late-stamina refills and its two late maximum
HP increases. The default assisted route retains its prior resource policy.
A first-refill receipt identifies the actual assistance boundary rather than
inferring it from a later route name. Potion recovery diagnostics record HP,
poison dose and sequenced native combat events without changing game state.

The original-PC34 no-refill control reaches map7 `(2,11)`, tick31186, with
CHANI/IAIDO/WUUF at53/45/1 HP. WUUF dies at31189; the route rejects the
loss at31190 and all requested unreached endpoints fail. This is a verified
negative control, not an unassisted campaign pass. Its local run exits1 in
100.81 seconds, peak RSS41008KiB. The TRV2 diagnostic builds pass. Ordinary
healing, rest and encounter-controller extensions remain work in progress.


### Native PC34 door, square and pending transport components

The opt-in physical queue now packs fresh C01/C02/C05–C10 source records
and checks their source/payload bindings before dispatch. C10-to-C01 and
blocked C01/C07 continuations preserve the copied EVENT's original time,
priority and unused union bytes; source replacement uses the real physical
allocator. Legitimate already-satisfied door operations remain no-ops.
Closing obstruction uses C00.Vertical independently of the square orientation.
An empty party still blocks at its source position without damage or RNG;
creature obstruction retains the source's full two-tick retry delay.
Final door steps also make their source rattle request.

Door damage uses checked native group reactions and physical F0190 cleanup.
The regression covers sparse C37/C14 ownership, complete group removal,
surviving-creature event conversion and off-party cleanup. F0249/F0267
transport updates pending C14 and matching C25 records in their existing
physical slots, preserving EVENT time, type, priority, heap/free-slot history
and projectile energy/attack/grace. C15 sensor publication failure stops the
transport with a sticky fault before later destination linking.

Moved C24 preserves its original EVENT and runtime projection, with durable
provenance from the actual admitted floor move. The constructed test covers
later C14 movement, repeated C15 movement, clone/free isolation, canonical
hashing, rejected legacy serialization and eleven corrupted/reused-owner
cases. Historical BUG0_23 expiry is explicitly unsupported: the native
dispatcher faults before popping that due C24. This does not implement the
original orphan/cloning corruption or establish full C24 lifecycle parity.

M11 public input, pointer, animation and clock paths reject preexisting native
faults, reentry and malformed pending bindings before changing UI or World
state. Newly failing commands stop their remaining frontend tails and retain
already committed source mutations rather than report success or fake rollback.

F0249 no longer truncates an ordinary floor pile at64 Things. Its bounded
heap snapshot covers the14-bit type/index identity space and rejects repeated
identities before moving objects. A genuine70-object C08 case fails on the
previous limit and passes with all source identities, rotated cells and
raw/typed links retained at the destination. A separate deliberately cyclic
chain verifies terminal failure after the actual C08 pop/open, without
pretending those source changes rolled back. This is constructed evidence,
not an original-media maximum-pool or separate self-teleporter proof.

All 50 selected registered regressions and the standalone F0209 terrain test
pass after rebuilding the shared libraries and every selected test object for
the changed World layout. All six focused tests also pass in a separate full
ASan/UBSan build, with leak detection and halt-on-error enabled, including
the large-pile and cyclic-chain paths. The broader M11 probe remains byte-identical to
the preceding published control:485 passes, 115 existing failures and 31
asset-dependent skips out of631 invariants. Its exit1 is not a full-suite pass.
These are constructed component and regression results. Ordinary M11 still
uses the compact scheduler; native startup, original-media native campaign,
larger source capacities and historical C24 expiry remain open. See
[integration limits](docs/dm1/dm1_pc34_native_timeline_integration.md).

The recorded assisted HoC-to-END pass above is the earlier
`e7e2975d2` replay. Current door timing changes require further long-route
controller work: the latest normal-resource diagnostic reaches the prisoner
room's southern lure, then loses CHANI at tick28495; the assisted rerun stops
in the earlier Teowand Worm bypass. These are negative replay results, not
new ending proofs or completed normal-resource balance.

2026-12-16 revalidation: the current `m11_dm1_pc34_assisted_full_ending_real`
CTest passes through the original English PC34 HoC-to-END route, including
again after rebasing onto the latest `main` and rebuilding: 352.64 seconds.
The native Chaos Fuse and authenticated END complete at phase4, gameTick66804.
The original ZIP hash remains
`6d9ce72e827e066d5dd4a9294f0258801bbb32e7cdbe09a20e6b47308fd46a33` before
and after; the runner reaped its child. A fresh no-refill campaign probe
stops earlier at tick4758 in the live Mummy6 corridor before collecting the
original Copper. IAIDO's real Katana Slash reaches the live encounter but
several consecutive attempts do no damage; the bounded test controller then
fails while the party is alive. This is a controller/combat-route gap, not
proof of an engine balance defect. A complete normal-resource campaign,
later-pose original viewport comparison, default native scheduler admission,
expanded custom-dungeon capacities and independent other-edition parity
remain open. No release was created.


### Optional pcrecomp reference-tool check

Pinned pcrecomp revision `a23ba8b9f765946714590b475222050608df9bfa`
passes a synthetic DOS/MZ decoder, boundary and function-map check using
Python3 alone. The real decoder/analyzer CLI paths also pass on the authored
45-byte fixture; invalid/truncated images are rejected. No original program
or BIOS bytes were read or transferred, and no lifted instruction execution
or game parity is claimed. Temporary tool source/fixture files were removed
after preserving the small logs and hashes. See the
[reproducible assessment](docs/reference/pcrecomp_dm1_assessment.md).

## Native square transport regression

The complete C08/C09 component passes with genuine cold admission for the
large-pile and cyclic-chain fixtures. The displaced C24 assertion checks
original-square expiry and the source dangling reference. This verifies
synthetic source-shaped fixtures, not a complete original campaign.

## DM1 self-damage defense (2026-12-17)

The native F0321 C2 calculation now includes the live Ninja skill after
halving wound defense. Focused tests cover both scaling paths and the legacy
snapshot serialization boundary.

## Floor ornament sensor ordering

The F0172 T0172030 floor-ornament scan continues through all sensor Things.
The last matching ordinal replaces the calculated value, including zero.
The focused native test covers multiple sensors and the zero case. This is
a source-order check and does not establish full visual parity.

## Legacy text timer and palette coverage, 2026-12-19

The host compatibility timer now ignores nonpositive elapsed times and
expires messages before subtraction could overflow. The focused test covers
these boundaries. Palette tests check all 4096 raw RGB values against the
DARKCOLR.C F0431 and PALETTE.C F0436 component steps.

## D2L ceiling-pit contract, 2026-12-19

The PC34 D2L rectangle helper now rejects the flipped variant, matching
ReDMCSB DUNVIEW.C F0111's D2L/D2R orientation. Focused tests cover both
profile and automatic selection. This helper has no production caller, so
the change does not establish live viewport parity.

## FM Towns ceiling pits, 2026-12-19

The F20 renderer uses native bitmap sizes and C862–C870 anchors from
ReDMCSB COORD.C and DUNVIEW.C. Original GRAPHICS.DAT dimensions and focused
crop tests cover the changed geometry. The renderer compiles on trv2.

F20 HUD bars now leave the framebuffer unchanged for the 0/0 case, as in
CHAMDRAW.C F0287. A focused sanitizer test covers the empty values.

## Amiga 3.6 entrance audio fixture, 2026-12-20

The original-media entrance test now uses a 50 ms lower bound for its busy
stereo-pair fixture. The authentic graphic 671 sample produces 3541 frames
(about 74 ms at 48 kHz), so the former 200 ms threshold rejected the media
before playback. The test now reports sample-length and first/second playback
failures separately. It passed three consecutive runs with SDL dummy audio.
This verifies the focused F0709 busy-pair wait, not campaign audio parity.

## Focused DM1 original-media audit and Clockwise route, 2026-12-20

Eight configured mirror lifecycle tests pass without skips, including Amiga
demo, Atari, Amiga 2.0 FR/DE and 3.6, and FM Towns EN/JA variants. Focused
PC34 mirror equipment, door125 button and route, door132 west face, level8
pit plate, legacy graphics corpus and FM Towns graphics tests also pass.
The existing 713-record PC34 asset census covers archive records, not exact
rendered pixels at every pose or complete interaction parity.

The original PC34 level-13 campaign entry test now clears a live creature
group at map10 `(0,1)` through its native combat helper before moving north
from `(0,2)` onto the first Clockwise pad. At tick 9676 the previous straight
UP step was blocked by that group although input dispatch succeeded. The
focused test passes after this route correction. Earlier plate continuations
and a complete normal-resource campaign remain open.

## PC34 plate continuation item recovery, 2026-12-20

The focused original-media M11 level-10 east plate and Zoooom Door125 tests
recover original chest `0x6405` from map8 `(19,3)` through ordinary UI floor
input after it leaves the inventory during a refill tick. If that pickup
displaces the earlier weight on plate `(20,3)`, the fixture retrieves and
replaces the original item through ordinary inventory and floor input. It
checks unique ownership at both steps. Both focused tests pass. This does
not establish an unassisted full campaign or all plate interactions.

## Normal-resource PC34 Copper and first map-2 descent, 2026-12-20

The original-media replay using `dm1_pc34_normal_resources_probe.json`
passes from Gold57 through the live three-creature Copper Mummy, original
Copper/fountain gate, first map-2 descent, central chest, Matrix Gold and
first exit lock. The normal-resource controller omits an extra five-tick idle
after each Katana Slash in the Copper and northern Mummy fights; source
cooldowns, movement, damage, ownership and raw/typed death checks remain live.
The assisted ending profile retains its original waits.
The previous first failures at ticks 4758 and 7299 move to Creature Cavern
group 19 at tick 13157. The authenticated PC34 archive hash was unchanged
before and after the replay. This is a verified normal-resource prefix, not
an ending or full campaign result.
The focused `m11_dm1_pc34_normal_matrix_gold_real` CTest registers this
unassisted endpoint at map 2 `(22,30,E)` and passed against the original
archive. Its runner checks that the archive and executable remain unchanged.
The assisted full-ending profile was rerun with the original five-tick waits;
its fixed-binary run passed authenticated END at tick 66804 in 302.66 seconds.
The runner confirmed unchanged executable, profile and original archive.

## Normal-resource PC34 map 3 arrival, 2026-12-20

The registered `m11_dm1_pc34_normal_map3_arrival_real` test passed against the
original DOS 3.4 archive without skips. The normal-resource controller uses
native inputs and preserves live HP, mana, movement, combat, food, object
ownership, and source timers. It avoids under-skilled Fireball attempts for
the observed Creature Cavern groups 19 and 22; ReDMCSB `MENU.C F0412:1833-1843`
allows these casts to fail after consuming a combat input. On the finite-food
return from map 1, the controller eats authentic carried rations until each
champion's food is positive, while the assisted rest route retains its
existing 512 target; ReDMCSB `CHAMPION.C F0331:2254+` applies later nutrition
effects through native ticks. The replay passes Creature Cavern, Room Of The
Gem, the Ra alcove, Time Is Of The Essence, fourth Gold, and the actual map 3
stair handoff at `(30,31,N)`, tick 25906, with HP `52/75/40` and the unique
original Ra owner. The runner reports child exit 0 and unchanged executable,
profile, and archive hashes. This proves that prefix, not a complete
normal-resource campaign or full presentation parity.

## Normal-resource PC34 map 3 west food, 2026-12-20

The registered `m11_dm1_pc34_normal_map3_west_food_real` original-media test
passed without skips. At map 3 arrival, the normal-resource controller checks
positive food and uses ordinary REST to recover HP and stamina before native
Rockpile combat; it no longer requires a finite ration that is first reached
at the original supply pile. The replay then recovers the real Axe, waterskin
and Cheese, passes the first Gold gate, reaches Teowand with the observed
living Worm owners and Ghost death, and eats the original west-food ration.
It ends at `(6,18,N)`, tick 28449, with HP `66/30/40`. The archived game media
and runner inputs remain unchanged. This is a bounded normal-resource prefix;
the later prisoner route and full ending are still open without assistance.
The assisted full-ending profile was rerun on the same final candidate binary:
authenticated END phase 4 passed at tick 66804. The runner recorded exit 0,
reaped its child, and confirmed unchanged binary, profile and archive hashes.

## Normal-resource PC34 Door55 and Door54 checkpoint (2026-12-20)

`m11_dm1_pc34_normal_door54_real` passed on the local original DOS 3.4
archive. Native F0070 formation moves IAIDO behind the two door guards,
and the real Door55 button kills both generated Worms at tick28889. The
original flask cures WUUF's C75 event, then a paid Lo Vi Bro cures CHANI;
a paid Vi heals WUUF. The party clicks Door54 from map3 `(2,18,N)` and
remains alive. The runner reaped its child and checked unchanged archive,
binary, and profile hashes. This proves a bounded normal-resource prefix,
not the prisoner release or full campaign.

## Normal-resource PC34 prisoner release (2026-12-20)

`m11_dm1_pc34_normal_prisoner_release_real` passed on the local original
DOS 3.4 archive without resource assistance. The continuous controller
kills the HP1 prisoner with an actual Throwing Star, checks its native C14
retirement and seven scheduled departure effects, then observes the real
door, text and sensor aftermath. At tick29049 all four resident Worm groups
are transported to their source destinations with their HP, possessions,
AI owner, source slot and history preserved. The party is alive at map3
`(7,3,S)`. The runner reaped its child and checked unchanged archive,
binary and profile hashes. Resident combat and the map4 stair handoff
remain open under normal resources.

## PC 3.4 random ornament arithmetic (2026-12-20)

The live floor and wall selectors now use 16-bit unsigned intermediates for
the authenticated DM1 PC 3.4 graphics identities. ReDMCSB DUNGEON.C F0169
and the Turbo C build configuration establish the arithmetic width.
Focused vectors cover wrapping and edition admission. The local PC 3.4
archive has ornament seed 99 and 14 maps. Exact rendered pixels at a
matched original pose remain unverified.

## PC 3.4 teleporter field compositing (2026-12-20)

The live DM1 PC 3.4 field pass now preserves the viewport for black source
pixels, as specified by ReDMCSB BLITMASK.C F0133's final F0132 blit.
Focused tests cover source transparency, mask rejection and final black
transparency. Matched original-frame pixel parity remains open.

## PC 3.4 right-side floor pits (2026-12-20)

The live floor-pit pass now mirrors right-side source bitmaps before clipping,
matching ReDMCSB DUNVIEW.C F0105 and its D3 through D0 callers. Focused
source-coordinate tests cover right, left, center and clipped source edges.
Exact matching original-frame pixels remain unverified.

## PC 3.4 right-side stairs (2026-12-21)

The live stair pass now mirrors the full native bitmap for right-side views,
before clipping, as specified by ReDMCSB DUNVIEW.C F0105 and its callers.
Focused tests cover right, left and center selection. Matched original-frame
pixel parity remains open.


## PC 3.4 right-side floor ornaments (2026-12-21)

The authenticated PC 3.4 floor ornament pass now flips the complete native
bitmap before clipping it to the destination zone, as in ReDMCSB
DUNVIEW.C F0108/F0791. Focused source-coordinate tests cover clipped flipped
and unflipped edges. Matched original-frame pixel parity remains unverified.

## PC 3.4 signed sound priority (2026-12-21)

The compatibility sound request now preserves F0064's signed volume at the
soft-distance boundary. A focused regression checks that a negative-volume
request cannot replace a zero-volume pending sound solely through priority.

## PC 3.4 center footprint orientation (2026-12-21)

The live floor-ornament pass now follows ReDMCSB DUNVIEW.C F0108's
G0076 parity for center footprints at D1 through D3. Other center ornaments
remain unflipped. Focused tests cover both parities and all side slots.
Matched original-frame pixel parity remains unverified.

## PC 3.4 champion name hit zones (2026-12-21)

The source input path now limits inventory-owner selection to the champion name hit zone. Empty status-box gaps no longer select the leader. Focused boundary and input tests cover the distinction.

## PC 3.4 visible footprints (2026-12-21)

The authenticated English PC 3.4 viewport now draws the C15 footprint overlay
after the ordinary floor ornament, using the F0172/F0315 scent window and
F0108's native bitmap orientation. Focused tests cover the window, newest
matching scent, map and square boundaries. Matched original-frame pixels
remain unverified.

## MEDIA009 floor pits (2026-12-21)

DM1 Atari ST and legacy big-endian Amiga now select the source G0140–G0151
frames and M754–M767 graphics for open floor pits. The later PC34 C-zone
layout is unchanged. The focused test covers visible and invisible pits at
all supported depths and sides, including the absent invisible D3 bitmap.
Matched original viewport pixels remain unverified.

## MEDIA009 ceiling pits (2026-12-21)

DM1 Atari ST and legacy big-endian Amiga now use the native G0152–G0160
frames for F0112 ceiling pits, including the mirrored right lanes. The
focused test checks all nine source frames. The later C-zone paths remain
unchanged. Matched original viewport pixels remain unverified.

## MEDIA009 visible footprints (2026-12-21)

DM1 Atari ST and legacy big-endian Amiga now retain the F0172/F0315
scent window through movement and decay and render the F0108 C15 overlay
with the native G0206/G0191 material route. The existing original-media
ornament test covers C15 raster material separately. A matched live movement
capture is still needed to establish complete pixel parity.

## Assisted PC34 map 4 item exit (2026-12-21)

An original-media replay with the explicit early-combat assist reached map 4
through the native prisoner stair, returned for the original Bow, solved the
Mirror and Blue Gem routes, and killed Couatl42 with four paid Lo Des Ven
casts through the closed portcullis. Native C14 projectile ownership and
Couatl retirement passed. The party carried the original Bow, Blue Gem,
Mirror and Gold Coin to map 5 `(6,20,E)` at tick 31255. This is an assisted
checkpoint; the continuous normal-resource campaign still stops after the
map 3 prisoner release, and the map 5 Riddle Room is not verified here.

## Front stairs under the party (2026-12-21)

The D0C front-stair path now draws both source halves on PC34 and MEDIA009. Focused source-path tests cover both directions and side exceptions. Matched original-image comparison remains open.

## PC 3.4 ceiling-pit source geometry (2026-12-21)

The authenticated PC 3.4 path now selects MEDIA720 graphics 64–69 and the native C696 anchors. A focused UBSan test covers all nine routes and invalid inputs. Local original graphics confirm the dimensions and anchors. Full matched raster parity remains open.

## Assisted PC34 map 8 scroll and map 9 stair (2026-12-21)

An original-media replay with explicit early-combat resource assistance
continued the recruited party through the map 5 Riddle Room, map 7 Solid
key and Arena, and the original stair into map 8. The original Arena Axe
was stowed through inventory before REST and equipped afterward; an
ordinary action destroyed Door152. This avoids the observed Giggler theft
during a prior REST attempt.

At map 8 `(10,23)`, ordinary pickup transferred original scroll `0x9c0d`
from the floor to the leader's hand. Native inventory C071 eye input held
LEFT for the source eight VGA edges and displayed the exact scroll text
`LIGHTNING BOLT\n\nOH KATH RA.`; release closed the panel. Game tick and RNG
were unchanged by the eye hold. The source mouse route now gives C070/C071
priority over the overlapping champion status parent, and the test harness
supplies current mouse state and monotonic host time through public bindings.

The party waited while original Pain Rat group70 moved off map8 `(2,27)`,
walked to Door122, opened Door122 and Door132 with rendered button clicks,
and descended the original stair at `(10,5)` through ordinary input. The
native map9 arrival was `(12,0,S)` at tick32455, with all three champions
alive. No pose, HP, mana or door-state injection occurred between map8
arrival and this handoff. Earlier HP, mana and stamina assistance still
applies to the run. The map8 chest at `(9,7)` remained on the floor, so
chest pickup and later natural continuation are not established. The
continuous normal-resource campaign still stops after prisoner release.

## Assisted PC34 original chest, Green Gem and Door98 (2026-12-21)

An isolated replay of the same original DOS 3.4 archive and explicitly
resource-assisted recruited-party route continued from the native map8
Door122/Door132 opening. Ordinary movement triggered once-only sensor252
at `(9,11)` and deposited unique chest `0x2405` at `(9,7)`. The party
returned by the up stair at `(11,11)` to map7, crossed to the original
upper pit at `(1,2)`, and fell to the chest square. Ordinary floor input
picked up the chest; inventory input opened it and extracted its original
Green Gem `0x2848`. Dropping that Gem on sensor253 opened Door98, and
the party retrieved it before walking through the door.

The probe asserted one owner each for the chest and Gem after Door98
opened at tick32477, with the party alive at map8 `(9,9,N)`. It then
reached map9 `(12,0,S)` through the native stair at tick32525, with 24
ordinary route inputs. The map9 floor search reports no chest square
because the chest is carried in CHANI's action hand. This run uses the
earlier HP, mana and stamina assists and does not establish a continuous
normal-resource chest route or later map9 completion.

A separate opt-in replay continued from that native map9 arrival. One
ordinary north input returned through the reciprocal stair to map8
`(10,4,N)` in one game tick. Live public movement crossed the already
opened Door98 to `(9,9,N)` at tick32575; ordinary inventory input stowed
the Green Gem, leaving the leader hand empty. The chest remained in
CHANI's action hand and both original objects retained exactly one owner.
No pose or resource write was used in this return. The RA Key route after
this checkpoint remains unverified in the continuous assisted replay.

A further opt-in original-media replay used public movement from that
return point to the west approach of the six fireball pressure plates at
map8 `(16,3,E)`. The live and terrain planners both found the route;
the party arrived at tick32603 after two ordinary turns, with Door98 open
and exactly one carried owner for the chest and Green Gem. No pose or
resource write was used in this approach. The pressure-plate sequence
itself and the RA Key route remain open in this continuous replay.

A subsequent opt-in replay used ordinary inventory input to retrieve
uniquely carried original item `0x2802`, stepped to `(17,3,E)`, and used
the rendered front-floor drop to place it on the empty first plate at
`(18,3)`. Source sensor261 SET targets launcher `(22,3)` cell3. The
party immediately strafed south to `(17,4,E)` and observed a native
fireball while the dropped item, chest and Green Gem each retained one
owner. At tick32607 all three champions were alive with HP `35/45/8`.
No pose or resource write was used in this new segment. The other five
plates and the RA Key route remain open.

The next opt-in original-media replay waited off row 3 for the first
fireball to retire, retrieved a distinct carried original item `0x1827`,
and dropped it onto lower plate `(18,4)` through the rendered front-floor
input at tick32619. Source sensor258 SET targets launcher `(22,4)` cell3.
An immediate ordinary north strafe reached `(17,3,E)` at tick32621;
a native lower-row fireball launched while HP stayed `35/45/8`.
The chest, Gem and both plate weights each retained one owner. No pose
or resource write was used in this new segment. Four plates remain.

A third opt-in replay selected actually carried original item `0x1810`
after `0x287b` was unavailable. Once the first two projectiles and pending
launcher events cleared, ordinary input stepped to `(18,3,E)`, dropped
the item on `(19,3)` at tick32634, and immediately strafed south to
`(18,4,E)` at tick32636. Source sensor262 SET targets launcher `(22,3)`
cell3; its native upper-row fireball launched. HP stayed `35/45/8`, and
the chest, Gem and all three plate weights retained one owner each.
No pose or resource write was used in this segment. Three plates remain.

At the fourth plate, the party had no spare item from the original
candidate list. A further opt-in original-media replay used rendered
floor input to reclaim `0x1827` from plate `(18,4)`. Source sensor258
remained SET and queued no CLEAR on removal. Ordinary movement returned
to `(18,4,E)`, then front-floor input dropped the same uniquely owned
item on `(19,4)` at tick32652. Sensor259 SET targets lower launcher
`(22,4)` cell3. An immediate north strafe reached `(18,3,E)` at
tick32654 and a native lower-row fireball launched. HP was `36/45/8`;
the +1 arose during ordinary ticks. The chest, Gem and reused weight
each retained one owner. Plate `(18,4)` is now empty while its prior
SET persists. No pose or resource write was used. Two plates remain.

A fifth opt-in original-media replay reclaimed item `0x1810` from
third plate `(19,3)` through rendered floor input. Sensor262 queued
no CLEAR. The party then dropped the same uniquely owned item on
fifth plate `(20,3)` at tick32668. Sensor263 SET targets upper launcher
`(22,3)` cell3. An immediate south strafe reached `(19,4,E)` at
tick32670 while the native upper fireball launched. HP stayed
`36/45/8`; the chest and Green Gem retained unique owners. No pose
or resource write was used. One plate remains.

The sixth opt-in original-media replay reclaimed `0x1827` from fourth
plate `(19,4)` through rendered floor input; sensor259 queued no CLEAR.
It dropped that same uniquely owned weight on sixth plate `(20,4)`
at tick32686. Sensor260 SET targets lower launcher `(22,4)` cell3.
The party moved west and, after a bounded native movement gate, north
to `(18,3,E)` at tick32690. The lower fireball launched and HP stayed
`36/45/8`. All six source sensors have been activated through public
input without a pose or resource write. Door74 and the RA Key remain
open in this continuous replay.

A further opt-in original-media replay waited for both launch rows to
go quiet, then used ordinary inventory input to retrieve the uniquely
carried empty waterskin `0x282a`. A rendered front-floor drop covered
the previously vacated upper plate `(19,3)` at tick32701. The party
escaped west and south to `(17,4)` at tick32705, waited for the new
upper fireball to retire, and used public movement through `(17,3)`
and the covered upper row to reach `(21,3,E)` at tick32724. HP stayed
`36/45/8`; the chest, Green Gem and plate weights retained unique
owners. No pose or resource write was used. Door74 and the RA Key
remain open from this corridor exit.

A later opt-in original-media replay used ordinary source movement from
that corridor exit to the adjacent northwest waypoint `(8,0,E)` at
tick32774. The live and terrain planners both admitted this target;
the original group75 had occupied the initially chosen `(7,0)` goal.
HP was `37/46/8` after ordinary regeneration, and the chest and Green
Gem retained unique owners. No pose or resource write was used.
The northwest secret, Skeleton Stair and Door74 remain open.

A later original-media replay observed group75 move to `(6,0)` and
used the live and terrain planners plus ordinary movement to reach the
northwest sensor face `(3,2,E)` at tick32795. HP stayed `37/46/8`,
sensor282 retained its source type, and the chest and Green Gem kept
unique owners. The rendered sensor input and secret opening remain open.

The next opt-in original-media replay clicked sensor282 through the
rendered viewport at `(3,2,E)`. At tick32798 the one-shot source
sensor changed type1 to type0 and queued one native SET event for
fake wall `(2,1)`. At tick32799 the original tile changed `c0→c4`
and opened. HP remained `37/46/8`; chest and Green Gem ownership
remained unique. The northwest chamber and Skeleton Stair remain open.

A stricter opt-in original-media replay walked through that open fake
wall to the northwest chamber `(1,1,E)` at tick32806. HP remained
`37/46/8`. Original group74 stayed alive and uniquely carried Skeleton
Key `0x284b`; no floor copy existed. The chest and Green Gem also kept
unique owners. Key acquisition and the Skeleton Stair remain open.

## PC 3.4 teleporter field packing

F0133 now samples the continuous packed destination rows and overlays the
reflected native mask for DM1 PC 3.4. The focused UBSan test covers 138
checks, including all 16 planes and four phases. Matching original-frame
pixel comparison remains open.

## PC 3.4 wall ornament raster coverage

The opt-in original-media test covers all 60 selectors across 15 views
against an independent ReDMCSB coordinate oracle. All 900 raster cases
passed in a focused native probe. The probe used current M11 code with
older support libraries and abort stubs for unrelated symbols. Full
integrated original-media testing remains open.

## PC 3.4 closed fake-wall ornaments

I34E/I34M closed fake walls now honor the source's shared random-ornament
flag on all faces. Original dungeon data contains 25 flagged closed
fake walls. A focused synthetic M11 probe passed 16 direction and wall
cases on trv2 using an incremental link. The original-media regression
is registered for local execution.

## Fake-wall scheduler aspects

The DM1 scheduler now receives the F0172 wall or corridor aspect for
closed or open fake walls. The focused M11 test passed 35 checks on trv2.
An isolated local I34E probe checked 84 closed and three open fake walls.
The incremental link and isolated probe do not establish full frame parity.

## PC entrance timing API

The entrance runtime-delay helper now returns the same 55 ms presentation
cadence as the production PC door transition for all 31 source steps.
The source schedule still records one logical VBlank per step. The focused
frontend integration test passed on trv2. This does not establish a measured
original-PC frame duration.

## PC closed fake-wall ornament ordering

I34E F0172 skips F0171 random ornament selection for closed fake walls.
Explicit sensor ornaments remain eligible. The viewport also filters random
alcoves on out-of-map walls as F0171 does. The focused trv2 test passed
39 assertions with one opt-in skip. The out-of-map branch has source
review only and still needs an integrated fixture.

## PC entrance and virtual-wall regression coverage

The entrance compositor uses the C004 snapshot taken before drawing the
closed doors. A source-order screen-space oracle now checks every pixel of
all 31 opening frames. The left-door bounds use signed arithmetic.
The focused UBSan test passed on trv2. This does not establish original
frame timing or matched-capture parity.

The public viewport sampler now has a regression for virtual-wall alcove
filtering. The focused trv2 test passed 43 assertions with one media skip.
The prior unfiltered implementation fails the new assertion.

## PC selector presentation pacing

The I34E selector counts a blocking host present toward the next 70 Hz
source retrace. The focused timing test covers nonblocking, 60 Hz and stalled
presentations. The current main loop passed a trv2 syntax check. Physical
display cadence and original-hardware timing still need measurement.

## Diagonal closed fake walls

F0172 clears the object-chain head for closed fake walls diagonal to the
party after processing wall sensors. M11 now preserves the wall and sensors
while excluding that chain from floor and live-effect presentation. The
focused trv2 test passed 97 checks with one original-media skip. The previous
static path failed four checks. Matched original frames remain to be compared.

## PC message line feeds

Explicit F0047 line feeds now create a row even at the origin and reset the
cursor to column zero. The 12-pixel indent remains reserved for implicit
wrapping. The focused trv2 test passed 185 checks, including empty lines.

## PC entrance selector switch sound

The PC34 selector now requests the native switch sample after the selection
loop, at source volume 3. Authentic PC boot media use the existing Sound
Blaster bank path. A focused production-path check covers the PC request
and the separate Atari ownership. Physical audio timing remains unmeasured.

## PC entrance door sound gain

The PC selector's door rattle now uses Sound Blaster volume 3 through the
resident sample bank. The focused production probe covered 11 audible and
20 silent steps, with separate Atari volume ownership. Physical playback
timing remains unmeasured.

## I34E selector sound ownership

The authenticated PC selector submits switch and door samples through its
resident Sound Blaster bank at volume 3. Quit now plays and drains the switch
before leaving, as SELECTOR.C:1026–1038 requires. Focused branch tests and
the main-loop syntax check passed. Full SDL integration remains unverified.

## I34E credits input

The PC selector credits screen now accepts the current mouse-button state
and repeated keyboard input as SELECTOR.C F8327 does. All dismissal paths
restore the closed selector palette and frame. Focused source-function tests
and the main-loop syntax check passed on trv2. Full SDL integration remains
unverified.

## FM Towns original title frames

The original-media startup test now decodes the title picture from the
English FM Towns archive and checks all 20 composed frames, palette selection
and the 18 source VBlank intervals. The test passed with the original ZIP.
Physical presentation timing and Japanese title composition remain unverified.

## PC 3.4 English front fountain hit area

The front fountain click zone now uses the native 96 by 56 graphic's
placement from the I34E C696 records and ReDMCSB's F0635/F0791 path.
Focused tests cover the inclusive edges and points outside the zone.
Other editions retain their existing hit areas pending their own checks.

## PC 3.4 Creature Cavern compact group census

The normal-resource original-media campaign's living-group retreat census now
compares C04 byte5 with packed `Cells` under the compact timeline. ReDMCSB
`GROUP.C F0183:434-435` aliases that byte with the ACTIVE_GROUP source slot
only under the native timeline. The corrected test passed the former false
assertion at tick10972 and continued to a distinct combat death at tick11071.
It does not prove a survivable Creature Cavern route or full DM1 completion.

## PC 3.4 normal-resource map 3 arrival

The original-media `m11_dm1_pc34_normal_map3_arrival_real` checkpoint passes
with the continuous party and ordinary input. The route kills Cavern groups
17, 50 and 19, preserves the bypassed generated group 0, passes Room Of The
Gem and Time Is Of The Essence, heals IAIDO with the carried source Vi during
the returning Mummy8 fight and pays for a real Fireball. It reaches map3
`(30,31,N)` at tick17913 with HP47/59/28 and one owner for the original Ra.
The longer prisoner-release replay stops at map3 food exhaustion; it does not
establish normal-resource completion beyond this arrival.

## PC 3.4 English front ornament interaction

Front ornament hit zones now share the checked C696/F0635 placement used by
the raster path. The focused ornament tests passed on trv2, including clipping
and source-derived anchors. Interactive click parity remains unverified.

## FM Towns Japanese title frames

The original JDM test now checks all 20 composed title frames against
JDATA/GRAPHICS.DAT and the source palette and timing receipt. The English
and Japanese original-media tests passed. Physical presentation timing
remains unverified.

## PC 3.4 English door button placement

The native PC 3.4 button frames now follow I34E C696 and F0675 scaling.
The D1C click zone shares the rendered frame. The focused frame test and
M11 syntax check passed on trv2. Interactive verification remains open.

## PC 3.4 Level 9 wall-button route

The original-media assisted Level 9 D chamber, Level 10 east plate, and
Zoooom Door125 tests pass on the local build. The controller now clicks the
source-rendered front ornament rather than a stale upper-wall coordinate.
Sensor424 opens the original fakewall `(20,28)`, and D button S351 opens its
target on the continued route. The Ruster encounter retains test-only
resource refills; this does not establish a normal-resource campaign.

## PC 3.4 mirror depth material oracle

The PC34 host now uses G345 for D1 side mirrors and G346 for the
front. The previous material check expected G346 in all three views.
[Two DOSBox-X Hall views](docs/parity/DM1_PC34_C2500_CENTER_DEPTH_2026-12-27.md#side-facing-hall-ornaments)
confirmed the D1L mirror and D1R grate at every viewport pixel. The
original-media C127 side and depth material test, mirror skills and
equipment test, and shared ornament unit checks passed.

## Normal PC34 map8 Door122 and Door132 checkpoint (2026-12-21)

A focused continuous original-media replay with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR132_ONLY=1` exits 0. At native map8
arrival `(12,26,S)`, T33878, public REST input runs 160 source ticks to
T34038; IAIDO mana rises 6→10 and WUUF mana 4→8 while all original
champions stay alive. After Door97 and the authentic Lightning Bolt scroll,
WUUF pays 4 mana to brew Lo Vi in the carried original flask, and CHANI
heals 26→37 at T34123. Ordinary movement reaches Door122 `(3,22)` and
Door132 `(7,12)`; rendered button clicks open both original doors. The
endpoint is `(8,12,W)`, T34231, HP28/44/30, with both doors open, scroll
owner count one, and no new resource or pose writes. The upper pit chest,
Green Gem and map9 stair remain outside this normal-resource proof.

## Normal PC34 map8 chest sensor checkpoint (2026-12-21)

A focused continuous original-media replay with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_SENSOR252_ONLY=1` exits 0. After the
source-paid Door122/Door132 checkpoint, ordinary movement walks to `(9,10)`
and steps south onto original sensor252 at `(9,11)`. Its native one-shot
transition changes sensor type to zero, opens the pit at `(28,0)` (`b0→b8`),
and drops unique original chest `0x2405` onto `(9,7)`. At T34243 the
party is alive, HP24/44/30, and the Lightning Bolt scroll remains uniquely
carried. Chest pickup, Green Gem and map9 stair remain outside this focused
normal-resource proof.

## Normal PC34 map8 upper pit chest checkpoint (2026-12-21)

A focused continuous original-media replay with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_CHEST_ONLY=1` exits 0. After the verified
sensor252 chest drop, ordinary movement uses the original up stair to map7
`(3,5)`. The party rests for 160 native ticks there, then WUUF pays for two
Lo Vi doses and IAIDO pays for three more using the carried original flask.
CHANI rises 13→46 HP, WUUF 30→48, and IAIDO mana falls 12→0. Ordinary
movement reaches the upper pit, its native fall lands on map8 `(9,7)`, and
public floor pickup removes original chest `0x2405` with exactly one owner.
At T34558 all three original champions remain alive, HP9/18/13. Green Gem
extraction, Door98 and the map9 stair remain outside this focused proof.

## Normal PC34 map8 Green Gem extraction (2026-12-21)

A focused continuous original-media replay with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_GEM_ONLY=1` exits 0. From the verified
upper pit chest pickup, ordinary inventory input places original chest
`0x2405` in CHANI's action hand and opens its native slots. The public
slot click extracts Green Gem `0x2848` into the leader hand with exactly
one chest owner and one Gem owner. At map8 `(9,7,N)`, T34558, all three
original champions remain alive, HP9/18/13. Sensor253, Door98 and the
map9 stair remain outside this focused normal-resource proof.

## Normal PC34 map8 Door98 Gem crossing (2026-12-21)

A focused continuous original-media replay with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY=1` exits 0. Public floor drop
of the extracted original Green Gem activates sensor253; its native door
event opens Door98 `(9,8)`. Public pickup retrieves the uniquely owned Gem
and ordinary movement crosses the open door to map8 `(9,9,N)`, T34567,
HP9/19/13. All three original champions remain alive. The later six-plate
puzzle and map9 stair remain outside this focused normal-resource proof.

## Normal PC34 native map9 stair arrival (2026-12-21)

A focused continuous original-media replay with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP9_STAIR_ONLY=1` exits 0. From the verified
Door98 Gem crossing, the live map8 stair planner selects original stair
`(10,5)` and 24 ordinary movement or turn inputs reach it. Native stair
input hands the party to map9 `(12,0,S)` at T34615, HP9/19/13, with all
three original champions alive, one chest owner, one Green Gem owner, and
22 original live groups on arrival. Later map9 puzzles and combat remain
outside this focused normal-resource proof.

## Normal PC34 reciprocal map8 return (2026-12-21)

A focused continuous original-media replay with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP9_RETURN_ONLY=1` exits 0. From the verified
north map9 arrival `(12,0,S)`, public input faces north, waits for the
native movement gate, and steps through the reciprocal stair to map8
`(10,4,N)`, T34617, HP9/19/13. All three original champions remain alive;
the chest and Green Gem each retain exactly one owner. The original upper
plate approach is reachable from this returned pose. Alternate stair access
and map10 remain outside this focused normal-resource proof.

## PC34 first Hall startup frame (2026-12-22)

Fresh DOSBox-X C040 and C007 frames confirm the source movement-control
hatch. In the narrow M11 indexed comparison, the 87×45 movement zone matches
all 3,915 pixels in both frames; the full C040 and C007 frames differ at
4,245 and 5,193 pixels respectively. A later current presented C007 comparison
is recorded below. See the [focused capture report](docs/parity/DM1_PC34_C040_C007_MOVEMENT_HATCH_2026-12-22.md).

A fresh DOSBox-X original-media route reaches CHANI's first Hall mirror,
C040, resurrection and the C007 FOOD/WATER inventory. The mirror viewport
matches all 30,464 pixels. The leader's yellow name and title match all
247 glyph pixels in the narrow M11 indexed comparison; its full C007 frame
differs at 5,746 pixels, down from 6,156 before that correction. C040 and
the remaining inventory surfaces still differ. See the
[focused parity report](docs/parity/DM1_PC34_FIRST_MIRROR_INVENTORY_NAME_2026-12-22.md).

The Hall door at `(map0,1,3,N)` now matches the same-archive DOSBox-X
viewport at all 30,464 RGB pixels after restoring ReDMCSB's mirrored right
center-door frame. The corridor and first right-turn views also match at all
30,464 viewport pixels. See the [focused source and capture report](docs/parity/DM1_PC34_HALL_DOOR_FRAME_FLIP_2026-12-22.md).

The actual Firestaff menu route captured its first presented Hall frame after
the PC34 selector handoff. Against a same-archive DOSBox-X screenshot after
Enter, the 224x136 viewport matches at all 30,464 RGB pixels. The full frame
differs only at 54 cursor pixels. This is a startup-frame match; the original
internal pose and subsequent movement remain unverified.

## PC34 first right-turn presented frame (2026-12-22)

After the actual menu handoff, Firestaff's first `key:kp6` right-turn frame at
host tuple `(map0,1,3,W)` matches a same-archive original DOSBox-X right-turn
click screenshot at all 30,464 viewport RGB pixels. The full frame differs at
61 original cursor pixels. The original internal command and pose are not yet
traced, so this is a bounded visual match.

## PC34 native CLI test fixture repair (2026-12-22)

The original-media CLI fixture now includes the authentic `END` companion in
its mixed and no-SWSH installations, excludes duplicate PC34 graphics archives
from the distinct-edition selection case, and maps selector test clicks
through the current presentation rectangle. Its forward movement assertion
checks the resulting movement receipt without depending on the diagnostic
action label. The complete script passed locally with authentic PC34 media;
its roughly 28-minute run exceeded CTest's previous 1,500-second default, so
the CTest case now has a 2,400-second timeout. This verifies the scripted
routes, not all DM1 platform or gameplay parity.

## PC34 first forward presented frame (2026-12-22)

After the actual menu handoff, Firestaff's first `key:kp5` forward frame at
host tuple `(map0,1,4,S)` matches a same-archive original DOSBox-X forward
arrow click screenshot at all 30,464 viewport RGB pixels. The full frame
differs only at 71 original cursor pixels. The original binary's internal
pose and command dispatch remain untraced; this is a bounded visual match.

## PC34 first Hall champion mirror view (2026-12-22)

After the 28-key Hall route from New Game, the first visible original DOSBox-X
champion mirror viewport and Firestaff's actual presented view at host tuple
`(map0,14,3,N)` match at all 30,464 RGB pixels. The full frame differs at
54 original cursor pixels. The mirror was not clicked in this capture; other
mirrors, recruitment interactions and the original internal pose remain open.

## PC34 first mirror candidate status row (2026-12-22)

The first mirror click reaches a provisional one-champion candidate. The
initial status-row repair admitted a leaderless candidate, but ReDMCSB
`REVIVE.C F0280` actually selects the first candidate as leader immediately.
That source state is now modeled and the ownership receipt rejects a
leaderless party. The focused ownership test passed, and the HUD reports
`pc34-top-row-presented`. A second original DOSBox-X capture held the mirror
mouse button and showed the same C040 candidate phase as Firestaff. The
same-phase comparison improved from 4,711 to 3,718 differing full-frame
pixels. The inventory viewport still differs at 1,818 pixels, so full
candidate-panel parity remains open.

## PC34 inventory movement-arrow hatch (2026-12-22)

The PC34 inventory draw now applies ReDMCSB `PANEL.C F0355`'s black checker
hatch to C009. In a same-phase original DOSBox-X candidate comparison, all
3,915 pixels of the movement-arrow rectangle match; its previous 553
differences became zero. Full-frame differences fell from 3,718 to 3,165.
Candidate inventory and the other right-side controls remain open.

## Normal PC34 direct six-plate entry (2026-12-21)

A focused continuous replay of the unchanged original PC 3.4 archive with
`FIRESTAFF_TEST_DM1_NORMAL_RESOURCES=1`,
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_DOOR98_ONLY=1` and
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_DIRECT_PLATE_ONLY=1` exits 0. From the
verified Door98 crossing at map8 `(9,9,N)`, tick34567 and HP9/19/13,
public inventory input stows the unique Green Gem. WUUF spends finite
source mana 5→1 on one original-flask Lo Vi, healing CHANI to HP20.
Ordinary movement then reaches the original six-plate entry `(16,3,N)`
at tick34593, HP20/19/13. The original chest `0x2405` and Green Gem
`0x2848` each retain one owner. Plate activation and passage remain open.

## Normal PC34 first six-plate activation (2026-12-21)

A focused continuous original-media replay with the normal-resource,
Door98, direct-plate and `FIRESTAFF_TEST_DM1_NORMAL_MAP8_FIRST_PLATE_ONLY=1`
flags exits 0. An original carried item `0x2802` moves through ordinary
inventory input into the leader hand. A rendered floor click drops it on
the empty first plate at map8 `(18,3)`, activating original sensor261.
The party immediately strafes south to `(17,4,E)` and the native first
plate launches a fireball by tick34599. All three champions remain alive
at HP20/19/13; item, chest `0x2405` and Green Gem `0x2848` each have one
owner. The remaining five plates and field exit remain open.

## Normal PC34 second six-plate activation (2026-12-21)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_SECOND_PLATE_ONLY=1` to the verified
first-plate flags and exits 0. After the first fireball retires, public
inventory input retrieves distinct original carried item `0x1827`.
A rendered floor click drops it on sensor258 at `(18,4)`, and an immediate
north strafe escapes the lower firing row. The second native fireball
launches by tick34613 with the party at `(17,3,E)`, HP20/19/13. Both
plate items, the chest and Green Gem each retain one owner. Four plates
and the field exit remain open.

## Normal PC34 third six-plate activation (2026-12-21)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_THIRD_PLATE_ONLY=1` to the verified
first- and second-plate flags and exits 0. After both native firing rows
become quiet, public movement reaches the first occupied plate.
Rendered inventory and floor input drops distinct original carried item
`0x1810` onto sensor262 at `(19,3)`; an immediate south strafe avoids the
upper-row fireball. The party reaches `(18,4,E)` at tick34628,
HP20/19/13, and all three plate items, chest and Green Gem retain one
owner each. Three plates and the field exit remain open.

## PC34 first candidate leader and spell menu (2026-12-22)

The first C127 candidate is now assigned leader and magic caster during
`F0280`, before the C040 decision panel. `F0456`'s source checker hatch is
applied to the disabled spell and action menus. The authentic PC34 mirror
skills/equipment test and focused ownership test pass. A same-phase DOSBox-X
comparison reduces full-frame differences from 3,165 to 2,785; the spell
area falls from 395 to 15. At this stage the candidate viewport still differs
at 1,818 pixels and one action icon at 53 pixels.

## PC34 action-icon palette table (2026-12-22)

The action-icon painter now applies all 16 entries of ReDMCSB
`ACTIDRAW.C G0498`: only source index 12 becomes cyan; all other source
indices become black. A same-phase original candidate capture improves from
2,785 to 2,766 differing full-frame pixels and from 53 to 34 action-area
pixels. The remaining icon silhouette difference is open.

## Normal PC34 fourth six-plate activation (2026-12-21)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_FOURTH_PLATE_ONLY=1` to the verified
first-through-third flags and exits 0. No fourth distinct spare item
remains in the source-carried candidate set. After the third fireball
retires, ordinary west movement and rendered floor pickup reclaim item
`0x1827` from the second plate while preserving its unique owner.
Ordinary east movement and rendered floor drop reuse it on sensor259 at
`(19,4)`; an immediate north strafe avoids the native lower-row
fireball. The party reaches `(18,3,E)` at tick34646, HP20/19/13.
All three plate items, chest and Green Gem retain one owner each.
Two plates and the field exit remain open.

## Normal PC34 fifth six-plate activation (2026-12-21)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_FIFTH_PLATE_ONLY=1` to the verified
first-through-fourth flags and exits 0. After the fourth fireball retires,
rendered floor pickup reclaims source-owned item `0x1810` from the third
plate. Ordinary east movement and rendered floor drop reuse it on
sensor263 at `(20,3)`; an immediate south strafe avoids the native
upper-row fireball. The party reaches `(19,4,E)` at tick34662,
HP20/19/13. All three plate items, chest and Green Gem retain one owner
each. The sixth plate and field exit remain open.

## Normal PC34 sixth six-plate activation (2026-12-21)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_SIXTH_PLATE_ONLY=1` to the verified
first-through-fifth flags and exits 0. After the fifth fireball retires,
ordinary west movement and rendered floor pickup reclaim source-owned
item `0x1827` from the fourth plate. Ordinary east movement and rendered
floor drop reuse it on sensor260 at `(20,4)`. West and north movement
escape the lower firing row before its native fireball arrives. The party
reaches `(18,3,E)` at tick34682, HP20/19/13; all three plate items,
chest and Green Gem retain one owner each. The six plate activations are
verified, while crossing the fireball field remains open.

## Normal PC34 six-plate field exit (2026-12-21)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_FIELD_EXIT_ONLY=1` to the verified
first-through-sixth flags and exits 0. After the sixth fireball retires,
public inventory input retrieves unique original carried item `0x282a`.
A rendered floor drop covers the vacated third plate `(19,3)`; public
west and south movement escapes its new upper-row fireball. After both
native firing rows clear, ordinary movement crosses the spent field to
map8 `(21,3,E)` at tick34720. All three original champions remain alive
at HP20/19/13. The three reused plate items, cover item, chest and
Green Gem each retain one owner. The route beyond the field remains open.

## PC34 upgraded-skill eye panel (2026-12-22)

ReDMCSB `CHAMPION.C F0304:981` marks a base skill after a late-edition
level-up. `PANEL.C F0351:2059` colors that row light green, and
`PANEL.C F0353:2185-2190` clears the mark on an empty-hand eye release.
Firestaff now carries the transient flag through DM1 world XP awards and
the inventory eye panel. The local source-level XP threshold test passed
for signed and unsigned XP policies with the UI flag independently enabled
and disabled. The original DOS 3.4 archive eye test passed:
it rendered green-to-silver skill pixels and cleared the flag on release.
This verifies the focused interaction, not all skill-panel pixels or every
edition's level-up presentation.

## Normal PC34 northwest first Fireball (2026-12-22)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_FIREBALL_ONLY=1` to the verified
Door98, plate and field-exit flags and exits 0. IAIDO's source-owned
Vi potion `0xa00c` heals CHANI 20 to 31 through public inventory and
mouth input without spending her mana. Ordinary guarded movement reaches
map8 `(9,0,W)` with HP20/19/13. A rendered CHANI Lo Ful Ir spends 13
mana (27 to 14); native Fire validation accepts the cast and the
projectile reduces original group75 from 195 to 173 HP. The party stays
at HP20/19/13. The three plate weights, cover item, chest, Green Gem
and empty potion retain one owner each. Group75 still guards the next
step toward `(8,0)`, so the northwest sensor remains open.

## Normal PC34 northwest thrown weapon (2026-12-22)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_THROW_ONLY=1` to the verified Door98,
plate and field-exit flags and exits 0. The authenticated F0158 audit
finds no Bow-class ammunition; IAIDO instead carries original Throwing
Stars `0x144b` and `0x145d`. Public inventory and throw input launch
`0x145d` from map8 `(9,0,W)`. Native impact lowers group75 HP173 to 172
at tick34792. Party HP remains 20/19/13, and the thrown star, chest and
Green Gem each retain one owner. Group75 still blocks a safe step to
`(8,0)`.

## Normal PC34 guarded northwest crossing (2026-12-22)

A focused continuous original-media replay adds
`FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_CROSS_ONLY=1` to the verified Door98,
plate and field-exit flags and exits 0. After the unique throwing-star
hit, two public movement inputs retreat to map8 `(10,1,W)`. Group75
moves from `(7,0)` to `(7,1)` at tick34800 while the party waits only
five native ticks. Three ordinary inputs reach `(8,0,W)` at tick34807;
each projected step remains at least two tiles from the group. CHANI,
IAIDO and WUUF remain alive at HP15/19/13. Group75 retains 172 HP;
throwing star, chest and Green Gem each retain one owner. The sensor
approach beyond this waypoint is not yet verified in the normal route.

## Normal PC34 northwest westward continuation (2026-12-22)

A focused continuous original-media replay adds `FIRESTAFF_TEST_DM1_NORMAL_MAP8_NW_WEST_ONLY=1` to the verified Door98, plate and northwest crossing flags. Two further public forward inputs reach map8 `(6,0,W)` at tick34813, HP13/19/13, while group75 remains at `(7,1)` with 172 HP. The first step reaches `(7,0)` at tick34810 and HP14/19/13. The original throwing star, chest and Green Gem remain uniquely owned. The focused run exits 0.

## Assisted PC34 Vexirk73 refuge to spent fireball field (2026-12-22)

A bounded continuous replay against the unchanged original DOS PC34 archive
used the existing early combat HP assist and the documented Vexirk73 stair
refuge, including test-assisted combat resources. Public stair input returned
from map9 after group73's native death, reached Door98 at game tick 44752, and
carried the unique original chest and Green Gem. Public inventory and floor
inputs then activated all six original plates and crossed the spent fireball
field to map8 `(21,3,E)` at tick 44901, HP102/122/5, with one owner each for
the chest and Gem. This receipt is from a bounded exploratory run that stopped
later at the northwest approach; it does not prove a continuous key pickup or
normal-resource survival.

## PC34 first resurrection message pixels (2026-12-22)

The authentic DOSBox-X CHANI C007 frame shows the source green
`CHANI RESURRECTED.` message. ReDMCSB `REVIVE.C:F0282` publishes that
message through M11's C015 text state with six-pixel M653 cells. A fresh
current-upstream presented-frame comparison confirms all 211 green glyph
pixels, the full C015 area, and the movement hatch match the original.
The C007 frame differs by 229 of 64,000 RGB pixels, including 177 pointer
pixels and 52 pixels at the FOOD/WATER bar tips. ReDMCSB initializes both
needs with random values at resurrection; the bar lengths in both captures
are possible from that source rule, so no bar drawing change is warranted.
See
`docs/parity/DM1_PC34_C007_RESURRECTION_MESSAGE_2026-12-22.md`.

## PC34 first mirror C040 emulator parity (2026-12-22)

A same-state fast-timing capture of the current upstream executable and the
original DOSBox-X CHANI C040 frame differs in 87 of 64,000 pixels, all within
the original mouse cursor at x=111–121, y=74–89. Every game pixel outside
that cursor matches. The source archive, binary and capture hashes, route
timing, and ReDMCSB leader call order are recorded in
`parity-evidence/dm1_pc34_c040_current_upstream_emulator_parity_20261222.md`.

## Modern sprite PBR input (2026-12-23)

Modern CPU and GPU renderers now apply authenticated sprite RGB as material
albedo before lighting. A black dielectric sprite retains its environment
reflection in the focused GPU regression; transparent sprite discard remains
unchanged. This is material behavior only, not a source-art parity receipt.

## Modern source door-panel PBR inputs (2026-12-23)

The authenticated PC34 panel-preview material now binds flat normal and matte
roughness inputs. An original-media GPU check preserves the source alpha mask
across D1–D3 split and vertical door states; a temporary smooth roughness map
changes reflected HDR light without moving any masked pixel. A fixture-only
CPU overlay now matches all 24 tested GPU D1–D3 split and vertical material
masks, with less than 0.01 mean absolute HDR error on panel pixels. It needs
the authenticated 448x272 source pose and an explicit call; the live CPU
renderer and Classic viewport never invoke it.

## Modern GPU BRDF lookup reuse (2026-12-23)

The GGX BRDF integration table is constant for a GL context. Reusing its
texture across material refreshes reduced focused warm upload median time
from 18.048 to 10.098 ms over seven runs each. The GPU smoke test verifies
unchanged HDR and material pixels after repeated uploads. This does not
resolve source-art or live D1 full-frame HUD parity gaps.

## Modern sprite motion vectors (2026-12-23)

CPU billboards now compute previous-screen position for each rendered pixel, and
GPU billboard corners use the previous camera-facing axis. In a combined
camera turn and object move, creature/item/projectile/source-item samples have
0.0005-pixel CPU/GPU mean absolute velocity error and a 4.07-pixel velocity
span across the sprite. Warm 96x64 renders measured 0.720 ms CPU and
0.575 ms GPU including readback. This is a motion-buffer input improvement;
full live source-art parity remains open.

## Modern object-edge motion blur (2026-12-23)

CPU and GPU velocity blur now replace taps that cross a material boundary
with the current pixel. The exact CPU split-material fixture passes; the
moving-source-sprite CPU/GPU 96x64 presentation differs by 1.829/255 mean
absolute LDR channel value. Warm GPU blur presentation costs 0.060 ms/frame
at that resolution. This fixes a postprocess bleed, not source-art parity.

## Modern GPU temporal material history (2026-12-23)

GPU TAA now stores material IDs beside its HDR and normal/depth history and
rejects prior color when a reprojected pixel changes material. A focused wall
material swap at unchanged geometry passes with byte-identical current-color
presentation on changed pixels; the old GPU object fails that regression.
Stable-material HDRI TAA still passes. Five-run median warm 448x272 resolve
and present measured 0.438 ms versus 0.400 ms before this change. CPU
temporal history uses a separate caller-owned material buffer.

## Modern CPU temporal material history (2026-12-23)

The Modern host now supplies caller-owned material history to CPU TAA. A
same-depth material swap rejects the old color, then stable pixels can blend
again on the next frame. The 512/513-wide temporal reference, jitter, scene,
GPU smoke, and HDRI tests pass. Warm 448x272 CPU resolves measured 1.166 ms
with material history versus 1.135 ms without it in the focused fixture.
Classic and gameplay routes are unchanged.

## Modern same-material depth blur (2026-12-23)

CPU and GPU three-tap velocity blur now replace taps whose depth differs by
more than 0.1 plus 5% of the current pixel depth. An exact CPU fixture covers
equal material IDs at 2- and 4-cell depths. The GPU test finds 31 such scene
edges; CPU/GPU LDR error there is 1.559/255 versus 4.226/255 with the old
GPU shader. Warm 96x64 GPU blur presentation measured 0.058–0.086 ms/frame
across focused runs. This preserves existing Classic and gameplay rendering.

## Modern disabled-effect sampling (2026-12-23)

CPU postprocess skips bloom and AO neighbor work when their strengths are
zero; GPU presentation skips bright-pass sampling when bloom is zero. Focused
blur, GPU smoke, and HDRI tests pass. A warm 448x272 blur-only CPU fixture
measured 1.938 ms/frame after the change versus 2.333 ms/frame with the old
CPU source. Classic and gameplay presentation remain unchanged.

## Modern two-foot floor contacts

Mummies, skeletons, Trolins and Demons now cast separate soft contacts
under the posed soles. The CPU and GPU contact test passed, including
the solid-cell and pit controls. The controlled PC34 G613 doorway pose
lost the concentrated shadow between the feet. Its G819 control stayed
byte-identical. See [floor contacts](docs/dm1/MODERN_CONTACT_SHADOWS.md).

## Modern Oitu profile contact

The mirrored G654 profile now reflects its floor contact with the mesh.
CPU and OpenGL checks covered four facings and ten controlled PC34 map 11
views. Only the two west-facing views with a visible shifted contact
changed. See [Oitu profiles](docs/dm1/MODERN_CONTACT_SHADOWS.md#oitu-profiles).

## Modern contact shadow solid-cell gate (2026-12-23)

CPU and GPU floor-contact paths now suppress a primitive whose projected
shadow center lands inside a solid cell. An original scene fixture confirms
the occluded object leaves both CPU HDR and GPU presentation unchanged;
existing visible creature, item, and projectile contact checks still pass.
The focused GPU test passes at 448x272. This remains an approximate floor
contact model rather than full geometric shadowing.

## Modern point-light specular (2026-12-23)

Optional point lights now add GGX specular light as well as diffuse light to
Modern PBR materials. A metallic wall fixture with the directional light off
gains 0.0244 HDR in CPU shading and 0.0243 HDR in GPU shading at the tested
pixel. GPU smoke and shadow-softness tests pass. Source art and Classic
presentation are unchanged; this does not establish full scene parity.

## Modern disabled point-light shading (2026-12-23)

CPU and GPU PBR shading now skip optional point-light GGX calculations when
the light intensity is zero. A focused dark-metal material check confirms
that enabling the point light still raises CPU and GPU HDR at the test pixel;
GPU smoke and point-shadow softness checks pass. This does not change source
art, Classic presentation, or game logic.

## Modern live HDRI specular preview (2026-12-23)

The opt-in live Modern DM1 HDRI preview now builds and owns a filtered
specular environment when its manifests are admitted, binds it to the CPU
scene, and destroys it on manifest change. The focused specular environment
test and M11 build pass. A warm 448x272 CPU fixture measured 16.2 ms per
frame with filtered reflections versus 13.2 ms before binding; this cost
keeps broader real-time performance and visual parity open.

## Modern filtered diffuse HDRI parity (2026-12-23)

The CPU renderer now samples the same 16x8 cosine-weighted HDRI diffuse
irradiance map as the GPU. Nine focused CPU/GPU fixtures passed; dielectric
HDR mean error fell from about 0.007 to 0.0007–0.0014 across roughness and
normal-map variants. Reusing the filtered sample for shared normals kept
the HDR result unchanged and reduced a warm 448x272 CPU fixture from
16.7 ms to 15.0 ms. This is component parity, not a complete live-frame
or emulator visual match.

## Public PC34 projectile image identity (2026-12-23)

At the authenticated first-Mummy T448 public throw, map 1 party `(6,0,S)`
owns projectile slot 0 with associated Thing `0x9827`. The source draw
receipt identifies G523 at `(39,68)` with size 54x13 and 438 opaque pixels.
The copied projected RGBA has FNV-1a `8801222e`; every opaque pixel matches
the indexed Classic frame. The focused Modern CPU scene preserves the doubled
1,752-pixel projectile material mask with zero mismatches. This is a bounded
original-media identity and art gate, not a general live Modern projectile
admission.

## T448 projectile static ownership (2026-12-23)

With `FIRESTAFF_DM1_T448_PROJECTILE_SOURCE_PAGE=1` and the existing Modern
source ownership flag, the public T448 throw now publishes its same-frame
static owner page. The authenticated T447 and T448 owner pages are byte
identical across all 30,464 viewport pixels, while the T448 projectile
receipt retains G523 and the pinned RGBA hash above. Default rendering and
gameplay are unchanged. Live Modern projectile admission remains open.

## Opt-in T448 live Modern projectile (2026-12-23)

The host now admits the exact public T448 throw only when source ownership,
the T448 owner page, and the projectile trial flags are enabled and its
map/pose, C14 slot, Thing `0x9827`, G523 rectangle, and projected RGBA hash
all match. It adds the projectile from the source F0115 rectangle even
though its C14 is in the party square. The authenticated CPU host mask is
1,752/1,752 pixels with zero mismatches; the hidden GL scene has the same
projectile, button, item, and Mummy object masks. Outside-view pixels and
the tested tick/C14 owner are unchanged. The trial fails closed without
its flag. Broader projectile states and full visual parity remain open.

## Second public projectile frame (2026-12-23)

One native idle tick after the authenticated throw moves C14 Thing `0x9827`
from map 1 `(6,0)` to `(6,1)` at T449. F0115 still draws G523 with the
same 54x13 RGBA hash `8801222e`, now at `(49,68)`; all 438 opaque pixels
match the final Classic frame. The static owner page remains byte-identical
to T447. The opt-in live Modern host admits this second exact receipt, with
CPU and hidden GL object masks matching all 1,752 doubled projectile pixels;
outside-view pixels and C14 ownership remain unchanged. At T450 the C14
receipt is retired and the host trial rejects the frame. The T448 trial
flags cover both authenticated flight frames only.

- DM1 V2 viewport light falloff ignores nonpositive radii and safely handles extreme center coordinates and radii. Focused viewport tests cover these bounds.

## Opt-in T447 party light (2026-12-23)

The camera-facing Mummy receives no direct light from the default direction. A bounded party-light trial reduces its original-media RGB mean absolute error from 32.299 to 19.697, preserving the 7,520-pixel mask and HUD. Nearby static surfaces brighten and their error rises from 74.038 to 98.118. The trial remains opt-in pending scene-wide lighting calibration.

## Opt-in Modern camera key light (2026-12-23)

The camera-relative directional light reduces authenticated T447 Mummy RGB MAE from 32.299 to 22.646 while static MAE changes from 74.038 to 75.873. Floor error increases, so the trial remains opt-in. CPU and hidden GL object masks match across the tested poses. See `docs/dm1/modern_camera_key_light_trial.md`.

## Opt-in Modern map1 floor color calibration (2026-12-23)

The authenticated PC34 T447, two-weapon, and Arrow-flight views now share
an opt-in map1 floor material calibration after source surface classification.
Source floor RGB MAE falls to 52.919, 48.013, and 99.494 respectively.
CPU/GPU object masks and HUD boundaries remain exact in the Arrow route;
see `docs/dm1/modern_map1_floor_calibration.md`.

## PC34 Modern wall-ornament static exclusion (2026-12-23)

The opt-in general static owner page clears opaque F0107/F0791 ornament
pixels at their actual raster writes. An original-media three-pose regression
now admits the wall-sensor view and checks exclusion within its live ornament
rectangle. Readable inscriptions remain fail closed.

## Opt-in Modern Arrow Screamer source cutout (2026-12-23)

At the authenticated Arrow-flight pose, the generic Screamer obscured
15,132 source floor pixels. The G603 source projected cutout now replaces it
after a same-frame Thing, graphic, rectangle and RGBA hash check. Its doubled
8,056-pixel silhouette matches exactly, and all 26,532 source floor pixels
receive floor material. CPU/GPU owner masks and the original Arrow impact
remain verified.

## PC34 frame-local creature draw list (2026-12-23)

F0115 now records each source-anchored creature blit in draw order with its
group Thing, creature ordinal, source cell, projected rectangle and indexed
cutout. A bounded RGBA copy API rejects overflow and stale party poses. An
original-media diagnostic view of map 1 `(0,19,E)` verifies five distinct
draws from two live groups.

## PC34 frame-local projectile draw list (2026-12-23)

F0115 C2900 now snapshots completed projectile cutouts in source draw order,
with their C14 pool slot and source cell. The bounded RGBA copy rejects
overflow, short buffers and stale party poses. The original-media Arrow
flight checks the list entry against its existing G455 receipt and pixel hash.

## Opt-in Modern source creature draw binding (2026-12-24)

The live presenter now binds bounded same-frame PC34 F0115 creature receipts
to C04 group Thing and ordinal identities, then rejects any rendered
silhouette mismatch. Original-media T447 Mummy and Arrow T11/T12 frames
retain exact 7,520 and 8,056 creature masks. Arrow CPU/GPU owner masks and
gameplay impact pass. The authentic five-creature source pose remains on
Classic because the baseline Modern host rejects its visual state. See
`docs/dm1/modern_source_creature_draws.md`.

## Original-media two-creature Modern owner proof (2026-12-24)

After the live F0003 map1 handoff, a controlled camera at `(2,19,W)` renders
both members of C04 group `0x1009`. Opt-in Modern CPU and hidden OpenGL each
match the complete doubled F0115 cutout union of 13,080 pixels. The wider
five-creature view at `(0,19,E)` remains guarded by source mask differences.

## Opt-in Modern source projectile draw binding (2026-12-24)

The live presenter now validates bounded PC34 F0115 C14 draw receipts
against active slots and exact post-render source masks. Original-media
public fireball T448/T449 and Arrow T11/T12 frames retain their 1,752 and
348-pixel projectile silhouettes. Arrow CPU/GPU host owner pages match,
the public fireball isolated GPU mask matches, and the Arrow gameplay
impact remains intact. See `docs/dm1/modern_source_projectile_draws.md`.

## PC34 creature final-index diagnostics (2026-12-23)

With `FIRESTAFF_DM1_CREATURE_FINAL_INDEX_DIAGNOSTIC=1`, the ordered F0115
creature cutouts retain the completed source viewport's indexed pixels for a
separate, bounded per-draw comparison. The API reports
transparent, same-index, changed-index, and later-creature-covered pixels;
same-index pixels remain candidates rather than proven owners. The authentic
map1 `(0,19,E)` five-creature frame has 3,683 same-index, 123 changed-index,
and 388 later-creature-covered cutout pixels. Stale-pose and short-buffer
requests fail closed. No Modern rendering admission changes.

## Original-media simultaneous projectiles (2026-12-24)

Normal PC34 Arrow and Dagger pickup, inventory selection, and pointer throws
at map1 `(7,5,E)` produce two active C14 slots and two ordered F0115 draws
at tick13. Their exact combined source mask has 688 doubled pixels. Opt-in
Modern CPU and hidden OpenGL reproduce the full mask with zero owner or
outside-viewport differences; original gameplay and archive remain untouched.
See `docs/dm1/modern_source_projectile_draws.md`.

## Original PC34 first-Hall viewport comparison (2026-12-24)

A local DOSBox-X 2026.08.02 run of the installed PC 3.4 archive captured one
post-Enter 320×200 VGA screenshot under an isolated X11 display. The capture
harness passed its raw-frame health check and cropped the 224×136 dungeon
viewport. A focused Firestaff `M11_GameView` probe built from the current
source rendered the original-media map0 `(1,3,S)` viewport. The two RGB crops
matched at all 30,464 pixels (pixel SHA-256
`06cf0b8721e0abdc740b632b39e1fdea144a0f8fa12d02a32b359e1e6a1129b4`).
The original shot was labeled by its input route; an original runtime party
tuple was not captured. This establishes that viewport image match only, not
input timing, full-screen cursor, or later gameplay parity. The emulator,
staged media, and screenshots remain in ignored local scratch.

A second fresh DOSBox-X run captured the Hall start and then one `kp5` forward
input. Both distinct raw frames passed the harness health gate. The second
224×136 crop matches the original-media Firestaff map0 `(1,4,S)` view at all
30,464 RGB pixels (pixel SHA-256
`69d2e4a4e2248903bdb41cfc52ba8ff926e7f9d0dd24db787068afdc57982c46`).
The two original crops differ at 13,068 pixels. The original guest party tuple
was not captured, so the second pose identification remains a visual match
to the input-labeled route rather than an independent state trace.

A third fresh run replayed the recorded 61-token public-input Hall route to
its mirror shot. The original viewport shows a champion portrait wall ornament;
its raw capture passed the health gate. The original-media Firestaff map0
`(14,3,N)` viewport matched the 224×136 original crop at all 30,464 RGB pixels
(pixel SHA-256
`74b9529a62fabcaf88dada95fa8c8ea7af42c53e3c51f7d00b6abfe6b33136fc`).
The route shot is visually identified without an original guest party tuple.
The media and crops remain only in ignored scratch.

A fourth fresh route continued from that mirror with two public pointer clicks.
The DOSBox-X full frame visibly reports `CHANI RESURRECTED` and its viewport
shows the blue emptied mirror. At the visually matched Firestaff map0
`(14,3,N)` pose, the same clicks were accepted and the party gained one
champion. The 224×136 RGB viewports differ at 113 of 30,464 pixels; every
difference lies within the original mouse cursor's 16×16 viewport box
`x=130..145, y=82..97`. The viewports match everywhere outside that box.
This verifies the visible mirror transition under public input, with cursor
and original guest-state capture still outside the comparison.

## PC34 co-visible wall and dynamic cutouts (2026-12-24)

The opt-in Modern presenter admits disjoint source wall ornament and
floor/creature cutouts after checking their complete material masks.
Original PC34 map1 `(1,2,W)` and `(1,3,N)` floor views and `(11,2,S)`
creature view pass CPU checks. Hidden OpenGL passes the floor and creature
checks, including a virtual boundary wall at the grid edge. Overlapping
cutouts and missing source draw lists still fall back to Classic.
See `docs/dm1/modern_wall_ornaments.md`.

## F0107 source raster write diagnostic (2026-12-24)

PC34 sensor ornament receipts now count actual opaque F0107 raster stores,
including writes of the same palette index. The original sensor fixture
checks the store count, and the five-creature map1 diagnostic confirms that
sensor `0x0c20` has no F0107 draw in its complete source frame. This does not
establish final pixel ownership; Modern admission remains fail-closed.

## Modern subpixel temporal reprojection

CPU and OpenGL temporal resolves now sample bilinear history taps and reject
each tap independently at depth, normal and material boundaries. Focused
tests cover fractional offsets and partial rejection. A moving-camera GPU
fixture measured 0.040/255 LDR mean absolute error against the CPU resolve.
Full animated-scene temporal parity remains unverified.

Modern motion blur now runs with temporal resolve and excludes camera jitter
from its velocity. A stationary OpenGL jitter fixture produced identical
blurred and unblurred output across all 6,144 pixels. The original PC34 host
probe checks the combined temporal and blur settings.

Eligible GPU temporal presentation now runs contact processing before history
resolve. The original PC34 wall/creature host probe covers consecutive frames,
forced presenter failure and resumed GPU history. Adaptive exposure remains
on the CPU path.

The Modern host now binds a built-in synthetic atrium HDRI with cached
diffuse and specular prefilters. The generated image matches the authored
PFM within 0.000001 radiance units. The focused OpenGL fixture measured
CPU/GPU HDR mean absolute error of 0.0004 over 6,144 matching pixels.
This fixture does not establish full dungeon lighting parity.

# DM1 V2.2 Modern core selection

Selecting V2.2 now requests the existing CPU Modern scene without an extra
environment flag. Explicit overrides and the V2.1 opt-in path remain. The
scene's existing source ownership and per-pose fallback checks still decide
whether the Modern frame can be presented. The focused mode-policy test passes;
this change does not establish full gameplay visual parity.

Ordinary V2.2 selection with the 3D setting unset requests guarded source
ownership, surface, wall, floor, creature, and projectile paths. Explicit
settings retain control. Three original PC34 poses pass exact wall and
dynamic ownership checks. Broader gameplay parity remains unverified.

Unset GPU render and present flags also request their eligible paths.
Source masks, closed-door eligibility and CPU fallback still decide the
actual backend. A controlled original-PC34 map1 pose invokes the GPU render
and presentation callbacks. Separate injected failures verify CPU rendering
and postprocessing fallback. This does not establish public-input campaign
or broad GPU parity.

# Modern PC34 cross-lane draw order

The F0115 floor, creature and projectile draw receipts now share a same-frame
sequence and Modern validates final opaque ownership in that order. The
original-media first-Mummy T447 frame passed with 77 floor/creature overlap
pixels and unchanged static RGB error; the focused floor receipt and
occlusion test passed. See `docs/dm1/modern_cross_lane_draw_order.md`.

The two-projectile original-media route verifies increasing sequence values;
three wall/dynamic poses retain exact CPU and hidden-GL ownership masks.

# Procedural Modern Mummy anatomy

A standalone V2.2 Mummy mesh now generates bounded head, torso, limbs,
hands, feet, dark eyes and raised bandage geometry. The focused C11 test
passes deterministic output, finite bounds/normals, outward winding and
material coverage. Runtime host and OpenGL integration remain open; see
`docs/dm1/modern_mummy_anatomy_mesh.md`.

## Surviving spell area after champion death

The DM1 F0319 runtime preserves an open spell area when another champion
survives. The focused production-path regression checks the surviving caster's
symbols and confirms that the area closes on a party wipe. This is a bounded
source-contract test, not an original-media death capture.

## Modern source luminance detail

The opt-in CPU and GL paths now modulate static shading with bounded,
per-owner source luminance. Original PC34 entrance, HoC and T447/T448
probes show lower source RGB error with unchanged ownership masks.
See [the measurements](docs/dm1/DM1_MODERN_SOURCE_LIGHT_AUDIT.md).
Broader campaign validation remains open.

Modern source-detail temporal resolve now rejects stale static luminance
history on CPU and GL. Synthetic tests and original PC34 T447 host frames
cover the bounded change. See [the audit](docs/dm1/DM1_MODERN_SOURCE_LIGHT_AUDIT.md).

## F0324 dead roster RNG

Native fireball/door fanout now rolls once per party roster entry before
rejecting dead champions, as CHAMPION.C F0324:2015-2020 does. The focused
synthetic C15/C25 regression checks mixed and dead rosters and fails on the
previous implementation. Original-media combat traces remain unverified.

## F0331 movement-delay word

The needs pass now truncates elapsed movement time to the source unsigned
16-bit word before applying idle stamina bonuses. The live M11 caller
preserves the previous timestamp across clock wrap. Focused source-contract
tests cover 50 and 300 ticks, an extra 65536 ticks, and clock wrap.

Opt-in Modern source luminance calibration reduced RGB error in selected
original PC34 entrance, HoC and T447/T448 comparisons. See the
[measurements](docs/dm1/DM1_MODERN_SOURCE_LIGHT_AUDIT.md).

Modern Mummy source luminance calibration reduced T447 source RGB error
on CPU and GL. See [the audit](docs/dm1/DM1_MODERN_SOURCE_LIGHT_AUDIT.md).

Modern source-sprite luminance calibration reduced RGB error in original
PC34 floor and projectile probes. See the [audit](docs/dm1/DM1_MODERN_SOURCE_LIGHT_AUDIT.md).

Modern source projectile motion vectors now have an opt-in receipt-based
path. Original PC34 T448→449 CPU and GL probes measured the 20-pixel shift.
See [the audit](docs/dm1/DM1_MODERN_SOURCE_LIGHT_AUDIT.md) for TAA and blur limits.

## Party collision with resident creature groups

The M11 movement path now consumes the blocked-by-group reaction request.
It resolves the destination group and schedules the source C31 reaction
through the existing F0209 path. ReDMCSB CLIKMENU.C F0366:312-313 calls
F0209 with CM1 before discarding input. The focused native fixture covers
the scheduled event, unchanged RNG and frozen-group behavior. Interactive
original-media traversal remains unverified for this change.

## Modern D1 presented transition verification

The original-PC34 host test now checks the controlled D1 state sequence
through GL temporal presentation and indexed fallback. It verifies history
cuts on re-entry, exact source HUD and fallback RGB preservation. Door
event timing and enhanced viewport pixel parity remain unverified. See
`docs/dm1/DM1_MODERN_LIVE_D1_PANEL_GATE.md`.

## Modern source visibility beyond named poses

Frame-bound wall sensor and alcove receipts now permit source-invisible
wall Things to pass the geometric prefilter. Corridor TextStrings retain
source message handling without becoming geometry. Original-PC34 controlled
checks admitted 18 of 25 Hall poses versus zero previously, with unchanged
source pixels after individually removing and restoring 289 wall items.
Visible alcoves and unsupported wall inscriptions retain conservative
fallback. See `docs/dm1/modern_general_static_ownership.md`.

## Modern static visibility GPU verification

The original-PC34 controlled Hall scan presented 17 of 18 admitted poses
through GL with exact CPU material IDs and HUD. The closed-door pose
retained CPU fallback with identical RGBA. Forced GPU failures and a
two-frame temporal resolve passed. Enhanced RGB differs from CPU and
original-color parity remains unverified. See
docs/dm1/modern_general_static_ownership.md.

## Modern creature volumes

The Modern source-draw path now builds rounded, source-silhouette volumes for
admitted creature draws. The source rectangle remains the visibility boundary.
The shared synthetic geometry test passes. These are inferred volumes from
original sprites. Full per-type interactive visual verification remains open.

## PC34 F0446 retained group identity

ENDGAME.C F0446:820-825 retains the GROUP pointer across F0445 updates.
The admitted DM1 path now retains the corresponding Thing handle and writes
each morph to its raw, typed and active owners. The focused native FUSE test
relocates the group between updates and verifies the Lord Order write still
reaches it. This synthetic control does not establish a full ending replay.

## Modern far closed-door source visibility

Verified F0128 scheduling and frame-bound source ownership now allow
source-invisible D4/D5 closed doors to be omitted from Modern geometry.
Sixty original-PC34 controlled poses preserved source pixels when the
door square was removed and restored. Thirteen presented on GL,
including Hall (6,14,N). Near-door and missing-ownership controls
remained guarded. See docs/dm1/DM1_MODERN_LIVE_D1_PANEL_GATE.md.

## Modern procedural creature geometry

The standalone Modern mesh builder covers all 27 PC34 C000–C026 creature
IDs from DUNVIEW.C G0219. It provides indexed geometry, normals, UVs,
material parameters and phase-driven poses in local coordinates. The
anatomy and colors are original interpretations of the indexed sprites.
The focused test checks all IDs, bounds, materials and animation phases.
Runtime presentation and visual acceptance are tracked separately.

The Modern creature builder now joins limb volumes at rounded joints,
uses higher tessellation and analytic surface normals, and distinguishes
spectral, elemental and quadruped silhouettes. The optional pose builder
accepts a source-driven strike amount. The full-roster diagnostic sheet
was inspected locally. Final in-game visual acceptance remains pending.
# Modern stone materials

The built-in stone maps now use 256 × 256 tiles with worn joints and
near-field mineral detail. CPU and OpenGL surface, ownership and material
checks passed in controlled renderer scenes. The GPU material arrays use
approximately 12 MiB more memory. Physical 4K performance remains unmeasured.

## Modern creature poses and surface luminance

The owned DM1 Red Dragon, Magenta Worm and Skeleton studies now retain
closer source-inspired poses through their attack frames. Bob and the
CPU/OpenGL creature checks passed. Depth and intermediate poses remain
inferred from the original views. Dragon scale detail is limited to its hide.

Modern source-surface luminance is interpolated only among neighboring samples
with the same owner. Focused CPU/OpenGL and original-media checks passed.

## Modern Giant Wasp

The owned DM1 study now has pale wing veins, a banded abdomen and articulated
poses. Bob verified 76 closed components across four poses. All 27 creature
tests passed on CPU and OpenGL. The wings have open veins without a membrane,
and fine feet and veins can disappear at distance.

## Modern GPU target resizing

Adaptive scale transitions retain the OpenGL context, shader programs and
uploaded materials. Resize and fresh-target presentations matched in the
adapter test, including temporal history reset. The original-media 164-frame
CPU/OpenGL regression and optional 4K checks passed with retained local
build objects. A focused offscreen grid benchmark reduced the 6× to 8×
transition from 169 ms to 22 ms on this host. Allocation failure can still
require context recreation.

## Modern Couatl surface detail

The Couatl skin now uses the existing scale texture on continuous skin UVs.
Other material regions and discontinuous UV triangles retain their prior
finish. CPU and OpenGL creature readbacks and the 164-frame original-media
regression passed. The texture adds color and roughness variation without
changing the source silhouette.

## Modern Couatl scale relief

Close Couatl skin now derives a normal perturbation from the scale height
texture in the surface UV frame. The effect fades with depth and excludes
UV seams. Focused CPU and OpenGL readbacks verify the scale response.

## Modern Couatl profile admission

Both G624 mirror flags now admit the Couatl mesh in the verified map 4
poses. Captured F0107/F0791 wall ornaments remain protected source pixels.
The active F0128 plan excludes the outer D2 pit/stairs floor passes.
Original-media tests replace those tiles with corridors and confirm identical
native pixels and ownership, then check CPU and OpenGL mesh presentation.

## Native Modern launch admission

Authenticated PC34 English I34E graphics can launch the source-bound V2.2
renderer without an external reviewed art pack. Other editions retain the
reviewed-pack gate and V2.1 fallback. This admission does not establish full
3D coverage or visual parity for every scene.

## Modern braided rope

The PC34 G571 floor rope has three closed, twisted strands, an open
coil and a trailing end. Icon 136 still uses the compact coil. Both Bob
exports reproduced byte for byte. On map 8 at (17,1) facing west, Thing
0x68ab draws at (133,133) with 261 opaque pixels in a 27 × 13 rectangle.
At 4× the new silhouette overlapped the original by 77.94% (intersection
over union), up from 38.17%. The CPU and OpenGL material masks agreed on
all 4,034 rope samples. Focused checks covered the source identity,
ground contact, mirroring, clipping and tilted inventory pose.

## Modern box and source controls

The green inventory box keeps its enamel and brass finish and faceted crystal.
PC34 Modern preserves opaque front mirror and portrait writes and retains
native controls when no reviewed HUD pack is installed. Original-media
progressive CPU/OpenGL checks cover 164 frames. Other objects still require
source-bound geometry or retain native presentation.

## Modern front Mummy

PC34 G613 can use the authored front Mummy when remote D4 wall records do
not contribute drawable pixels. The guard checks the source scheduler and
record types. Focused CPU/OpenGL tests preserve floor-item writers. A live
no-pack session confirmed the mesh and native controls at map 1 (6,0,S).

## Modern jewel amulets

PC34 G514 Jewel Symal and Illumulet reuse the CSB chain and the reviewed
faceted gem. Raw subtype and charge icons gate the model. Focused source,
inventory, mirror and CPU/OpenGL projection checks passed.

## Modern material filtering and Mummy linen

Supported GPUs use up to 8x anisotropic filtering on smooth material maps.
The OpenGL smoke test checks enablement and reset on all three maps.
The moving PC34 Mummy uses layered linen shading in CPU and OpenGL.

## Modern leader-hand cursor and alcove chest

Supported non-weapon leader-hand objects use the inventory mesh at the
native F0702 hotspot. The source underlay and current icon are validated
before replacement. Original-media cursor tests cover the actual host
presentation, clipping, stale receipts and pack-only views.

G499 alcove chests reuse the existing chest mesh after verifying the
C2548 source writer and wall ownership. A synthetic wall placement using
a real PC34 chest verified the source projection and CPU/OpenGL rendering.
A naturally occurring alcove-chest scene remains unverified.

## Modern open doorway frame

The authenticated PC34 open doorway uses source-owned C733/C726/C727
frame material while preserving the G315 button pixels. CPU/OpenGL tests
check the keyed frame against the source projection and reject tampering.
The 164-frame original-media regression passed with anisotropic filtering.

## Modern footwear geometry

PC34 leather boots, suede boots, elven boots, Boots of Speed and sandals
reuse matching Bob-authored CSB geometry. DM1 materials preserve the source
colors. Raw Thing subtypes and inventory icons gate the model selection.
The focused mesh test verifies geometry bounds, normals and material variants.
Original PC34 recruitment and floor-drop tests cover all five variants on CPU
and OpenGL. Sandals use an overhead projection matching the source view.

## Modern iron helmets

Four PC34 armour identities share G508. The model reuses the Bob-authored CSB
cap and straps with iron finishes. Raw subtype and inventory icons gate
selection. Focused CPU/OpenGL tests cover the geometry and source binding.

## Modern leather jerkin

PC34 leather jerkin subtype 16 uses the shared Bob-authored CSB jerkin.
The G522 floor graphic also serves other garments, so their identities retain
the source presentation. Focused CPU/OpenGL and source checks cover the jerkin.

## Modern plate cuirass

PC34 torso plate and the Lyte and Darc variants share G519 and the Bob-authored
CSB cuirass. Their distinct inventory icons select separate steel finishes.
The indexed mesh welds identical corners within the runtime vertex limit.
Focused source and CPU/OpenGL tests cover the three variants.

## Modern magical plate greaves

PC34 Greave of Lyte/Ra and Greave of Darc/Dragon reuse the Bob-authored CSB
G555 geometry. Raw subtypes and inventory icons select the two finishes.
Focused source and CPU/OpenGL tests cover both variants.

## Modern armour surface smoothing and mail

Leather footwear and plate armour smooth coincident corners within the same
material while retaining sharp edges. Original-media CPU and OpenGL sweeps
passed 164 frames each. Controlled floor captures show smoother plate surfaces.

Mail Aketon and Mithral Aketon reuse the matching Bob-authored G518 mesh.
Source subtypes and inventory icons exclude other G518 identities. Focused
source and CPU/OpenGL tests verify the two finishes and ring relief.

PC34 robe bodies reuse the matching Bob-authored G523 mesh. Source subtype
and icon checks exclude other garments sharing the graphic. Focused CPU and
OpenGL tests cover cloth relief and source binding.

## Modern PC34 G554 sandal pose

A DM1 floor model gives the sandals the splayed pose and brown
footbeds visible in G554. The shared CSB model and inventory pose
are unchanged. With the Hall floor ownership changes, all six
[original-media views](docs/parity/DM1_PC34_C2500_CENTER_DEPTH_2026-12-27.md)
had identical CPU and GL material masks. Comparing each 896 × 544
mask with the original opaque pixels at 4× scale, the mean
intersection over union improved from 0.376 to 0.535. The clipped
D1L view has the lowest overlap at 0.446.

## Modern PC34 blue clothing

TIGGY’s Kirtle, CHANI’s Gunna, GANDO’s Blue Pants and STAMM’s Tunic
produced identical G568 images in controlled Hall views. The
[Bob model](tools/bob/README.md#pc34-g568-blue-garments) preserves
the separate torso and leg identities. Native inventory clicks and
drops in both near cells verified icons 69, 86, 89 and 73. A stale
decoded record for another garment in the same slot blocked the model.

The 61 × 18 images at (37,146) and (124,146) each retained all 667
indexed samples. CPU and GL material masks matched at 896 × 544 in
all eight views. The 10,903 left and 10,782 right mask pixels gave
85.7% and 86.1% intersection over union with the 4× source silhouettes.

## Modern PC34 folded robes, Tabard, Ghi and Ghi Trousers

The [Bob model](tools/bob/README.md#pc34-g523-robe-skirts) replaces
G523 on the floor for armour subtypes 6, 8, 11, 21 and 22. The PC34
media test used native inputs and controlled camera positions. It took
ELIJA’s Robe skirt (0x5809) from his leg slot and picked up the Fine
Robe skirt (0x9872) from beneath 0x9871 on map 2 in a separate run.
The original pile in cell 2 stayed indexed. Other runs removed IAIDO’s
Ghi (0x9810) and Ghi Trousers (0x9811) and the Tabards of SYRA (0x180f)
and WU TSE (0x1803). Each kept its original slot and inventory icon.
A stale decoded subtype blocked substitution even between garments
sharing a slot and floor image.

All twelve Hall drops retained the 638 indexed samples at (36,148) or
(123,148). CPU and GL material masks matched at 896 × 544, with 10,132
pixels on the left and 10,119 on the right. Raising the left fold and
reshaping the hem increased intersection over union with the 4× source
mask from 78.3% to 86.6% on the left and from 78.7% to 86.9% on the
right. The Robe and Fine Robe bodies and Silk Shirt remain separate.

## Modern PC34 Leather Pants, Barbarian Hide and Cloak of Night

The [folded G522 model](tools/bob/README.md#pc34-g522-leather-pants)
uses the same floor silhouette for three distinct garments. Native
input removed STAMM’s Leather Pants (0x181e), the Barbarian Hides
worn by HALK (0x9801) and AZIZI (0x1805), and GOTHMOG’s Cloak of
Night (0x9876). Controlled Hall views covered both near cells. All
eight drops retained 638 source pixels at (36,148) or (123,148).
The three icons stayed indexed. A stale decoded subtype blocked
the model even when the replacement shared G522.

Raising the folded edge and widening the hem increased intersection
over union with the 4× source silhouette from 61.9% to 89.2% on the
left and from 61.3% to 88.0% on the right. At 896 × 544, CPU and GL
material masks matched at 9,985 and 10,112 pixels respectively.
On map 3, views from (15,0,E) and (16,1,N) admitted both 0x5849 and
the shared CSB jerkin 0x584a. Looking north or east from (16,0)
kept their overlapping near views indexed.

## Modern PC34 Silk Shirt floor model

The Silk Shirt uses a separate Bob model for subtype 10. PC34 original-media
checks on CPU and GL lifted CHANI’s shirt and dropped it on both sides of
her square. Each drop kept all 638 original G523 pixels in the source
ownership map and selected one mesh. A stale decoded subtype selected
none. The inventory, cursor and keyed floor image matched the baseline
byte for byte. The inferred folds and cyan seams use a two-sided
non-emissive material. The upright icon still uses the original artwork.

## PC34 Silk Shirt in flight

[Centred G523 throws](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#silk-shirt-in-flight)
use the folded Silk Shirt through D3C. CPU and OpenGL agreed on every
mesh sample in twelve poses. The keyed edges reveal the pre-throw room.
Eight [right-lane views](docs/parity/DM1_PC34_HALL_SPELL_PROJECTION.md#right-edge-and-wall-occlusion)
retain the full projection when the viewport clips the model. The two
backends agreed on 18,450 mesh samples. Wall occlusion and other robes
retain their native art.

## Modern velocity shutter

Both Modern presenters share validation of the existing 0.20-strength
depth-aware velocity shutter. Invalid settings retain the default and
`FIRESTAFF_DM1_MODERN_MOTION_BLUR=0` disables it. Camera cuts discard motion,
and the shutter excludes TAA jitter. Focused policy and velocity tests pass.

## Modern boulder

PC34 junk subtype 25 and its inventory icon select the shared Bob-authored
G575 boulder. Focused source and CPU/OpenGL tests cover its projection.

## Adaptive Modern row composition

The adaptive presenter copies identical output rows when scene samples,
source ownership and EPX rows agree. Door overlays retain per-pixel
composition. The focused row-policy test covers all supported scale pairs.
An original-media OpenGL A/B check compared 1,290,240,000 output bytes across
three scenes, seven scale pairs and both TAA settings without a difference.

Direct expansion of 6× scene runs onto the 12× canvas matched all
1,622,016,000 RGBA bytes in a separate original-media OpenGL check.
This covered all eleven supported scale pairs with TAA on and off at
map 11 (21,12,E), map 11 (29,29,S) and the closed door at map 1 (6,2,N).
The mixed map 2 test also checks every 2×2 block across owner boundaries.

## Modern high-resolution RGBA buffers

The large DM1 Modern presenter now swaps renderer-owned RGBA buffers after
a successful SDL presentation. The display suite passed on SDL dummy and
private X11. Focused offscreen checks covered RGB brightness, alpha,
screenshot replay, acquisition failure, resize and indexed fallback.
Original-media comparisons matched all 220,160,000 bytes in ten frames.
See [display scaling](docs/dm1/modern_display_scaling.md) for timings.

## Modern Calista and Crown of Nerra

PC34 G552 shares the CSB Bob circlet across armour rows 23 and 24. DM1
checks icons 103 and 104 and uses blue front jewels. Bob reproduced the
804-point, 1,560-triangle export byte for byte. Focused source and CPU/GL
tests passed for both rows and both viewing angles. Live inventory and
floor captures remain unverified.

## Modern closed helmets

PC34 G551 uses the shared CSB closed helmet for the Armet, Helm of Lyte,
Helm of Darc and Dexhelm. The four inventory icons remain source-checked.
Bob reproduced the 512-point, 980-triangle export byte for byte. Focused
source, CPU and OpenGL tests cover identity, mirroring and occlusion.
Live floor and inventory captures remain unverified.

## Modern planked shields

PC34 G509 uses a shared Bob model for the Wooden Shield, Large Shield,
Shield of Lyte and Shield of Darc. Source checks cover the 70x20 graphic,
icons 108–111 and mirror handling. Bob reproduced all 1,044 triangles
byte for byte. CPU and OpenGL checks passed for the floor and inventory
angles. Live shield captures remain unverified.

## Modern round shields

PC34 G553 uses the CSB round shield proportions for the Buckler, Hide
Shield and Small Shield. Bob verified the adjusted shape is watertight.
Focused source checks passed for all seven shield icons and both floor
graphics. CPU and OpenGL checks covered projection, inventory tilt and
occlusion. Live round shield captures remain unverified.

## Modern golden halter

PC34 G583 uses the shared Bob halter for armour subtype 57 and inventory
icon 196. Bob reproduced all 1,368 triangles byte for byte. Indexing the
692 positions preserves separate corner normals and UVs for the chain and
faceted jewels. Focused source, CPU and OpenGL tests passed, including
mirroring and the inventory angle. Live halter captures remain unverified.

## Modern floor greaves at a wall corner

[Two map 11 right lanes](docs/parity/DM1_PC34_G555_SUPPORT_2026-12-27.md#right-lanes-behind-a-centre-wall)
now show the surviving G555 image in 3D where the centre wall
previously hid all or part of it. CPU and OpenGL matched on 3,856
and 1,753 visible samples, with no material over the final wall mask.

## Modern floor greave leather

The [G555 floor model](docs/parity/DM1_PC34_G555_SUPPORT_2026-12-27.md#floor-fastenings)
has four closed Bob leather pieces. Both plates keep their support
triangles and the same separation. Item identity, mirrored CPU and
OpenGL projection and contact checks passed. Three map 11 source
projections were unchanged on both paths. Two showed visible material
samples and one remained hidden.

## Supported Modern floor greaves

G555 magical greaves now rest in a V on a shared local plane. The
inventory and cursor models retain the parallel arrangement. Both
finishes passed support and CPU/OpenGL tests. The original-media map 11
probe admitted the pair in three views on both renderers.

## Modern PC34 floor keys

Junk rows 9–24 use the shared CSB beveled key on the floor. G517 and
G561 retain separate metal finishes. Inventory and leader-cursor paths
retain icons 176–191. Bob inspected the 420 triangles exported from the
procedural C builder and found no open or non-manifold edges. Focused
tests checked all sixteen raw identities, mirroring, support, clipping
and CPU/OpenGL projection.

Original-media CPU and OpenGL probes admitted the Solid Key at map 1
(14,8,N) and Gold Keys at map 1 (13,4,S) and map 2 (18,28,W). Other
probed views retained source presentation. The bow and two teeth are
interpretations of the small source graphics. These probes do not
establish every key placement or inventory pixel parity.

## Modern PC34 magical boxes

The [floor cases](tools/bob/README.md#pc34-g562-and-g578-magical-boxes)
share a curved handle, lid joint and bevelled enamel body. G562 carries
a gold stem on the front and G578 carries a silver cross. The two
shadow columns stay outside the sculpt. Inventory and cursor registration
are unchanged. Bob 1.3.1 reported seven watertight groups. The floor
and inventory exports reproduced byte for byte.

Focused original-media checks compared the projected PC34 alpha mask
with the CPU material mask at 4× scale. The table gives intersection
over union. CPU and OpenGL agreed on every item sample in these views.

| Map and camera | Graphic | Previous | Updated |
| --- | --- | ---: | ---: |
| 6 (4,14,S) | G562 | 62.0% | 86.3% |
| 1 (14,31,E) | G578 mirrored | 62.3% | 88.5% |
| 1 (15,30,S) | G578 | 61.7% | 88.6% |

## Modern PC34 Gem of Ages and Ekkhard Cross

Junk rows 37 and 38 use G514 on the floor, just like Jewel Symal and
Illumulet. Reuse the CSB chain and pendant only for matching 32×9
floor receipts in zone 2500. Inventory and cursor retain icons 120
and 121. Bob found no boundary or non-manifold edges in the shared
1,840-triangle mesh. Focused source and CPU/OpenGL tests passed for
all four necklaces, including mirrored and clipped views.

The sampled original map 4 views retained their sprites. The map 6
item had no visible draw in the sampled views. In an isolated test
using original media, the three Things were moved one at a time to
map 1 (15,31) in memory. Both renderers showed all three from
(14,31,E) and (15,30,S). The scene guards remain unchanged.

## Modern PC34 Rabbit Foot

Junk row 46 requires icon 137 and G572 in C2500 row 8 (D1C).
The 16 × 7 image uses white and light grey fur with a yellow tip.
G46 icon 137 shows a ring and cap. The Bob model has a raised arch,
four toes and a fluted gold binding. All seven solids are closed.
Both the toes and the cap touch the ground. The export reproduced
1,536 vertices and 3,048 triangles byte for byte.

Both original drops project to 12 opaque pixels in a 10 × 4 rectangle.
At 4× the silhouette overlap (intersection over union) improved from
46.40% to 74.07% for Thing 0xa8b5 on map 2 (24,3,S) and from 45.30%
to 70.13% for Thing 0x282b on map 4 (6,27,W). CPU and OpenGL agreed
on all 184 and 201 paw samples respectively. The second view also
includes coins. Focused checks covered the two finishes, mirroring,
clipping and ground contact. Other rows, inventory and leader cursor
retain their original images.

## Modern PC34 Magnifier

Junk row 50 requires icon 193 and the 17×9 G577 floor graphic in
C2500 row 8 (D1C). Inventory and cursor retain the original icon.
The Bob model has a fluted silver handle, a raised bezel and a blue
lens with a cyan reflection. The lens is opaque and does not magnify
the floor. The three closed solids reproduced byte for byte. The handle
and the rim touch the floor at 97 metal vertices.

On map 9 (17,3,E), the original Thing 0xa912 projects to 30 opaque
pixels in an 11 × 6 rectangle starting at (136,125). At 4× the new
silhouette overlaps the source by 81.84% (intersection over union),
up from 42.14%. CPU and OpenGL agreed on all 431 material samples.
Tests also covered the blue glass, cyan streak, mirror and clipping.
Six other views including the opposite D1C fallback, both Rabbit Foot
locations and the map 8 rope matched the previous frames byte for byte
on both renderers.

## Modern PC34 Foot Plate

Armour row 41 requires icon 116 and the 64×25 G555 floor graphic in
zone 2500. Foot Plate shares the supported Bob pose with the magical
greaves and uses the ordinary Torso Plate steel finish. Inventory and
leader cursor retain icon 116. Bob reproduced all 396 positions and
760 triangles and reported no open or non-manifold edges.

The source and CPU/OpenGL tests passed for all three variants, including
mirroring and support. Both renderers showed Foot Plate at map 10 (6,3)
from (6,2,S), (7,3,W), (6,1,S) and (8,3,W). The sampled map 9 views
retained their sprites. Map 9 and map 11 control frames matched their
pre-change output byte for byte.

## Modern PC34 Screamer surface relief

G603 and G604 guide the Screamer's leaf folds, cyan flecks and bark
ridges. Their relief follows the posed Bob mesh on CPU and OpenGL.
The 2,987 rest positions and their gait and strike deltas reproduced
from the Bob scene. Both 27-creature render tests passed, including
the new Screamer surface normal, color and depth checks.

The original-media map 1 (6,24,W) G603 probe retained all 2,014 source
pixels and byte-identical ownership masks on both renderers. The live
probe covered the resting view. The attack used the render test scene.

## Modern DM1 Trolin skin

G635 through G638 guide the skin color and pose. Both renderers now
use the Bob model's rest coordinates for fine skin relief. All 2,762
rest positions and their gait and strike deltas reproduced from the
Bob scene. Geometry and club shading are unchanged.

The CPU and OpenGL 27-creature tests passed, including Trolin normals
at rest and on strike and a CPU depth comparison with relief disabled.
Original PC34 map 2 probes passed on both renderers for G635 from
(1,15,S), both G636 profiles and the mirrored G865 distance view.
The G635 ownership masks matched the previous build byte for byte.
The strike was checked in the render test scene.

## Modern DM1 Vexirk cloth

G627 through G630 retain their poses and casting palette. The hood,
sleeves and robe share the cloth weave used by robe items. OpenGL
now limits stone grain to stone surfaces. Bob reproduced all 2,805
rest positions and their gait and strike deltas.

Both CPU and OpenGL passed the 27-creature render tests and the robe
and mail item tests. The original PC34 map 8 (4,8,N) probe verified
the G627 through G630 source extents. Both G629 figures together
retained all 2,141 owner pixels with byte-identical masks. The cast
was checked in the render test scene.

## Modern DM1 Oitu shell

The Oitu's orange streaks guide shallow ridges and pits in the close
views. Bob reproduced all 2,710 rest positions and their gait and
strike deltas. The 27-creature CPU and OpenGL tests passed, including
the shell normals and the G656 needle extension in the render scene.

The original PC34 map 11 probes retained byte-identical ownership
masks for G653 (22,11,S), G655 (24,19,N) and both G654 profiles at
(24,13,E/W) on CPU and OpenGL. The profiles kept the green fork on
the correct side and preserved the 95 item pixels in the west view.

## Modern DM1 Demon hide

G657 through G660 retain their ochre body and cobalt extremities.
The arm texture follows each of the 19 rings through the attack.
Bob reproduced all 2,787 rest positions and their motion deltas.
The mesh and both 27-creature render tests passed, including the
texture coordinates, surface normals and attack in the render scene.

The original PC34 map 12 G658 (18,5,E) and G909 (17,5,E) probes
retained byte-identical ownership masks for the paired Demons on
CPU and OpenGL. The two views kept 6,266 and 2,712 creature pixels
respectively and preserved 206 and 374 floor ornament pixels.

## Modern DM1 Magenta Worm folds

Bob reproduced the 2,814 rest positions and motion deltas. The mesh
and both 27-creature render tests passed, including the 73 ring
coordinates and surface normals at rest and during the G634 strike.

The original map 3 group 0x101f retained byte-identical ownership
masks in the G631 front (16,20,S) and G632 side (15,21,E) views on
CPU and OpenGL, with 4,313 and 4,351 owner pixels respectively.
Five other adjacent views of 0x101e and 0x101f did not admit Modern
creature rendering before or after this change. The strike was
checked in the render scene.

## Modern DM1 Giant Wasp eyes

Bob reproduced all 2,872 vertices and their motion deltas. The mesh
and both 27-creature render tests passed, including the rest and
G642 attack eye coordinates and surface normals.

Original PC34 map 10 probes for groups 0x1062, 0x106d and 0x1091
covered eight G639 through G641 views with byte-identical ownership
masks on CPU and OpenGL. In the single-Wasp views (25,13,S) and
(24,14,E), changed pixels stayed within the eye regions. Seven other
nearby probes did not admit Modern creatures before or after this
change. The attack was checked in the render scene.

## Modern DM1 Giant Scorpion chitin

Bob reproduced all 2,860 vertices and motion deltas. The mesh and
both 27-creature render tests passed, including shell coordinates
and surface normals at rest and during the G587 strike.

On original PC34 map 9 the G584 views (18,30,S) and (29,17,S)
retained 4,049 owner pixels each. The G585 profiles (7,17,E) and
(17,31,E) retained 4,111 each. All four masks matched byte for byte
on CPU and OpenGL. Four other nearby views did not admit Modern
creatures before or after this change. The strike was tested in the
render scene.

## Modern DM1 Skeleton bone

Bob reproduced all 3,048 vertices and motion deltas. Mesh, CPU and
OpenGL creature tests passed. G620 now exercises the exact vertical
normal with detail off and the profile contrast with detail on.
The bone coordinates stay fixed during G622.

The original map 9 G621 views (3,12,N) and (3,18,N) kept 1,306
and 4,364 owner pixels. G620 (2,17,E) retained 4,399. All three
masks matched the previous build byte for byte. A map 7 profile at
(2,27,W) also rendered on both backends. Other adjacent probes
included views that did not admit Modern creatures. The front and
attack were checked in the render scene.

## Modern DM1 Water Elemental ripples

Bob reproduced all 2,809 vertices and motion deltas. Mesh tests
verified the two wave phases at half and full turns in both poses.
The CPU and OpenGL 27-creature tests passed, including surface
normals and unchanged depth at rest and on attack.

The original PC34 map 10 (8,28,W) probe verified the G651 and G652
source spans. G651 retained the same 1,288 owner pixels and lower
rim at row 148 on both backends. G652 was rendered in the test scene.

## Modern DM1 Animated Armour plate

Bob reproduced all 2,983 vertices and motion deltas. Mesh tests
verified the first 855 vertices for fluted steel. CPU and OpenGL
creature tests passed, including the G646 strike in the render scene.
The normal checks require 500 affected steel pixels in the standing
view and 250 in the narrower attack.

Six original PC34 map 11 views of groups 0x103e, 0x1014 and 0x108b
retained byte-identical ownership masks across G643 through G645,
including (27,2,E) with two floor items. Four adjacent views did not
admit Modern creatures before or after this change.

## Modern DM1 Materializer core

Bob reproduced all 1,836 vertices and motion deltas. Mesh and both
27-creature render tests passed. The unlit checks measure the blue
and cyan centroids and the white highlight in all four poses.

The PC34 map 11 probes retained byte-identical ownership masks in
four G647 through G649 views of groups 0x1084, 0x108a and 0x1089.
Eight other nearby views did not admit Modern creatures before or
after this change. G650 was checked against the indexed source and
rendered in the test scene. G649 still has extra strands in Modern.

## Modern lighting and camera renderer checks

The [Modern lighting notes](docs/design/MODERN_3D_LIGHTING.md) describe
bounded volumetric scattering, haze, optional metallic maps, opt-in planar
water and depth of field. An optional canopy transmission grid controls directional sunlight and
volumetric scattering. Six focused scene, asset, bridge and GL tests
passed locally. Additional water views and general eye classification remain open.

## PC34 G521 leg plates on Modern floors

The Leg Plate and the Poleyns of Lyte and Darc now use crossed steel
sleeves in the nearest center floor view. The C2500 row 8 check requires
G521 at 55 × 26. The decoded and raw armour subtypes 40, 45 and 50 must
agree with inventory icons 93, 94 and 95 respectively. Other views keep
the source presentation. Inventory, cursor and gameplay stay unchanged.

The [Bob model](tools/bob/README.md#pc34-g521-leg-plates) has domed knee
guards, rolled edges, flutes and an attached leather loop. Both plates
share a floor plane. A controlled original PC34 check faces west at
(24,28) on map 11. Thing 0x1868, the Poleyn of Darc, owns 377 pixels at
(124,114) in a 36 × 17 rectangle. Silhouette intersection over union
increased from 38.1% to 76.5%. CPU and OpenGL agreed on all 6,491 item
samples at 896 × 544. Focused checks covered the three source identities,
both mirrored placements, projected contacts and varying roughness.
Only the Poleyn of Darc was visually checked in the dungeon.

## PC34 G506 elven clothing on Modern floors

The [folded Bob model](tools/bob/README.md#pc34-g506-elven-clothing)
uses a turned front flap, four red studs and five yellow stitches.
PC34 armour rows 13 and 14 retain icons 71 and 87. In the nearest
centre view, a single G506 drop requires a complete G78 floor underlay
and the original C2500 row 11 rectangle.

Controlled original-media checks covered both near cells in the Hall
with Syra’s Doublet, Linflas’s Doublet and Huke, and the Huke picked
up on map 2 at (19,4). The original map 2 placement retained the
indexed image. All eight drops verified the 638 native writes, red
and yellow details and rejection of a stale armour subtype. CPU and
OpenGL agreed on the item masks. Silhouette intersection over union
was 87.1% left and 85.5% right, compared with about 57% for the prior
model with the same drop eligibility enabled for comparison.

A separate controlled drop at (20,4) on map 2 gave 75.7% and 75.8%
in the eastward and northward D1C views. These checks used native
pointer input and controlled camera placements.

## PC34 G518 mail in the nearest center floor view

Leg Mail and Mithral Mail use folded leggings. Hosen uses a pair of
mail stockings. Flamebain reuses the Aketon. The armour rows 33, 35,
37 and 54 require matching raw records, equipment masks, icons 91, 92,
115 and 141 respectively and the 59 × 21 G518 floor image. The new
rows keep the original sprite outside C2500 row 8. Inventory and
cursor registrations are unchanged.

Bob reproduced the shared CSB Aketon and the two new meshes. The
identity check and CPU and OpenGL item and mail tests passed. Original
PC34 probes admitted Leg Mail on map 3, Leg Mail and Hosen in the
four-item pile on map 4 and Mithral Mail on map 5. The map 4 pieces
overlap. A controlled pickup of Hosen there and drop on map 2 also
showed the stockings separately in two views. The two renderers
agreed on all 20 sampled item receipts and eight after the drop.
The map 6 probe did not expose a Flamebain receipt. Its shirt fit
was checked in the focused render test.

The revised [Bob leggings](tools/bob/README.md#pc34-g518-mail)
have 13 closed components, 3,965 vertices after UV splits and 5,054
triangles. The iron and mithral variants share the folds and use
different finishes. Hosen reproduced byte for byte. In controlled
PC34 views, the projected G518 silhouette overlap rose from 36.6% to
82.9% for Leg Mail on map 3 at (3,23,W) and from 35.6% to 84.6% for
Mithral Mail on map 5 at (18,27,E). CPU and OpenGL coverage agreed
in both views and at (26,29,E) on map 4. The latter comparison covers
the whole pile, whose overlapping items cannot be measured separately
by material ID.

## Modern Screamer Tripo transfer

Recovered the private G603 study and sampled 90,116 positions and UVs.
The Tripo crown profile guides 77 rosette offsets. Color, roughness
and metallic samples follow all 2,987 Bob vertices. Bob verified 140
closed components and 5,414 triangles at rest, both gait extremes and
strike. All rosettes intersect the central crown in all four poses.

The fixed-light PC34 probe on map 1, looking west from (6,24), retained
the original 2,014-pixel ownership mask in both renderers. The CPU
showed 678 green and 533 root samples. OpenGL showed 678 and 535.
G604 was checked against the indexed image and in the strike fixture.
The study has no motion and its side depth was inferred from Bob.

## PC34 Dragon cast with the Modern mesh

The map 13 Dragon retains its mesh during the G668 cast. The following
C14 fireball keeps its native projected pixels over the relit scene.
The controlled original-media replay checks the cast latch, draw order,
projectile ownership and exact 4× fireball output on CPU and OpenGL.
Other projectile poses remain subject to the existing fallback.

## Mouth-action vital caps

ReDMCSB PANEL.C F0349:1922-1927 caps current health and stamina
after every successful mouth action. The live consumable helpers now
apply the same caps for food and charged water as for potions. Rejected
uses leave the champion unchanged. Focused tests cover all three paths.

## Modern Tripo Mummy and garment refinement

The [Mummy fit](docs/dm1/tripo-creature-import.md#mummy-multiview-fit) uses
Tripo proportions with the existing articulated native mesh. Its mean
normalized source-mask overlap rose from 58.4% to 60.9%. The rig and all
27 editable exports were validated. The [Demon trial](docs/dm1/tripo-demon-quality-trial.md)
remains outside the runtime because of visible geometry defects.

Bob now generates folded robe and aketon meshes with separate finishes.
CPU and OpenGL focused tests passed. The [quality report](docs/dm1/modern-model-quality.md)
records remaining visual gaps.

The [Demon fit](docs/dm1/tripo-creature-import.md) retains the native
rig and improves the four normalized source-mask comparisons. The raw
Tripo geometry remains unsuitable for direct use. Bob also generates
continuous mail stockings with recessed cuffs and bound toes. Focused
CPU and OpenGL tests passed.

The Ghost now has two articulated inner wisps. The [Vexirk trial](docs/dm1/tripo-vexirk-quality-trial.md)
informed a native robe and sash adjustment. The raw export was rejected
because of artifacts and missing rigging. Bob also revised display sandals.
The Ghost and Vexirk still require corrective shapes for accurate attacks.

Bob also revises the leather and suede boots with turned cuffs, dark
linings and outward toes. CPU and OpenGL checks passed. Both boots still
stand upright in the floor view, where the source tips one boot.

## Modern Boulder and status hands

The Bob Boulder now follows the PC34 G575 height and fractured outline.
Normalized CPU silhouette overlap rose from 88% to 93%. Focused CPU and
OpenGL checks passed. Live floor placement remains unverified.

Modern also renders supported non-weapon inventory models in the eight
champion status-hand slots. Original mode and unsupported or obscured
icons retain their indexed artwork. Focused PC34 CPU and OpenGL checks
covered both hands, opposite-hand protection and inventory and chest
regressions. A complete current-source build remains necessary.

## Modern loose floor gems

The blue, orange and green floor gems reuse the CSB Bob cut of the same
source images, with DM1 finishes. CPU mask overlap at 4× rose from 65.6%
to 71.9% near and from 63.8% to 72.1% far. Model scores rose from 53–54
to 61 of 100. CPU and OpenGL gem and amulet checks passed. The amulet
bezel keeps the earlier compact cut. The [review](docs/dm1/modern-object-visual-review.md#floor-gem-revision)
lists the remaining gaps.

## Modern scanned floor food, waterskin and mail

Drumstick, waterskin, mail, bread, apple, corn and the Boots of Speed have
Tripo models posed after their PC34 floor graphics. Floor items no longer
hover above their torch shadow in the OpenGL renderer. The
[review](docs/dm1/modern-object-visual-review.md#scanned-floor-food-waterskin-mail-and-boots-of-speed)
lists scores and gaps.

## Modern scanned floor clothes, flasks, shields and other objects

Garments, shields, the Bezerker Helm, crowns, sandals, leg and foot plates,
the halter, flasks, scrolls, bones, boxes, the mirror, rope, corbamite and the
remaining food have Tripo models posed after 26 PC34 floor graphics. A single
scanned item beside the centre wall no longer vanishes. The
[review](docs/dm1/modern-object-visual-review.md#scanned-floor-clothes-flasks-shields-and-other-objects)
lists scores and gaps.

## Modern scanned floor armour

Torso plates, closed helmets and the leather, suede and elven boots have
Tripo models posed after G519, G551, G507, G528 and G556. The torso plates
keep their three finishes. Each boot has its own contact shadow, and the
shadow follows the drawn edge. Alcoves and the inventory are unchanged.
The [review](docs/dm1/modern-object-visual-review.md#scanned-floor-armour) lists
the scores and gaps.

## Rebirth effects and effects behind a free slot

DM1 draws C100 and C101 in the altar ahead, from item 696 and the scales of
F0115, in Original and Modern.
Lists of projectiles and explosions reuse free slots. Several loops stopped at
the number of live records, so an effect in a later slot vanished when an
earlier one ended. They now look at every slot.
`m11_dm1_side_creatures_real` and
`dm1_v1_viewport_runtime_materialization_pc34_compat` cover both.

## Modern spells and explosions, and smoke around the party

`dm1_modern_effects.c` draws the spell shapes of CSB Modern. Smoke (C040) on
the party's own square was missing in Original and Modern: its patterns are
G495 to G497, which it shares with poison (F0115), and not the objects from
G498. `dm1_modern_effects`, `dm1_v1_f0663_smoke_material_pc34_compat` and
`m11_dm1_side_creatures_real` cover this.

## DM1 Fluxcage in the view

F0224 created the cage and its removal event, but no drawing step followed.
`m11_draw_dm1_fluxcage_at` now ends each F0115 call with it, except the first
pass of a door square (DUNVIEW.C F0115:1956-1961), through the F0113 field
route with graphic 77 and the two random draws of F0113. F0446 hides it.
Modern draws a lattice in the near and the far face of the square instead
(`DM1_EFFECT_CAGE`), also beside the original view.
`m11_dm1_side_creatures_real` checks the opening at D0, D1 and D2 on the
original files, and `dm1_modern_effects` the lattice. The picture was not
compared with an emulator capture of the original.

## Real-ESRGAN in V2.1

The scaling filter REAL-ESRGAN draws the DM1 V2.1 dungeon view with
`realesr-general-x4v3` in a background thread
([how it works](docs/dm1/modern_display_scaling.md#real-esrgan-in-v21)). It is
off by default. `m11_neural_net` compares the network with a plain reading of
the same weights (at most 1 of 255 apart) and checks the view, its partial
updates and missing weights. It also passed as a Windows program under Wine,
and the network under ARM emulation. `m11_dm1_neural_view_real` checks colors,
pointer and Original mode on the original files at 1280×800 and 1920×1080.
The picture now continues mirrored outside its border. Repeated edge pixels had
given short white streaks at the top of the ceiling.

## DM1 save menu and quit question

The dialog box was drawn with item 17, the inventory page, and its message was
squeezed into 77 pixels and ran outside the view. DIALOG.C F0427 uses item 0 and
the zones C469 and C471, which are 188 pixels wide. Message, choices and version
now use the source positions and PC 3.4's colors. The larger text size applies
to the buttons when every label still fits. Looked at on PC 3.4 English and
Atari ST 1.2. All DM1 editions share PC 3.4's version text and colors.

## Creature models hide the effects behind them

DM1 Modern cut spells, explosions and the Fluxcage along the original bitmap of
a nearer creature. Holes showed around its legs and light over its body. The
pixels of the 3D model decide now (`progressive_cover_request`), in the order of
F0115. Two creatures with a spell between them are told apart by distance.

An explosion on the square of a creature also left red or gray flecks around the
model. Explosions are drawn on an empty page first, so the record of the view
below them was empty, and a check from the Fluxcage work took a cleared creature
record for a new writer. `dm1_modern_effects` and `m11_dm1_side_creatures_real`
check both.

## Straight wall corners and carved fittings in Modern

- G0163 draws some walls one source pixel wider than the projection. Where a
  farther wall stood beside such a corner, the corner had notches. The shader
  now follows the source page there (`stoneCorner`).
- The wall beside a flight of stairs had steps at the floor and the ceiling.
- Gray wall fittings take the grain of the stone, and the joint of the painted
  wall no longer runs across the mask (G334). Short strips of bare wall above and
  below locks are gone. Brown plates look like timber, yellow ones like gold,
  and black locks and doors are black.
- Checked on the 359 PC 3.4 views of every level, with software OpenGL. Other
  editions and a real graphics card were not checked.

## Every level in Modern beside Original

359 views, chosen to show each kind of wall, door, ornament, creature and item
on every level, were captured in Original and Modern and compared by eye.
Fixed in DM1 Modern:

- A creature or item beside a wall straight ahead was hidden by the wall mesh.
  That wall is now as wide as the original's (160 of 224 pixels).
- Creatures at D1L and D1R stood in the middle of the view. They keep the
  original's lane, 0.64 of a square to the side.
- Open fake walls were drawn closed (DUNGEON.C F0172:2651-2664).
- Niches and texts behind doors that can be seen through were flat.
- Floor plates and fittings shone white. They take the stone's color.
- The painted joints above and below locks, gems and coin slots stood out as
  light patches (`dm1_modern_joint_covers`).
- Pits in the ceiling were covered by stone (`ceilingPit`).

Checks: `dm1_modern_marks` and `dm1_modern_carved_stone_gl`. The views were
captured in software OpenGL at 1280 x 800, and six of them at 1920 x 540.

## The eye's notes and new levels

- The panel under the eye showed host text such as "ARMOUR  ICON 72" behind a
  host dialog. It now tells what PANEL.C F0342:1226-1472 tells: (BURNT OUT),
  (CONSUMABLE), the attributes and the weight, each from its own line (F0335),
  in letters six pixels apart, with the panel's red left out. A scroll gets the
  arrow or the eye beside it as well (F0339).
- CHAMPION.C F0304 announces a new level, "HALK JUST GAINED A FIGHTER LEVEL!",
  in the champion's color. Nothing was shown before. All editions of Dungeon
  Master use the same call. Seen in Theron's Quest and in Dungeon Master on
  PC 3.4, Atari ST 1.2, Amiga 2.0 and Amiga 3.6.

## Thieves Eye in Modern mode

Modern drew a solid wall over the hole that DUNVIEW.C F0124 cuts in the wall
ahead, so the spell showed nothing there. The hole and its edge now stay, in
carved stone, in the plain OpenGL view and in the CPU view, also at 32:9.
Doors already showed theirs. `test_m11_dm1_panels_real` checks it on PC 3.4.

## The view while falling through pits

MOVESENS.C F0267:539-562 draws the view from every open pit before the party
drops to the next level. Dungeon Master showed only the last one. Every
edition now shows each level for 400 ms, a chosen time, not with the inventory
open, while asleep or on the first level of a rope. A teleporter in such a
view draws its random numbers before the fall hurts, as in the original.
`test_m11_dm1_panels_real` puts two open pits above each other on PC 3.4,
Amiga 2.0 and 3.6 and Atari ST 1.2 and 1.3 and lets the party step in.

## Clicks behind a waiting step on Atari ST and Amiga

COMMAND.C F0380 leaves a step that may not be taken yet at the head of the one
command queue, so a click made meanwhile comes after the step, and a fifth
command is lost (G0432). These editions ran such clicks at once.
`test_m11_dm1_panels_real` checks it on both machines.

## Darker light levels in Modern

Walls, creatures, a door and a teleporter were captured at light amounts
255, 80, 60, 30, 10 and 0 on PC 3.4. Modern gets darker in the same six steps
as the palettes of Original. In complete darkness it keeps about a sixth of
the brightness, so a near wall stays just visible; Original shows specks only.

## Wall fittings as models in Modern

The Medusa and demon fountains, wall torches, empty holders, manacles, skulls,
iron rings and levers were flat drawings. They are now models that take the
torchlight and cast a soft shadow on the stone. Looked at ahead, from the side
and at 32:9 in 70 captures of PC 3.4, in three each of Atari ST 1.2, Amiga 2.0
and 3.6, and behind Mummies and Screamers that were placed there.
See [modelled wall fittings](docs/dm1/modern_carved_stone.md#modelled-wall-fittings).

## Sharp keyholes, plates and hooks in Modern

On side walls Modern drew the small side graphics of F0107, with coarse shapes
and gray smudges from the painted joints, and on walls further ahead the
shrunken front graphics. It now hangs the whole front graphic there, in
perspective on side walls. The stone locks have even edges instead of broken
white dashes. Looked at from the side in 51 captures of 28 kinds of ornament,
ahead in 54, and in a few each on Atari ST 1.2, Amiga 2.0 and at 32:9.
Original and the CPU renderer are unchanged.
See [fittings on side walls](docs/dm1/modern_carved_stone.md#fittings-on-side-walls-and-further-ahead).

## Contacts and lightning of the Vi altar in Modern

Modern showed two upright torches in the altar, where the original has a
contact on each side wall, and the lightning of a rebirth was a star in the
middle. DM1 and CSB Modern now have bronze arms with hot contacts, and the
lightning jumps from one to the other, as in graphic 464. Looked at one and two
squares ahead and beside the party at 32:9 on PC 3.4, one square ahead on Atari
ST 1.2, Amiga 2.0 and 3.6, and one square ahead on FM Towns CSB, also in the dark.
The two steps of a rebirth show in all of these DM1 editions, not only PC 3.4.

## Things in alcoves beside the view in Modern

At 32:9 the side bands drew things in an alcove as enlarged original pixels,
while the same things ahead were models. `lateral_fill_alcove` now places the
models on the shelf of every alcove that faces the party. An alcove with a thing
that has no model keeps its picture. Looked at in the 55 views one lane to the
side and one or two squares away of every alcove with things on PC 3.4.

## Sharp wall ornaments beside the view in Modern

At 32:9 the side bands drew locks, mirrors, hooks, holes and texts as enlarged
original pixels, and one that crossed the edge of the view changed there. The
shader now draws them in the bands from the mended pages of the view. The fine
pits of a fitting on a side wall follow that wall instead of smearing along it.
Looked at in 55 views with 35 ornament numbers on PC 3.4, and in
two of them on Atari ST 1.2, Amiga 2.0 and 3.6. Software OpenGL only. The mean
brightness on both sides of the edge differs by less than 1 percent (median).

## Teleporter beside the party

ReDMCSB DUNVIEW.C F0125 and F0126 end with F0113 for a visible teleporter on
D0L and D0R. The square table of the F0128 scheduler refused that step, so the
field was missing in Original and Modern. Seen at map 7, 26 17 facing north and
south on PC 3.4, and facing south in Modern on Atari ST 1.2, Amiga 2.0 and 3.6.
Not compared with the running original program.

## Ra doors as lightning

The strokes of the energy door (ReDMCSB DUNVIEW.C F0111, G0693 set 3) were
enlarged pixels with loose dots, and dull pieces of metal beside the original
view. They are now joined, glowing lightning in DM1 and CSB Modern with the
pattern of the original. Looked at on DM1 PC 3.4, Atari ST 1.2, Amiga 2.0 and
3.6, and on CSB FM Towns, Atari ST, Amiga 3.1 and 3.5, in software OpenGL only.
No measurable cost in a 3840 x 2160 view. When a door crosses the edge of the
middle view, each new reflection draws the side bands again. The panel beside
the view stands up to three source pixels higher than in the original graphic.
Test: `dm1_modern_soft_pixels`.

## Calmer stone ceiling

The ceiling of DM1 and CSB Modern was covered with hard black specks close to
the party. Its relief is now gentler; the joints remain. Compared before and
after in three DM1 and three CSB views at 2560 x 720, in software OpenGL only.
Tests: `dm1_modern_carved_stone_gl`, `csb_v22_carved_stone_gl`.

## Moss and floor marks

Moss was one flat green in Modern, and floor marks in the side views had the raw
colors of the palette. Moss now has relief and an uneven edge in DM1 and CSB,
and the shader draws the floor marks of the side views as in the middle view.
Looked at on DM1 PC 3.4 (map 1, 29 19, 29 20 and 28 20; map 7, 26 13) and CSB FM
Towns (levels 6 and 8), in software OpenGL only. The moss of wall ornament 33
was not found in a CSB view. Test: `dm1_modern_carved_stone_gl`.

## Light from burning creatures

The Black Flame (type 11) and the Materializer (19) light the carved stone in
DM1 Modern. Looked at on PC 3.4 in six views (map 12 at 12 12, 15 10, 14 5 and
12 11; map 11 at 16 24 and 27 29), 2560 x 720, in software OpenGL only. There
the time for a frame did not change measurably. Test: `dm1_modern_carved_stone_gl`.

## Doors of wood and steel

Wooden doors in DM1 Modern have boards with grain instead of gray strokes and
black specks, steel doors and grates look like steel, and gold fittings have no
white rim. Manacles behind a grate no longer cover its bars, and a door two or
three squares away has no black box where a corridor goes on behind it. The
doors of the side views at 32:9 match. Looked at on PC 3.4 in 30 views at 1280 x
800 and 1920 x 540, and on Atari ST 1.2, Amiga 2.0 and 3.6 in four views each,
in software OpenGL only. Tests: `dm1_modern_carved_stone_gl`,
`dm1_modern_side_marks`.

## Things far away beside the view

At 32:9 in DM1 Modern, a teleporter, creature or thing four squares away or more
showed beside the view and was cut at the edge of the middle view, which draws
none there. Both now end at the same distance. Looked at on PC 3.4 in three views
of map 7 at 1920 x 540, in software OpenGL only. Tests: `dm1_modern_side_marks`,
and the creature part of `test_m11_dm1_modern_side_fill_real`. Its slow full run
was not repeated.

## Locks and windows on doors

Locks, barred windows, hinges and gold fittings on the wooden doors of DM1 Modern
have clean edges instead of black teeth. A creature behind a closed door no
longer casts its shadow on the front of it. Looked at on PC 3.4 with 24 doors,
and twelve half-open and broken ones, at 1280 x 800, in software OpenGL only.
Tests: `dm1_modern_side_marks`, `dm1_modern_carved_stone_gl`.

## The frame of the party's own door

From inside a doorway, DM1 Modern shows the door frame (G086) as a lit stone post
with the black slot of the door. It was a dark slab with a soft shade. Looked at
on PC 3.4 in two doorways and on Atari ST 1.2, Amiga 2.0 and 3.6 in one, software
OpenGL only. `dm1_modern_carved_stone_gl`
checks the light of the post and its slot; `dm1_modern_still_gl` passed as well.

## Doors across the edge of the middle view at 32:9

A door beside the view was smaller in the side band than in the middle view, so
it broke in two at the edge. Both parts now have the same place and size, one and
two squares ahead, and wooden doors lose the black teeth of their rim. Looked at
on PC 3.4 in fourteen views at 1920 x 540, software OpenGL only.
`dm1_modern_side_marks` checks the rim; `dm1_modern_carved_stone_gl` and
`dm1_modern_still_gl` passed as well.

## The crossed beams on wooden doors stand out

In DM1 Modern the beams melted into the boards behind them. They now have their
own tone, grain along the beam, rounded edges and a soft shadow, on closed,
half-open and broken doors up to three squares ahead and in the side bands at
32:9. Looked at on PC 3.4, Atari ST 1.2 and Amiga 2.0, software OpenGL only.
`dm1_modern_side_marks` checks the side bands; `dm1_modern_carved_stone_gl` and
`dm1_modern_still_gl` passed as well.

## One wood and one lintel across the edge of the middle view

At 32:9 in DM1 Modern the boards of a door beside the view had another grain and
tone in the side band than in the middle view, and the stone above the doorway
was missing there. Both parts now use the same rock heights and the same place
for the grain, and every doorway has its lintel. Looked at on PC 3.4 in ten
views with doors and twelve random ones at 1920 x 540, software OpenGL only.
`dm1_modern_side_marks` checks the lintel; `dm1_modern_still_gl` passed as well.

## A clean shadow where walls meet the floor and the ceiling

In DM1 Modern the relief of a wall looked past its foot and its top into stones
that are not there, which gave a dashed light line along side walls. It now ends
in the shade of the joint. Looked at on PC 3.4 in twelve random views at
1920 x 540 and six views with pits, software OpenGL only. The new check in
`dm1_modern_carved_stone_gl` covers the sides of pits, which a first version of
the change smeared, but not the line itself. `dm1_modern_still_gl` passed as well.
CSB Modern was looked at in two views and does not have the line.
