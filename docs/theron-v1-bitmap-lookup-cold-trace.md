# Theron bitmap lookup cold trace comparison

This optional test exercises the existing native bitmap lookup flow against
the private cold JP PCE Fast instruction capture with SHA-256
`2680998e66c0ecc8fd19da5761da2ed38d548105765bc1857614663bce0e726b`.
The capture and game media are not distributed. Set
`FIRESTAFF_THERON_TRACK02_JP_RAW` to the authenticated JP BIN, compile
`tests/test_theron_v1_bitmap_lookup_cold_trace.c` with assertions enabled
and the native Theron library, then run
`scripts/verify_theron_bitmap_lookup_cold_trace.py --trace PATH --test BINARY`.
CTest uses `FIRESTAFF_THERON_BITMAP_LOOKUP_COLD_TRACE` for the trace path
and skips the test when the trace or JP media is not configured.

The instruction hook sampled CPU registers, zero page, MPR5 and its first
256 mapped bytes before the source instructions at $C6EC, $C956, $C95C,
$C964, $C972, $C97A and $C71A in bank $69. The trace has 8192 rows,
including two leading rows that do not establish an unmasked transaction.
The remaining 234 complete zero-$92 transactions contain 3744 words.
The test checks the sampled windows against the authenticated JP source
banks, the ordered CPU store bytes against the native VWR observer, and
the inferred native addresses and $99/$9A values.

The test uses a cleared native VDC with increment one. The capture does
not independently record VDC addresses or control-register increments.
It does not prove a connection to a world dispatcher, test the masked
or nonzero-$92 paths, or establish IRQ timing. The native flow requires
the source jump patches to have been installed.
