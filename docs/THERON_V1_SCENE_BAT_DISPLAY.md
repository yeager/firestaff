# Theron scene BAT and display handoff

The JP $6D:D97A and US $6D:D9B5 routines take a surface index in A
and a palette group in X. They call the source surface loader and
$D8C7 (JP), $D902 (US) twice. The second destination adds $19 to
the encoded destination high byte. Index 2 wraps to index 0 for the
second call. The bounded adapter admits indices 3 through 9, which
are covered by the retained surface table without the wrap or a
preceding table header.

The loader at JP $D8A2 / US $D8DD reads the tile word and encoded
destination from the four bytes preceding each eight-byte surface
entry. The entry begins with width and height in tiles. The drawing
loop converts the destination to a 64-word BAT row, replaces the
tile word's palette nibble, and writes consecutive tile words via
the VDC ports. The native adapter requires one-word VDC increments.
It validates both rectangles before writing.

The authenticated JP frame 4300 has the expected first rectangles
for indices 3 through 9. Their palette groups are 1 for indices
3 through 8 and 3 for index 9. An independent cold VWR trace observed
$6D:D8F4 writing the BAT at frame 4225. The captured VRAM SHA-256
is 6d640c063dfb0cdf0c767d650fb80b87d358fc43ef42064218eb5d33b6768f69.
The source verifier checks complete JP/US Track 02 MD5 identities
and the exact loader and pair instruction spans. The optional capture
check verifies the visible first rectangles against that VRAM.

The display-start adapter publishes a stable first-active-line
snapshot using HDR.HDW, VDR.VDW, BXR and BYR. The active dimensions
are (HDW + 1) * 8 and VDW + 1. The source frame 4300 state has
HDR=$0327, VDR=$00C7, BXR=$0000 and BYR=$0000, giving 320 by 200.
The PCE Fast VDC reloads its background Y offset from BYR on the
first active line and increments it on subsequent lines. It samples
BXR for each line. The caller must establish stable registers and
VRAM for the frame. Mid-frame changes need scanline scheduling.

These adapters do not establish which surface or palette is selected
by a live gameplay state, or schedule VBlank, DMA or interrupts.
Those remain separate runtime ownership requirements.
