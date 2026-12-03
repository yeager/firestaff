# Theron PCE Fast Direct-Page Consumer Read Coverage (2026-12-03)

## Finding

The PCE Fast main-RAM consumer trace observes normal reads through `RdMem()`,
but several HuC6280 zero-page instructions read `HU_Page1[EA]` directly. This
includes `LD_ZP`, `LD_ZPX`, `LD_ZPY`, `RMW_ZP`, and `RMW_ZPX`; indirect address
setup in `GetIND`, `GetIX`, and `GetIY` also reads pointer bytes directly.
Those accesses bypassed the existing consumer hook. Therefore the single
`$1F00C8` read recorded before the D334 arm in run 8 was not a complete census
of possible later direct-page reads.

## Instrumentation

The reference-only build now inserts
`TheronTraceDirectPageRead()` into those direct `HU_Page1` read paths. When
MPR1 selects BaseRAM pages `$F8-$FB`, it forwards the logical address, resolved
physical address, and value to the existing bounded main-RAM consumer observer.
That observer supplies the same event sequence, instruction PC, fetched code
bytes, and quota behavior as reads taken through `RdMem()`. Writes are left on
their existing observer paths. The instrumentation is installed by
`scripts/build_mednafen_theron_irq2_trace.sh`; it does not enter Firestaff's
runtime.

## Verification

The extracted-hook test verifies that `$20C8` maps to `$1F00C8` with MPR1
`$F8`, maps to `$1F20C8` with MPR1 `$F9`, and passes values through unchanged.
It also checks that non-BaseRAM MPR1 `$F7` emits no consumer receipt, that all
eight direct-read macro families are instrumented, that store destinations are
not rewritten, and that instrumentation is idempotent. The fixture uses
synthetic CPU values solely to test the capture tool; it does not model game
behavior or supply game data.

The patched Mednafen 1.32.1 PCE Fast source rebuilt on TRV2. Its executable
SHA-256 is `3215d8e0ab93b6bccf3464fc97a8e54d2903323c4c7e94327b57a83a974e3372`.
The local real-data directory contains authentic Japanese Rev. 1
`TQJP02.bin` (MD5 `b7afb338ad31be1025b53f9aff12d73a`); this build check did not
run a new capture against the media.

## Remaining evidence

No new authentic consumer read, game handoff, `$C8` meaning, movement effect,
or native parity is established. Rerun a bounded authentic JP cold capture
with the direct-page hook and a focused physical range around `$1F00C8`; bind
any read to its preceding write and exact Track 02 load occurrence before
assigning semantics. See the [D334 run 8 report](theron-jp-d334-cold-up-run8-20261203.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md).
