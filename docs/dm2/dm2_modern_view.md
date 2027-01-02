# DM2 Modern dungeon view

DM2 Modern draws the 224x136 dungeon view in 3D and keeps the interface of
the game, enlarged with smooth outlines. Original mode is not involved. Set
`FIRESTAFF_DM2_MODERN_3D=0` for the enlarged Original view.

## Parts

| File | Task |
| --- | --- |
| `src/dm2/dm2_modern_tap.inc` | Records every picture that the V1 renderer places, with its square |
| `src/engine/m11_dm2_modern.c` | Makes a scene from the map and the recorded pictures |
| `src/engine/dm2_modern_gl.c` | Draws the scene with OpenGL 3.3 in its own hidden context |
| `src/engine/dm2_modern_fixtures.inc` | Builds pillars, furniture and trees |
| `src/engine/dm2_modern_wall_fixtures.inc` | Builds ladders, fences, pipes and other things on walls |
| `src/engine/dm2_modern_wall_things.inc` | Builds machines, statues, plates, plants and holes on walls |
| `src/engine/dm2_modern_standing_things.inc` | Builds the machines, stone gates and spiked balls in the middle of a square |
| `src/engine/dm2_modern_gateways.inc` | Builds the pictures on the floor that stand up: gateways, the altar and brush |
| `src/engine/dm2_modern_crafts.inc` | Builds the loose items that no DM1 model fits: staffs, shields with patterns, clothes, jewelry and more |
| `src/engine/dm2_modern_bodies.c` | Poses DM1's and CSB's creature and item models for this view |
| `include/dm2_modern_stone_gl.inc` | Creates the stone, on top of the DM1 shader in `dm1_modern_stone_gl.inc` |
| `src/dm2/dm2_v1_runtime_modern_sides.inc` | Records what stands beside the view, for wide windows |
| `m11_present_dm2_modern_page` | Presents the page, in `src/engine/main_loop_m11.c` |

The recorder is armed only while a DM2 game shows Modern. When it is not
armed it stores nothing, and it never writes to a V1 frame. The launch
keeps Modern only when the host has installed the renderer. If OpenGL fails
later, the page is drawn enlarged.

## Camera

DM2's wall pictures fit the same pinhole as those of DM1: 1.3125 squares
behind the party with a focal length of 290 source pixels. The horizon is
row 38.5 of the view, the roof 0.1965 squares above it and the floor 0.518
below. A picture recorded at its place in the view therefore stands where
its square is, and depth only decides what hides what.

## What is geometry and what is a picture

- Walls, floors and ceilings are built from the map. GRAPHICSSET 2 is cave
  rock, 1 and 5 are hedges and grass, 4 is the battlements, and the rest is
  masonry. The mean color of the recorded wall, floor and ceiling pictures
  tints them, and the floor picture sets the strength of the light, so
  torches, spells and the hour of the day follow the game.
- Stairs follow bits 2 and 3 of the stair square (SKWINSPX
  `skguivwp.cpp:2660-2679`). Pits, holes in the roof and the alcoves
  WALL_GFX 1 and 38 are cut out of the stone.
- Doors, their posts and buttons are geometry, see `dm2_modern_doors.inc`.
  `dm2_modern_tap_door` records one mark without pixels for each door: its
  GDAT 14 number, ornament, state, opening direction and frame. The kinds are 0
  grate, 1 planks (ornament 15 is a bronze ring), 2 steel plates, 3 bars, 4 sun,
  5 grate with a skull, 7 web, 9 mask and 10 marble (ornament 9 is two
  dragons). Other numbers do not occur in the dungeon and are not drawn. A
  broken door keeps its edges; the pieces inside `door_gone` are cut away.
- DM2 keeps pillars, tables, barrels, boulders, wells, fountains, fire bowls
  and trees in the GDAT category CREATURES. The recorder keeps the category,
  type, heading and 5x5 cell of each picture, and `dm2_modern_fixtures.inc`
  builds the types that `dm2_modern_fixture_known` lists.
  The machines, the standing stones, the spiked balls and the great gate (70)
  are in `dm2_modern_standing_things.inc`. The shutter of the gate follows the
  empty part of its picture.
