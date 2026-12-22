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
endpoint regression. The 1,082-pixel door difference therefore describes
the stale prebuilt runtime only. It is not a current-source defect or a
current-source parity claim. A rebuilt executable from this worktree must
repeat this exact Hall door route before assigning any remaining pixels to
the current renderer.
