# Modern source-driven local lighting

The default V2.2 local light uses the active PC34 dungeon light level,
including carried torch and magical light contributions. Explicit scene
diagnostics can enable it with `FIRESTAFF_DM1_MODERN_SOURCE_LOCAL_LIGHT=1`.

The renderer approximates the light as a warm point near the camera. It uses
bounded inverse-square attenuation, a smooth cutoff and soft visibility
sampling. The position and color are artistic approximations. The source
provides the light level.

The CPU and GPU paths share the attenuation parameters. The focused shadow
test checks their lighting behavior. An optional original-media test uses an
authentically collected and equipped HoC torch, then places the party at a
controlled corridor pose to compare frames with the light enabled and disabled.

Run the original-media probe with
`FIRESTAFF_TEST_DM1_SOURCE_LOCAL_LIGHT_PROBE=1` and
`FIRESTAFF_DM1_DATA_DIR` pointing to the authorized PC34 archive. Use the
offscreen SDL video driver for headless execution.

## Live torch transitions at the first grate

ReDMCSB `PANEL.C` F0337 selects the dungeon palette from the map,
equipped torches and magical light. A change to this palette or the
Modern point light intensity now starts a fresh temporal history
on both presentation paths. The old history could still contribute
when removing the torch at a fixed camera.

The PC34 original-media test uses movement and clicks from the
entrance to recruit Chani and take the torch at (3,14) from (4,14,W).
The source action hand receives Thing `0x5463`. On map 1 at (6,0),
removing and replacing it changes light 100 to 0 and back to 100,
and palette 0 to 5 and back to 0. Facing east exercises the full
presenter. Facing south exercises the progressive presenter. Each
lighting change starts cleanly on OpenGL, and the next unchanged
frame can reuse history. Re-equipping restores the first lit
viewport byte for byte on both CPU and OpenGL.

### Grate transparency

The lit view exposed a solid rectangular panel covering the floor
and filling the openings in the original G248 grate. F0111 in
`DUNVIEW.C` (4218–4339) composites the panel and skips transparent
color 10. F0124 draws the G091 lintel and two G087 jambs. For a
successful D1C draw of this unornamented vertical 96×88 panel,
the progressive renderer now draws the underlying corridor without
the extra solid slab. The original door writers still control the
bars. This affects the presentation scene only. The game retains
the original door state for movement and clicks.

The renderer checks the current frame and square, frame graphics,
panel state 1–4, orientation and absence of Thieves' Eye and bound
primitives. Other door types retain their existing handling. Waiting
at this closed grate also used to trigger the tick-447 Mummy
diagnostic for one frame. A current G248 draw now keeps the normal
presentation path at that tick.

### Native route

The native SDL application used the English PC34 archive, offscreen
video, a 1280×800 drawable and V2.2. After Return and game startup,
the keypad route was `5555511122222115115111112166`. The mirror
clicks were (112,83) and (130,115). The next keys were
`211122211221111122222254`, then clicks at (112,82) and (33,19).
Keys `4566153336` brought Chani to (6,0,E). Two clicks at (33,19)
removed and replaced the torch. Keypad 6 turned south, followed by
the same two clicks. The coordinates here are logical source pixels.
The application received each coordinate multiplied by four plus two.
No position or inventory data was injected.

The OpenGL application run used `wait:22` after the initial keys,
`wait:30` after each mirror click, then `wait:42` after each
subsequent command. At tick 447 the view stayed on OpenGL.
The foreground floor measured 156, up from 16 during the one-frame
switch to the old diagnostic view.

The CPU application run used the same route with waits of 4, 9 and
6 respectively. Its indexed viewport and source owners matched
OpenGL for all six lighting and direction samples. The largest
per-view mean absolute RGB difference was 0.60 levels or less.
After waiting at the grate, Chani's equipped torch weakened from
100 to 97 at tick 512. The palette changed from 0 to 1 and the mean
viewport level fell from 133 to 104. This is the ordinary
`GAMELOOP.C` line 126 call to `PANEL.C` F0338, observed separately
from manually removing the torch.

