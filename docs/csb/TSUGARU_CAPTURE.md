# Preparing a Tsugaru viewport

The paired capture tool expects canonical dimensions. For a nearest-neighbor
scaled Tsugaru screenshot, prepare the viewport in a private directory.

```sh
python3 tools/csb_tsugaru_capture.py \
  --capture /private/tsugaru.png --crop 0,106,448,272 --scale 2 \
  --out-dir /private/csb-viewport
```

The example coordinates apply to the tested 2× capture layout. Inspect
the actual capture before selecting a crop. The tool rejects nonuniform
scaled blocks and invalid bounds. It writes `viewport.png` and a receipt
containing the source and normalized hashes, crop and scale. Existing
outputs are never overwritten. Pillow is required.

For comparison, follow [the paired capture contract](../parity/PAIRED_CAPTURE_DIFF.md).
Bind the normalized image hash to the reference state evidence and retain
the normalization receipt alongside the private manifest. The receipt does
not establish camera pose, game state or frame timing. Verify those from
the emulator and Firestaff runtime separately.

For a native indexed viewport comparison, use
`tools/compare_csb_fmtowns_viewport.py` with the matching executable,
indexed buffer and capture. The comparison checks every capture pixel
within each scaled native pixel. A nonuniform block counts as one
different native pixel even when its first pixel matches. The reported
nonuniform count helps distinguish capture scaling problems from
rendering differences. Match the light row, language layout and source
pose before interpreting the result.

## Controlled Red Dragon comparison

The `csb_tsugaru_pose_fixture` build target creates a private test save
from an exact original F31E or F31J MINI. It moves the party to the
map 9 Dragon, clears the map 4 active-group owners and sets magical
light to 99. The dungeon and remaining save sections are preserved.
The output must be a new file.

```sh
cmake --build "$BUILD" --target csb_tsugaru_pose_fixture
"$BUILD/csb_tsugaru_pose_fixture" "$ORIGINAL_MINI" "$PRIVATE/dragon.dat"
python3 tools/csb_fmtowns_save_disk.py --template "$EMPTY_TSUGARU_DISK" \
  --save "$PRIVATE/dragon.dat" --output "$PRIVATE/dragon.img"
```

Use the matching language executable and load the disk through Resume.
Pause before movement and capture the screen and RAM. For the tested
F31E build, the words at 0x90306 are direction, X, Y and map
`(0, 6, 19, 9)`. For F31J, the corresponding words at 0x904E6 are
`(1, 3, 18, 9)`. Confirm the loaded executable and pose before
reusing those offsets. Crop the 448 × 272 viewport at (0,106) for
F31E or (0,102) for F31J in the tested 640 × 480 layout.

The original front is red with a yellow eye left of centre. The
Modern fit is checked with the original MINI GL probe. The controlled
save establishes a visual reference for this pose. It does not
establish natural encounter timing or pixel-exact Modern parity.

The optional `FIRESTAFF_CSB_V22_DRAGON_4K_CAPTURE` probe output renders
the corresponding facing and active palette at 3840 × 2160. The probe
substitutes the group in a controlled original dungeon scene. Its walls
and floor therefore differ from the Tsugaru map 9 capture. Compare the
creature's silhouette, orientation and colour separately from the scene.
The 4K frame still shows a stylised torso and faceted claws. Organic
head and limb transitions need further visual review.

## Matched F31 routes

The tested English and Japanese routes each cover 30 poses in map 0.
The local Tsugaru memory dumps placed the direction, X and Y words at
0x90306 for F31E and 0x904E6 for F31J, relative to the dumped RAM
origin. These offsets are specific to the tested loaded executables.
Confirm the pose against movement before reusing them.

The 2× captures use viewport origins (0,106) for F31E and (0,102)
for F31J. The Japanese movement controls are lower on the screen.
Capture the language-selected game, and crop the native Firestaff
frame at its edition's viewport origin before comparing.

The older directory labeled as a Japanese route contained English
frames after the language toggle. Its frames must not be used as F31J
evidence.

For standard 640×480 gameplay captures, the optional
`csb_tsugaru_capture.py --edition f31e` or `--edition f31j` check
rejects captures whose movement-control positions do not establish
the requested edition. It checks the cyan control bands and rejects
ambiguous layouts. Menus, hidden controls and other layouts require
separate verification. The check does not authenticate the game
executable or RAM pose. A new Tsugaru run kept the Japanese menu selected and used
the Japanese movement controls. All 30 RAM-verified F31J poses matched
the current native raster, with zero differing pixels out of 913,920
and zero nonuniform blocks. The English route also matched 913,920
pixels on re-export using its recorded poses. These checks cover the
recorded lighting and camera poses, and do not test movement timing.

## Batch comparison

