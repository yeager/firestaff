# Read-only PC34 door bitmap binding

`dm1_modern_door_bitmap_capture` copies a single source square's D1, D2, and
D3 front-door indexed GRAPHICS.DAT bitmaps, optional ordinary ornament bitmap,
and the selected 16-color dungeon RGB palette. Its source IDs come from
`Dm1ModernSourceDoor`, populated from DoorThing.Type and Map.DoorSet0/1.
The caller supplies the current map's F0173 local-to-global door ornament
table; absent or invalid translation rejects the entire capture. The snapshot
owns its bytes and survives asset-loader shutdown. Each capture is atomic and
bounded to 262144 pixels per bitmap.

The original-media oracle test loads the installed PC34 GRAPHICS.DAT and
compares every captured panel byte and map0's ornament 448 byte to the
decoder's original indexed slots. The map0 F0173 ordinal 1 maps to global 7,
as observed in the live PC34 game view at door square (1,2). It also checks
the active VGA palette and lifetime after loader shutdown.

With `FIRESTAFF_DM1_MODERN_DOOR_BITMAP_RECEIPT=1`, the live Modern host copies
the authenticated current-map F0173 table, captures each source door square,
logs panel/ornament IDs, palette level and a diagnostic indexed-pixel digest,
then releases the copied bitmap. Original PC34 map0 yielded:

```
door (1,2): raw 9c; panel 248,247,246; ornament ordinal 1 -> global 7,
            graphic 448; palette 0; digest b64c3b5f3dda6943
door (5,9): raw 94; panel 248,247,246; no ornament; palette 0
door (1,14): raw 9c; panel 251,250,249; no ornament; palette 0
```

The receipt is opt-in diagnostics only and does not change presentation.
At map0 party (1,3,N), the 640×400 presented screenshot with the receipt flag
matched the prior Modern CPU screenshot byte for byte after RGB decode. The
flag is off by default. The logged digest covers raw indexed bitmap pixels;
the palette level is logged separately.

## Fixture-only GPU panel study

`dm1_modern_door_bitmap_bind_panel_preview` converts one chosen D1/D2/D3
indexed panel to caller-owned RGBA using the captured source palette. It binds
the image to reserved material layer 15 for one explicit door cell. Only a
fixture sets `panelPreviewMaterialId`; the host leaves it zero. The GPU maps
the source image top row to the top of the door slab. The study skips the
generic geometric bolt overlays because the original bitmap already carries
them. It retains the frame and physical depth.

The hidden OpenGL fixture uses original map0 door (5,9), an ornament-free
Type0 panel: D1 graphic 248 (96×88), D2 247 (64×61), D3 246 (44×38).
All three render into 70,200 material-15 pixels at 448×272 and have distinct
HDR means. On the local hidden GL fixture, three uploads plus renders took
66.3 ms total; 16 warm D3 renders averaged 1.41 ms each. Diagnostic images
can be written under a caller-selected scratch
directory with `FIRESTAFF_DM1_DOOR_PANEL_PREVIEW_DIR`. The original indexed
pattern and vertical orientation are visible in the GPU panel. The physically
lit result is darker than the palette-mapped source art, so this is not a
classic appearance match. The current 64×64 material upload also downsamples
the source panel and prefilters the environment at each upload. This path is
not suitable for per-frame live binding.

## Ornament and special mask fixture

The original map0 (1,2) Type0 panel selects ornament ordinal 1, which F0173
maps to global 7 / graphic 448. The fixture composites it using the same
F0109/F0129 fixed-point sample phase, depth palette remap and transparent
color 9 as the classic M11 renderer. It then applies the F0111 whole-bitmap
horizontal/vertical flip, followed by optional original graphics 440
(Thieves Eye) and 439 (destroyed) masks. Mask assets are captured explicitly
and owned after the decoder shuts down; ordinary door captures do not require
them. The real closed door has neither special mask active. Its unmasked
composite is the black double door visible in the classic PC34 screenshot,
and the hidden GL fixture presents the same panel motif in the geometric
stone frame. The indexed fixture checks 8,284 source pixels changed by the
ordinary ornament, all coordinates of a two-axis flip, and 5,532 additional
pixels affected by the two special masks.

