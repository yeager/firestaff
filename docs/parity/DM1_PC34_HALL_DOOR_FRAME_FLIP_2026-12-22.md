# PC34 Hall door right frame parity

The original English DOS PC34 game ran in DOSBox-X with the private original
archive. The original Hall pose was map 0 `(1,3,N)` with no champions. The
Firestaff M11 test drew the same pose from that archive and captured the
320×200 indexed framebuffer. Both captures stayed outside Git.

The prior Firestaff frame differed from the DOSBox-X original in exactly
1,082 of the 30,464 viewport pixels. Every difference was inside screen
rectangle `x=155..179, y=46..139`. The corridor and first right-turn wall
views already matched exactly.

Read-only layer isolation on the Hall frame found that omitting the D2R wall
changed no final pixels, while omitting the D1R wall changed 802 pixels in
`x=176..190, y=42..150`. Omitting center door material changed 7,363 pixels
in `x=44..179, y=45..139`; its frame alone changed 3,356 pixels. The
original ReDMCSB `DUNVIEW.C` F0124 I34E path uses
`F0105_DUNGEONVIEW_DrawFloorPitOrStairsBitmapFlippedHorizontally` for the
right D1C frame (`G2117` into `C727`, lines 7887–7892). F0118 and F0121
likewise flip their right center-door frame. Firestaff was copying the right
frame without a horizontal flip. The door panel has an independent flip mask.

After applying the source-defined right-frame flip for native PC34 material,
the corrected indexed frame, mapped through the observed six-color grayscale
palette, differed from the DOSBox-X original in **0 of 30,464 viewport
pixels**. The correction changed exactly the same 1,082 pixels and bounds as
the prior mismatch. The focused original-media Hall draw passed, and the
unchanged native-startup profile passed after diagnostic probe code was
removed. Other scenes and editions remain outside this visual pair.