The route tool accepts a private JSON manifest. Paths are relative to the
manifest or absolute. Each indexed file contains one byte per native
viewport pixel in row-major order. The memory dump must correspond to
the same paused frame as its capture.

```json
{
  "edition": "f31e",
  "executable": "UTILE.EXP",
  "memory_offset": 590598,
  "scale": 2,
  "light": 0,
  "frames": [
    {
      "pose": [9, 0, 2],
      "memory": "frame-0.bin",
      "indexed": "frame-0.idx",
      "capture": "frame-0.png"
    }
  ]
}
```

Run `python3 tools/compare_csb_fmtowns_route.py /private/route.json`.

To render the indexed viewports directly from the matching local save,
omit each frame's `indexed` entry and supply the probe and private paths.

```sh
python3 tools/compare_csb_fmtowns_route.py /private/route.json \
  --probe build/csb_fmtowns_save_viewport --data-dir /private/f31-data \
  --save /private/CSBGAME.DAT --work-dir /private/work
```

The work directory must already exist. Temporary indexed viewports
are removed after each comparison. The probe changes only the camera
pose and does not advance the saved simulation.

To check bounded runtime movement instead of overriding the camera,
add a `route` string to each relevant frame, such as `"route": "LFF"`.
This requires the native probe. Each command string starts from the
selected save or new-game state. The probe must reach the RAM pose
declared for that frame. It rejects blocked moves and level changes.
The comparison does not replay elapsed ticks or other game events.

For a new-game route that includes wall-blocked movement, set
`"observe_wall_blocks": true` on that frame. The probe dispatches each
command and accepts an unchanged pose only for an in-bounds wall.
The default strict route rejects blocked movement. Observation mode
requires `--new-game` and a frame with a `route`.

A saved F31J Tsugaru run also verified four facing directions at one
position. Six successive turn captures, including two turns back through
previous directions, matched the native routed viewports with zero
different pixels out of 182,784. This covers the recorded static views
and turn destinations. It does not establish turn timing or animated
encounters.

Seven additional saved F31J captures exercised forward and backward
steps along the same corridor. Their RAM-confirmed native routes
matched all 213,248 pixels with no nonuniform blocks. These captures
do not establish movement timing.

Five saved F31J captures also covered left and right sidesteps,
followed by forward and backward steps. All 152,320 pixels matched
the native routed viewports after RAM pose verification. The game
clock and creature updates are outside this comparison.

An attempted F31E saved-game comparison did not reach gameplay.
The local save passed the header checksum and identified platform 7,
but Tsugaru reported an unsupported descriptor call during loading.
The native reader passed the save-part checksums but rejected a party
map index of 4 against a dungeon tail declaring two maps. The cause
of that mismatch remains unverified, so this attempt supplies no
visual parity evidence.

For poses in the original new-game state, use `--new-game` instead of
`--save`. The `--data-dir` argument also accepts the local FM Towns
JA-EN archive. The probe selects the manifest's language explicitly.
New-game comparisons do not reproduce changes to creatures, doors or
other dynamic state along the recorded route.

The new-game probe reproduced all 30 fresh F31E poses and two sampled
F31J poses without differing pixels. All 30 F31J frames also matched
using their independently exported indexed viewports.

Exit status 0 means every declared pose and pixel matched. Status 1
indicates a pixel difference, and status 2 indicates invalid input or
a pose mismatch. Keep manifests, dumps and captures outside Git.
The tool checks the supplied pose against RAM and does not establish
that the selected memory offset or lighting is correct.

For standard full-screen gameplay captures, set
`"check_edition_controls": true` in the manifest to check the movement
control positions on every frame before rendering. A mislabeled or
ambiguous layout is rejected. This option requires 640×480 captures
with visible movement controls. Leave it disabled for other layouts
and establish the edition independently. It does not authenticate
the executable or replace the RAM pose check.

Fresh F31E and F31J routes passed 30 frames each with zero differing pixels
and zero nonuniform blocks. Each pose was read from the paused RAM dump.
Relabeling the Japanese route as F31E was rejected. These checks cover
fixed poses and do not establish movement timing.

For captures with a live palette dump, add `palette_log` and
`palette_page` to the manifest. Run `DUMP PALETTE` once while paused
immediately before each screenshot, in the same frame order. The
page must be selected for the captured viewport. The tool requires
one complete two-page dump per frame and uses the selected page
for that frame. It still validates the executable's static table.
The static table alone may differ from the active video page.

```json
{
  "palette_log": "tsugaru.log",
  "palette_page": 1
}
```

## Rendering an authenticated F31 save

Build the `csb_fmtowns_save_viewport` target with testing enabled. It
loads a matching local F31 save through the native save admission path
and writes a new 224×136 indexed viewport. The output must not exist.