The original map0 (1,14) Type1 panel uses graphics 251/250/249 and vertical
travel. A fully closed panel renders with the Type1 source image in the
hidden GL fixture. The fixture maps authenticated PC34 C696/F0635 clipped
spans for states 1–3 onto the door plane: one vertical strip for Type1 and
two horizontally separated strips for Type0. The native source coordinates
choose the visible world rectangle and UV crop. State 0 draws only the frame.
In the 448×272 hidden GL study, Type1 D1 material coverage rises 19,205 →
38,647 → 58,089 → 70,200 pixels from states 1–4; the original ornamented
Type0 D1 split study at map0 (1,2) rises 18,200 → 35,620 → 53,300 →
70,200. The earlier
ornament-free Type0 panel at map0 (5,9) is vertically moving and is only
used for closed D1/D2/D3 image selection. D3 split states now render source
spans inside the 44×38 bitmap; states 1/2/3 cover
14,300/33,540/52,780 material pixels. These are source-record geometry
checks, not PC34 raster parity.

D3 split states 1–3 previously failed closed in the legacy fixture: G0180
asks for a 40-pixel source slice,
while original PC34 G246 decodes to 44×38. This mismatch exposed the
platform mix rather than missing padding. ReDMCSB `DUNVIEW.C:4218–4337`
uses G0180 only under `MEDIA009`; PC34 I34E selects `C3730` plus state and
uses `COORD.C F0635` to clip the native bitmap against the authenticated
C696 layout zone. `MEMORY.C F0616` copies the native bitmap's four-byte
width/height header into the temporary surface. `DUNVIEW.C F0791` then
passes the clipped zone and source offsets to `F0132_VIDEO_Blit`. Its source width/height come from the copied native
bitmap, not a padded 40-pixel frame. No PC34 D3 split sample reaches row 40
by the G0180 route. The read-only
[`dm1_pc34_door_zone_receipt.py`](../../scripts/probes/dm1_pc34_door_zone_receipt.py)
checks the SHA-256 of the installed original PC34 English GRAPHICS.DAT, parses
item 696 at offset `0x47a6f`, and resolves the bounded D3C chain
`3730..3739 → 132 → 126 → 4 → 3` against the native 44×38 panel. Parent
zone 126 is 44×40, while the actual bitmap is 44×38. F0635 intersects those
two bounds; it does not read or synthesize two more source rows. The original
records for D3C are base `(type1,parent132,x0,y1)`, vertical states
`(type4,parent132,x0,y10/20/30)`, first split half
`(type2,parent132,x6/12/18,y0)`, and second split half
`(type1,parent132,x42/36/30,y0)`. Parent 132 places the 44×40 zone at
viewport `(90,29)`.

For source state 1, the read-only F0635 derivation returns first-half
destination `(90,29,7,38)` from source `(37,0)` and second-half destination
`(132,29,2,38)` from source `(0,0)`. State 2 gives widths 13/8, and state 3
gives 19/14. Vertical state 1 clips to destination `(90,29,44,11)` from
source Y27; states 2/3 are 21/31 rows from source Y17/Y7. These are native
224×136 viewport coordinates. The script asserts all source spans remain
inside 44×38. This is a source-record/F0635 receipt, not a DOSBox image
comparison. No original emulator partial-door pose has yet been independently
captured with its source state/tick, so the live GPU door gate remains closed.
The [prior pinned PCRECOMP probe](../reference/pcrecomp_dm1_pc34_original_probe.md)
unpacked original PC34 `FIRES`, but did not identify F0111/F0635 machine-code addresses or a
door-state trace. It cannot independently validate a clip coordinate yet.