- FLOOR_GFX that lie down are laid on the floor. Those that stand up are built,
  see `floor_thing`. Most of these are gateways to another map. Behind a gateway
  stands its picture 202 with the land beyond. 26, 28, 31 and 50 have only a dark
  way painted behind them, so `add_floor_thing` opens the squares behind.
  The stone gates 14 and 15 are field stones (`gate_cobble`) in earth, and the
  mouths of caves 2 and 6 are one rope of rock along their rim (`mouth_point`).
  `lay_around` lays the grain of a stone by the side that each triangle faces.
  Pictures 10 and 66 are parts of the cauldron and the reactor, and 61 are
  the roots of a built tree, so they are left out.
- Ladders, climbing poles, iron fences, torches, the fireplace, pipes, valves,
  signposts, hatches, levers, the wall fountain and curtains are built on
  their wall, by WALL_GFX number.
  `dm2_modern_wall_fixture_known` lists them. Their measures are pixels of the
  picture one square ahead. A window or machine keeps its picture in a frame.
- DM2 draws wall pictures three and four squares ahead closer to the middle
  than their walls are. `center_on_wall` puts them, and what lies in an alcove
  or behind glass there (`shown_in`), at their own wall, where the built parts are.
- Clouds (SPELL_MISSILES with picture 0x41 before the party) are pictures or
  glowing balls, and gas and dust (7 and 40) are soft puffs. On the party's own
  square DM2 strews picture 0x42 to 0x44 over the view. `add_veil` shows smoke,
  fire or arcs of lightning there instead, in the mean color of that picture.
  Cloud 14 is drawn like the haze of a teleporter, in yellow.
- The machines of the shops (WALL_GFX 76, 77, 131 and 132), the talking
  terminal (91) and the wall of gears (42) are built too. `cut_screen`
  cuts their screen out of the picture and puts it in the frame. On a side
  wall the screen is dark.
- The rest of the wall pictures are built as well: the banner, the standing
  stones, the knight, the gargoyle, plates with key holes, rings, chains,
  plants, crystals, the skeleton and the mill wheel. 28, 39, 46, 48, 54, 96
  and 104 also cut a hole in their wall. The gate 66 is a drawn effect with a
  blue lamp.
- WALL_GFX 60, 121 and 125 have an opening in the roof painted into them, and
  59, 61 and 122 one in the floor. `find_hatch` cuts these as shafts beside
  the wall, and the ladders go on through them.
- Creatures that DM1 or CSB has as well use those models, with a tint where
  DM2 paints them in another color: types 12 (Golem), 16 (Ghost), 32
  (Vexirk), 38 (Mummy), 65 (Skeleton, file 165 with two swords) and 74 (Hellhound). The table is
  `creature_twin`. They stand on their 5x5 cell and turn with the map heading.
- DM2 draws every step of a blow, a spell and a death as a picture of its own.
  `dm2_modern_acts.inc` has one letter for each picture: how far the blow has
  come, or how far the creature has fallen, sunk together or come apart.
  `ease_act` glides between them. A type without an entry strikes while its CCM
  command is a blow, a throw or a spell. `add_sparks` draws the lightning
  between the hands of those who cast. FM Towns numbers all creatures, and the
  Amiga most, in an older way with four pictures for a pose; `old_poses` tells
  which and `s_old_acts` has one letter for each pose.
