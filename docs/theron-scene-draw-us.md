# Theron ordinary US text rendering

The ordinary draw-record path sets surface $0C and color $80 before
calling US $5E60. Its wrapper enters $71:A30A and $A319. The first
routine takes live X/Y as the pixel origin, resolves the surface
through $4848, and sets the six-pixel advance. The second reads the
NUL-terminated string and draws glyphs. The wrapper restores its saved
state on return.

The adapter authenticates the existing US renderer source and compact
font, and retains surface $0C. It accepts a prepared record, actual
$27F3 scratch, live surface entry, X/Y at $A30A and $2875 mask state.
It renders the bounded single-line printable path through the existing
US glyph VDC operations. The supplied surface must match the initial
source entry. All glyphs and tile bounds are checked before the first
VDC write.

The caller must establish the actual renderer entry and live X/Y.
The adapter does not infer them from the selector or the preceding
clear. Control characters, wrapping, unsupported VDC increments and
out-of-range physical tiles are rejected. The JP $5E93 path uses a
different font renderer and requires separate BIOS font ownership.
CPU scratch, wrapper state restoration and VDC timing remain with
the caller. The native glyph operations publish their own VWR
sequence.

The test authenticates both regions in BIN and ISO form. JP is
explicitly rejected. For US, it prepares each ordinary source record
and checks every resulting VRAM byte against an independent pixel
composition at multiple explicit origins and mask settings. This
checks the bounded renderer, without claiming a captured runtime
origin or a complete scene frame.
