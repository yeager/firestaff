# Theron's Quest V1 outline records

`theron_v1_outline_draw` applies one ordered $BA4A record to the VDC word
buffer used by `theron_v1_rect_draw`. The record contains x1, x2, y1 and y2,
with the color supplied separately. The original list ends with $FF in the x1
position. List parsing and surface selection remain the caller's responsibility.

Bank $70 $BA4A reads four bytes per record. At $BA72 it draws the top and
bottom horizontal spans, including both x endpoints. $BA94 calls $BB5D for
the left and right vertical spans, starting at y1 and stopping before y2.
When x1 equals x2, only the single vertical span is drawn. $BABF and $BB5D
use $B8DF for VDC addressing. $BAE5 and $BB86 merge pixels into the tile
buffer, with the latter selecting a single bit through the table at $BB7E.

## Evidence

The source is JP Track 02 raw SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
The source offset convention is described in
[rectangle drawing](THERON_V1_RECT_DRAW.md).

A cold JP run observed $4E57 calling $BA4A with color $02, surface $03 and
record `02 14 09 1a` at frame 4235. Surface entry 3 has base $4800 and
row stride $90 words. The first 192 writes for this record comprise six
horizontal tiles at $BB54 and six vertical tiles at $BBB4. The test checks
their order and addresses and compares the covered bits against native output.
It preserves the distinction between covered bits and unknown prior pixels.

The bounded probe and VWR trace have SHA-256 identities
`bdf5fd71338997646eb47601eea6bf74f7fa901c3fba2c419053a27f1cae4e36` and
`8cf0578ae8e230e6a492999867437e098cd411e147baaabb9a05ab34de1cd74f`.
The source test reads private inputs from `FIRESTAFF_THERON_TRACK02_JP_RAW`,
`FIRESTAFF_THERON_V1_OUTLINE_PROBE` and
`FIRESTAFF_THERON_V1_OUTLINE_VWR`. When capture paths are supplied, set
`FIRESTAFF_THERON_V1_OUTLINE_TEST_BINARY` to the compiled outline test.
Missing original media exits with status 77. Keep media and traces private.

## Scope

The `theron_v1_outline_to_vdc` bridge applies the same segments through
the native VWR transport. It requires a one-word increment and validates
the complete destination before writing. Its test can supply the native
sample, coverage mask and observed native VWR address sequence to the
source verifier above. The bridge preserves segment order, while CPU
timing and scratch registers remain caller-owned.

The helper accepts ordered records with positive height and a horizontal span
representable in one byte. Reversed, flat, sentinel and out-of-buffer records
are rejected before writing. It does not emulate CPU scratch state or VDC port
timing. The live draw selector at bank $68 $4E2C takes A as the drawing case
and X as the surface index offset by three. The observed case $01 reaches
$4E57. This establishes the immediate caller and record, with further work
needed to derive every selector and record from live map state.
