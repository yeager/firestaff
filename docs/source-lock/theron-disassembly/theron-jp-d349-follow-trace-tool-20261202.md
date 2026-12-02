# Theron JP PCE Fast `$D349` Follow Trace Tool (2026-12-02)

## Purpose and evidence boundary

The existing controller follow begins at the first `$44D2` instruction fetch.
It can therefore miss the input-dependent `$D349` path. This optional hook
starts at the `$D349` instruction fetch only when the accumulator is `$10`,
then records a bounded instruction window for later comparison with authentic
JP Track 02 bytes and a cold neutral control.

An authentic cold UP capture triggered the hook and produced 2,048 rows. All
rows match seven previously identified byte-identical occurrences in the
authentic JP Track 02 image, but the loaded occurrence remains unknown and the
full wrapper rejected the run without a completed handoff. See the [run 2
report](theron-jp-d349-up-cold-run2-20261202.md). The hook alone cannot
establish RAM-field semantics, party coordinates, movement, gameplay, or
native Theron parity.

## Contract

`scripts/instrument_mednafen_theron_pce_fast_d349_follow_trace.py` inserts the
observer immediately before PCE Fast opcode cycle dispatch. It requires unique
fetch and dispatch anchors, the pre-captured logical instruction PC, and the
shared event counter. Re-running the installer is idempotent when its unique
marker is present; missing or duplicate anchors fail closed.

The capture wrapper exposes
`THERON_CAPTURE_PCE_FAST_D349_FOLLOW_LIMIT`, with `0` disabling the observer
and values `1` through `4096` enabling it. The previous cold UP capture used
the historical 2,048-row bound; the larger bound is intended to include the
consumer branch successor that fell just beyond that capture. An enabled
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
and wrapper integration. The updated 4,096-row bound and capture-wrapper
validation passed three TRV2 loops. An isolated Mednafen 1.32.1 PCE Fast build
completed on TRV2; the resulting binary contains marker
`FIRESTAFF_THERON_PCE_FAST_D349_FOLLOW_TRACE_V1` and has SHA-256
`c559d862681fb069ad1bb3a8f3f67db61115ceaf054ae9c8b85d69e39d351e4e`. The
previously installed binary from the original 2,048-row implementation had
SHA-256 `8a9654b3653a51688352a4fd82c34f64a1783e17ed96994aeaa1b3c00f011f99`.
The broader controller-wait patch test also passed its clean-source patch
dry-run after its invocation was corrected to enable the PCE Fast core tested
by that suite. On authentic cold run 2, three source-comparison loops matched
all 2,048 emitted instruction rows to each of seven known JP Track 02 copies;
the result verifies bytes but does not disambiguate the loaded occurrence.

These checks verify instrumentation and build integration only. The
controller-wait patch test explicitly selects the PCE Fast configuration
because its assertions cover that core's trace path; its clean-source patch
dry-run is part of the final verification record.

## Next evidence step

The matched neutral capture reached frame 4240 with no D349 trigger, while
the UP capture triggered during its scheduled UP hold. Repeat the same
authentic cold UP route with the 4,096-row bound and verify whether the
`$D334` comparison and branch successor are captured.
Join the executing window to a unique CD-to-RAM load occurrence and close the
`$E11D` handoff/transition gate. Do not assign
movement or coordinate semantics from the follow window alone. See the [UP
run 2 report](theron-jp-d349-up-cold-run2-20261202.md),
[neutral control report](theron-jp-d349-neutral-cold-run1-20261202.md),
[run 1 short-capture rejection](theron-jp-d349-up-cold-run1-rejected-20261202.md),
[current Theron TODO](../../../TODO-theron.md#2026-12-02--capture-the-cold-d349-up-follow-trace)
and [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
