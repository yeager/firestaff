# T447 source static ownership and Modern silhouette

The public PC34 T447 `(6,0,S)` fixture now changes decoded source graphics
in memory, draws two completed F0128 frames, restores the graphics, and
checks byte-identical restored output. The wall bank is F0096/F0104
G93–G107 for map 1 wall set 0. F0098 background floor G78 and ceiling
G79 are probed independently. Every count below is from the **final**
320×200 source compositor, cropped to its 224×136 viewport.

| Source owner | Native final pixels | Modern 2× silhouette IoU |
| --- | ---: | ---: |
| Wall bank G93–G107 | 11,497 | 0.6556 |
| Floor G78 | 8,257 | 0.4486 |
| Ceiling G79 | 3,843 | 0.6582 |

The Modern wall comparison uses depth and near-horizontal surface normals,
excluding authenticated Mummy, button, Scroll, and door-frame material IDs.
It has 44,488 true-positive, 21,868 false-positive, and 1,500
false-negative doubled pixels. False positives cluster in the bottom left
and right (5,304 and 5,355 pixels) and middle center (5,066); false
negatives cluster at the top center (1,303). The Modern floor mask is a
strict subset of the source final floor mask at this pose: 14,818 true
positives, zero false positives, 18,210 false negatives. These are geometry
and projected ownership differences; PBR color alone cannot explain them.

The wall, floor, ceiling, and four established object masks partition all
but seven native source viewport pixels with zero mask overlap. The seven
pixels are at x100–102, y97–99. A separate reversible F0115 graphic
differential attributes one to G526 and six to G527. Thus a second tiny
source item draw remains absent from the test-only Modern scene. The live
guard remains closed.

The opt-in live presenter can now admit the authenticated T447 `(6,0,S)`
same-frame draw when both `FIRESTAFF_DM1_MODERN_3D=1` and
`FIRESTAFF_DM1_MODERN_SOURCE_OWNERSHIP=1`. This one-pose trial requires
G613 Mummy Thing `0x10a9` at `(80,62) 64×82` and uses its projected RGBA
cutout at source depth 1.0. Changed receipts still fall back to Classic.

A local offscreen **fixture** capture of this presenter measured a 7,520-pixel doubled
Mummy mask, matching source alpha. The Mummy region's RGB mean absolute
error was 28.396/255; source-owned static pixels measured 74.038/255, and
other viewport pixels 61.005/255. The fixture's pixels outside the dungeon
view are incomplete, so these RGB numbers are diagnostics for the fixture,
not a representative full gameplay screenshot. The HUD bytes were unchanged
between the two fixture frames. The source-sized

An additional opt-in `FIRESTAFF_DM1_MODERN_T447_FLOOR_CALIBRATION=1`
study reduces the T447 floor material's PBR base color to 20% while
retaining its normal and roughness maps. The same-frame original-media
fixture's floor RGB error fell from 87.520 to 62.582/255, and combined
static error from 74.038 to 65.312/255. Mummy RGB error and pixels outside
the dungeon view were unchanged. This value is calibrated to one pose;
broader source lighting and floor-material evidence is needed before
using it as a default.
cutout removes the previous oversized generic billboard, but lighting and
static materials remain visibly different. The available DOSBox-X
first-Mummy screenshot is not synchronized to this tick and cannot prove
DOS binary RGB parity. Captures contain private game art and are not
committed.

The PC34 F0115 draw list now retains each floor-item material receipt in
source order for the current frame. The T447 original-media probe checks
G526 Thing `0xa8d0` at `(102,96) 8×5` and G527 Thing `0xa8fa` at
`(99,97) 12×4`, both from map 1 `(6,3)` cell 2. Callers can copy each
projected RGBA rectangle by ordinal without replacing the existing final
floor-item receipt. These rectangles precede later source compositor passes;
their alpha does not by itself establish final ownership.
The focused test renders each rectangle separately through the 448×272
Modern CPU item path and checks every material-mask pixel against the doubled
source alpha mask. Both masks match with zero placement errors. This is a
test-only placement check, not a combined frame or live-scene admission.

No scene geometry correction is admitted from one pose. Clipping Modern
walls to the source final mask would discard physical depth, while changing
the global camera projection could alter previously verified corridors and
object placement. The next geometry study should compare authenticated
F0104 wall-zone silhouette at multiple poses and depths, then adjust the
scene's wall planes or camera only if the same source-backed correction
holds across those cases.
