# PC34 Hall viewport pair, 2026-12-22

## Capture

An operator-local DOSBox-X 2026.08.02 SDL2 session mounted the authenticated
PC34 English files from the supported ZIP and ran `DM -vv -sn -pm`. DOSBox-X
ran on a private Xvfb display with `machine=svga_paradise`, `core=normal`,
`cputype=386`, `cycles=fixed 3000`, `output=surface`, and 2× 640×400 PNG
capture. The original interaction was menu Enter, keypad 8, keypad 4,
keypad 4. The keypad 8 view and the following first keypad 4 view were
visually paired to Firestaff's Hall corridor and right-turn wall. The second
keypad 4 produced the Hall door view.

The Firestaff side used the prebuilt `build-check/firestaff` v3.0.600, the
same original files, a private Xvfb display, 640×400 2× presentation, menu
Enter, Up, then two clicks on the right-turn arrow. Its debug receipt for
the door view reported map 0, party (1,3), direction 0, zero champions.
The original executable did not supply a coordinate receipt; the first two
pixel-exact viewport matches anchor the visual route, not a proof of its
internal coordinates.

For each PNG, comparison samples the top-left pixel of each 2×2 block to
recover 320×200 RGB. The viewport is source rectangle x=0..223,
y=33..168 (224×136 = 30,464 pixels). Original screenshots, extracted game
files, normalized crops, and full-frame Firestaff screenshots remain only in
the operator-local capture directory, outside Git.

| Route frame | Viewport changed RGB pixels | Full frame changed RGB pixels | Source-space viewport difference |
| --- | ---: | ---: | --- |
| Corridor after keypad 8 / Up | 0 / 30,464 | 71 / 64,000 | None |
| First keypad 4 / right-turn click: wall | 0 / 30,464 | 84 / 64,000 | None |
| Second keypad 4 / right-turn click: Hall door | 1,082 / 30,464 | 1,166 / 64,000 | x=155..179, y=46..139 |

The full-frame differences outside the viewport include differing mouse
cursor positions. The door mismatch is confined within the viewport to the
right-side wall strip. The original normalized full-frame SHA-256 values,
in route order, are `38dcf6cb61c9629971cdbf040dc3d1f19c3b92fde9d9117dab50b90edd20d4ea`,
`a6a464836c6ffa7e36defcd026868abba9b62deff7c61223db890e34cdd47754`,
and `6a83552c1272f650726991f8289e1d4005fc870bf02c2d7f9095b60c39da6b7c`.

## Interpretation and next gate

The prebuilt executable is not a verified build of this worktree. Its debug
receipt for the door draws graphic 100 with a 75×71 source at (149,53).
The current source instead applies the native PC34 C710/C711 78×74
rectangles in `m11_draw_dm1_side_wall_host_receipt` in
`src/engine/m11_game_view.c`, using `dm1_v1_d2_side_wall_rect_pc34`.
`DONE-dm1.md` records that correction and its original-data production
endpoint regression. At the time of this first capture, the 1,082-pixel door
difference could only be assigned to the prebuilt runtime. The incremental
renderer retest below now narrows that uncertainty.

## Incremental renderer retest, 2026-12-22

The operator rebuilt `firestaff` v3.0.601 from a local source checkout with
seven changed C objects and two links at `-j1`; the rebuilt objects included
`src/engine/m11_game_view.c`. The D2 side-wall function body in that checkout
matched this worktree byte for byte. This was an incremental build, not a full
rebuild of every engine object. The same private PC34 media and original
DOSBox-X captures were used on a private 640×400 Xvfb display. The Hall view
was confirmed by runtime receipt as map 0, party `(1,3)`, direction 0.

| Original frame | Rebuilt viewport difference |
| --- | ---: |
| Corridor | 0 / 30,464 pixels |
| Right-turn wall | 0 / 30,464 pixels |
| Hall door | 1,082 / 30,464 pixels |

The rebuilt Hall door viewport is pixel-identical to the earlier v3.0.600
capture. The difference from DOSBox-X remains confined to source coordinates
`x=155..179, y=46..139`. Thus the newer D2 side-wall code has not removed
the observed Hall door difference. This supersedes the earlier inference
that the difference can be assigned only to the stale binary; the remaining
rendering path still needs investigation before a source fix is claimed.

A temporary diagnostic build traced the live D2R receipt: `pc34_zone=711`,
`nativePc34=1`, initial destination `(149,20)` and size `75×71`. The native
78×74 correction branch in `m11_draw_dm1_side_wall_host_receipt` is selected.
Disabling that branch in the diagnostic build left the final Hall door pixels
unchanged. Suppressing the entire D2R draw also left them unchanged, showing
that a later layer covers its visible contribution at this pose. Suppressing
the D1R wall draw changed 800 viewport pixels and worsened the original
difference to 1,858 pixels; D1R is therefore contributing correct pixels
elsewhere. All probe edits were temporary and were removed.

The next targeted check is the layer order and horizontal extent around the
center D2 wall, its wall ornament, and the D1R wall. The debug receipt records
the center D2 wall as graphic 102 at `(59,52)` with size `106×74`, the
ornament as graphic 378 at `(59,52)` with size `105×73`, and D1R graphic 95
at `(164,42)` with size `60×111`. ReDMCSB `DUNVIEW.C` F0119/F0120 and F0123
are the source reference for those wall passes. The emulator image is the
visual oracle for the remaining strip; the probes do not establish which
layer or coordinate is wrong.
