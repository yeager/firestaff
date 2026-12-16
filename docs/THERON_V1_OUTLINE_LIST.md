# Theron outline lists

`theron_v1_outline_list_to_vdc` consumes the inline records of the
$70:BA4A drawing routine. Each record contains x1, x2, y1 and y2.
$BA58 tests x1 for $FF before reading the other bytes. The source uses
an eight-bit Y index starting at one, so the bounded bridge admits at most
63 records and requires the terminator before the index wraps. The caller
supplies the selected surface and color. The consumed length includes
the terminator and excludes any following commands.

The bridge preflights every record and its destination before writing.
It preserves the record order through the existing outline VDC bridge.
It rejects reversed and zero-height records, destination wrapping and
unsupported VDC increments. It leaves the device and consumed output
unchanged on rejection. CPU registers, timing and bank selection remain
outside the bridge.

## Source and live evidence

The authenticated JP Track 02 raw SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.
The bank projection is described in [rectangle drawing](THERON_V1_RECT_DRAW.md).
The isolated cold run matched the existing frame-4300 VRAM, VCE, SAT,
surface and VDC state byte for byte. It observed $68:4933 calling $70:BA4A
with five records, and $68:4E57, $4E6B and $4EA4 with one, one and three
records respectively. The first list is reached after the $6B:C7E5
banked call to $68:4927. The source $68:4933 list begins
`09 5F 08 1F` and ends with $FF. The $70:BB54 and $BBB4
VWR writes belong to the horizontal and vertical drawing paths.

The observed $68:4175 list contains a zero-height record. This bridge
rejects that complete list until the original zero-height behavior is
established. It does not derive selection of the list from the map.

Run `tests/test_theron_v1_outline_list_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` pointing to the private raw track.
Set `FIRESTAFF_THERON_V1_OUTLINE_LIST_TEST_BINARY` to the compiled
C test to exercise the admitted and rejected source lists through the
native bridge. Missing media exits with status 77. Keep media and traces
outside the repository.
