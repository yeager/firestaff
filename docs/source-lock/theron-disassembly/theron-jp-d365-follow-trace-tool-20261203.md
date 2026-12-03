# Theron JP `$D365` comparison-follow trace tool

## Purpose

This opt-in Mednafen PCE Fast observer follows the authentic runtime sequence
at logical PC `$D365` when its eight instruction bytes are exactly
`A5 C9 C9 FF F0 51 C9 00`. It records the `$C9` load, `$D369 BEQ`, and the
actual successor fetch (`$D36B` or `$D3BC`) with the shared event sequence,
physical PC, MPR values, registers, and lazy zero/negative flags. The verifier
joins the operand fetch to a same-event `$20C9` BaseRAM consumer receipt at
physical `$1F00C9`, checks the observed byte and selected branch successor, and
rejects truncated or incomplete rows.

The tooling is reference instrumentation only. It does not change Firestaff's
native runtime or define `$C9` gameplay semantics.

## Build and capture

Build the instrumented PCE Fast Mednafen binary with
`scripts/build_mednafen_theron_irq2_trace.sh`. The build installer applies
`scripts/instrument_mednafen_theron_pce_fast_d365_follow_trace.py` to its
isolated Mednafen source copy. Run the normal authentic-media cold capture
wrapper with:

```sh
THERON_CAPTURE_PCE_FAST_D365_FOLLOW_TRACE=1 \
THERON_CAPTURE_PCE_FAST_MAIN_RAM_CONSUMER_RANGE=20c9-20c9 \
THERON_CAPTURE_MAIN_RAM_CONSUMER_SAMPLE_LIMIT=2097152 \
scripts/capture_theron_mednafen_live_trace.sh
```

Use the repository's normal capture arguments and verified JP Track 02 plus
matching System Card media. Do not load a save state for a cold-start claim.
The capture fails closed if the binary marker, line-delimited trace header,
same-sequence consumer join, source bytes, or branch successor check is absent.
The wrapper records the trace path, status, and SHA-256 in its receipt.

The related code-bank RAM-write trace accepts an optional physical destination
range using `THERON_CAPTURE_PCE_FAST_CODE_RAM_WRITE_RANGE=START-END` (hex,
24-bit half-open range). Its default remains `0D0000-0D2000`. The trace header
records the normalized range as version 2. A write hit can indicate a possible
code-RAM provenance lead; it does not bind a disc LBA to the executed copy.

## Evidence boundary

Run 11 observed `$D365` at physical PC `$0D7365`, outside the old default code
write destination window, and found seven byte-identical copies of the code
window in authentic JP Track 02. That observation motivated configurable
destination filtering; it did not identify a unique loaded copy. The D365
observer has been built on TRV2, but no capture using this observer has yet
passed its verifier. Until such a receipt exists, there is no D365-follow
result to cite. Even a passing capture would establish only the bounded read
and branch path, not map/pose ownership, input causality, game handoff,
gameplay, or native parity.

See the [run 11 report](theron-jp-pce-fast-frame3800-consumer-run11-20261203.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md).
