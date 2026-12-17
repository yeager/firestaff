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

The initialization branch at 0x06019058 through 0x060190c0 selects the
turn sign from the low input-selector byte, multiplies the signed speed
by the signed scale and stores the low word as both remaining turn and
rate. The native `nexus_v1_saturn_turn_begin` implements the observed
left and right branches. The paired initialization register capture
checks all 16 events, including the changing speed during the holds.
The speed producer at 0x06010074 squares a signed 16.16 accumulator
using the fixed-point multiply at 0x060873b0. It returns the signed high
word, limited by the source comparison to 288. On the store path it adds
the supplied increment to the accumulator. The native
`nexus_v1_saturn_turn_speed` reproduces this operation.

Three paired deterministic captures bind the speed accumulator reads,
the independently captured increment stores and the initialization speed
register. All 16 held-input events match. The observed increment is
0x3000, and the first eight speeds are 100, 103, 107, 111, 115, 119, 123
and 127. The source resets the accumulator to 0x0a0000 after each hold.
A further 60-frame hold verifies 38 accumulator stores and 22 limit-path
events. The accumulator remains at 0x112000 on the limit path and the
returned speed is 288. The host input timing remains unverified in live play.

Build the position library and run the verifier with a complete scoped
placement-write capture containing high WRAM and its trace receipt.

```sh
cc -std=c11 -shared -fPIC -Iinclude src/nexus/nexus_v1_saturn_position.c -o /path/to/position.so
python3 -B scripts/verify_nexus_turn_step.py /path/to/capture --position-library /path/to/position.so
```

For a capture with the paired active-turn register trace, add
`--read-dump /path/to/capture` to validate the observed tick counts.
Add `--init-dump /path/to/capture` for the paired initialization registers.

Retail memory and captures remain outside the repository.

To verify the speed producer with paired captures, run

```sh
python3 -B scripts/verify_nexus_turn_speed.py \
  --speed-dump /path/to/speed --input-dump /path/to/increment \
  --init-dump /path/to/initialization --position-library /path/to/position.so
```

The native `nexus_v1_saturn_turn_input` combines the observed speed,
initialization and active-step branches. Its idle branch restores the
source accumulator value and preserves the angle. The caller supplies
the selector, increment, scale and ticks. It covers the turn-only
input path. The eight-frame viewport test uses this function to derive
yaw before rendering the captured scene.

The combined turn verifier accepts `--motion-input-dump /path/to/increment`
alongside `--init-dump`. It replays the native turn-only input path from
the independently captured increment stores and input selectors. The
60-frame hold matches the source angle and remaining turn on every frame.
Without a paired active-turn register capture the verifier infers one tick.
