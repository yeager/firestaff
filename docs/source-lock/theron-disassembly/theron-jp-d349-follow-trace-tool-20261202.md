# Theron JP PCE Fast `$D349` Follow Trace Tool (2026-12-02)

## Purpose and evidence boundary

The existing controller follow begins at the first `$44D2` instruction fetch.
It can therefore miss the input-dependent `$D349` path. This optional hook
starts at the `$D349` instruction fetch only when the accumulator is `$10`,
then records a bounded instruction window for later comparison with authentic
JP Track 02 bytes and a cold neutral control.

An authentic cold UP capture with a 4,096-row bound applied all 24 scheduled
inputs and emitted the full window. It still stopped before the later
`$D334/$D337` consumer branch and the wrapper rejected the capture: no
`$E11D` handoff was observed before timeout. Eight shared event-sequence
increments between the end of the instruction window and a later `$D334` read
do not bound the missing instruction count because the capped observer no
longer increments that sequence. Some emitted instruction windows also do
not occur in the raw BIN, so they require runtime-write provenance. The hook
alone cannot establish RAM-field semantics, party coordinates, movement,
gameplay, or native Theron parity.

## Contract

`scripts/instrument_mednafen_theron_pce_fast_d349_follow_trace.py` inserts the
observer immediately before PCE Fast opcode cycle dispatch. It requires unique
fetch and dispatch anchors, the pre-captured logical instruction PC, and the
shared event counter. Re-running the installer is idempotent when its unique
marker is present; missing or duplicate anchors fail closed.

The capture wrapper exposes
`THERON_CAPTURE_PCE_FAST_D349_FOLLOW_LIMIT`, with `0` disabling the observer
and values `1` through `8192` enabling it. The 8,192 value is a fail-safe
ceiling, not an evidence-based guarantee that the consumer branch fits. The
observer records the pre-execution `$D337` BNE fetch and predicts its next PC
from lazy `HuCPU.ZNFlags`; PCE Fast's BNE handler in
`src/pce_fast/huc6280_ops.inc` tests the low byte, not `P_local`. A nonzero low
byte predicts `$D346`, while zero predicts fall-through `$D339`. The very next
opcode fetch must match that address for `status=target_successor`. A different next fetch ends with
`status=unexpected_successor`; a nonmatching branch opcode ends with
`status=branch_mismatch`; the row cap ends with `status=row_limit`. Any
partial trace is reported separately by the wrapper. An enabled
observer requires
`THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast`. It writes a dedicated
`${THERON_LIVE_TRACE_OUTPUT}.d349-follow` sidecar and reports its status and
SHA-256 in the capture receipt. The emulator trace records the one-shot trigger
at logical PC `$D349` with A=`$10`, then up to the configured number of
instruction rows. Each row includes opcode/code bytes, logical and physical
PCs, registers, all eight MPR values, and a shared capture event sequence.

## Verification

The focused instrumenter test covers the source anchors, trigger predicate,
row bound, marker idempotence, duplicate/missing anchor rejection, and build
and wrapper integration. The 4,096-row capture used a binary with SHA-256
`c559d862681fb069ad1bb3a8f3f67db61115ceaf054ae9c8b85d69e39d351e4e`; its
sidecar SHA-256 is `0b33a0bba1e2dc797119fd0bd75f055ba26b1471d09af695d2bbc46d8cf3852a`.
Three authentic-source comparison loops verified matching windows where
present but found 36 captured eight-byte windows absent from the raw BIN,
including runtime-bank code near `$C6xx`. The raw bytes alone therefore do
not bind every executed row to a retail source occurrence. The earlier
2,048-row binary SHA-256 was
`8a9654b3653a51688352a4fd82c34f64a1783e17ed96994aeaa1b3c00f011f99`.
The status-aware successor extension passed three focused instrumenter loops
on TRV2. The broader capture-wrapper test passed once locally and once on TRV2;
its optional USA Backup RAM case skipped because that authentic file was
unavailable in the TRV2 checkout. The extension built successfully in an
isolated Mednafen 1.32.1 PCE Fast tree. The resulting
binary has MD5 `bd2c6840ddb9991c83d4a55d5ac4b331` and SHA-256
`f41c8d920667e63841a84ea6578a6a0e4b2fe9f223cbfedbb9bb5b07163c9cb4`; it
contains the trace marker. An authentic cold UP capture with that binary
emitted all 8,192 rows, validated their logical-to-physical mappings, and
ended explicitly with `status=row_limit`. It did not contain `$D334`, `$D337`,
`$D339`, or `$D346`; the successor stop was not reached in that historical
capture. The corrected independent D334 capture later verified `$D339`; see
the [D334 run 2 report](theron-jp-d334-cold-up-run2-20261203.md) and [run 4
report](theron-jp-d349-up-cold-run4-20261202.md).

These checks verify instrumentation and build integration only. The
controller-wait patch test explicitly selects the PCE Fast configuration
because its assertions cover that core's trace path; its clean-source patch
dry-run is part of the final verification record.

## Companion D334 consumer observer

The D349 post-store instruction window and the later D334 comparison are
separate execution paths. The companion
`scripts/instrument_mednafen_theron_pce_fast_d334_follow_trace.py` observer
arms on a D349 instruction fetch with A=`$10`, opcode `$8D`, and bytes
`8D 12 29`, then waits for logical PC `$D334` with the exact eight-byte JP
reader window `cd1229d00dee2029`. It records the D334 fetch, the
pre-execution `$D337` BNE fetch, P, and lazy `HuCPU.ZNFlags`, then requires the
very next opcode fetch to match the predicted `$D339` or `$D346` address. A different PC is
`unexpected_successor`; it cannot be mistaken for a later fetch at either
address. The main-RAM writer sidecar must independently confirm the `$D349`
store. The capture wrapper exposes
`THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT`, with `0` disabling it and values
`1` through `1000000` bounding post-arm instruction fetches. Its sidecar and
receipt are independent of the D349 row cap. The observer does not read
`$2912`; join its shared event sequence with the main-RAM consumer sidecar.
Seven identical raw JP source candidates remain, so the byte window does not
identify which copy was loaded. The branch and successor alone do not assign
field, movement, or gameplay semantics. See the [D334 contract](theron-jp-d334-follow-trace-tool-20261203.md).

## Next evidence step

The matched neutral capture reached frame 4240 with no D349 trigger. The
separate D334 observer's authentic cold UP result now records a complete
instruction and `$2912` writer/read join; see the [D334 run 2 report](theron-jp-d334-cold-up-run2-20261203.md).
The next evidence step is to bind runtime-bank instruction bytes through
code-write provenance and join the executing window to a unique CD-to-RAM load
occurrence, then close the `$E11D` handoff/transition gate. Do not assign
movement or coordinate semantics from the follow window alone. See the [UP run 2 report](theron-jp-d349-up-cold-run2-20261202.md),
[UP run 3 report](theron-jp-d349-up-cold-run3-20261202.md),
[UP run 4 report](theron-jp-d349-up-cold-run4-20261202.md),
[neutral control report](theron-jp-d349-neutral-cold-run1-20261202.md),
[run 1 short-capture rejection](theron-jp-d349-up-cold-run1-rejected-20261202.md),
[current Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return)
and [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
