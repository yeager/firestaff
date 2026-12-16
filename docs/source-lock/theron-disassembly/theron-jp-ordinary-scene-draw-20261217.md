# JP ordinary scene text to VDC

The ordinary $5E93 wrapper enters $71:A47D. The string loop at
$A497 reads a byte, or a high/low pair, and calls $A120. The
$A144 branch selects the compact font for a single byte when
$A3 bit 0 is clear. Otherwise it calls the System Card font
function at $E060. $A1A5 normalizes the returned sixteen rows
and sets the advance. The compact path at $A2B6 uses six source
rows and the $A0 advance. $A474–A478 sets $A0=6 and clears $A3.
$A4BB advances the cursor by $A4.

The bridge composes the authenticated compact font, System Card
glyph source and $A209 VDC compositor. It accepts a prepared
ordinary record, the live surface entry and caller-owned cursor
and flags. It uses the $0C surface and $80 color set by the
ordinary wrapper. The borrowed System Card buffer must remain
alive and immutable. No original media is embedded.

The bridge preflights all glyphs and physical tile bounds before
issuing VDC operations. It excludes control codes, alternate
paths, wrapping and unsupported compact indices. CPU scratch,
line handling, final cursor state and timing remain caller-owned.
The caller must establish the live $A47D entry and flags.

The optional test uses JP BIN and ISO with the authenticated System
Card. It renders all ordinary records at four cursor/flag settings
and compares VRAM to a pixel reference. The test verifies rejection
without device changes for an invalid lead byte. The source and
compositor tests independently verify the BIOS instruction path
and tile operations.
