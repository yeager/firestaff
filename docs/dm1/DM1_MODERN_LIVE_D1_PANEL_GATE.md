# Optional original PC34 D1 vertical panel binding

`FIRESTAFF_DM1_MODERN_GPU_D1_PANEL=1` permits one live Modern GPU door
candidate only when `FIRESTAFF_DM1_MODERN_3D=1` and
`FIRESTAFF_DM1_MODERN_GPU=1` are also set. The admitted state is original
PC34 map0 party `(6,9,W)`, source door `(5,9)` raw square `0x93`, vertical
travel state 3, at D1. Other partial and closed doors retain their existing
classic or CPU presentation. The default is unchanged.

The host copies G248/G247/G246 and the LIGHT0 palette through
`dm1_modern_door_bitmap_capture`, verifies source door metadata and the
decoded-image-plus-palette digest `6410821d1c927f54`, and converts G248 to
caller-owned RGBA. Source transparent index 10 becomes alpha zero. The
GL backend refreshes its native 96×88 panel texture independently of the
material/HDRI cache; unchanged RGBA is reused, changed RGBA uploads before
render. The snapshot and RGBA are freed after synchronous rendering. Any
capture, digest, bind, or GPU failure returns to classic presentation for
this partial state. No gameplay or source state is modified. The digest is
an integrity check for this one original-media study, not an art approval.

The authenticated DOSBox-X tick-288 D1 state-3 panel has 3,339 opaque
source pixels. Firestaff classic matched the same DOSBox viewport at all
30,464 pixels in the prior original-media receipt. The hidden GL fixture
at the same party cell/facing reproduces the doubled C696 panel mask at
13,356/13,356 pixels with no false positives or negatives. The GPU's
physically lit panel differs from the original palette: RGB MAE is
39.41/255 over those panel pixels, and the sparse fixture's full viewport
MAE is 62.12/255. These comparisons use the locally captured original
frame and source panel; neither is committed.

The focused original-media bitmap and hidden GL tests assert admission,
tamper rejection, source alpha mask, same-pose UV projection, and a
same-revision texture refresh. The hidden offscreen fixture measured
2.579 ms per warm 448×272 D1 render plus HDR/depth/normal/material
readback over 16 frames. This timing excludes host HUD composition and
actual route input.

## Live original-media gate receipt

A normal V2.2 host replay followed the repository's PC34 public keypad route
to the Hall mirror, recruited the original champion, and walked onto the
Hall plate. At map0 party `(6,9,W)` the source door advanced through raw
`0x93`, `0x92`, `0x91`, and `0x90`; the first three states appeared for one
source render attempt each. With all three Modern/GPU/D1 flags enabled,
the committed host still returned to classic at raw `0x93`. Its broad
prefilter visits the inactive teleporter `(1,3)` raw `0xb0`, five squares
forward and six aside, and rejects Sensor Thing `0x0e14`. Even if that
far cell is excluded, primitive extraction visits a far TextString Thing
`0x081f` at `(1,4)`, and GPU eligibility visits the far closed door
`(1,14)`. ReDMCSB `DUNVIEW.C` F0118's source viewport draws D1–D3;
these cells are outside that source view. No visibility-bound change was
committed because the full surrounding artwork still differs materially.

A temporary diagnostic bound, applied only at that exact raw-`0x93` pose
to the three host scans, produced a live 640×400 GPU frame. Its material-15
mask was **13,356/13,356** against the original G248/C696 doubled D1
state-3 mask, with zero false positives and false negatives. The same-tick
source EPX frame and GPU frame had **zero differing pixels outside the
448×272 viewport**. Inside the viewport, GPU versus source EPX RGB MAE
was **64.30/255**; over the panel rectangle it was **37.81/255**. Source
EPX versus nearest-doubled DOSBox viewport MAE was **2.36/255**, reflecting
the different scale filter. The opt-in GPU scene has the correct panel
silhouette but a different stone surround, lighting, floor, and ceiling.

The diagnostic measured **9.798 ms** for the second raw-`0x93` full frame,
including Modern render, composition, and present. Cold entries across
runs measured **62–336 ms** as the offscreen GL context/materials were
prepared and system load varied. These are local offscreen timings, not
steady live-frame guarantees. The temporary source-view bound and capture
code were restored after the receipt. The committed gate continues to
fail closed at this original pose, and adjacent raw `0x92`/`0x91` partial
states retain classic presentation. Private original, source, and GPU
frames remain under `.codex-scratch` and are not committed.

## Surround and floor attribution

The same captured source EPX and diagnostic GPU frames were compared in
fixed 640×400 presentation coordinates. RGB mean absolute error per channel
is shown below; the overlapping panel rectangle includes its stone gaps.

