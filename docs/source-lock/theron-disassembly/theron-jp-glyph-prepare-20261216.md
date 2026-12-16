# JP glyph preparation

JP bank $71:$A1A5–A207 processes the 32 bytes left by BIOS $E060
in $2F54–$2F73. Each of the 16 rows consists of a high byte followed
by a low byte. The caller must supply the actual BIOS output.

A nonzero $5E6F selects a fixed advance of 16 without shifting.
Otherwise the routine checks all bytes for a blank glyph. A blank
glyph advances 4. For a nonblank glyph it shifts each row left until
some row has bit 7 set in its high byte. It measures the rightmost
occupied column, adds one spacing pixel, and caps the advance at 16.
The advance is stored in $A4 and used by $A4BB to move the cursor.

The US bank $71:$A111 path instead uses a compact six-row glyph
source. The JP helper does not implement that path, BIOS font lookup,
glyph addressing, cursor wrapping or VDC writes.

The optional verifier checks the original JP and US Track 02 identities
and the respective instruction spans. Set
`FIRESTAFF_THERON_TRACK02_JP_RAW` and/or
`FIRESTAFF_THERON_TRACK02_RAW` to private raw BIN paths. With neither
file staged it exits 77.
