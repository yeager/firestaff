# CSB Atari C015 message area

ReDMCSB `TEXT.C` F0042–F0047 and F0044, `BASE.C` T0017009–T0017012,
and `CHAMPION.C` F0304 define the S20E/S21E message path.

The native 320×28 indexed raster retains the separate seven-line staging
bitmap, source cursor, row expirations and per-VBlank pixel shifts. The
selected original GRAPHICS.DAT supplies the 768-byte M653 font. Direct text
and staged text use different baselines. The renderer copies the raster
without advancing it. Source waits are accounted for against subsequent
host VBlank edges. F0304 preserves its separate text calls.

Data-free tests cover font bounds, direct and staged output, seven shifts,
final injection, wrapping, interrupted scrolling, expiry and source fragment
order. Original Atari ST handoffs cover the native font and presentation
modes. Matched original captures are still needed to establish pixel parity.

Synchronous source waits currently advance the stored message raster before
intermediate host frames can be presented. Other interrupt owners continue on
the host clock, so their relative timing during those waits remains open.
