# US glyph tile composition

US bank $71:$A172–A1B2 divides the six prepared glyph rows between
8×8 tiles. It visits the upper-left tile, then the upper-right tile
when $9D ≥ 3, then the corresponding lower tiles when $9E ≥ 3.
The right tile is $10 VDC words after the left tile. The lower tile
adds the caller's $97/$98 stride. The original restores $93/$94
after composition.

$A1D3 and $A1BA select row ranges and the $A100/$A108 masks.
$A1F6–A276 reads 32 bytes from VDC, composites the selected rows,
and writes the tile back. The two bytes at offsets 2r and 2r+1
hold planes 0 and 1; offsets 16+2r and 17+2r hold planes 2 and 3.
Bits 0–3 of $09 select the background plane values, and bits 4–7
select foreground values. Nonzero $2875 replaces both mask and
inverse mask with $FF.

$A342–A360 decrements $9F, adds $A4 to $2873 and advances
$9D/$93 by tile boundaries. The byte additions and word address
wrap as on the processor. The caller owns VRAM I/O, tile aliasing,
glyph preparation, and the initial cursor and color state.

The optional verifier checks the original US Track 02 identity and
instruction spans. Set `FIRESTAFF_THERON_TRACK02_RAW` to a private
raw BIN path. It exits 77 when the media is absent.
