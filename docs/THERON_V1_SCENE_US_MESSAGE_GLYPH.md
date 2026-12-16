# Theron US scene message glyphs

The bounded US bridge draws a selected message plan into an explicitly
supplied VDC surface. It uses the authenticated compact font and the existing
US glyph preparation, tile compositing and VRAM transport.

In US Track 02, bank $68:$5E60 calls $71:$A30A and $A319 after mapping the
glyph code. $A30A copies the helper table and supplies X/Y to $A2A4. That
routine indexes the surface table at $4848, adds twice (X & $F8) to the
surface word base, and adds (Y >> 3) row strides. $A2F7 sets $A0 to 6.
$A319 reads the terminated string, dispatching $0A/$0D separately and
calling $A110 for glyph bytes. $A342 decrements $9F and advances the
cursor by $A4, moving 16 words on each 8-pixel wrap. The wrapper restores
the prior $2873 and $9F. The bridge takes already split lines, so embedded
controls are rejected. It admits printable $20..$5F and source table
indices 0..10. Source $A110 has additional behavior for surface $0B,
which remains outside the retained table.

The caller supplies the source-selected plan, surface index ($07), color
($09) and mask mode ($2875). The bridge does not prove that $C2DC is
reached or that a given surface is selected during live gameplay. It
rejects physical address wrapping and non-unit VDC increments. It
preflights the complete operation before mutating the device.

JP $5E93 sets $A0 to $10 and sets bit 0 of $A3. JP $A148 then selects
the BIOS glyph path, including the $E060 call at $A197. The compact
font bridge cannot reproduce those 16x16 BIOS glyphs. JP requires an
authenticated BIOS font provider and its separate glyph compositor.

The media-gated test checks both US BIN and ISO, six source-derived
messages, two explicitly selected source surfaces and both mask modes.
It compares complete VRAM against an independent pixel reference and
checks failure atomicity. It does not claim a live message trace.
