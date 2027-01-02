# Carved stone and torchlight

DM1 Modern draws the dungeon walls, floor and ceiling as rough stone
blocks lit by one warm light at the party. Original mode, the CPU
renderer and direct renderer tests do not use this path. Set
`FIRESTAFF_DM1_MODERN_STONE=0` for the previous materials.

## Stone

`dm1_modern_stone_gl.inc` holds a shader that creates the stone when the
game starts. It uses no image files. It writes pigment, height, slope,
roughness and enclosed shade for walls, floor, ceiling and plain rock.
A tile covers 1.5 cells and measures 1024 pixels, or 2048 when the window
or the rendered image is at least 1200 pixels high. If the larger size
fails, the game tries 1024 and then keeps the previous materials.

`dm1_modern_stone_shade_gl.inc` traces the height, so joints and pits
have depth and cast short shadows. The effect fades with distance and at
flat viewing angles. Points deep in a wall joint get less light, most where the
wall is seen from the side. Otherwise the end of the next stone shines there.
It reads one whole mip level between the two axes of the pixel footprint, with
ten steps for depth and six for shadow. Lights that the torch replaces are
skipped on stone.

## Camera

The PC34 graphics do not match a camera in the middle of the party's
cell. The D1C, D2C and D3C frames in ReDMCSB `DUNVIEW.C` G0163 are 160,
104 and 76 pixels wide. They fit a camera 1.3125 cells behind the party
with a focal length of 290 source pixels. The stone uses this camera, so
every wall keeps four courses and its corners meet the source outlines.
The shader follows each column through the map to find its wall.
Creatures and items keep the existing camera. Their shadows are looked up
where the bodies meet the stone, 0.4 squares beyond the mesh, and the kept
picture stores that place in the alpha of its shadowed half.

The [side views](DM1_MODERN_ULTRAWIDE.md) at 21:9 and 32:9 use the stone
camera for everything they show. Walls, door frames, door leaves,
creatures and items therefore share one perspective with the main view.
Open pits show a stone shaft that fades with depth. `FIRESTAFF_DM1_MODERN_SIDE_FILL=0` restores
the strict visibility check, which then follows both cameras. A strict
side view stays black if either camera can see something unsupported.

The main view keeps the floor level under stairs and pits. The older
surfaces raise the floor of a stair square without a riser, which left
the clear color in front of the step.

## Light

The light stands 0.10 cells ahead of the party, 0.26 to the right and
0.06 above eye level. The active palette sets its strength, because the
palette already includes the torch and magic light of ReDMCSB `PANEL.C`
F0337. A faint cool light keeps distant walls readable.
Models of floor items take their main light from the same place. A fixed
world direction left wood and metal black when the party faced that light.

## Stairs and alcoves with real depth

`dm1_modern_room_gl.inc` continues the view ray behind a wall face, into a
niche or a flight of stairs. It finds the step, wall, shelf or handrail that
the ray meets, so these places change with the view and catch the light like
the rest of the stone. The torch reaches only what it can see through the
opening. The shape comes from the D1C graphics:

- **Stairs** lie in the faces along the axis of their square (ReDMCSB
  `DUNGEON.C` F0172, `DUNVIEW.C` F0104). Eight steps climb one square. The
  flight down is less steep, or no step would show from the next square.
- **Alcoves** are the three ornaments of G0192: square, Vi altar and arched.
  The altar keeps its rune. A bronze arm with a hot contact reaches in from
  each side wall, as in the original graphic, and lights the niche.

The dressed stone around a niche and the rune stone of the altar have a dark
joint (`roomJoint`). It hides the cut against the relief of the wall behind
them, where half a pit could show as a black speck. CSB shares this code.

`modern_collect_rooms` follows every column of the stone camera and lists up
to 48 such faces, for the main view and the side views together. In the main
view, the source pixels of stairs and alcoves become plain stone (fixture code
224), and the shader decides what each output pixel shows. When the
party stands on stairs and looks out, `stoneRails` puts a handrail along each
wall of its own square, in place of G0114, G0121 and G0125. It is level where
the flight ends and climbs or drops behind the party. Things in an alcove keep the place and size of
F0115, so they stand in the plane of the wall. `progressive_open_alcoves` lets
their models cover every pixel of the niche ahead that no other thing was drawn
on. Without it they were cut to the pixels of the original drawing, which
differ a little from the shape of the model. The CPU renderer shows the
original stairs and alcoves. In the side bands, `lateral_fill_alcove` lays the
same models on the shelf.

