# Stage compact text

At JP $C75C the stage path sets $07=$08 and $09=$08, calls
$5D97 with the stage index, and passes the resulting $208A/$208B
pointer to $5E3A at $C76B. The stage-zero inline command is $0B,$02,$14,$2D.
The first byte is patched from the stage table at $C7C2.
The US call is at $C76A with its relocated callees. The caller must
resolve the live pointer and run the preceding $A47D cursor setup.

The compact path at JP $A2B6 and US $A132 selects six font rows
per glyph. JP $A4BB and US $A342 advance the cursor by $A4 and
move the tile word by $10 on an eight-pixel boundary. This bridge
accepts the resolved glyph indices and cursor, with $A4=6 and
$2875=0. It uses the existing tile compositor. Other text controls,
font modes and caller scratch updates remain outside this path.

The cold JP trace at frames 4234–4235 records $2D14 as
54 48 45 52 4F 4E 00, and $A2B6 receives these six indices.
The first cursor is $93=$5210, $97=$00C0, $9D=$03, $9E=$02,
and $09=$08. The next offsets are 1, 7, 5, 3 and 1.
The ordered 160 VWR commits at indices 2864..3023 of the private
full $C7E5..$C81D capture and the resulting full VRAM match
the native execution. The test replays the preceding reference
writes to initialize VRAM. Media and captures remain private.
