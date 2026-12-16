# Theron bitmap iterator

## Boundary and source

The regional $B920 entry saves $20A7..$20BB to JP $2F2C / US $2F09.
The caller still owns $5981, the source record, $B8C3 and $B8DF setup.
After that setup, $B948 initializes the row, $B959 calls $B9A1 for
each tile, and $B95B tests the horizontal remainder. A positive
byte result after subtracting eight advances $B4/$B5 by $10 via
$B8B7. Otherwise $B970 tests the vertical remainder. A positive
result advances $AA/$AB by $B2/$B3 via $B8A9 and starts a new row.
$B985 restores the saved bytes, loads A=$06 and jumps to the regional
continuation. The helper returns the action and leaves that continuation
to the caller. The arithmetic follows the wrapped byte operations with
decimal mode clear.

The tile helper calls the existing $B9A1 upload transaction on the
supplied bus before advancing. The existing mapped bus resolves every
CPU address through the caller's live MPR array. The iterator makes no
MPR changes. Physical memory callbacks must support ordinary reads
and writes, with non-aliasing scratch and source memory during the
transaction. IRQ timing, CPU flags and source preparation remain external.

## Verification

The source test authenticates regional RAW/ISO media and checks the
regional entry, save/restore addresses, iterator and address helpers.
Run `python3 tests/test_theron_v1_bitmap_iterator_source.py` with
`FIRESTAFF_THERON_TRACK02_JP_RAW`, `FIRESTAFF_THERON_TRACK02_US_RAW`,
`FIRESTAFF_THERON_TRACK02_JP_ISO` or
`FIRESTAFF_THERON_TRACK02_US_ISO` set. Exit 77 means no media was
provided. The legacy RAW variable names are also accepted.

The unit test isolates the upload transaction with a stub, covers
byte wrap and address carry, regional save/restore and live MPR
mapping. The optional trace test also stubs the independently tested
transaction and replays iterator transitions from observed $B95B
states. It checks ordered source PCs, unchanged MPRs and resulting
register bytes at the next tile or exit.

A cold authentic JP trace covered 3 complete runs, 77 tiles,
70 column advances and 4 row advances. Its TSV SHA-256 is
`05120e5e220e731943d30ac7463c20a92fcc4dd30610643e7f7bc2ae7d478bec`.
The private trace is not distributed. Run
`test_theron_v1_bitmap_iterator_trace iterator.tsv` to check a
compatible capture. This does not establish US runtime behavior,
source record selection, full scene ownership, IRQ timing or visual
parity.
