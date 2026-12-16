# Intervening scene glyphs

The six $C81E calls to $5E3A use $09=$80 and surface 8. On this
bounded path, the inline bytes supply x, y=$0C and a pointer to a
compact-font glyph byte. $71:A47D sets the position, $A48C resolves
the pointer, and $A120/$A2B6 reads six rows from bank $74. The source
replaces a six-pixel span with color 8 over color 0, preserving
pixels outside the span. $A421 selects the surface and computes the
tile address. $A357/$A33E write the affected tiles in row-major order.

The native bridge accepts only the $C81E command family, glyphs
$60..$77 and the verified six-bit font rows. It uses the retained
compact font and source surface table. It emits complete 16-word tiles
through VWR in source order. The caller owns the live command sequence,
CPU scratch and VDC read/register timing. The $C85D control-$18 path
and other $5E3A modes remain outside this bridge.

The cold JP trace resolves six calls with x=0F,1D,2B,39,47,55
and glyphs $60..$65. The calls span frames 4234 and 4235. The native
test compares all 352 ordered VWR commits and the entire final VRAM
snapshot. The private CPU trace SHA-256 is
`c9bf02139ca5ba8aac235154b80ab47186884735776cd095603c71f139c8b374`.
The VWR trace SHA-256 is
`68f99da1eebfb104875294ad9a11557b017609f8ecf6827a5131c0bbe7669800`.
The before/after VRAM SHA-256 values are
`6ca2d2bb58ffbb81569f04c43e871db6d387b4c6c98ded0d9ec852ffdd8d3519`
and `4e7af894b8605f674e9ad7174289193cf8228f1640ac6c2d4c9b2a7986fdf34d`.
Keep captures and original media private.

The source test checks JP/US BIN or ISO instructions and font masks.
Set FIRESTAFF_THERON_V1_GLYPH_TRACE_PREFIX for the private capture
prefix and FIRESTAFF_THERON_V1_GLYPH_TEST_BINARY for the compiled
native test. The native capture comparison also requires
FIRESTAFF_THERON_TRACK02_JP_RAW. Missing media returns 77.