## Stairs, pits, doors and frames

The game view records which PC34 graphic drew each visible fixture pixel
(ReDMCSB `DUNVIEW.C` F0104, F0105 and F0111). Later writers clear the
record, so creatures and items in front keep their own pixels. The
progressive presenter sorts these pixels into materials:

- Door frames become dressed stone. A mean along each row
  removes the speckles and keeps every step and joint.
- The frame of the door the party stands in (G086, code 200) takes the light of the
  wall behind it, and its slot is drawn as a black groove.
- Handrails and wooden doors become boards with fine grain. G0693's wooden
  panel draws its grain and shade in the dark gray of iron, so that gray counts
  as wood unless it lies between light gray or a hole. The black joints remain.
- The crossed beams of a wooden door (ornament 3 as F0109 counts them) have the
  grain along them, are darker than the boards and throw a soft shadow. Their
  place comes from the door's square and F0111's zones, in
  `progressive_door_beams`; the paint marks them with no green, and blue gives the
  direction. `dm1_modern_door_beam` holds the shape, also for the side bands.
- Plates and bars on wooden doors become metal, and white beside yellow is gold.
- Grates and iron doors are rolled steel: cool, smooth and with a broad shine.
  They hide modelled fittings further away.
- Floor pits become shafts in the carved floor. Their walls are about half as
  bright as the floor at the rim and darken fast below it (`stoneShaft`), or a
  pit two squares away looks like a raised block. Ceiling pits are stone.
- The relief of a wall ends at its foot and its top. Looking past them gave a
  dashed light line, so those pixels take the shade of the joint. Pit sides lie
  outside that range and keep their own rock.

Gray wall fittings are cut from the rock around them and take its grain. Black
is lacquer with little shine, up to two squares away. The pure brown and the pure yellow of the palette
become timber and gold, and red stays red. `dm1_modern_close_joint` fills the
row where the stone mask (G334) lets a joint of the painted wall show.

DUNVIEW.C G0163 paints some walls one source pixel wider than the projection.
`stoneCorner` looks in the source page which wall the original drew beside a
corner, so that the corner is straight. Two corners are painted much wider: the
far end of D2L and D2R by four pixels, and the front of D3L2 and D3R2 by ten.
There the nearer wall is carried on over the whole strip. The wall beside a flight of stairs
reaches from the floor to the ceiling.

The shader lets neighbouring source pixels vote on the material of each
output pixel. Diagonal edges therefore do not follow the source squares.

Metal doors, grates and wall fittings take their relief from the light
and dark of the original drawing. PC34 paints distant metal darker, which
would add to the falloff of the torch. These doors therefore get one
common middle tone, and fittings gain some light with distance. Floor
plates without a color of their own become stone slabs.

`dm1_modern_side_doors_draw` paints the doors of the side bands on the CPU. Its
source pixels vote in the same way (`panel_sample`), its yellow is the same
gold, and red rivets are bronze. `wooden_panel` and `grain_of_wood` repeat the
boards of the shader. When the party stands at the edge of the 32 x
32 grid, the stone camera stands outside it. `build_vertices` then adds the two
walls beside the camera, which hide doors, sparks and things behind them.

A side door fills the rows that the original gives its panel, 18 to 104 one
square ahead, so that it meets the part in the middle view. It ends three rows
below the line where the floor meets a wall at that depth. The black rim of a
wooden panel takes the boards beside it.

The grain of a wooden side door is the same as in the middle view. `make_rock`
builds the height of the plain rock (kind 3 of `dm1_modern_stone_gl.inc`) once on
the CPU, and `grain_of_wood` reads it at the place that the shader uses. Change
both together. `lintel_column` draws the stone above every doorway beside the
view, also an open one (`DM1_SIDE_DOORWAY`), at the height of F0111's frame top.

## Things that lie together

F0115 draws the things of a square over each other. Their models have bodies, so
`progressive_bind_items` moves a model towards the camera until it stands in
front of each one that its rectangle covers. Size and place on the screen stay
the same. `M11_GameView_RestoreDm1ModernCreatureBackground` gives back the floor
under such a pile when all its things have models.

