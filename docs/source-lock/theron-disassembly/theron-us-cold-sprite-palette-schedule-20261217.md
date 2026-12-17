# Theron cold sprite palette schedule

After the first sprite palette wait, JP and US $D637 copies
the live $411D/$411E pair repeatedly into $28BC..$28DB. The
source changes the destination low byte to $20 and queues 16 colors.
The schedule adapter reads the pair from the caller's live MPR2
bank, then resumes the existing source-scoped wait continuation.
The caller owns IRQ delivery, wait completion and the bank mapping.

The US frame-5135 reference records $68:4375 as the last writer
of VCE $100..$10F at frame 2948 and $120..$12F at frame 2949.
The native scheduled IRQ flushes match these 32 colors. Their
little-endian FNV-1a 64 digest is `2c3cb5f4b23efc64`.
The intervening $110..$11F colors depend on the live scratch tail
and are outside this comparison.

The schedule test reads the pair from authenticated JP/US BIN/ISO
and exercises a changed live bank view separately. The optional
`tests/test_theron_v1_us_cold_palette_reference.py` verifier
checks the pinned private capture and recomputes the digest. Set
`FIRESTAFF_THERON_US_COLD_FRAME_OWNER_DIR` to its directory.
The verifier returns 77 when the directory is unset.

This establishes the bounded palette schedule with explicit caller
events. The test supplies timer changes and IRQ flushes. Native host
timing, the scratch tail and full-frame ownership remain outside
the comparison.
