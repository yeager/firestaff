# US compact glyph preparation

US bank $71:$A110 saves the input byte, copies $A0 to $A4 and
maps bank $74 at $8000. It calculates $8000 + 6 × input. Each
of six rows is loaded, with its spill byte cleared. The row is
shifted right $9D times through the spill byte. The results occupy
$2EFD–$2F02 and $2F03–$2F08. The source subsequently composites
these bytes into VDC tiles. The helper stops before composition.

The authenticated compact font accessor contains 120 six-row entries.
The source can address all 256 byte values, but the helper rejects
indices above 119 because their glyph meaning is unproven. It also
requires $9D in 0–7, the pixel position within a tile. The caller owns
$A0, cursor movement, and control-byte handling. US $A31C handles
zero, line feed and carriage return before calling $A110.

JP and US share the 720 compact font bytes at user-data offsets
$099800 and $09A000 respectively. JP's main glyph path uses a
different BIOS-backed renderer. The boot profile retains these bytes directly
from the authenticated raw Track 02 image. The production helper consumes
that bounded copy and does not link the historical font catalog.

The optional verifier checks original Track 02 identities, the
compact font and the US instruction span. Set
`FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` to private BIN paths. With neither
file staged it exits 77.
