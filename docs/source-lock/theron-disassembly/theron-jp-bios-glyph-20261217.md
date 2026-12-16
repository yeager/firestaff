# JP ordinary scene glyph source

The ordinary JP renderer at $71:5E93 enters the string loop at
$71:A47D. The loop passes a single byte or a high/low pair to $71:A121.
The $A144–A176 branch maps space, period and parentheses to $8140,
$8144, $8169 and $816A. Other single-byte characters use $82 and
the input byte plus $1F. A high byte bypasses this mapping.
$A182–A199 sets $F8/$F9, destination $2F54, and $FF=0 before
JSR $E060. For single bytes $A148 branches to the compact glyph path $A172 when
$A3 bit 0 is clear. The BIOS mapping applies when it is set. High-byte
pairs reach $A177 regardless of $A3. The compact path is outside this helper.

The verified headered System Card 3 image has MD5
ff1a674273fe3540ccef576376407d1d and SHA-256
df4f75feebb95e53dfef72dea0787df743e3474ba046ff5a4cb88e34dda93ff1.
Its $E060 vector jumps to $F124. $F1E3 converts the code using the
row offsets at $F27E. With the game's $FF=0, $F17D–F1B5 maps the
32-byte glyph into the ROM window and $F1B6–F1C3 copies it to $FA.
The mapped physical ROM offset is $10000 + 32 times the resulting
16-bit ordinal. The file has a 512-byte header. The helper borrows
the authenticated immutable firmware and reads the offset table and
glyph directly from it. The caller must keep the buffer alive and
unchanged. No firmware data is included in source.

The helper accepts Shift-JIS lead ranges $81–9F and $E0–EF and
rejects invalid trails and offsets beyond the available ROM. The BIOS
also accepts some non-lead bytes; those out-of-table inputs are
deliberately unsupported. The returned bytes precede the $A1A5
normalization and the caller-owned VDC operations. String control
codes, line handling, compact glyphs, and live cursor state remain
caller-owned.

The optional test takes the authentic JP BIN, JP ISO and System Card
image. Its independent instruction interpreters execute the original
$A144 game branch for both $A3 bit-0 states and the BIOS $F1E3 routine
for every applicable input. The resulting ROM bytes are compared to the
C projection. The ordinary string setup at $A474–A478 clears $A3 and
sets $A0=6, so ordinary single-byte characters take the compact path
unless another caller changes $A3. High-byte pairs still use BIOS. It also checks firmware corruption and
invalid inputs. The test does not establish a live scene dispatch or
prove the caller's $A3 state.