- DM2's other creatures have bodies of their own in the same format, see
  [Jointed creature bodies](../dm1/modern-creature-skins.md#dungeon-master-ii).
  File 100 plus the GDAT type: 0, 9, 13, 14, 15, 18, 23, 28 (also 35), 29, 31,
  34 (also 67 and 68 in other colors), 44, 56, 66 (also 72) and 82. The tusk
  plant 56 waits with its mouths just out of the ground (picture 0x23), turns
  them to the party and is loose earth in pictures 0x33 to 0x3e.
  On the Amiga and FM Towns 12, 14, 15, 23, 29, 34, 44, 56, 67 and 68 have bodies of
  their own, 400 plus the type (the list `old` in `creature_twin`).
- Items that DM1 has as well use those models, as wide as DM2's own picture.
  Files 201 to 206 are the kite shield, the closed and the horned helmet, the
  spiked club and the dragon staff (205 is free). In a pile the later item lies
  nearer, as DM2 draws it last. The table is `s_items`.
  `s_old_items` holds what the Amiga and FM Towns paint otherwise, with a yellow
  strap across the red plate. They lie on the floor, in the alcove ahead and on
  furniture.
- Items without a model in DM1 are built by `dm2_modern_crafts.inc`, listed in
  `dm2_modern_craft_tilt`. Their measures are pixels of the item's own picture,
  on a plane that leans a little. An item that is missing in that list falls
  back to its flat picture, so check it after an edit. The patterns are functions, not copies of the
  picture. The built items are kept on the stone's vertex format, with paint for
  cloth and ring mail, so the stone shader lights them. The item 20:15 keeps
  its picture.
- On the battlements `wall_parapet` puts a coping and a horned mask on every
  square of the parapet, as in the wall pictures.
- Still figures are sculpted models, files 210 to 221: the petrified miner, the
  gargoyle, the tomb knight, the oak, the skull, the horned mask, the plants,
  the toadstools and the entwined tree. `s_figures` in `m11_dm2_modern.c` ties
  each WALL_GFX or tree picture to its model and gives its size in pixels.
  `add_crown` puts leaves on the oak and the entwined tree. A mirrored body has
  a negative width. `gate_stone` places the leg and the capstone of the stone
  gates, files 220 and 221. Seen from the side the middle stone 15/61 is two
  legs with a slit between them, each under the end of its own beam.
- The gate of beasts (10/23) uses the gargoyle, file 211, on pillars of stacked
  stone. `wing_point` adds the wings. The oak's model has hollows on one side
  only, so `in_hollow` in `tools/edit_dm1_creature.py` makes some on the others.
- `clear_of_walls` moves what lies on the floor out of hedges and rock, along
  the line of sight, so that it stays at the same place in the view.
- Rain is not a picture of a square, so `dm2_modern_tap_rain` records its
  strength and wind. `draw_rain` lets drops fall through the squares ahead.
- The whirlwind (type 2) and the living fire (55) have no body. `add_spirit`
  gives their pictures an effect that the sprite shader draws. The fall of rock
  (24) is built from blocks by `stand_rockfall`, which goes by the number of
  the picture for its state.
- Thrown items fly as the same models. Weapons have pictures 0x0c (across the
  view), 8 (coming) and 9 or 10 (going), and `aim_flyer` turns the model the
  way the picture points.
- Other creatures, spells and other wall ornaments are the recorded pictures at
  the depth of their square.
- All that lies beyond the walls is drawn by `dm2_modern_sky_gl.inc`: the clouds
  of graphics sets 1, 4 and 5 (effect 17), the edge of the forest or the castle
  wall (ENVIRONMENT field 0x63, effect 18), the towers of the castle (4/00 to
  05, effect 19), the castle from afar (1/00 and 5/01, effect 20) and lightning
  (0x64 to 0x66, effect 21). `add_distance` takes the place from the picture and
  `picture_tones` its mean, its darkest and its brightest color, so the hour and
  the flash of lightning still come from DM2's palette. Clouds and horizon are
  functions of the direction in the map (`yaw`), so a turn shows the right part
  and a wide view has no mirror images. `gather_clouds` lets the clouds of bad
  weather (0x67 to 0x69) gather in about a second instead of in one tick.
- `dm2_modern_wall_signs.inc` has the shop signs 9/51, 9/89, 9/90 and 9/127, the
  ram's head 9/23, the plates 9/29 and 9/43 and the sleeping chamber 9/92. DM2
  lists the chamber as an alcove (`DM2_MODERN_ALCOVE`), but it is built like an
  ornament with a niche behind it. The curtains of a window (9/80) are lifted by
  the wind in the four steps that their picture fields give, and the night outside
  is the function `outlook()` in `dm2_modern_sky_gl.inc`.
- `wall_shop` builds the gold frame, the glass and the counter of a shop window
  (9/114). `in_shop` finds the goods that DM2 draws after it, and `add_item`
  stands them before the glass, which bulges out 16 units. Only the coins and the price stay pictures.
- The boards that carry a wall text (category 8, fields 0xfc to 0xfe) become a
  fixture `DM2_MODERN_BOARD`: planks, or smooth rock in a cave. The letters are
  the picture that follows in the list. DOS has no such board in a cave or a hedge at
  the start, so those two looks are unseen.
- `dm2_v1_render_hole_rain` reports the rain that DM2 draws in the opening of a
  gateway, and effect 25 lets streaks fall over the picture of the land there.
- A door in the open is darkened by its distance (`door_shade`), since no torch
  light falls off there as it does indoors.
- The void (map 38, `scene->hollow`) has no stone. `dm2_modern_void_gl.inc` marches
  through heaps of cloud on the squares where DM2 draws floor thing 10/40
  (`scene->land`) and hangs strands of dust from their edges. The green gate
  10/60 is a function in `dm2_modern_outland_gl.inc`: lightning around crags that
  stand at their own distances. The glow around the great gate (10/36) is still
  the picture, behind the built gate 15/70.
- The reactor's ring (10/66) has running lightning, effect 22, and the gate that
  it opens (10/65) whirls with effect 8.
- Fire bowls, wall torches and spells in flight light the stone and the bodies
  within two and a half squares. The light does not pass walls. There can be
  eight such lamps. Original has no light of this kind.
- The SPELL_MISSILES pictures 0, 3 and 6 are drawn as glowing balls and 2 and 4
  as lightning with a shine around it. `add_spell` holds the list.
  Where 3 strikes (fields from 0x40 on) it is a burst of splinters, effect 36,
  and 6 is a dark green cloud like 7.
- A ball that floats in the party's own square is between the eye and the torch,
  so the stone shader lights it from a little behind (`loose`).
- The champion in a mirror is an ornament of its own (category 22), recorded
  before the machine around it. `cut_portrait` puts it on the machine's glass.
- Graphics set 5 is the marsh. Its ground pictures fade into the gray of the
  sky, so `mist` hides everything about five squares away, low things first.
  `before_tone` turns the color of the sky picture into the light that the
  shaders show as that color.
- The hovering skeleton (type 73) waits unseen as picture 0x0C and fades in and
  out with 0x06 to 0x0B (0x16 to 0x1B from the side). `gone` in its body leaves
  out that share of its specks. Its order is a blow from the first speck to the
  last, so the picture and not the order leads its blow.
- `state` of a wall fixture is its picture number divided by four. 0 is a lever
  that is up, a cold torch or fireplace, or open curtains. Pictures from 0xC8
  are what is seen through a window. They stay pictures behind real bars.
- The button beside a door would hang behind a hedge or rough rock.
  `before_the_hedge` moves it to their surface, at the same place in the view,
  so the click area fits.
- The blood fountain (15/37), the signs on the graves (15/57) and the beetle on
  pillar 15/8 show on every side they can be seen from, as the
  Original draws the same picture all around. The chest item (20/0) is built by
  `stand_chest`, like the chest that floats (15/84). On the Amiga and FM Towns
  the item is of dark wood and the floating one is red.
- The boiler, the glass case and the floating chest (15/47, 46 and 84) turn
  their front to the party's place, as Original has one picture of them. The
  pump (15/71) has a picture for each side and stands still.
- The tusk plant (15/56) waits with its tusks just above the grass (picture 0x23).
  While it digs (0x33 to 0x3E) only earth shows, drawn by effects 26 to 28.
- The slime (15/9) is lower when it is seen from the side, as its pictures are.
  It flattens to a puddle and rises again as it crawls (pictures 0x0D to 0x25).
- The merchants (15/34 and 15/68) show their goods with their hands in pictures
  4 and 9. Number 68 throws lightning when it is attacked (0x2E to 0x33).
- The spiked balls are creatures that float about. They are crafted bodies, as
  the loose items are, and no part of the stone, so they glide and turn without
  building the stone again. They grow out of nothing in pictures 0 to 3, where
  the Original gathers specks.
- The cobweb (9/128) hangs flat on its wall and also across the corner below
  the ceiling, which is how Original draws it from the side.
- Cave rock is darker than masonry, or orange turns yellow in the torchlight.
- The battlements (GRAPHICSSET 4) get dark with the distance although there is a
  sky (`roof` in the shaders), and so do hedges. Ground in the mist is darker.
- The hedges of GRAPHICSSET 5 are thick vines with roots (`add_vines`). Their way
  comes from the place in the map, and the distance only changes how finely the
  tubes are drawn. A close wall takes about as many vertices as a green hedge.
- The gates of two trees (10/29, 32 and 50) are two sculpted oaks, file 213. The
  built trunks are only used without that file.
- The statue on the grave (15/58) is a still figure. A negative tint in
  `s_figures` tells the mesh shader to draw it in plain stone.
- What lies on a table (15/25, 59 and 60) stands on its top. The height of the
  item's picture decides how near it lies. What lies in brush is lifted onto it.
- Loose items are 0.74 of the size of their pictures, as DM2 scales them on the
  floor and in alcoves. What flies keeps its full size.
- Small windows (9/99 and 100) and the blue whirl (9/66) fade with the distance,
  as their pictures do.
- Type 23 is Lord Dragoth. `dragoth` in `tools/edit_dm1_creature.py` gives him
  his colors. His level has no walls, so `day` there only lights the creatures.
- Scanned items use the fine maps of DM1 and CSB (see "Fine surfaces" in
  `docs/dm1/tripo-item-import.md`). Another thread reads them, and an item has
  its vertex colors until they are here. Captures wait for them
  (`DM2_ModernScene.wait`). The card keeps the maps of 16 items.
- Loose items press the grass down (`find_laid`), or the nearest blades would
  hide them. Their places are therefore part of what `geometry_changed` checks.
- The branch, the crossbow and the slayer (16/33, 26 and 28) are built in
  `dm2_modern_crafts.inc`, because DM1's models look like other things there.
- Brush (FLOOR_GFX 5 and 58) is built before the grass, which stays away from
  its squares, because grass and hedges may use all vertices.
- Map 38 has a ceiling and floor of one black row. The scene is then `hollow`:
  no walls, only the glowing floor and what stands on it.
- What shines by itself and the sparks of a teleporter get fainter in the dark,
  as the palette does in Original. Glowing parts also fade with the distance.
- Messages and the pointer are the pixels that differ between the finished
  frame and the recorded view.

### States

A wall picture (category 9) has four fields for each state, so
`DM2_ModernFixture.state` is the field divided by four. The building functions
read it: a key in a lock, a longer rope, an open eye, a flame. A new wall thing
needs its states checked too; most types have two and some have eight.

Machines that are creatures (17 the ore, 36 the capstan, 41 the reactor and 71
the pump) rest in field 0x10 and move through 0x80, 0x84 and 0x88, which become
the states 1 to 3. All editions number these in the same way.

## Steps and turns

A step or a quarter turn glides for 180 ms. The game has moved at once, so the
rules, sounds and click areas are not late. `glide` in `m11_dm2_modern.c`
compares the party's place with the frame before. A turn or a step to the side
shows the old scene for the first half and the new one for the second, because
each recorded view only knows the pictures in its own direction. A step ahead
or back shows the new scene from the old place. `find_passed` and
`add_passed` carry over what only the other view has: objects, flames and lights
that the party passes, or that are at the edge of a step to the side. The camera is in `camera` of
the scene, and the shaders move the finished geometry, so nothing is built
again for each frame.

The eye is 1.3 squares behind the party and swings through rock in a turn.
The shader therefore leaves out walls and objects that are nearer than the
party's own square. The sky, the castle and the towers only turn.
What stands out from a wall is inside the square, so the square that counts
gets smaller for it as the eye swings. The views at 32:9 show exactly the walls
that this rule removes. They swing only 0.14 radians and show everything. A
door button that hangs before a hedge follows the eye (`keep_buttons`).

Stairs, teleporters to other maps and half turns do not glide. When a frame
takes more than 70 ms, the next 20 steps show still pictures. Replay and
capture runs without a clock never glide. `FIRESTAFF_DM2_MODERN_GLIDE=0` turns
it off. Original has no such movement.

## Creatures and missiles on the move

DM2 moves a creature by jumps of up to a square and turns it a quarter at
once. `ease_place` lets its body walk there in 240 ms and turn the short way
round. It follows the record of the creature on the map, so the party may step
or turn meanwhile. A jump beyond 1.3 squares is a teleporter and shows at once.

Missiles have no record in the list, so `ease_flight` takes the nearest of the
same kind in the scene before. Some need two ticks for a square. Each square
therefore takes as long as the one before it, from one tick to two.

A door opens in four steps of one tick, upwards or as two leaves that go aside.
`door_glide` moves the same solid door from one step to the next. It starts
over when the party moves.

The game's own places do not change, and the last part of a move is always the
place where DM2 has the creature or missile. `FIRESTAFF_DM2_MODERN_GLIDE=0`
and runs without a clock show every jump as it comes.

The main loop shows the scene again about 30 times a second while something
moves, or 60 when a frame takes less than 8 ms. A slow card gets fewer steps: a
pause after each frame as long as the frame took. Only four frames in a row
above 70 ms stop the movement for five seconds.

## Keeping still views

Walls, floor and still figures stay the same from frame to frame while nobody
moves. `draw` in `dm2_modern_gl.c` therefore keeps their finished color and
depth in `still` and adds only what moves: creatures, sprites, rain and
spells. `still_key` covers the camera, the geometry, the light and the lamps,
so any change draws everything again.
`FIRESTAFF_DM2_MODERN_KEEP_STILL=0` turns this off.

The shadow under a creature moves with it, so `draw_shades` lays it on the kept
stone. As a blob of the stone shader it would have the whole view drawn again
for each frame of a walk: 320 to 380 ms instead of 35 to 50 in software OpenGL
at 960 x 600.

A frame of a glide that comes late sets `hurry` for the next steps. The scene
is then drawn at two thirds of its size while it moves, and in full as soon as
it stands still.

The files of a creature take about a tenth of a second to read. Creatures
within five squares of the party, seen or not, are listed in `expected`, and
`dm2_modern_body_expect` reads them on another thread, one at a time. Their
skins go to the graphics card while the view stands still, so the picture does
not stop when a creature comes into view.

`find_seen` marks the squares that the eye can see between the rock, now and
on its way to the new place. The others get no walls, floor, grass or spikes,
which saves up to three quarters of the vertices while the party turns.
Outdoors with low walls everything is kept.

Graphics time per frame on a Ryzen 9 9950X3D's integrated graphics (Mesa
26.2.4) on 2027-01-01, before `find_seen`, with a game using 70 to 80 % of the
card:

| Size | Standing still | Turning |
| --- | --- | --- |
| 1080p | 6 to 8 ms | 11 to 28 ms |
| 1440p | 9 to 11 ms | 18 to 41 ms |
| 4K | 16 to 19 ms | 28 to 56 ms |

Before still views were kept, standing still took 21 to 30 ms at 1080p and 50
to 63 ms at 4K. The time between whole frames was not measured, because the
other game decided it.

## Side views at 21:9 and 32:9

With the display aspect 21:9 or 32:9 the dungeon goes on beside the 320x200
page, which keeps its size and place. The same scene is drawn a second time
with the same camera, for columns -196 to 516 of the page. The page itself is
left out. `FIRESTAFF_DM2_MODERN_SIDES=0` turns the sides off.

The V1 view leaves out most squares beside the party. Before each frame the
runtime therefore draws the view of a party up to four squares to the left and
right into a page that nobody sees, and the recorder keeps a list for each.
Creatures, items, doors and wall pictures come from the view that stands
straight behind their square, and pictures on a side wall from the way beside
it. `choose_views` picks the list. A picture on a side wall or on the floor is
drawn in perspective from the place where it was recorded. The sky goes
on beside the view.

The frame of the party follows last, so click areas, plans and traces are its
own. The random numbers are put back after each extra view. The source has no
picture outside the 224 columns, so the sides cannot be compared with Original.