A thing in an alcove has `sourceItemShelf`. Its model stands in front of the
flat wall while the shader carves the shelf, so it is left out of the shadow
cube. The contact pass darkens the shelf under it instead. An empty flask
(potion 20) emits its stopper first and its glass as a veil, which
`draw_veils` blends over the finished scene.

A white spot beside a green stone with a black rim (ornament 4 on map 1) is a
facet of the stone, and the black rim is the shade of its hole.

## Modelled wall fittings

The Medusa fountain, the demon's face, the torch, its empty holder, the manacles, the skull, the
iron ring and the lever are models (`dm1_modern_fittings.h` has the ornament
numbers). The original graphic decides where each one hangs and how high it
is, through the camera of the stone. The wall goes on behind it, and the
eight nearest ones darken it softly. The pulled lever is the same model turned
over. `tools/import_dm1_wall_fitting.py` makes the meshes and, as items 900
to 907, their fine maps. `tools/add_dm1_fountain_water.py` then fills the
basin of the fountain. The shader of both games moves that water
(`dm1_modern_fountain_water_gl.inc`, which repeats the numbers of the tool):
rings run out from the stream, and streaks run down it. Like the creatures it
follows the motion clock, and a fountain in the view asks for about 30
pictures a second. Without a clock, as in tests, captures and with
`FIRESTAFF_DM1_MODERN_MOTION=0` in DM1, the water stands still. Without the
carved stone and in the CPU renderer the original graphics remain. CSB Modern hangs the same models
(`csb_v22_scan_load_fitting`), since its graphics have the same numbers, and
keeps a broad one on its own square of wall. `test_dm1_modern_fittings` checks the models and
`test_m11_dm1_modern_side_fill_real` a torch in the game.

## Fittings on side walls and further ahead

F0107 has a second, narrow graphic of each ornament for side walls, with only
a few pixels, and it shrinks the front graphic for walls two and three squares
ahead. The carved stone hangs the whole front graphic on every wall instead,
turned with it. `modern_collect_texts` gives each such face a page with the
colors of the graphic, and the shader votes on its pixels in perspective
(`stoneFace`). `dm1_modern_fitting_turns` leaves out alcoves, the amalgam and
fittings with a model. The mirror straight ahead can hold a champion and keeps
its own path. The gray streaks beside the cyan glass of a mirror are its
shine, so they do not turn to stone like other gray fittings. The side bands at 32:9 and the CPU renderer do not use these
pages.

The stone locks and slots (ornaments 22, 28, 49 and 54) have edges of white
dashes that blend into the painted wall of the original.
`dm1_modern_mend_plate` gives each edge one tone and removes the cracks above
the locks. CSB Modern uses it too.

The small and the tiny switch (ornaments 7 and 14) are painted with a piece of
the wall and its joint around them. `dm1_modern_free_switch` keeps only the
switch, as a dark hole with a knob of stone in it, in both games.

Locks and slots of brass or bronze have their shine and shade painted on as
white, gray and red lines. `dm1_modern_plain_metal` turns these into tones of
the metal in DM1 Modern. The shader rounds the edge of such a plate and darkens
the stone beside and below it (`plateEdge` and `plateShade`).

## Turquoise

One wall lock is cyan with blue patches in a painted frame.
`dm1_modern_turquoise_plate` keeps it as a clean rectangle with its keyhole.
The shader makes it, and every cyan or blue inlay in a wall, polished turquoise
with thin brown veins. Green stones stay emerald.

The locks of stone (wall ornaments 22 and 28) have a painted frame that uses a
joint of the painted wall as its lower edge. `dm1_modern_stone_lock` marks the
whole slab with one tone, and the shader draws it as plain rock with a round
edge, without the joints of the wall behind it.

Ornaments on walls two and three squares away use the picture of the near view
in its own colors, so the shader does not lift their tones. Only pictures from
the original distance palettes need that.
Moss grows in fewer and larger cushions there, as small ones would melt into
one flat green.

## Door buttons

