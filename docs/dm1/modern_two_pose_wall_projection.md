# Two-pose PC34 wall projection check

## Third authenticated pose: bootstrap facing south

The original PC34 bootstrap at map 0 `(1,3,S)` supplies a third
public-input depth view without a fabricated pose. Its final F0104/F0098
ownership has 16,311 wall, 9,970 floor, and 4,183 ceiling native pixels;
the three classes partition the 224×136 viewport. With the same Modern
physical scene, wall IoU is 0.7126 at FOV 1.10 (62,802 true positive,
22,892 false positive, 2,442 false negative doubled pixels) and 0.7198
at FOV 1.35 (63,019 / 22,309 / 2,225). The same wider FOV leaves the
near-wall west entrance unchanged at 0.8162 and improves T447 only from
0.6556 to 0.6654. Thus three authenticated poses still do not support
a single camera correction. The near wall remains a full-height physical
occluder where source F0104 preserves floor and ceiling bitmap margins;
changing FOV cannot expose them. No live camera or mesh change follows
from this diagnostic.

## Source wall-zone depth contract

ReDMCSB `DUNVIEW.C:581–594` defines the I34E wall frames: central D1C
is y9–119 (111 pixels), D2C y20–90 (71), and D3C y25–75 (51).
`DUNVIEW.C:7831–7840` draws the D1C bitmap through its fixed zone.
At the Modern camera's 1.10-radian horizontal FOV, a 224-pixel source
viewport gives focal length 182.676 pixels. A one-cell-high physical
wall at the near faces of D1, D2, and D3 cells (0.5, 1.5, and 2.5
cells away) would project to approximately 365, 122, and 73 pixels
before viewport clipping. Fitting the three source heights separately
would require physical heights 0.304, 0.583, and 0.698 cells. Thus a
single wall-height adjustment cannot reproduce these three zone frames.
The source graphics use a depth-dependent artist projection, with F0098
floor/ceiling underneath and F0104/F0128 zone blits above it. The Modern
ray marcher instead intersects the first full-height solid boundary.

This calculation explains the authenticated near-wall overfill and the
limited FOV gains at bootstrap and T447. It also narrows the next
implementation: retain physical depth for object occlusion, while a
separate source-zone silhouette controls which wall, floor, or ceiling
surface is visible at each pixel. The existing same-frame ownership feed
already supplies that silhouette for three poses; more public-input
poses and RGB/material checks are needed before default promotion.

Two public original-PC34 poses were compared with the same final-compositor
graphic differential and the optional Modern 448×272 CPU/hidden-GL scene.
The entrance pose is the original bootstrap map 0 `(1,3,S)`, turned once
right through public input to `(1,3,W)`. T447 is the first-Mummy map 1
`(6,0,S)` route. The source masks are G93–G107 wall faces, G78 floor,
and G79 ceiling; the decoded graphics are restored and the next completed
source frame remains byte-identical.

| Pose | Source wall/floor/ceiling native pixels | Modern wall IoU, FOV 1.10 | FOV 1.35 |
| --- | --- | ---: | ---: |
| Entrance `(1,3,W)` | 24,864 / 3,584 / 2,016 | 0.8162 | 0.8162 |
| T447 `(6,0,S)` | 11,497 / 8,257 / 3,843 | 0.6556 | 0.6654 |

The entrance source masks partition the entire 224×136 viewport. Its
Modern wall normal/depth mask fills the whole viewport at either tested
FOV: 99,456 true-positive and 22,400 false-positive doubled pixels, zero
false negatives. The false positives are exactly the 5,600 native source
floor/ceiling pixels shown around the near wall. Widening the FOV from
1.10 to 1.35 radians cannot reveal those surfaces because the immediate
full-height geometric wall still covers them. At T447 it improves wall IoU
only 0.0098, without resolving the floor projection gap. The authenticated
Mummy, button, Scroll, and door-frame masks remain exact at the existing
FOV; no camera change was admitted. Hidden GL has the same entrance wall
normal mask as CPU (zero mismatches) and finite HDR.

The pinned [PCRECOMP original-PC34 probe](../reference/pcrecomp_dm1_pc34_original_probe.md)
identifies an unpacked `FIRES` game-code candidate, but it does not locate
F0104/F0128 wall routines or F0111/F0635 addresses. It therefore cannot
corroborate the viewport call sequence or the two silhouettes. ReDMCSB
`DUNVIEW.C` F0096/F0098/F0104/F0128 and the original-media final frames are
the source evidence here. No private executable or generated image is
committed.

No scene geometry change follows from these two poses. A screen-space
clip to the indexed wall graphics would punch holes in a solid 3D wall,
while a global FOV change leaves the entrance mismatch intact. A future
source-backed geometry study would need to model the near-wall trim/ceiling
relationship across more depths and check object occlusion before changing
the live renderer. The host gate remains closed.

## Near-wall cause and geometry gate

ReDMCSB `DUNVIEW.C` F0098 initializes the viewport ceiling and floor
bitmaps, then F0128 draws the squares from distant to near. The D1C wall
branch (around line 7831 in the 20210206 source) blits the wall-set bitmap
into `C710_ZONE_WALL_D1C` or `C712_ZONE_WALL_D1C`. Thus the surviving
entrance floor and ceiling are the uncovered margins of a fixed source
bitmap, rather than evidence of a literal opening in that wall. The measured
3,584 floor and 2,016 ceiling pixels equal 16 and 9 complete 224-pixel
rows respectively; their row distribution still needs an explicit source
mask check before either margin can be used as a projection constraint.

Modern CPU `dm1_modern_scene.c:wall_hit` takes the first solid cell boundary.
At this pose the wall is half a cell ahead, so its one-cell-high face spans
more than the 272-pixel viewport at both tested FOVs. The GL backend builds
the same full-height wall faces in `dm1_modern_gl.c:build_vertices`. This
explains the identical overfill on CPU and GL. A shorter or recessed wall
could reveal floor and ceiling, but the current two masks cannot establish a
world-space height or recession that also preserves T447 and object depth.
Keep such geometry trials test-only until a multi-depth source-mask and
occlusion comparison passes on both backends.

At the entrance, all 224 columns show 9 ceiling rows, 111 wall rows, and
16 floor rows in the final 136-row source viewport. A centered pinhole
projection at the measured half-cell wall distance would require a wall only
`0.304` cell high at the current 1.10-radian horizontal FOV
(`111 × 0.5 / (224 / (2 tan(1.10 / 2)))`). Even the trial 1.35-radian FOV
implies only `0.397` cell. The asymmetrical 9/16 margins also shift the wall
midpoint three source pixels above the camera center. These values describe
the fixed D1C bitmap's screen projection; applying either as a physical
height would leave a large opening between the wall and the floor/ceiling,
and would alter ray depth and object occlusion. ReDMCSB `DUNVIEW.C:7831–7840`
confirms D1C is a bitmap blit, not a world-space wall-height parameter.

The focused original-PC34 entrance probe was rerun on the source archive:
24,864 wall, 3,584 floor, and 2,016 ceiling final pixels; Modern CPU wall
IoU remained 0.8162 at both FOV values, and hidden GL matched the CPU wall
normal mask. This rejects a uniform physical wall-height correction as a
source-backed live change. The remaining work is an image-space source
projection with independent geometric depth and explicit object occlusion
checks at multiple poses, including T447. The geometry gate stays closed.
