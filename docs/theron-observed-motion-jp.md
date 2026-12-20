# Observed JP movement receipt

An isolated cold JP run with PCE Fast 1.32.1 produced two coordinate
changes at the observed `$C1FC` TII and `$C203` continuation. With
Button II held, the sampled coordinates changed from (2,3) to (3,3),
then (3,3) to (3,4). The recorded pad value was `$01` at both
copies. The source copy is at raw Track 02 offset `$A2A1C` in the
authenticated JP Rev. 1 BIN. The reference trace SHA-256 is
`90abd3859b631a209fc01c294f895daadfd2aa1bdb3711cf5823f49f8f4f87b0`.

This was a separate run from the II+UP reference. Run, I, II and the
arrows were explicitly bound to Return, Z, X and the arrow keys.
After five seconds, hold Return for four seconds, wait three seconds,
hold Z for four seconds, wait two seconds, hold Z for four seconds,
wait two seconds, then press Z sixteen times for one second with
one-second gaps. Wait one second. For each of Up, Right, Up, Left,
Down, Up, hold X, wait 0.5 seconds, hold the arrow for three seconds,
release it, wait 0.5 seconds, release X and wait one second. Timing
depends on host scheduling. Window captures after the first two
moves show different views. The trace is an instruction-boundary
observation, not a complete write history or a proof of all input
and collision behavior. The initial BRAM allocation contains an empty
record and the run did not establish a stage clear or a progressed
game save. Emulator snapshots are not game saves.

The reference uses the read-only save/motion observer whose source
SHA-256 is `c74099126ef8c1bea3e53bbb0c4f4deaf81701e43856be7ef333e141aa26d1d3`.
Its executable SHA-256 is
`7f253e92a8deda35d4b8f00cde7fca3673ab29d09a56f004efb489255ba3b178`.
The observer and executable are private artifacts. The verifier
checks the executable identity, original media identities, source
instruction and ordered trace pairs. It cannot authenticate an
untrusted trace by itself. Use `--reference` to require the exact
recorded trace as well. A fresh capture can have a different event
sequence and may not meet the two observed transitions.

```sh
python3 scripts/verify_theron_observed_motion_jp.py --reference \
  --trace "$TRACE" --track "$JP_TRACK02" --cue "$JP_CUE" \
  --binary "$OBSERVER_MEDNAFEN" --bios "$SYSCARD3"
```

All artifacts remain outside Git. With no arguments or environment
configuration the checker exits 77. With partial configuration or
mismatched evidence it fails. The CUE hash does not authenticate
referenced audio files. No native gameplay parity is implied.
