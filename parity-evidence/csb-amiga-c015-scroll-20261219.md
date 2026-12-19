# CSB Amiga C015 message area

ReDMCSB `TEXT.C` F0042–F0047 and F0644/F0646, `VBLANK.C` F0577, `GAMELOOP.C` F0044 call, and `CHAMPION.C` F0304 define the source behavior.

The native 320×27 indexed raster retains the separate seven-line staging bitmap, seven PAL scroll steps, direct output and independent row expirations. The selected GRAPHICS.DAT item 695 supplies the original 768-byte M653 font. The renderer copies the raster without advancing it. The host clock supplies 50 Hz edges, and source waits consume subsequent host edges without counting them twice. Existing runtime transaction receipts retain the raster on rollback.

The data-free tests cover scroll geometry, pending output, blocked updates, direct-output preservation, unsigned expiry comparisons, long words, font addressing and clock delivery. Original-media launcher tests check the font binding for A31E, A31M, A33M, A35E and A35M. These tests do not establish full visual parity. Multiple synchronous source waits can advance the stored raster before the host presents intermediate frames, so their presentation timing still needs comparison against an original capture.
