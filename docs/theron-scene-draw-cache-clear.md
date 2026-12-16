# Theron scene draw cache clear

The $6A:$DBFA (US $DC0D) draw path saves the old $2DF6
selector in $BA. After $58FF and $5BE4 return, the source compares
A with $BA. A changed selector is stored at $2DF6, $2923 is
incremented, and $5C73 (US $5C75) is called. The first call there
is $5CBA (US $5CBC), which sets $07=$0C, maps bank $70 into MPR5
using $44FB (US $4501), and calls $B920 (US $B9A3) with the inline
rectangle color 0, x 0, y 0, width 224, height 16.

The adapter authenticates these instructions and the source surface
entry. It enters at the comparison after the caller has executed
$58FF/$5BE4. Equal selectors leave VDC unchanged. A change applies
the rectangle's VRAM word effect through the existing native rectangle
renderer and reports the projected selector, redraw count and mapping.
The caller supplies the live surface entry, which must match the
authenticated initial entry. JP surface $0C begins at word $6580
and US at $6800, with a 448-word row stride.

The caller owns the source path, cache and CPU shadow stores, actual
bank mapping, and the rest of $5C73/$5C75. The native rectangle
renderer publishes VWR commits using its own port sequence. This
adapter does not reproduce the original CPU scratch, VDC read-port
sequence or timing. It requires binary arithmetic, $00=$68 and
one-word VDC increment. Invalid inputs leave the device and result
unchanged.

The test authenticates JP and US BIN and ISO media. It verifies
the changed and unchanged paths, count wrapping, 896 ordered VWR
word commits, unchanged words outside the rectangle and rejection
of a changed surface entry or unsupported VDC state. The test
supplies the selector and live state explicitly. It does not assert
that the draw path was reached in a recorded play session.
