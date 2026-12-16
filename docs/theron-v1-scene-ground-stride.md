# Theron ground stride continuation

The JP and US Track 02 source spans at bank $69:$C71A..$C747 match.
The reader authenticates the complete BIN or ISO and checks the instructions.
When $92 is zero, $C71A skips the call to $CA98. If $20 is at least $C8,
the source clears $20, adds its previous value to $A0 and increments $A1
on carry. It then adds the signed byte $96 to the 16-bit $22:$21 pair.
The helper stops at RTS and returns the accumulator value. Binary arithmetic
is required. The nonzero-$92 call, flags, stack and IRQs remain outside
the helper.

The source test exercises all pairs of byte values with boundary and wrap
cases using authenticated JP/US BIN/ISO source. The optional cold JP trace
comparison uses a private Mednafen 1.32.1 PCE Fast instruction hook that
records live registers and zero-page bytes before $C71A and $C747 for the
zero-$92 path at frames 4230–4245. Its 384 complete pairs are pinned by
SHA-256
`bf3f41062ffaa7512d1bbbd97a3e9a805ebb59576472a1179649ced5ffacef2c`.
The capture and game media are not distributed. Set
`FIRESTAFF_THERON_TRACK02_JP_RAW` to the authenticated JP BIN, compile
`tests/test_theron_v1_scene_ground_stride.c` with assertions enabled and
the native Theron library and stride source, then run
`scripts/verify_theron_ground_stride_trace.py --trace PATH --test BINARY`.

The trace checks observed accumulator, unchanged X/Y and stack pointer, and
the affected zero-page bytes at RTS. It does not check CPU flags or establish
which higher-level scene dispatcher owns the call. The $C71A entry can be
reached from several drawing paths.
