# Nexus Saturn turn step

The active turn branch at SH-2 addresses 0x06018bfc through 0x06018c36
multiplies the signed rate and tick count, sign-extends the low word, and
limits its magnitude to the remaining turn. The angle and remaining turn
are stored as words. The native helper implements this operation.

The paired Ymir input capture from 2026-12-17 contains one left and one
right turn. The verifier compares both source angle and remaining-turn
writes against the native helper. A single active tick is inferred for each
event. The capture does not establish multi-tick timing or the active flag
lifecycle. Those remain the responsibility of the caller.

A second paired capture holds each direction for eight input frames. It
contains 16 turn events, with source rates 100 through 127 and -100 through
-127. The active-turn register snapshots establish a tick count of one
for these events. The verifier checks the rate, multiplication result and
both source writes for each event using the paired snapshots.

Build the position library and run the verifier with a complete scoped
placement-write capture containing high WRAM and its trace receipt.

```sh
cc -std=c11 -shared -fPIC -Iinclude src/nexus/nexus_v1_saturn_position.c -o /path/to/position.so
python3 -B scripts/verify_nexus_turn_step.py /path/to/capture --position-library /path/to/position.so
```

For a capture with the paired active-turn register trace, add
`--read-dump /path/to/capture` to validate the observed tick counts.

Retail memory and captures remain outside the repository.
