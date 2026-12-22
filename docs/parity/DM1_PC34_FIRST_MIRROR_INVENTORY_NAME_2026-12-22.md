# PC34 first mirror and inventory name pixels

An original English DOS PC 3.4 session in DOSBox-X 2026.08.02 used the
private retail archive, `DM -vv -sn -pm`, and the source 28-click Hall route.
The original 640×400 raw captures were reduced by taking one pixel from each
2×2 block. They remain local, outside Git:

| State | Capture SHA-256 |
| --- | --- |
| First CHANI mirror | `faac7523caadb1e54f9d355154be3ed0de05dcfb3588efd24aed03dbd29dd954` |
| C040 after portrait click `(112,83)` | `3b93300ebd602220ebf6bac6d486813ee091b087aa5188d8d1b1a6a42d982bc8` |
| Hall after C160 `(130,115)` | `513ff057cabc57c1a67a40da49968eaa0a222422b6e2ea94749632ee2664b5b7` |
| C007 FOOD/WATER after name click `(54,14)` | `fb1444e5b1f2a4c2a9f30d6b5dadffe363f06d372b3a2f536fd206c37e7ca23f` |

The narrow M11 real-media test reached the same `(map 0,14,3,N)` mirror,
candidate ordinal 5, and C040/C160/C007 route. Its indexed 320×200 frames
were mapped through the observed PC34 palette before comparison. The first
mirror viewport matched all 30,464 pixels; 62 host-pointer pixels differed
in the right controls. C040 had 4,798 full-frame differences, unchanged by
this patch. The C007 inventory frame improved from 6,156 to 5,746 differing
pixels. In its name/title zone, all 247 original yellow glyph pixels now
match exactly.

ReDMCSB `CHAMDRAW.C:F0292` at lines 847–875 selects yellow for the I34E
leader and gold for other champions, then prints the inventory name and
title at the viewport text baseline `(3,7)`. Firestaff had used silver and
placed the glyph top at viewport row 7. The corrected glyph top is row 3.
This changes only the source inventory name/title draw. C040's candidate
body and the remaining C007 panel, status, action-area, and pointer pixels
still need separate parity work.

The original-media I34E startup probe and Hall mirror census/HALK recruitment
passed. Atari ST and Amiga original-media alcove inventory regressions passed.
`m11_dm1_hoc_real_mirror_viewport_material` failed its D1 C127 portrait
assertions on both the unmodified baseline and this change, so it is not
evidence of a regression from the name correction.