In the lit south view, the mean RGB level for the foreground floor
at viewport x=76–147, y=112–131 rose from 17 to 156. The lower
grate opening at x=94–105, y=82–93 rose from 17 to 136. The
original-media test checks every output sample of all 4,454
opaque grate pixels against the source scaler on both renderers.

### Torch burnout and room lighting

Removing the torch used to leave the foreground and aperture near
97 and 89. The directional and environment light still simulated a
bright room even when F0337 selected the darkest dungeon palette.

For the built-in G78, G79 and wall materials, both Modern presenters
now read color 15 in the current PC34 dungeon bank. Its six-bit VGA
white levels are 63, 54, 45, 36, 27 and 18. The renderer converts
this white to linear light with the existing color table. It scales
the directional light, diffuse and specular environment and fog on
the floor, walls, 3D items, creatures and undimmed open door frame.
The glass fallback uses the same room light. The G79 ceiling already
follows its own palette luminance. Projected source art, the HUD,
independent emission and the torch point light keep their own values.
This response is a Modern approximation. F0337 supplies the palette.

The original-media test follows the route above and waits at the closed
grate using ordinary idle ticks. It checks all 15 F0338 charge losses
at 512-tick intervals. The same torch remains in Chani's hand at zero
charge. At each new palette, the test checks the foreground, the
opening and every protected grate pixel on CPU and OpenGL.

| First tick sampled | Palette | Power | PC34 foreground | Modern foreground | Modern opening |
| --- | --- | --- | --- | --- | --- |
| 447 | 0 | 100 | 182 | 156 | 136 |
| 512 | 1 | 97 | 146 | 126 | 105 |
| 3072 | 2 | 68 | 109 | 95 | 75 |
| 4608 | 3 | 46 | 73 | 66 | 46 |
| 6144 | 4 | 24 | 41 | 39 | 25 |
| 7680 | 5 | 0 | 13 | 18 | 14 |

These are mean RGB levels rounded to the nearest display value.
The application run covered removal, replacement and the first
natural drop. The native input test continued through burnout.

A separate controlled map 11 view at (26,13,W) checks G654, G580
and G78 in the unlit room. Geometry tests that count specific colors
use `FIRESTAFF_DM1_MODERN_SOURCE_ROOM_LIGHT=test-atrium` to reproduce
the fixed atrium used to calibrate their absolute color thresholds.
The progressive renderer caches that environment separately from
the castle cellar. A value of `0` still disables F0337 in the cellar.
The torch cycle, dark-room samples and bright-floor comparison run
with ordinary cellar lighting. The original-media suite also repeats
the open first door and overlapping G579/G501 glass checks under
both fixed and ordinary lighting. Through the empty flask, all 16
samples of the blue potion stayed below 32 in the blue channel in
the unlit room. Neither path changes the PC34 palette
selection, equipment, charge schedule or original pixel ownership.

### First Mummy encounter

A second native input run follows the same route, leaving the torch
equipped on the eastward approach. Turn south, wait until game tick
411 and press the first door button at logical (167,81). In the
original-media test, five idle ticks follow each movement command.
The results below are from the game view and the live presentation
entry point. They do not establish matching DOSBox timing.

Group `0x10a9` on map 1 first shows its back in D3C. F0115 in
ReDMCSB `DUNVIEW.C` lines 5330 and 5356–5368 selects the rear image
when the directions agree. F0460 in `STARTUP2.C` lines 907–926
allocates the D3 and D2 pairs in front, side and rear order.
The Mummy's D3 rear key is 818 + 4, or G822. It owns 337 pixels in
a 28×36 rectangle at (98,69). The stored group direction used by
the indexed renderer is south. The active AI direction is west at
this instant. The Modern renderer now verifies the same stored
direction and back image before turning the existing mesh. Changing
one indexed pixel or withdrawing that direction rejects the binding.
The D4 sensor and weapon exclusions remain subject to the same
source schedule and bounds checks as G819 and G613.