| Viewport region (x0,y0,x1,y1) | RGB MAE /255 |
| --- | ---: |
| Panel rectangle (130,92,318,234) | 38.31 |
| Upper surround (0,66,448,92) | 92.00 |
| Left surround (0,92,130,234) | 89.01 |
| Right surround (318,92,448,234) | 53.56 |
| Floor band (0,234,448,338) | 66.73 |

The source panel's exact 13,356-pixel mask confirms its C696/F0635
projection. The original source viewport uses grayscale indexed stone and
floor graphics, while the optional GPU scene uses warm procedural PBR
materials with direction-dependent lighting. Its left-facing stone is
especially dark. These differences dominate the surround error; RGB MAE
does not identify a geometric offset. Source-authored wall faces also vary
with view depth and lateral position (`dm1_v22_shapes.c`, PC34 graphics
93–107), whereas this geometric scene assigns a single wall material to
each solid cell. That is a concrete scene appearance contract gap, not a
verified change to wall depth or camera projection. The C696 panel mask
and the visible doorway bounds give no basis for moving the door or wall
geometry. The live GPU door gate remains closed pending source-face
binding and same-pose visibility evidence for the entire viewport.

## Source wall-face mapping at the D1 pose

The original PC34 source draw receipt at map0 party `(6,9,W)` selects the
following projected wall faces before the door panel. Coordinates below
are native 224×136 viewport coordinates, before the V2.2 2× scale.

| Source relative square | Cell | Graphic | Decoded size | Destination |
| --- | --- | ---: | --- | --- |
| D3 left side | `(3,10)` | 106 | 83×49 | `(7,58)` |
| D3 right side | `(3,8)` | 105 | 83×49 | `(134,58)` |
| D3 center front | `(3,9)` | 107 | 70×49 | `(77,58)` |
| D2 right side | `(4,8)` | 100 | 78×74, clipped to 75×71 | `(149,53)` |
| D1 left side | `(5,10)` | 96 | 60×111 | `(0,42)` |
| D1 right side | `(5,8)` | 95 | 60×111 | `(164,42)` |

The source renderer's F0635 wall records place these images at fixed
screen rectangles and use transparent index 10 for the side faces.
`m11_v22_shape_for_view_square()` already preserves the graphic-number
mapping, but `Dm1ModernScene` contains world cells and a shared stone
material rather than source view-square image placement. The 60×111 D1
side faces and 83×49 D3 faces contain baked perspective; uploading them
as repeating albedo on 1×1 world quads would apply that perspective a
second time. A source-correct optional 3D binding needs a measured
unprojection into world surface coordinates, or a separately authored
tileable wall material with explicit provenance. Neither is established by
this receipt. No new mesh UV or wall-depth change was admitted, and the
classic path and live GPU door gate remain unchanged.

## Source-visible cells behind the partial panel

F0128's draw order includes D4 object squares, D3 side and center squares,
D2 side and center squares, D1, then D0. It also visits D3L2/D3R2 and
D2L2/D2R2. The Modern prefilter currently scans a wider forward/side cone
through distance five, so it can reject source-invisible cells, but simply
cutting it at D3 would also omit source D4 objects. A conservative
visible-only replacement needs the exact F0128 square list and Thing-pass
rules; no scan bound was changed here.

The authenticated `(6,9,W)` classic source trace draws D3C wall ornament
graphic 332 at cell `(3,9)` into the native `(92,72,40,22)` rectangle. The
same-tick source EPX frame retains **281 dark-orange ornament pixels** in
its upper half outside the exact D1 panel mask. The private-image check is
reproducible with `scripts/probes/dm1_modern_d1_visible_ornament.py`. Thus
the partially open D1 panel cannot occlude every farther source cell. The
Modern axis occlusion predicate previously treated travel states 1–3 as
full blockers. It now treats only state 4 as an opaque door; unsupported
art behind a partial door can trigger classic fallback. The focused raw
state test covers original `0x94` closed, `0x93`/`0x92`/`0x91` partial,
and `0x90` open. This only tightens fallback and does not change source
gameplay. The live GPU D1 gate remains closed because the GPU scene does
not render the D3C ornament or establish full F0118/F0115 ordering.

## Fixture-only D3C wall ornament

At the authenticated `(6,9,W)` partial pose, F0118/F0107 selects
wall ornament G332 (92×52 indexed, source-pixel FNV-1a `cfe4327b`),
scales it with G0198 D3 palette `00c3430639ab0102`, and places its
40×22 result at native screen `(92,72)`. A hidden GL fixture loads only
that original image and the already authenticated G248 door. It inverts
the shared camera projection at the D3C wall front plane `x=4` to place
one camera-facing decal at the exact doubled source rectangle, slightly
toward the camera to pass the wall depth test. Ordinary scene primitives
provide the depth, material ID, and velocity path; this is a single-pose
fixture, not a live wall-ornament renderer.