A door button is bronze in a dark hole. Its colored pixels become bronze,
the pixels next to them the hole, and a light rim outside it the stone of the
frame. The shader lifts distant wall pictures, so the bronze is darker two and
three squares away.

The red stones on door locks are red pixels between gray or yellow ones on both
sides; the dark pixels beside them belong to the stone. Two squares away the
original paints them brown. There, a brown pixel with gold on all four sides
and a blue stone close by is a red stone. `dm1_modern_side_marks.c` draws the
same stones and buttons in the side bands at 32:9. Invisible pits stay hidden, also in the side views.
The CPU renderer keeps the original pixels for all of these.

The frame of a door directly ahead keeps the original joints.

The screen-space floor reflections skip the stone. They first remove
environment light, which the stone never receives, and left black specks
on side view floors that looked toward the south-east of the map.

## Sparks, energy doors and remaining original pixels

`dm1_modern_soft_pixels.c` draws every original pixel that no model or
material replaces, after the scene and on the processor. Items and missiles
get a smooth outline and their speckles melt together. The result is kept
until the pixels change. Sparks of a teleporter (ReDMCSB `DUNVIEW.C` F0113)
become points of light in their original places and colors, of many strengths.
They hang in a blue mist (`draw_field_haze`) that hides the straight edges of
the original rectangle. Each open, visible teleporter also lights the stone
within a square and a half (`progressive_field_lights`), as the burning
creatures do, but not through a wall (`fireReaches`). The strokes of an
energy door (G0693 set 3) become lightning in the color of the active palette,
and the space between them stays open. The original draws bolts that end in
rows of single dots. Gaussian filters in twelve directions, long along a line
and narrow across it, join the dots to threads, and a round one gives the
thick parts. The light is added to the scene in linear values. Each pixel under
a stroke takes the surface of its nearest neighbour, so the stone or the room
behind goes on below the light. F0111 reflects the door anew for each picture,
and the side bands use the same reflection (`s_dm1DoorFlip`). This step runs
only with the carved stone.

## Rebirth at the altar

`m11_draw_dm1_alcove_rebirth` draws the two steps of F0115 in an alcove ahead,
in Original and Modern. Step 1 (C100) is bitmap 464, the back of the lightning
bolt, with scales 32, 20 and 15 at zones C3000 to C3006. Step 2 (C101) is the
fire explosion with scales 24, 16 and 12 at zones C3007 to C3013. In Modern
they become lightning and the fire of the next section, also beside the
original view. The lightning runs between the two contacts of the altar
(`DM1_EFFECT_ARC`, `m11_dm1_modern_arc_box`), as bitmap 464 does. The original flips the bitmaps at random. The tick decides
here, so the game's own random numbers stay as they are. In the capture tool,
`burst64_1:0:4:17:2:70` and `burst65_1:0:4:17:2:70` show them.

## Spells and explosions

`M11_GameView_LiftDm1ModernEffects` takes the bitmaps of spells in flight and
explosions out of the frame and out of the records of the view. The scene
behind them is then drawn as if they were not there. `dm1_modern_effects.c`
draws flames, bolts, slime, poison and smoke in the places of the original
pixels, and their light falls on the scene. They have the shapes of CSB
Modern (`spell_source` in `csb_v22_gl_volume.c`), computed on the processor:
a white-hot blast with sparks, lightning with branches that jump 13 times a
second, a wet lump of slime and rolling clouds. What the original hides of a
bitmap stays hidden. Sparks of a spell explosion keep
their shape and shine through the soft pixels. All of this runs on the
processor, in every Modern renderer that starts from the source page. An
explosion on the party's own square surrounds the view, as in F0115. Its
flames leave the middle open and also fill the full height of the side views.

Thrown things come out of the frame in the same way with the carved stone.
Each then uses the model of its floor graphic at the C2900 anchor. Arrows,
daggers, swords, axes, clubs and throwing stars have their own flight bitmaps
(G454 to G481, F0142). `dm1_modern_fit_flight` turns their floor model along
the course instead, with the length of the side bitmap. F0115's bitmaps and
flips still decide which way it points and which end is up. From behind and
from ahead the model is drawn at an angle, as the original bitmaps are.

## Light from burning creatures

