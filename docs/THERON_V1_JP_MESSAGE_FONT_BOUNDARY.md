# Theron Japanese message font boundary

JP Track 02 $68:$5E93 calls $71:$A47D, sets $A0 to $10 and sets
bit 0 of $A3, then calls $A48C. The string loop at $A497..A4AF
passes single-byte values or paired high-bit values to $A120.
At $A148 the set bit selects the System Card $E060 service, called
at $A197. Space, period and parentheses map to $8140, $8144,
$8169 and $816A. Other single-byte characters map to $82 followed
by the byte plus $1F. Paired values pass through as the font code.

The game-owned compact font has 120 entries of six rows. The
alternative branch at $A172 uses that font when $A3 bit 0 is clear.
The $5E93 path selects 32-byte, 16×16 BIOS glyphs instead. The
existing glyph preparation helper models the post-service width
processing and accepts caller-supplied rows. It does not own the
glyph data or establish a runtime source for it.

The authenticated JP streams contain 96 distinct glyph codes after
excluding newline controls, including 71 double-byte codes. The six
records accepted by the current bounded layout contain 52 distinct
codes, including 51 double-byte codes and space. This census does
not prove that the live game selects $C2DC or any particular surface.

For private reference comparison, System Card 3 $F1E3..F27D
normalizes the Shift-JIS code to a font index. For $FF=0 the service
reads 32 bytes from $10000 + index × 32. Searching the authenticated
JP ISO for the 95 nonblank reference glyphs found no exact matches
in row order, byte-swapped row order or 8×8 quadrant-major order.
This limited search cannot rule out compressed or transformed game
graphics. No game-owned codepoint-to-bitmap route has been proven.

A native implementation still needs a game-owned source for the
correct glyph pixels, a verified source-driven reconstruction path,
or an explicit resolution of the project constraint. System Card
images and glyph data must stay out of the repository. A runtime
BIOS dependency is outside the project requirements. The compact
font or a host font cannot establish authentic JP glyph parity.