The current default cellar environment gives the following results.
The earlier neutral atrium produced a mean red of 81 for the first
frame. The fixed atrium control also suppresses source dimming, so the
combat replay keeps the live light response throughout. At tick 415
the rear pose covers 3,480 CPU and 3,479 OpenGL samples above red 40.
A local negative control forced only the mesh to the incorrect west
profile while leaving the source pose intact. It produced 2,323 and
2,312 such samples, with mean red 34 on both paths. The test checks
both coverage and mean brightness as well as sole contact.

| Tick | Image | Torch power | Mean red on CPU / OpenGL |
| --- | --- | --- | --- |
| 415 | G822 rear | 100 | 46 / 46 |
| 427 | G819 front | 100 | 59 / 59 |
| 435 | G819 front | 0 | 9 / 9 |
| 439 | G819 front | 100 | 63 / 63 |
| 446 | G613 front | 100 | 88 / 88 |
| 447 | G613 front | 100 | 88 / 88 |
| 448 | G613 front | 100 | 88 / 89 |
| 460 | G613 front | 0 | 7 / 7 |
| 464 | G616 attack | 100 | 71 / 71 |
| 480 | G616 attack | 100 | 88 / 89 |

These integer means cover x=420–475, y=160–279 relative to the
896×544 viewport. Click Chani's action hand at (33,19) on ticks
435, 439, 460 and 464. Chani lost 25 HP during the last switch.
A second attack registered at tick 479.

### Doorway and grid step

A separate live replay presented every tick from 413 to 448. At tick
446 the group stepped from (6,2) into (6,1). F0115 changed from the
42×54 G819 view to the 64×82 G613 view in a single tick. OpenGL
discarded the old colour history but still used the old mesh pose
for motion blur. The progressive presenter now includes the source
square in the key for the group's member and pose. A grid step
therefore drops the old velocity. Within the square it still follows
the changing animation phase.

At tick 447 the legacy full-scene probe used to replace both jambs
and the door button with plain masonry. The original sprite also left
a dark silhouette behind the mesh. The default presenter now excludes
that diagnostic on the same verified F0124 open frame used by the
progressive renderer. The explicit 3D trial remains available.

The following measurements compare the continuous replay with the
previous code at 1280×800. The bandage sample uses the mean absolute
red difference between adjacent rows of the torso patch above. The
button count uses green exceeding red by more than 30 levels. The
floor sample sits between the Mummy's legs.

| Sample | CPU before / after | OpenGL before / after |
| --- | --- | --- |
| 446 bandage edge | 21.66 / 21.66 | 7.91 / 21.50 |
| 447 green button pixels | 0 / 126 | 0 / 121 |
| 447 floor red | 112.2 / 150.1 | 112.1 / 150.1 |

The indexed screen, ownership page and palette stayed byte-identical
to the respective control on all 36 ticks. Both renderers preserved
the complete output through tick 445. On OpenGL ticks 447 and 448
now reuse same-square animation and temporal history. The automated
combat check presents the ten ticks in the table above and tests the
three consecutive G613 frames.

### Longer burnout replay

A separate local replay opened the grate at tick 7604 with the
original torch still equipped. Chani fell from 47 to 30 HP before
burnout. Group attacks registered at 7672 and 7689. Across ticks
7679 and 7680 the OpenGL torso sample fell from 40 to 21 and the
foreground floor from 39 to 18. OpenGL discarded history at 7680
and resumed it at 7681. CPU and OpenGL differed by 0.15 RGB levels
on average at burnout. The automated combat check uses the short
route. The existing closed-grate check covers all 15 charge drops.