The fixture produces 865 visible ornament pixels. Against its nearest
projection of source alpha it has 20 extra and 37 missing pixels, largely
from the shared 64×64 sprite upload. The 13,356-pixel G248 partial panel
mask is unchanged. Against the same-tick source EPX frame, the GL decal
covers **271 of 281** distinctive dark-orange ornament pixels visible
through the grate, with no ornament pixels over the opaque panel. Sixteen
warm 448×272 hidden GL renders including HDR/depth/normal/material
readback averaged 2.434 ms in this local run. The indexed F0107 scale,
palette, and PBR color are not pixel-identical; 10 visible source pixels
remain outside the GL mask. The private source and GPU masks are not
committed. The live GPU door gate remains closed.

The decoded full G248 panel has 3,974 transparent-index-10 pixels out of
8,448, including 1,241 in its central `(20,20)–(76,68)` region. A controlled
original-PC34 source compositor test holds map0 door `(5,9)` at its original
closed byte `0x94` and places the party at `(6,9,W)` without executing the
pressure plate. The door Thing is vertical, set 0, and selects D1 G248. An
open-door `0x90` render provides a background control. Within the D3C G332
ornament rectangle, **438 of 498** G248 transparent pixels match that open
background in the closed final indexed frame; **71** retain the ornament's
dark-orange palette index. Thus the closed vertical G248 grate does expose
source artwork. The test makes no claim that this closed party pose is
reachable by ordinary public input; it is an authenticated source-renderer
composition using the original dungeon and graphics.

Modern's visibility scan now treats only a closed vertical set-0 door whose
source D1 panel is G248 as porous. Missing or unknown door metadata also
fails toward source presentation. Other closed doors keep their blocker
classification. This may increase Classic fallback behind that grate; it
does not enable the live GPU door gate or change source gameplay.

## D1 source visibility and material ownership

The opt-in D1 panel path now admits three precisely identified PC34 sensors,
one invisible text record and the far door at (1,14). The original compositor
was compared at the same tick and (6,9,W) pose with each sensor removed and
restored, then with all three sensors, text and far door removed together.
All 64,000 indexed pixels matched in each comparison. The far door button
and square were also tested independently. Exact raw records, coordinates,
square states and decoded fields guard the exemptions. Other records retain
the conservative fallback.

The G248 panel shares material ID 15 with projectiles. The D1 path now
rejects scenes containing projectile receipts before exempting that material
from the projectile ownership comparison. The focused hidden GL test observed
13,356 panel pixels and one presentation. A changed source record closes the
gate. The door's partially open state 3 is a controlled test input, and
these checks do not establish full live campaign or visual parity.

Set `FIRESTAFF_DM1_D1_SENSOR_VISIBILITY_PROBE=1` or
`FIRESTAFF_DM1_D1_PROJECTILE_OWNERSHIP_PROBE=1` when running
`test_m11_dm1_pc34_projectile_impact_real` with the original PC34 archive.

## Presented transition receipt

With `FIRESTAFF_DM1_D1_PROJECTILE_OWNERSHIP_PROBE=1` and
`FIRESTAFF_DM1_D1_TRANSITION_PROBE=1`, the original-media host test
steps the source door square through 4, 3, 3, 2, 1, 0, 1, 2, 3, 4, 3.
The full Modern presenter uses GL and temporal resolve on each of the four
state-3 frames. The consecutive pair has one history cut followed by
one continuous resolve. Each return from fallback resets history. The seven
other frames reject GPU admission and the indexed fallback preserves every
source RGB pixel under nearest scaling. The four GPU frames retain the
source HUD exactly against the EPX expansion.

This is a controlled source-state sequence using original media and the
runtime presenter. It does not establish a public gameplay route, actual
door-event timing, or pixel parity inside the enhanced viewport. Other door
states continue to use source fallback.

## Far closed-door visibility

The Modern scene now treats closed D4/D5 doors as corridor geometry when
the verified F0128 schedule, frame-bound static page, wall receipt and
dynamic draw receipts are available. F0128 (DUNVIEW.C:8318–8561) visits
D4 for F0115 without a door material pass. The exemption requires a
single door Thing on the square. Near doors retain the existing guard
and source state is unchanged.

FIRESTAFF_DM1_FAR_DOOR_PROBE=1 exercises 60 controlled original-PC34
poses across maps 0 and 1. Removing and restoring the far door square
preserved all 64,000 indexed pixels in each comparison. Thirteen poses
presented on GL, twelve used CPU Modern, and the remaining 35 were
rejected by the host. CPU/GPU material IDs matched on admitted poses.
The previously CPU-only Hall pose (6,14,N) now presents on GL.
Three distinct near-door controls stayed GPU guarded. Disabling source
surface ownership or adding a co-located Thing also prevented GPU
admission. The existing D1 transition probe still passed.

This check covers source-invisible far doors. Visible door panels, frames
and ornaments at nearer depths retain their existing restrictions.
Public gameplay reachability and enhanced viewport color parity remain
unverified.