The Black Flame and the Materializer light the stone, fittings, creatures and
items within one and a half squares, and more so when they strike. The colors
and strengths are those of `viewport_creature_light` in CSB. The light does not
flicker as in CSB, because every change would draw the kept picture of a quiet
view again. `dm1_modern_body_place.h` finds their places on the stone.

The middle view and the side bands share one list of lights.
`progressive_side_fires` adds the creatures that stand beside the view, and the
bands take the whole list, without the extra light of a blow. They do not read
it from their own creatures: those repeat the ones of the view at slightly other
places, which lit the stone twice.

## Plates, grates and fire pits

`dm1_modern_floor_set` names the floor ornaments (F0108) that are modelled: the
square, round and tiny pressure plates (1, 4, 7), the square and round grates
(0, 3) and the fire pit (5). `modern_floor_sets` lists their squares, and they
travel as three bits for each square in `stoneFloors`. `floorSet` in
`dm1_modern_floor_set_gl.inc` finds the surface. A plate is a slab of plain
stone with a worn edge in a dark joint. A grate has iron bars over a black
shaft, with moss around the square one. A plate under footprints keeps its
graphic. Moss, cracks and puddles (2, 6, 8) are still graphics.

`firePit` in
`dm1_modern_fire_pit_gl.inc` follows the view ray into a hole of 0.235 squares
radius: it meets the ring of stones, the wall or the bed of embers. CSB Modern
uses the same function, with the squares in `stone_rooms` under side 4. The
painted graphic gives way, also where it reaches into the next square. The glow
is steady, because a flicker would throw away the kept still picture.

## Things on the floor

Things on the stone floor darken it around the place where they touch it. The
present shader counts item pixels near each floor pixel, within a reach from
`stone_item_footprint`. A thing in the air casts no such shadow. Flasks are
glass: the vertex tint -2.4375 selects deep colored liquid, sharp highlights
and a dark edge, and the stopper keeps its own material.

Beside the original view a thing has the same model, size and pose as in it
(`lateral_item_model`). The source picture may put a thing lower than the
stone floor at its distance, so `lateral_stone_central` brings it nearer until
the floor no longer hides its lower part. A thing that only the side view
shows is laid up to a quarter square farther out if the edge of the original
view would cut it. In the capture tool, `witem5_18+8_2+6_10+5_8` puts an axe,
a flask, a shirt and a dagger on the square to the left.

## Side views

The wide side views have no source pixels. `dm1_modern_side_marks.c` puts the
bitmap of view wall D1C (F0107) on every wall face there, in perspective and
in the light of the stone around it. Texts and the fittings of
`dm1_modern_fitting_turns` skip that step: the shader draws them from the same
mended pages as in the view, for up to 16 faces (`modern_collect_texts`). `M11_GameView_CopyDm1ModernSideEffects`
places spells, explosions and thrown things in the same camera, with the size
and height that F0115 gives them at D1. A creature or item that is nearer hides
them. Thrown things with a model become primitives of the side scene instead
(`lateral_fill_thrown`), and only spells and things without one stay flat. In
HDR the side views fall back to standard range while an effect is visible.

Floor ornaments there are the bitmap of view square D1C (F0108), laid on each
square in the same camera. A teleporter field (F0113) stands where the view
ray enters an open, visible teleporter (F0172). Creatures in front of it hide
it, and it falls back to standard range in HDR like the effects.
Creatures and things there end three squares ahead, as in the middle view
(F0128), so that none is cut at its edge. Fields fade out after that square.

Doors there carry their D1 panel (F0111) with its ornament (F0109) or, when
broken, its hole. A rising door hangs from the lintel and the halves of a
sliding door stand at the jambs, one quarter for each state. A solid door has
a leaf in the scene. A grate, an energy door or a broken door has none and is
painted over the finished view, so a creature behind it is not barred. A door
seen from its side stays a corridor (F0172).

A stair square there is solid, with its flight behind the faces along its
axis. An alcove ahead shows its
things in the zone of view wall D1C (F0115, C2548). Like the source, an
alcove in a side wall shows none.

Capture an effect with `dm1_modern_dungeon_capture`: a case name with
`spell80_1` or `burst00_2` holds the hexadecimal type and the distance. `throw2000_1` throws the thing
with that value. `door2` puts every door of the map in state 2. Letters after
the type of a burst move it: `w` and `e` one lane to the left or right, `l` and
`r` to one half of the square, and `o` opens the squares on the way, as in
`burst00wo_1`.

