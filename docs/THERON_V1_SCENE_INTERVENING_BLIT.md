# Intervening scene rectangle

The $C85D call on JP issues $B920 with inline bytes
`00 0A 16 45 09`. $B920 treats the first two bytes as color and x
and reads y, width and height from the next three. With $07=8,
$B8C3/$B8DF select surface entry 8. The native bridge uses the
existing rectangle VDC implementation on that surface.

The source reads and writes complete 16-word tiles, preserving the
uncovered pixel bits. The bridge preserves the same ordered VWR commits
under the one-word VDC increment condition. CPU scratch, VDC read
timing, and final register state remain outside its contract. It handles
only this fixed command. The surrounding $5E3A calls remain separate.

The private cold JP capture at frame 4235 records entry $70:B920 and
return to $6B:C877. Surface 8 is `0C 04 00 52 50 35 1C 08` and
the VDC control value is $00C8. The full before/after VRAM snapshots
are equal because this rectangle clears already-zero pixels. The
ordered VWR capture is therefore required for the stronger check.
The snapshot SHA-256 is
`4e7af894b8605f674e9ad7174289193cf8228f1640ac6c2d4c9b2a7986fdf34d`.
The ordered VWR trace SHA-256 is
`d3765fe01689ee0db7731cab738ba625c034386612151b1d6ff519628bfde616`
and contains 288 commits. Keep captures and original media outside the repository.

Run the source test with authenticated JP/US Track 02 BIN or ISO.
For the native test pass the private capture prefix as its sole argument.
It reads `.before.vram`, `.after.vram`, `.before.txt` and `.vwr`
and compares all ordered VWR commits and the final full VRAM image.
