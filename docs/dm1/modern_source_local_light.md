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
viewport level fell from 133 to 111. This is the ordinary
`GAMELOOP.C` line 126 call to `PANEL.C` F0338, observed separately
from manually removing the torch.

In the lit south view, the mean RGB level for the foreground floor
at viewport x=76–147, y=112–131 rose from 17 to 156. The lower
grate opening at x=94–105, y=82–93 rose from 17 to 136. The
original-media test checks every output sample of all 4,454
opaque grate pixels against the source scaler on both renderers.
With the torch removed, these Modern floor patches still average
about 97 and 89. The original palette is much darker. These checks
cover the fixed camera and closed grate. Torch burnout, moving
creatures and dark-scene parity remain open.