An explosion at the edge of the view goes on in the side band at 32:9. The
band takes the place and size that F0115 gives it (C3014 and C3031 of layout
696), and both get the whole box of the bitmap, so the two halves meet. To the
right of the view lies the panel. An explosion that the original has wholly
outside the view there stands in perspective in the band instead.

Objects in alcoves use the same models as on the floor. ReDMCSB
`DUNVIEW.C` F0115 draws them through zones C2548 to C2568, with view cell 4
and the scale G2030[2 × depth − 2].

The Fluxcage (F0115:1956-1961) is an effect as well. Its owner page covers the
whole opening of F0113. `Dm1ModernCage` names the near face of its square, from
which the lattices of the near and the far face follow. A creature drawn over
an effect keeps the bare surface below the effect as its background.

The 3D model of a creature hides the effects behind it. `Dm1ModernMaterialRegion`
returns the materials and distances of its pixels, and `Dm1ModernEffectCover`
turns them into the number of the last effect that F0115 drew before that
creature. Without these pixels its original bitmap sets the outline.

## Wall text and floor marks

ReDMCSB `DUNVIEW.C` F0107 writes text on the wall ahead, and F0108 writes
pressure plates and other marks on the floor. The renderers draw those
surfaces anew, so `dm1_modern_marks.h` adds the marks to the finished
picture. The game view records the pixels. A later draw at the same place
removes them. Text is cut into the wall, and plates take the light of the
floor. Every Modern renderer uses this step, also translated text.

F0107 shows any other text, further away or on a side wall, as a scribble.
The carved stone shows the text itself. `modern_collect_texts` lists up to
sixteen wall faces with a text in view and draws each as F0107 does on view wall
D1C. The stone shader cuts these pages into their faces, so creatures and
items stay in front. Without a GPU the scribble stays.

Moss (the green of floor ornaments, and wall ornament 33) has small cushions
and an edge that follows the grain of the stone. Its shape is that of the
original graphic, give or take a pixel. Slime from a drain stays smooth and wet.

In the side views the shader draws floor marks too. The graphic of the square
ahead (ReDMCSB DUNVIEW.C F0108) gets a page like the wall fittings, with face 4
(`DM1_MODERN_TEXT_FLOOR`), nearest squares first. Marks that do not fit in the
16 pages are drawn by `dm1_modern_side_floor_draw` in muted colors.

## Window size

The source-owned presenter now also draws views without creatures at
1280 × 800 and below. The full presenter showed plain walls for some
stairs and a solid door for some grates. Views with creatures follow the
same path in every window size.

## Creatures

The strict binder accepts creatures only in reviewed poses, and keeps them
inside their old sprite in front of doors and wall ornaments. Carved views
use it for the Dragon only. A general binder places every other creature
sprite of the view: the floor contact comes from the foot of the sprite, the
distance from its square, and the direction from the group. Pixels of a
door, frame or stair behind a creature do not cut the model. Floor items
beside creatures use their models as well.

`keep_off_walls` slides a long body that stands across the view off the walls of
its square, and `keep_sides_off_walls` does the same for a bent body along it.

The dungeon's triangles are built for the camera of the source page. Once the
stone is colored, a second depth target holds the walls where the stone camera
shows them, and the bodies are tested against that. The ceiling is left out. Items
stand 0.4 squares nearer than creatures in this pass, so the test alone puts
them back by that much (`itemBehind`).
The later passes read the first depth, with the bodies copied into it.

A clock moves breathing and blows between game steps. The loop then
presents about 30 times a second while a model is visible. If a frame
costs more than 28 ms, it waits five seconds before it tries again. Tests and scripted runs follow
the game steps only. `FIRESTAFF_DM1_MODERN_MOTION=0` turns it off.

## Checks

`dm1_modern_carved_stone_gl` checks the course rows, the warm falloff,
the palette response and an exact return to the shared materials. It also
checks the side views for gaps, black floor specks, the floor edge and an
open pit. It draws marked stone, wood, metal and pit pixels and checks
their color, the smooth outline and the shaft. It opens every kind of alcove
and stairs in a wall and checks the shadow inside, the edges of the steps and
the untouched wall beside them. It puts a flask on the floor and in the air and
checks the shadow. The CPU renderer draws side views without the stone.
`dm1_modern_dungeon_capture` saves views through the game's presenter:

    dm1_modern_dungeon_capture ARCHIVE OUTPUT 1280 800 wall:2:1:7:1:60