```sh
cmake --build build --target csb_fmtowns_save_viewport -j 1
build/csb_fmtowns_save_viewport ja /private/f31-data \
  /private/CSBGAME.DAT /private/frame-0.idx
```

Use `en` for F31E and `ja` for F31J. Optional `X Y DIR` arguments
place the diagnostic camera on another square of the saved map.
This changes the pose in memory for the render only. It does not
simulate movement, time, doors or creature updates. Compare only
frames whose other state still matches the saved state. Bind each
capture to its paused Tsugaru RAM pose using the batch manifest above.

To exercise bounded movement after loading the save, append `--route`
and a command string after the output path. `F`, `B`, `l`, `r`, `L` and
`R` mean forward, backward, strafe left, strafe right, turn left and turn
right. The probe rejects blocked or unsupported steps and writes no
viewport on failure. It accepts at most 32 commands and inserts no clock
ticks. For example, append `--route LFF` to turn left and move twice.
The original F31J save regression compares two such routes with their
fixed-pose viewports. It does not establish emulator movement timing.

For the tested Japanese save, a FAT12 disk image with 1024-byte sectors,
8 sectors per track, 2 heads and 192 root entries let Tsugaru load the
local `CSBGAME-JP.DAT` as `CSBGAME.DAT`. The captured saved pose at
map 0, (13,13), direction 1 matched all 30,464 native pixels at light
row 0. A 512-entry root layout produced a damaged-game dialog in
the emulator, even though a host FAT checker accepted the image.
Keep disk wrappers and captures private.

The FM Towns disk also needs its IPL4 boot sector. A host FAT12 format
alone was rejected as an invalid save disk in Tsugaru. The local
Tsugaru `-GENFD <private-image> 1232` template supplies the IPL4 sector
and compatible geometry. Preserve its boot sector when inserting the
local save, and mount the image with write access. Move the pointer
outside the viewport before capturing.

The private wrapper tool preserves the IPL4 sector and writes the save
into an empty template. Create the template with the local Tsugaru
`-GENFD <private-template> 1232` command, then run

```sh
python3 tools/csb_fmtowns_save_disk.py --template <private-template> \
  --save <local-CSBGAME.DAT> --output <new-private-image>
```

The output must not exist. The tool rejects nonempty or incompatible
templates. Do not commit the template, save or resulting disk.

A repeated F31J capture with that wrapper and the authenticated save
had RAM pose (13,13), direction 1. The native save probe matched all
30,464 viewport pixels at light row 0, with zero nonuniform scaled
blocks. The first capture still had the pointer over the floor and
differed at 180 pixels. This check covers the initial saved frame
only and does not establish movement or combat timing.

Using the generated wrapper and the route comparison tool, three paused F31J frames
after turning left and moving forward twice matched the native saved
route probe. The RAM poses were (13,13,0), (13,12,0) and (13,11,0).
All 91,392 viewport pixels matched with zero nonuniform blocks.
This verifies the resulting views, not the delay between commands.

The same Japanese save was compared over 11 paused frames, including
the front-wall champion portrait. With the captured page 1 palette,
all 335,104 viewport pixels matched and every 2× block was uniform.
The static table produced 47 differences per portrait frame because
its colors 9 and 10 differ from the captured page 1 palette. Only
color 9 occurred in the mismatching pixels. This confirms the
recorded corridor and portrait poses at this lighting, including
three repeated portrait frames. The camera override does not
replay simulation. The probe rejects front inscriptions and alcove
callbacks and does not establish parity for other ornament geometry,
combat or later maps.

ReDMCSB DRAWVIEW.C F0093 replaces dungeon colors 9 and 10 after
the light row is selected. The existing M11 source path uses
replacement sets 8 and 12 when the map has no assigned colors.
The static G8151 table alone therefore does not describe the
effective palette for this corridor.

The save probe also binds F0108 floor geometry and F0172 ornament
selection. The live renderer and probe share the F31 stair and pit
placement rules. In a separate F31J capture, the camera reached
(9,13), direction 3. A D3L2 down stair was behind a nearer wall.
ReDMCSB F0128:8478-8499 draws F0676/F0677 before F0116/F0117.
The previous order painted the stair over the wall, differing at
1,621 pixels in each of two frames. Dispatching all D3 outer
elements in source order matched all 396,032 viewport pixels in
13 frames with their individual dumped palettes and RAM poses.
Other stair zones and floor ornament cases still need matching captures.

An additional F31J route continued one step west to (8,13), direction
3. All 426,496 viewport pixels across its 14 frames matched using the
per-frame palettes and RAM poses. The nearer view still shows a wall,
so this route does not establish visible stair raster parity.

