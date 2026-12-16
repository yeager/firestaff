# Theron scene draw dispatch

The ordinary path at JP $68:5C8C (US $68:5C8E) selects relative bank
$0B and reads two indexed pointer columns into $8A/$8B. Selector $40
takes a separate branch. The far call enters a routine that copies
the zero-terminated bytes at ($8A),Y into $27F3. The pointer addresses
data in the mapped bank, rather than an executable far target.

The columns are 89 bytes apart in both editions. The reader verifies
the regional instruction window and copy routine, then retains the
bounded source records. The record view borrows storage from the boot
profile's source copy. It excludes the terminator from its length. The
copy helper includes the terminator in the caller-owned scratch buffer.

The helper does not derive the selector from a world square or execute
the subsequent drawing operations. Tests compare every admitted record
to the original raw bytes and check the special and out-of-range cases.
Run `tests/test_theron_v1_scene_draw_dispatch_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` or `FIRESTAFF_THERON_TRACK02_RAW`
and `FIRESTAFF_THERON_V1_SCENE_DRAW_DISPATCH_TEST_BINARY` set.
Missing private media or the test binary returns status 77.
