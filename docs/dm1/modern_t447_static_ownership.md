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