`FIRESTAFF_CAPTURE_CLOCK_MS` sets the motion clock for it and for
`csb_modern_dungeon_capture`, so that moving water and creatures can be seen
at a chosen time.

Its images contain original game graphics. Keep them outside Git.

## Wall edges

The original wall frames end up to three rows below or above the projected
foot and top of the wall, mostly two squares away. Those rows show the floor
or the ceiling, which fit the projection exactly. Before, the lowest joint of
the wall was stretched over them as a dark strip. The software renderer can
draw one brighter row at such an edge, because it shares texture gradients
between neighbouring pixels.

## Ceiling

The carried light almost grazes the ceiling, so at full relief every small pit
there is a black speck. The ceiling uses half the slope, 30 percent of the
close grain, 70 percent of the enclosed shade and relief shadows that stop at
55 percent. CSB uses the same numbers in `csb_v22_carved_stone_glsl.inc`.

## Beyond three squares

The source page ends three squares ahead (ReDMCSB DUNVIEW.C F0128). For floor
and ceiling pixels farther than that, the shader follows its own ray and shows
the wall it meets, until the stone is black nine squares away. Where the page
paints a wall but the grid has none that near, the grid decides. Beside a nearer
front wall, whose painted edge differs by a few pixels, the ray looks past it.
Closed doors from the fourth square on are solid in `stoneCells`. Bits 16 to 23
of `stonePits` mark them and `stoneFloors` holds 1 plus their door set.
`stoneFarDoor` moves the hit to the middle of the square and
`stoneFarDoorSkin` colors the panel, since the original has no graphic there.

## Gliding steps and turns

A step or a quarter turn shows as a glide of 180 ms. The rules have moved the
party at once, as in the original (`CLIKMENU.C` F0365 and F0366); only the
picture is late. `FIRESTAFF_DM1_MODERN_GLIDE=0` turns it off.

CSB Modern draws the dungeon from a moved camera. DM1 Modern cannot: pages and
masks of the original decide what each pixel of a view shows, so a view exists
only for the middle of a square. `m11_dm1_modern_glide.c` therefore keeps the
finished pictures of both squares and lays them on the map.

- For each 4 x 4 source pixels it follows a ray from the camera on its way to
  the first wall, the floor or the ceiling of the map, with the numbers of the
  stone camera (`stoneBack`, `stoneFocal`, `stoneTopRow`, `stoneFootRow`), and
  looks up where the two still pictures show that place. Squares with an edge
  in them are split down to half a pixel.
- The new picture takes over in the middle of the glide, with a soft seam
  where one of the pictures ends. A place neither shows borrows the stone a
  few squares on in the same plane.
- `torch` estimates the light of `stoneLamp` in both places, so the light goes
  with the party. Without it the walls beside the party turn pale.
- Creatures and objects stand before the stone. They are cut out of the
  pictures by their depth and drawn as cards. All that stands in one square
  gets the depth of its middle, or a group would fall apart. Where the edge of
  one picture cuts a creature off, the other picture shows it all the way.
- A turn needs more than the view, so the side picture of `Side views` is
  drawn in full for each square, also on displays without room for it.
- Nothing glides without a host clock (scripts, tests), with HDR output, from
  or into a false wall, or for the next 20 moves after two glides in a row in
  which most pictures came more than 70 ms after the one before. A picture on
  the way costs little here, so a single late one is mostly another program's
  doing. The glide then waits for it, up to 120 ms in all
  (`M11_Dm1GlidePace`). Another page, such as the inventory, ends the glide. The
  still views before and after it are the same pixels as without the glide.
- Game ticks come five to six times a second, and each asks for a new full
  picture, which can take longer than half the glide. The main loop lets such a
  picture wait until the party has arrived (`M11_Dm1ModernGlide_KeepsFrame`), at
  most 180 ms. A new step, a click, a page or a dialog does not wait. The time
  that the first picture takes to reach the graphics card is not cut from the
  way either. The last step shows the party exactly in place before the full
  picture is begun, or the view would stop a little askew while it is drawn.