## Tests and captures

`dm2_modern_gl` draws a small made-up corridor with a table, flames, an item
and a creature. It also checks that both scenes agree halfway through a step
and a turn.
`dm2_modern_original_unchanged_real_media` compares Original frames with the
recorder and its side views off and on, and needs the DOS English archive.
A display of 1920x540 or 2520x1080 shows the side views.
`dm2_modern_dungeon_capture` saves views through the game's own presenter:

    SDL_VIDEODRIVER=offscreen dm2_modern_dungeon_capture ARCHIVE OUT 1280 800 \
        orig_a:7:21:8:3 a:7:21:8:3

`glide=MS` shows a step or a turn on its way. Amiga, FM Towns and French DOS
archives work too. The tool places the party after a new game has started.

Its output holds original graphics. Keep it out of Git.

## Limits

- Amiga and FM Towns have been looked at beside Original in 18 places, and
  Original frames are unchanged on maps 0 to 15 there and in French DOS. The 16-color editions get the same stone; their pictures keep their
  own colors. The Macintosh edition was drawn on all 44 maps and looks like the
  DOS edition.
- Something in a square that no recorded view shows is missing in the sides.
  That can happen behind corners more than three squares away.
- The hollow in the hedge (WALL_GFX 105) is a niche with roots (`wall_hollow`). From the side the roots hide most of its opening.
- Openings in cave walls: `hold_opening` keeps the bent rock level with the wall fixture (0.14 out) around a niche, and `wall_rim` draws the worn rim. The alcove WALL_GFX 38 gets its rim as a fixture from `add_niche`. Behind every other fixture on a cave wall the rock is held the same way (`has_fixture`). `DM2_ModernNiche.kind` 2 cuts a round hole: `add_niche` drops the triangles of the wall inside a superellipse and draws the corners at its edge back to it. Kind 3 is a hollow in dressed stone under an arch, whose wall is filled up to the arch. Both are darker inside through `vCorners.y` (1.75 and 2.1).
- The rock of the caves turns red as the light sinks in the editions with sixteen colors, because their palette does (`tint` in `dm2_modern_gl.c`).
- With sixteen colors only the walls grow dark with distance and only they are hidden by mist. `build` marks the corners of every fixture but columns and boulders with -1, and the shaders of stone and bodies (`old`) then keep what stands before the walls lit. The PC edition lets bodies show through the mist too (0.45 of it).
- Body file 482 is the lion man of the Amiga and FM Towns editions, a gray beast with quills. `quilled_beast` in `tools/edit_dm1_creature.py` makes it from the PC lion man, prepared with `--triangles 18400`.
- The pole WALL_GFX 33 has a round hole at its foot: `find_hatch` places it and `add_cave_shaft` cuts it.
- Which wall an ornament hangs on follows from its picture: `field & 3` is 1 from the front and 0 or 2 from the sides (`on_side_wall`).
  start. They have only been looked at in made-up scenes, not in a game.
- The roots in WALL_GFX 105 keep their picture.

## Carried things

Modern shows a rendered picture of each object in the hands beside the
portraits, on the champion's page, in an open chest, under the eye and at the
pointer. The game draws its own icon first; `m11_dm2_note_item_before` and
`_after` tell Modern which object it was, where, and what lay under it, and the
picture is laid on the smoothed page when the page still shows that icon. How
the pictures are made: [Pictures of carried items](../dm1/tripo-item-import.md#pictures-of-carried-items).
The dark wooden hand buttons are commands, not things, and keep their drawings.

The object in the leader's hand follows the pointer in every presentation
([m11_dm2_held_item.inc](../../src/engine/m11_dm2_held_item.inc)). Modern lifts
it off the page before the 3D view is drawn and lays its picture on top.
