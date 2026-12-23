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