F0115 rear/front Thing ordering remains unimplemented. ReDMCSB DUNVIEW.C
F0676/F0677 draws floor ornament, F0115 pass1 (`0x0128` rear cells), F0111
door, then F0115 pass2 (`0x0349` front cells). Firestaff's classic scheduler
keeps that order in `m11_dm1_f0128_dispatch_door_pass1_square` and the
foreground phase. The geometric scene currently carries primitives without
source pass or source clipping metadata; ordinary depth testing alone cannot
reproduce the source order for all objects. The live GPU door gate remains
closed. ReDMCSB DUNVIEW.C F0111 and DUNGEON.C
F0173/F0174 own those source decisions; `src/engine/m11_game_view.c` uses
the same helpers in `m11_dm1_door_panel_graphic` and
`m11_dm1_door_ornament_info`.

## Original PC34 D1C partial-door pixel receipt

A controlled original-media route recruited CHANI from the Hall mirror and
stepped onto the Hall pressure plate. The Firestaff source runtime recorded
map0 door `(5,9)` raw `0x93`, `0x92`, `0x91`, `0x90` at ticks 288–291, which
are states 3, 2, 1, 0. Turning left during the first partial state produced
party `(6,9,W)` at tick 288, raw `0x93`. This diagnostic used the original
PC34 archive and public movement/click input. An unrelated D3 floor-plate
visual assertion in the existing monster test was bypassed only for the
temporary trace; its source file was restored. The normal test remains
unchanged.

The same input sequence ran in local DOSBox-X 2026.08.02. Its first
partial-door frame showed the D1C vertical grate; the next distinct frame
showed the shorter panel, then a fully open frame. The emulator's internal
tick was not read, so state assignment comes from source-panel pixel matching
and the controlled Firestaff raw-square receipt. Original D1 graphic 248
(96×88), clipped through authenticated C696/F0635, matched **3,339/3,339**
opaque source pixels in the first partial frame (state 3) and
**1,015/1,015** in the shorter frame (state 1). The state-1 to open change
occupied exactly screen rectangle `(64,48)–(159,70)`, the 96×23 C696 span.
The local [pixel comparison probe](../../scripts/probes/dm1_pc34_partial_emulator_pixels.py)
reproduces these counts from caller-provided private captures. It requires
Pillow; no original frames or panel pixels are committed.

At the same tick-288 `(6,9,W)` pose, the existing classic indexed frame,
expanded with the original LIGHT0 VGA palette, differed from the DOSBox-X
frame at **0/30,464 viewport pixels**. This D1C vertical partial case needs
no classic renderer change. Full-frame differences were 219 pixels outside
the viewport, so this is a viewport receipt. Private diagnostics remain
under `.codex-scratch/pc34-partial-emulator2`, `pc34-partial-source`, and
`classic-partial.pgm`; SHA-256 values for the three emulator frames are
`25b354d2b1f8e5ef72057aa6507ffc01ef0796ba65224ce44e117d2cf4bcf755`,
`3e542f1b30cbfe1525a86033e99ac400418fd658cbb57aca3187312e1f9ad46f`,
and `eb4fb03798ebeaccf59b881aa005c16ac035c6277b34c05a885def9e33528ef5`.
The DOSBox capture script's multi-frame health gate flagged the last open
frame as a duplicate of its predecessor; those frames are intentionally
treated as one stable open state. The first partial and shorter frames are
distinct.

The `(5,9)` door square has only Door Thing `0x0099` (type 0, cell 0).
F0115 pass 1 and pass 2 therefore have no source object on that square to
reorder. The scheduler did execute its pass-1, panel and foreground phases,
but this pose does not validate rear/front Thing overlap. D3 split doors and
doors with rear/front Things still require independent original-media
receipts; the live GPU door gate remains closed.

A read-only census through `F0511_DUNGEON_GetSquareFirstThing_Compat` and
the decoded Door `next` links found 170 door squares across the original
PC34 dungeon, with no following Thing on a door square. Map0 has three
doors: `(1,2)` raw `0x9c`, Type0 split, ornament ordinal 1, no button;
`(5,9)` raw `0x94`, Type0 vertical, no button/ornament; and `(1,14)` raw
`0x9c`, Type1 vertical, button 1. This census narrows the F0115 overlap
question to things on adjacent visible squares and their source pass order;
it does not establish a D3 split partial-door pixel receipt. The census
used a temporary diagnostic in the original-media door test and its source
file was restored.

