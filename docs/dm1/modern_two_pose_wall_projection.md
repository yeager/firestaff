# Two-pose PC34 wall projection check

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
