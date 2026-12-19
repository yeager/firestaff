# Candidate TII comparison

This opt-in diagnostic compares a source-qualified two-byte transfer with a
preceding observed pad read. It does not establish movement, collision,
map identity, or mouse parity. The original JP capture documented in
[the observer notes](theron-pce-fast-tii-position-observer-20261029.md)
uses II+UP and a saved state. Cold-start identity is a separate requirement.

Use the PCE Fast input and movement-context observers from the existing capture
tooling in the same run. Both files must contain their shared-event-sequence
headers. Verify original media, firmware, state and capture hashes separately
with the appropriate existing verifier. A matching log header alone does not
authenticate a capture.

In a **private** source copy, generate the two diagnostic translation units
with new output paths, then replace the corresponding files in that private
copy before building the existing `test_theron_v1_native_frontend` target.
The native game-command unit is linked together with the generated frontend
test unit. Neither generated unit belongs in the production build.

```sh
python3 scripts/instrument_theron_candidate_tii_native.py   src/theron/theron_v1_native_game_command.c /private/scratch/game_command.c
python3 scripts/instrument_theron_candidate_tii_frontend.py   tests/test_theron_v1_native_frontend.c /private/scratch/frontend.c
```

With the private test executable and authenticated media environment configured,
run the existing frontend handoff runner with a native world replay. For example,
use `FIRESTAFF_THERON_WORLD_PROBE=script`,
`FIRESTAFF_THERON_WORLD_PROBE_FRAME` set to the first stimulus frame, and
`FIRESTAFF_THERON_WORLD_PROBE_SCRIPT` set to the independently matched
input plan. Capture both stdout and stderr. Native and reference frame origins
can differ. Select corresponding frames or ordinals only after independently
aligning game state and the preceding input history.

```sh
python3 scripts/compare_theron_candidate_tii.py   --input /private/reference.input --reference /private/reference.movement   --native /private/native.log --mask 0x12 --lag 16
```

The comparator requires the observed $C1FC mapping, MPR1 $F8, the ordered
$20B4/$20B5 reads and $2040/$2041 writes, and a recent matching input sample.
The reference input must be a physical game poll at $44C1 or $44D2 with the
same scripted mask. Native samples record the host pad value at a physical
port read. This does not prove that the sample caused the transfer. Repeated
transfers can be idempotent. Inspect the event history, screen and map state
before interpreting a match. The existing observer has bounded coverage and
may omit writes. Missing evidence is a failure, not a match.

The native diagnostic uses the frontend test's completed-frame counter and
prints only in the private instrumented build. Mouse motion and click mapping
require separate SDL event and port traces. The parser unit tests use
synthetic rows solely to test parsing and rejection.