A second F31J route reached a front-wall portrait at (12,14),
direction 2. All six frames matched 182,784 viewport pixels with
zero nonuniform blocks, using each frame's palette and RAM pose.

F31 D2 outer teleporter fields now also dispatch before D2 side
squares, matching F0678/F0679 and F0128. The local test verifies
dispatch order. The recorded routes do not contain a matched
D2 outer teleporter field.

A third F31J route reached (14,9), direction 1. All ten frames
matched 304,640 viewport pixels with zero nonuniform blocks.

A fourth F31J route reached (14,4), direction 1. All fifteen frames
matched 456,960 viewport pixels with zero nonuniform blocks.

A fifth F31J route reached (15,1), direction 0. All twenty frames
matched 609,280 viewport pixels with zero nonuniform blocks. This
route was also checked through the route tool's live save probe.


## F31J natural Rockpile encounter

Using the locally owned CSBGAME-JP.DAT save, start at map 0 (13,13),
facing direction 1. Strafe left twice, move forward once, strafe left
five times and move forward three times. At (17,6), click the door
button at (342,197) in a 640×480 Tsugaru capture and wait two seconds.
Move forward twice and strafe right onto the stairs. The captured RAM
places the party at map 1 (18,4), direction 2. Click the runes at
(478,169) and (566,169), then cast at (530,194). The original capture
after casting shows the Rockpile attack aspect, G606.

The native Modern application also reached map 1 (18,4), direction 2
and accepted the cast. With a matching local installation, the scripted
route can be exercised with the following options.

```text
--game csb --csb-fmtowns-ja --data-dir <fmtowns_iso> --save <CSBGAME-JP.DAT>
--presentation-mode v22 --width 640 --height 400 --no-music --no-vsync
--duration 14000 --debug
--script 'sl,wait20,sl,wait20,up,wait20,sl,wait20,sl,wait20,sl,wait20,sl,wait20,sl,wait20,up,wait20,up,wait20,up,wait20,click:228:104,wait120,up,wait20,up,wait20,sr,wait20,rune1,wait20,rune4,wait20,cast,wait5'
```

A debugger observed active group 0x1007 member 0 selecting the attack
aspect in the native run. The two captures were not tick-synchronized.
They establish a naturally reachable encounter and expose the need for
attack-specific material review. They do not establish frame parity.
Original media and captures remain outside Git.

## F31E new-game entrance check

The new-game entrance was captured in Tsugaru after selecting English and
Play Chaos Strikes Back. At the paused frame, the physical RAM dump had
direction, X and Y words (2, 9, 0) at offset 0x90306. The F31E viewport
origin was (0, 106) at 2× scale. Export the source-backed native raster
to a new private file and compare it with the matching private screenshot.

```sh
build/csb_fmtowns_save_viewport en "$CSB_DATA" --new-game "$PRIVATE/start.idx"
python3 tools/compare_csb_fmtowns_viewport.py \
  --executable "$CSB_DATA/CHTWE.EXP" \
  --indexed "$PRIVATE/start.idx" --reference "$PRIVATE/start.png" \
  --capture-layout f31e
```

The tested capture had zero differing pixels across 30,464 native pixels
and zero nonuniform scaled blocks. Keep captures and RAM dumps private.
This checks the original indexed viewport at the entrance. Modern shading
and later gameplay states require separate comparisons.

## F31E new-game four-heading check

The paused entrance and three right turns retain map 0 position (9, 0).
Their RAM direction words are 2, 3, 0 and 1 at offset 0x90306.
Each native export was compared with its matching Tsugaru screenshot
using the F31E origin and 2× scale. All four had zero differences across
121,856 logical pixels and zero nonuniform scaled blocks.

The registered original-media test checks the four native raster digests
and output-file protection. It uses camera overrides at the new-game pose.
The private captures and RAM dumps are not included in the repository.
This does not test the turn input timing, other locations or Modern shading.

### Bounded forward-command comparison

Starting at the F31E prison entrance, ten forward clicks produced map 0
positions (9,1) through (9,10), facing south. Paused RAM and viewport
captures agreed with the diagnostic's native indexed output at every
position. The `--walk-forward OUTPUT STEPS` mode dispatches the runtime
command queue and rejects any step that does not move one cell forward.
The regression checks eleven raster digests, including the entrance. The
next two emulator clicks left the party at (9,10), and both captured
screenshots matched step 10. The probe rejects requests for steps 11 and 12
without writing output, so the test checks the rejection rather than
asserting a raster for those blocked requests.
The diagnostic does not advance the game clock or reproduce input cooldowns.

## F31E front-door pose at (17,6) east