The map0 split door `(1,2)` has a specific public-input route constraint.
Original sensor Thing `0x0e12` at party square `(1,3)` is floor type 8,
data 27, effect SET, target `(1,2)`. ReDMCSB `MOVESENS.C F0276:1710–1714`
triggers that sensor only when the party possesses object type 27; `DEFS.H`
names type 27 as the Firestaff. The original door Thing `0x006b` is split,
ornament ordinal 1, and has no button. The initial Hall route therefore
cannot open it. A search of local original PC34 saves found none carrying a
verified Firestaff near map0 start. The reachable split doors on maps 1–2
also have no direct button and require separate source routes. The focused
original-media door test now pins the map0 door and possession sensor
metadata. A D3 split emulator capture remains open; no state or artwork is
fabricated to satisfy it.

A read-only census found 20 split doors in the original PC34 dungeon. Only
four have a door button: map4 `(4,25)`, map8 `(7,12)`, and map10 `(10,27)`
and `(20,27)`. None is on maps 0–2. The nearest alternate public-input
candidate is map1 `(18,18)`, which has a floor-party sensor at `(19,17)`
(Thing `0x0c34`, type 3, effect 1) and another sensor at `(20,18)`; no
validated input route from the map1 entrance `(6,0)` to this pressure plate
is currently available. The other map1 split doors use wall/object sensors
at `(17,20)`, `(24,11)`, and `(30,8)`, also without captured routes. This
census identifies candidates but does not establish a D3 split emulator
pose. Temporary census instrumentation was removed after inspection.

A read-only map1 topology check starts at the proven first-dungeon arrival
`(6,0)` and targets the pressure plate `(19,17)`. Treating only corridor,
stairs, doors, fake walls and teleporter cells as traversable leaves that
plate disconnected; a purely geometric shortest path appears only when a
pit is also allowed. That permissive path is 148 cell steps and crosses
multiple door cells, a teleporter and the pit at `(24,5)`. It is not a
valid gameplay route because the pit and teleporter have source behavior
beyond grid adjacency. The other map1 split doors at `(18,20)`, `(25,11)`
and `(31,8)` are likewise beyond this unresolved section; map2 `(31,25)`
is deeper still. There is therefore no validated short original PC34
public-input D3 split pose in maps 0–2. The D3 split emulator capture stays
open, without interpreting a permissive grid path as a playable route.

## D1 vertical GPU material lighting boundary

The optional hidden-GL source panel fixture is a physically lit material
preview, and its rendered door is visibly darker and cooler than the
original LIGHT0 indexed palette. A local 448×272 closed Type0 G248 study
sampled the geometry-projected source gray `(146,146,146)` texels; their
displayed GPU median was approximately `(34,41,53)` across 2,449 in-frame
samples. Source dark gray `(73,73,73)` yielded about `(24,28,36)` across
862 samples. These are diagnostic correspondences through a downsampled
64×64 upload and perspective projection, not a same-pose pixel parity
metric. The local [lighting sample probe](../../scripts/probes/dm1_modern_door_lighting_sample.py)
recomputes them from the fixture's private source and GPU PPMs. The same
fixture now exercises the authenticated D1 vertical partial states: state 3
draws 30,615 material samples at 448×272. With `--state3`, source gray
`(146,146,146)` maps to displayed median `(34,41,53)` across 2,147
projected samples. The source panel contains transparent color 10; those
pixels show the underlying geometric scene and were excluded. The shader converts
source sRGB to linear, applies its current directional/point/environment
PBR lighting, then the fixture applies ACES-like tone mapping. That path
does not preserve the indexed LIGHT0 output by design. A reviewed material
lighting target and same-pose geometric projection check would be needed
before changing exposure or claiming visual parity. The live GPU door gate
remains closed.
