# JP BIOS glyph VDC composition

The JP bank $71 code at $A209 shifts each 16-bit glyph row right
by $9D into three bytes at $2EFC, $2F0C and $2F1C. $A230,
$A258 and $A27C submit the top, middle and optional bottom tile
bands in order. The first and second columns are always submitted,
with the third submitted when $9D is nonzero. The upper band has
8 minus $9E rows, the middle has eight, and the bottom has $9E.
The source uses the mask tables at $A110 and $A118, with a zero
mask for the center column. $A357 and $A33E determine row ranges.
$A37A–A3FA performs VDC read/modify/write of each tile.

The helper authenticates the JP Track 02 and retains the two mask
tables. It accepts sixteen already-normalized big-endian rows.
The caller supplies the live tile address, stride, offsets, color
and $2875 flag. The device must use one-word increments. Address
wrap is unsupported. Aliased tile addresses are processed in source
order. Timing and cursor changes remain caller-owned.

The optional test uses authentic JP BIN/ISO and System Card 3 data,
normalizes actual ordinary record glyphs, and compares device memory
against an independent pixel reference over all offsets and mask
states for one glyph and varied offsets/colors for the corpus.
The test does not establish a live scene dispatch.