The captured natural Tsugaru route reached map 0 position (17,6) facing
east. Cropping the 2x viewport to (0,106)-(448,378) and reducing it to
224x136 matched the canonical indexed capture at all 30,464 pixels.
The Modern 1920x1080 pose was reviewed against the same capture. The
jamb joints and button broadly align, while the central boss, rounded
rivets, brown background and stronger shading remain Modern
interpretations. This comparison does not establish pixel parity for
Modern. Keep the captures outside the repository.

## F31E corridor poses beyond the prison entrance

From the entrance at (9,0) facing south, move forward six squares,
turn left, move forward three, turn right, move forward one, turn
left, move forward two, turn right, then move forward two. Paused
RAM at offset 0x90306 verified (12,6) east, (12,7) south, (14,7)
east, (14,8) south and (14,9) south.

The F31E native exports matched the Tsugaru screen captures at all
152,320 logical pixels, with zero nonuniform scaled blocks. The
registered route viewport test retains the five raster digests and
recreates the poses using camera overrides. It does not replay the
movement timing or establish Modern shading parity. Captures and RAM
dumps remain private.

## Slogar and the Rockpile stairs

The original F31 prison starts on map 0 at (9,0) facing south. Its
creature groups are all on map 1. The F31E run restored a paused Tsugaru
state at the prison entrance. Both native runs started through the Game
menu and C200 entrance with the original F31E or F31J archive.

1. Move forward six times, strafe left three times, move forward once,
   strafe left twice, back up once and strafe left three times. Turn left
   to face the portcullis at (17,6) east.
2. Back up three times, strafe left three times, advance twice and strafe
   left once. Click the portrait at (16,2) east and choose Resurrect.
3. With Slogar as leader, strafe right once, back up twice, strafe right
   three times and advance three times. Click the wall button at (17,6)
   east and wait for the door to rise.
4. Advance twice to (19,6) east. Strafe right onto the stairs. The party
   arrives on map 1 at (18,4) south facing group 0x1007 at (18,5).

The F31E emulator screenshots and RAM dumps used one paused checkpoint
after each movement, turn, portrait click, resurrection, button click and
door wait. An exploratory button click and blocked moves before recruitment
did not change the pose and were excluded. All 42 direction/X/Y triples matched
both M11 replays. The replays waited for movement gates, used 20 idle ticks
for the door and left combat to the runtime. No group, position or attack
was injected. Emulator timing and native tick numbers are independent.

The private Modern probe drew the central 640 by 400 GL viewport from the
M11 runtime with live dungeon registers at the door, mirror, door activation,
wait, two advances, descent and each of 20 subsequent idle ticks. This
checks rendering of natural runtime states independently of full-screen
HUD and overlay composition. The original capture showed red attack arcs
in darkness. Draw acceptance alone cannot establish their visibility.

### Wide mirror check

Replay the same route through the wide GL viewport with shared PBR maps
and HDR lighting. At (17,6) east the door button is visible on the right.
At (16,2) east the original shows Slogar inside the cyan mirror. Check
the portrait before clicking and the empty frame after resurrection at
the same pose. The previous renderer showed the empty frame both times.

In F31E and F31J the portrait was the only change among 26 matched wide
frames. The additional post-resurrection frame matched the previous empty
mirror exactly. The face looked slightly brighter than in Tsugaru. This
comparison covers the dungeon viewport independently of the HUD.

### Wide message area check

Draw M11's 320 by 200 indexed game page at the first door, Slogar's
mirror, after resurrection, on activating the door and on reaching the
stairs. Present each through the wide SDL path at 960 by 540. The
English instruction about saving the game crosses column 224. Moving
the last 96 columns to the right panel used to insert a 96-display-pixel
gap in the line at this resolution.

With shared PBR maps and HDR lighting, all five English frames matched
the page's bottom 31 rows across the entire 864 by 84 message strip.
Use source x = floor(x × 320 / 864) and y = 169 + floor(y × 31 / 84)
relative to the strip. The Japanese frames were unchanged. The initial
standalone probe lacked the Towns font, so those blank indexed pages
could establish only that the layout change left F31J unchanged.

### Japanese message visibility

Start Tsugaru from the original disc, select the Japanese game and enter
the prison. Follow the route above through Slogar's resurrection. For the
native replay, supply the local Towns font through
`FIRESTAFF_FMTOWNS_FONT_ROM` if no font host is already bound. The F31J
glyph resolver leaves unavailable Japanese glyphs black. A fast replay
can retain the opening instructions all the way to the mirror. To check
the expired state, wait 75 native idle ticks before the final left strafe
to (17,6). The message timer is 70 ticks. No timer or party state was
written directly.

All 28 direction/X/Y samples through resurrection agreed between the
Japanese emulator and native replays. In the 640 by 480 Tsugaru captures,
sample every second pixel from (0,374) to recover C015 at (0,167) in
the 320 by 200 page. The 224 by 33 glyph masks matched at four points.