The capture tool takes `glideF90` in front of a place for 90 ms into a step
ahead to that place, `B`, `W`, `E` for a step back, left and right, and `L`,
`R` for a turn to the left and right.

## The entrance

`dm1_modern_entrance.c` paints the entrance (ENTRANCE.C F0439/F0441 and, on PC
3.4, SELECTOR.C F8360) from the original page of the player's own files. No
picture of it is stored in the repository.

- Every pixel is sorted by its color and place: black iron, gray steel, brown
  bronze, the dotted plates, red rubies, green leaves, and stone for the rest.
  Each computer has its own shades, so the sorting goes by kinds of color.
- The shapes are smoothed along the direction of their lines. Steps of pixels
  become straight edges and corners stay. The result has a height, and light
  from the upper left makes the relief.
- The words on the buttons are strengthened, as smoothing takes contrast from
  thin lines.
- The corridor behind the doors is that of F0797, drawn with the camera, stone
  and torchlight of the dungeon. The first picture of the game follows with the
  same perspective.
- The page is painted once with closed and once with open doors, in about half
  a second. A door step only copies rows, so the doors keep the original pace.
  The entrance is drawn at no more than eight times the original size.
- A fade scales the brightness of the finished picture.

The FTL logo, title and credits go through `dm1_modern_title_draw`, which
smooths along lines too but adds no relief. It draws only what has changed since
the last frame. `FIRESTAFF_MODERN_HUD_SMOOTH=0` shows all these pages in
original pixels. CSB and DM2 are not covered.

## The endings

THE END, its buttons, the champions' page and the credits of F0444 fill the
screen, so no dungeon scene may be drawn for them (`m11_csb_loss_full_page`, and
on PC the presentation gate of F0444). They go through the same title painter.
While the last dungeon page fades, the scene stays and the renderer lays black
over the whole picture, sides included.

The PC film (ANIM END) shades with speckles of a few palette colors. Enlarged
along the lines they become worms, so `dm1_modern_film_draw` evens them out
first. Each pixel becomes the mean of pixels near it that look alike in a
slightly blurred copy of the page, where the speckles are gone, and that do not
differ much themselves, which keeps lines of one pixel. A second round uses the
result of the first as its guide. Only the changed part is drawn: a small change
takes about 9 ms on four cores, a new scene about 120 ms.

## Boxes over the dungeon

`M11_GameView_PageBehindBox` returns the page as it was just before the F10
panel, the question about the start menu or the timer's pause was drawn on it.
The scene is made from that page, and `m11_lay_dm1_box` copies the box from the
finished page on top. Questions leave about a third of the light in the view and
its sides. Such a picture has no HDR plane and does not glide. If the scene
cannot be made, or the text is so large that the panel fills the page, the whole
page is enlarged as before. Pages that replace the dungeon (sleep, GAME FROZEN,
the original's own dialogs) never have a scene.

## The original's own dialogs

The save dialogs (`DIALOG.C` F0427) fill the view with a gray plate and brown
buttons. `dm1_modern_dialog_clean` takes away light pixels of at most 16 in a
group that touch the black gap around a button, as they grew into blots.
`dm1_modern_dialog_finish` then shades the enlarged page: gray becomes worn
iron, brown becomes dark wood, torchlight falls from above, and the gaps shade
what is next to them. It goes by the colors at hand, so edges, letters and the
places to click stay. The last painted dialog is kept, since one at ten times
the size takes about a quarter of a second.

## Cost

Carved pixels skip the maps and lookups of the plain material. The number of
relief and shadow steps follows the length of the path in texels, and the fine
grain on close stone reads one mip level. Only pixels near a painted fitting
vote on its outline. In the software renderer at 1920 × 1080 this cut a freshly
drawn view from 239 to 272 ms down to 203 to 220 ms, of which about 78 ms are
not stone. On an AMD desktop the scene with three Mummies went from 33.9 to
26.4 ms, and a wall up close from 15.8 to 15.4 ms.

Whole mip levels and a map of the 8 × 8 blocks near paint came after that
measurement. They took the software renderer to 177 to 197 ms.
