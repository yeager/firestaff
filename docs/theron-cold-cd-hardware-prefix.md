# Cold CD command selection prefix

The System Card 3 ROM source windows at $E900 and $E944 are
checked by `scripts/verify_theron_syscard_cd_hw_prefix.py` against
the pinned original ROM. No ROM is required at runtime.

At $E900 the source reads $22A4 and loops while it is nonzero.
The clear path zeroes $229B, writes $81 to $1801, and tests bit 7
of $1800. A set bit branches to $E913. A clear bit writes the
accumulator to $1800 at $E944, clears X, and reads $1800 again.
The source masks bit 6 and branches to $E95A when set, or falls
through to $E94F when clear.

The live mapped bus must route these accesses to its CD device.
The reference PCE Fast CD implementation reads the bus BSY,
REQ, MSG, C/D and I/O signals at $1800. It writes the data bus
at $1801 and pulses SEL on a write to $1800. Both operations can
change hardware state, so the helper performs each access once.
The caller owns device progression and must advance the returned
instruction cycles and arbitrate IRQs before the next step.

The helper stops before $E913, $E94F or $E95A. The delay loops,
remaining command handshakes, data phase, errors and service
returns remain outside its scope. It accepts only the observed
cold caller stack frames. The test scripts device inputs to check
branches, IO order, busy polling and failed writes; it does not
claim a completed CD transaction.

The timed stage-two owner can execute the command builder, read prefix and
hardware prefix from a caller-owned, source-initialized $F104 state.
It advances the shared clock for each instruction and stops before the
hardware branches above. The initialization at $EC05 and the remaining
handshake require separate implementation. The timed test supplies an
explicit controlled entry and verifies the boundary on original game data.