| Map 0 pose | C015 result | Lit pixels |
| --- | --- | ---: |
| (9,6) south | Two instruction rows | 1,275 |
| (17,6) east | Expired | 0 |
| (16,2) east | Expired before portrait selection | 0 |
| (16,2) east | Slogar resurrected | 441 |

The white instruction pixels matched exactly. Resurrection green was
219 on the native page and 221 in Tsugaru. At 960 by 540 the entire
605 by 89 message strip at (0,451) matched nearest scaling of the native
page in all four SDL readbacks. This compares visible and expired states
without asserting that either replay reached them at the same time.

### Landing visibility check

The original F31E attack capture contained red arcs. Before the landing
change the accepted LIGHT5 attack and rest frames were identical. A
private flat-floor diagnostic isolated the upward steps as the occluder.
The final renderer keeps the floor and ceiling and places the treads and
risers along the two edges. G114 and the C696 zone origins agreed across
both editions.

In each native replay, count pixels with red more than 20 above green
in the unmodified 640 by 400 readback. The count was zero at tick 68,
4,112 at tick 70 with attacks on both sides, 2,056 at tick 74 with one
remaining attack and zero at tick 87. The six pre-descent samples stayed
byte-identical. These are local RadeonSI observations, not portable pixel
thresholds. Visual review confirmed the opening and both attacks. The
Modern arcs are thinner and less branched, with weaker amber highlights.
The brighter landing also showed side seams. The probe did not measure
real-time presentation or align combat timing with Tsugaru.

### Rockpile horizon at D4

At map 1 (18,4) south, the three central lanes are open through D3.
In both F31E and F31J the squares at (17,8), (18,8) and (19,8) are
walls with raw value 0x00. They are four squares ahead (D4).
ReDMCSB `DUNVIEW.C` F0128 lines 8468–8477 calls F0115 for the D4
contents. The square drawing sequence starts at D3 on lines 8478–8499.
The wide mesh emits zero wall faces for those D4 squares. The isolated
narrow mesh emits four per square, making masonry visible above the
Rockpiles in the older preview.

To check the horizon, sample the F31E 224 by 136 viewport from the
640 by 480 Tsugaru capture at (0,106) with a two-pixel stride on both
axes. Compare the central strip above the Rockpiles. For Modern, scale
by the image height divided by 136, center horizontally and round each
edge to the nearest pixel. The table uses inclusive coordinates. Count
a pixel as black only when all three RGB channels are zero.

| Capture | Columns | Rows | Black pixels / samples |
| --- | --- | --- | ---: |
| Tsugaru arrival during attack | 72–151 | 30–51 | 1,760 / 1,760 |
| Tsugaru later at rest | 72–151 | 30–51 | 1,760 / 1,760 |
| Wide SDL with PBR and HDR lighting, 960 by 540 | 321–638 | 119–205 | 27,666 / 27,666 |
| Earlier narrow preview, 1792 by 1088 | 576–1215 | 240–415 | 0 / 112,640 |

Use the wide presentation path when reviewing this horizon. The narrow
preview remains useful for stair and creature detail. These samples
check the distant wall at one pose independently of attack timing.

### Shared materials and stair edge coverage

The first manual route build used source materials. For a build without
a compiled source directory, set the following overrides from the project
root before opening the viewport.

```sh
export FIRESTAFF_CSB_PBR_DIR="$PWD/assets-v2/environment/shared-dungeon-pbr-v1/maps"
export FIRESTAFF_CSB_HDRI="$PWD/assets-v2/environment/shared-dungeon-hdri-v1/dungeon-light.pfm"
```

On the second run the PFM loader succeeded. All three texture arrays
passed `glIsTexture` and the scene shader's `shared_enabled` uniform was
one during the environment pass in all 27 draws per edition. Both native
replays retained the 42 recorded poses and the LIGHT5 attack counts.

To check the stair silhouette, decode G114 with index 10 transparent
as in F0104/F0105. Reflect its right copy and sample both at pixel
centers with the native vertical scale and symmetric horizontal crop.
The masks were identical in F31E and F31J. For the English arrival
at tick 67, compare the 640 by 400 readback against a diagnostic run
with just the floor and ceiling on the landing. Count a pixel as
covered if any RGB channel changed by more than 30. The intersection
over union with the original stair mask rose from 0.51 to 0.93 after
tapering the edges. This measures the footprint, with small differences
from shading and threshold choice. The three steps approximate the
outline and the middle band remains slightly heavy.

## Current prison entrance comparison

The Modern pose probe was rebuilt and rendered at level 0 (9,0), south,
at 896x544. The existing F31E Tsugaru entrance capture was cropped to
(0,106)-(448,378) and doubled with nearest-neighbor sampling for review.
The comparison uses the same camera placement. The probe does not advance
the game clock.

