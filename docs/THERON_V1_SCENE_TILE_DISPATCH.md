# Theron scene tile dispatch

The ordinary path at JP $68:5C8C (US $68:5C8E) selects relative bank
$0B, reads the low and high pointer bytes indexed by A into $8A/$8B,
and calls through the $45DD far-call helper. Selector $40 takes an
earlier separate path. The two pointer columns are 89 bytes apart in
both editions. Their entries resolve to bank $6C in the verified BINs.

The source reader checks the regional instruction window and reads the
columns from the mapped source bank. The target helper admits the
bounded indexed path and exposes the encoded pointer, bank and CPU
address. The boot profile retains the table with the other scene assets.
The helper does not derive the selector from a world square or execute
the target drawing routine.

The native test compares every entry to the original raw bytes and
checks the special and out-of-range cases. Run
`tests/test_theron_v1_scene_tile_dispatch_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW` or `FIRESTAFF_THERON_TRACK02_RAW`
and `FIRESTAFF_THERON_V1_SCENE_TILE_DISPATCH_TEST_BINARY` set.
Missing private media or the test binary returns status 77.
