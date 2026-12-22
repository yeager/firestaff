# PC34 C040 and C007 movement hatch pixels

Fresh original English DOS PC 3.4 frames were captured in DOSBox-X 2026.08.02
from the private retail archive after the 28-click Hall route, first CHANI
portrait click, C160 resurrection, and C007 inventory click. The C040 and
C007 raw 640×400 screenshot hashes are, respectively,
`3b93300ebd602220ebf6bac6d486813ee091b087aa5188d8d1b1a6a42d982bc8`
and `fb1444e5b1f2a4c2a9f30d6b5dadffe363f06d372b3a2f536fd206c37e7ca23f`.
Original screenshots and game media remain outside Git.

ReDMCSB `PANEL.C:F0355` lines 2367–2372 hatches the PC
`C009_ZONE_MOVEMENT_ARROWS` when inventory first opens. `BLITFILL.C:F0136`
routes PC hatching to `IMAGE.C:F0697` and the VGA driver. Firestaff already
had the correct indexed black checkerboard helper, but its frame rebuild
painted authentic C013 movement arrows without applying the inventory hatch.
The correction hatches the 87×45 C009 rectangle after C013 on authenticated
English PC34 C040 and C007 frames.

Both original captures were normalized to 320×200 by taking one pixel from
each 2×2 block, then compared with the narrow M11 real-media framebuffer
through the observed PC34 palette. Each movement zone had 553 differing
pixels before the change and zero afterward; exactly those 553 pixels
changed. Full-frame differences fell from 4,798 to 4,245 for C040 and from
5,746 to 5,193 for C007. The remaining C040/C007 differences include the
status, inventory body, FOOD/WATER bars, action area, and mouse pointer.

The authenticated I34E startup and Hall/HALK recruitment probes pass. Atari
ST and Amiga original-media alcove inventory regressions pass; the new hatch
is gated to the PC34 English asset identity. The separate HoC D1 C127
material regression remains failing on the baseline, independent of this
movement hatch change.