In the left-wall crop (0,60)-(120,350), mean RGB was 165.44/165.44/165.44
for the original and 198.47/197.18/196.11 for Modern. The ceiling crop
(300,0)-(550,60) measured 163.52/163.52/163.52 and
147.16/147.24/147.51. The floor crop (300,400)-(550,530) measured
166.74/166.74/166.74 and 142.95/141.18/138.66. These are display-space
averages of different rendering styles. They identify remaining lighting
and material differences and do not establish frame-by-frame parity.
Keep the captures and comparison outside Git.

Palette logs are read sequentially. Every `16-Color Palette` header must
be followed by complete Page0 and Page1 lines. A truncated dump is rejected
even if later dumps could make the total count appear correct. This keeps
palette entries aligned with the declared frames.

The English and Japanese 30-pose routes were also re-rendered from the
original local FM Towns archive with `--new-game` and the pose-confirmed
probe. Each edition matched all 913,920 viewport pixels, with no
nonuniform capture blocks. The probe sets camera poses without advancing
the game clock.

## F31 recruited portcullis and stair progression

The original F31E/J new-game handoff regression now recruits DEMA and
rejoins the documented map-0 route to (17,6) east. It publishes the next
F0128 frame before clicking the source C05 zone, waits for C10 to open
the portcullis, then walks through and takes the stair to map 1 (18,4)
south. This verifies the live M11 input, runtime door event and map
handoff together using the original media. The documented Tsugaru route
uses Slogar, so this test does not claim matching encounter timing,
combat outcomes or full-frame parity after recruitment.

## F31E and F31J turn and blocked-movement comparison

Fresh Tsugaru new-game routes in both languages used forward, forward,
right turn, forward, forward, left turn, forward and backward. The nine
captured poses per edition were checked against the edition's RAM
direction and coordinates. The first six commands changed the pose
through (9,0) south, (9,1) south, (9,2) south, (9,2) west, (8,2) west,
(7,2) west and (7,2) south. The last forward and backward attempts left
the emulator at (7,2) south.

The native probe replayed the commands from the original FM Towns
archive. Its viewport matched all 274,176 sampled pixels per edition,
with zero nonuniform scaled blocks. The observation route also dispatched
both wall-blocked commands and checked that the native pose remained
unchanged. This does not establish movement timing or other rejection
causes. Captures and RAM dumps remain private.

For a new-game route, the observation mode accepts a blocked movement
only when the destination is an in-bounds wall and the processed command
leaves the party in its original pose. The strict route still rejects
blocked moves.

```sh
build/csb_fmtowns_save_viewport ja "$CSB_ARCHIVE" --route-observe \
  "$PRIVATE/observed.idx" FFRFFLFB
```

## Repeated turns and revisited poses

Fresh F31E and F31J Tsugaru routes repeated the same short corridor
segment with alternating turns. The command sequence was
`FFRFRRFRRFRRFL`. Each edition captured the start and all 14 command
results. RAM coordinates and direction were checked against the native
route before comparing the viewport. All 456,960 sampled pixels per
edition matched, with no nonuniform scaled blocks.

The repeated positions exercise returning to previously viewed
directions. The native probe does not advance the game clock, and
these captures do not establish animation or input latency parity.

## F31E and F31J new-game sidesteps

The sequence `FFRrlFBrl` used the original on-screen sidestep
buttons in Tsugaru. Ten RAM-confirmed captures per edition included
both sidestep directions, a forward step and a backward step. The
route comparison tool matched all 304,640 viewport pixels per edition
with no nonuniform scaled blocks. The probe does not simulate the
elapsed time between inputs.

## Controlled Slime Devil comparison

The fixture also supports the original C01 on map 5. Use a new output
file and the matching language executable.

```sh
"$BUILD/csb_tsugaru_pose_fixture" --slime "$ORIGINAL_MINI" "$PRIVATE/slime.dat"
python3 tools/csb_fmtowns_save_disk.py --template "$EMPTY_TSUGARU_DISK" \
  --save "$PRIVATE/slime.dat" --output "$PRIVATE/slime.img"
```

Load Resume and confirm the party at (10,15) south on map 5 before
capturing. The F31E RAM pose is at 0x90306 and F31J at 0x904E6.
The original C01 group 0x1092 is at (10,16) in both MINI files.
The fixture clears active owners from the previous map and sets light
to 99 without altering the dungeon records.

G588 has a 53 by 64 source rectangle. Its green pixels occupy a
102 by 128 region in both doubled viewport captures. With the tested
crop origins (0,106) for F31E and (0,102) for F31J, the bounds were
(172,94)-(273,221) and (174,98)-(275,225) respectively. Both captures
contained 8,272 green pixels under the same RGB threshold. The wall-fit
projection has independent horizontal and vertical focal scales.
For the centered C01 copy, the Modern fit compensates for their
160:111 ratio and fits the D1C floor contact and height to the source
rectangle. The depth offset is an approximation of the bitmap placement,
not a change to the game position. Normals use the inverse transpose
of the scale.

The original MINI GL test checks green bounds in both editions and
retains the Black Flame and Dragon checks. The fixed bounds at 640 by
400 were (245,138)-(394,325) on software GL and (245,138)-(394,325)
on the local AMD GPU. The controlled source view and the projection
fit do not establish exact geometry or animation. Other depths,
off-centre groups, occlusion and natural movement still need visual
comparison. Captures and RAM dumps remain private.

In both controlled captures the unobstructed wall crop (80,45)-(140,110)
has mean RGB 97.69/97.69/97.69. The original MINI GL test maps this crop
to its output size. The source-light-scaled front-wall fill measured
100.11 on the local AMD GPU, compared with 64.55 before the change.
This is a display-space comparison of a single wall crop. The fill is
a Modern approximation and needs further depth and light-row review.

The map-5 floor crops (80,180)-(140,215) and (80,250)-(140,270)
measured 152.2 and 179.9 in the source. With the distant floor fill,
the AMD render measured 143.29 and 175.13. The original MINI GL test
also checks the darkest palette row. The fill is a Modern estimate
for the source's view-wide light, with the same treatment on stair
treads. A separate entrance view retained a brighter near-floor crop.

## Front down stair at D1C

The original MINI has square 0x68 at map 0 (12,2). To reproduce the
controlled south-facing view from (12,1), create a private save and wrap
it in a private copy of the original disc image.

```sh
"$BUILD/csb_tsugaru_pose_fixture" --stair "$ORIGINAL_MINI" "$PRIVATE/stair.dat"
python3 tools/csb_fmtowns_save_disk.py --template "$EMPTY_TSUGARU_DISK" \
  --save "$PRIVATE/stair.dat" --output "$PRIVATE/stair.img"
```

In the Tsugaru viewport, G120 is placed at native (35,17). The original
MINI GL test decodes its brown indices 3 and 5 and compares them with the
Modern timber near the projected source positions. It also checks the
lower stair crop. The source image and captures remain local.

The Modern stair is a perspective fit to the painted D1C view. The
raised bands do not represent the lower level's physical elevation.
Compare movement and the other stair views separately.

For the D2C comparison, use `--stair-d2` with a new output file.
Resume at map 0 (12,0) facing south. G118 is placed at native (63,24)
in the F31E capture. The decoded nontransparent pixels matched the
capture at that offset. The GL test checks the brown rail samples at
both D1C and D2C, including a 32:9 viewport. Keep the captures private.

## December 29 Red Dragon matched facing

Fresh F31E and F31J Tsugaru captures used the controlled Dragon MINI
fixture at magical light 99. RAM confirmed E (direction 0, X 6, Y 19,
map 9) at 0x90306 and J (direction 1, X 3, Y 18, map 9) at 0x904E6.
The Modern comparison used the same MINI map, the source mirror bit
0x40 and the F0093 row 0 palette. The GL frame was 1344 × 816.

At the normalized 448 × 272 viewport, a red-threshold bounding box was
(110,52)–(333,233) in the source and (109,73)–(342,223) in Modern E.
Modern J measured (109,73)–(344,222). The threshold depends on color
and dithering, so these bounds are indicative. The facing and yellow
eye agree broadly. Modern has brighter claws, more exposed teeth, a
lower head and more scale relief. The controlled save does not establish
natural encounter timing or pixel parity. Keep the captures and RAM
receipts in the private build directory.

## Controlled Dragon animation samples

At commit 7aad1f0f77, a fresh F31E/F31J Tsugaru replay loaded the
controlled map 9 save. RAM confirmed the same party pose as above in
each edition. A separate six-frame F31E sample kept the party at
(0, 6, 19, 9). The first frames repeated the resting sprite, then
the reflected front and open-mouth attack appeared. These samples
were captured by pausing and resuming the emulator, so their spacing
does not measure original animation timing.

A separately rendered Modern MINI used the same edition and party
coordinates with the corresponding front and attack aspects. The
source attack opens the jaw substantially. The Modern attack also
opens the jaw, although its tongue is brighter and its outer claws
spread farther than in the source. The Modern walls and lighting
differ from map 9, so this is a creature comparison only. The mirrored
rest sample was not matched to a reflected Modern render. Natural
encounter timing and continuous motion still need verification.

Keep screenshots, RAM and render buffers in the private review
directory. Record their hashes and the tested commit alongside the
capture receipt. Do not commit the game media or emulator ROMs.
