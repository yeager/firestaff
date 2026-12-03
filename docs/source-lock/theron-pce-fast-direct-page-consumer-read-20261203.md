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
not rewritten, and that instrumentation is idempotent. A follow-up audit found
one additional direct CPU read in SET opcode `$F4` (`HU_Page1[HU_X]`); the
instrumenter now wraps that read in `huc6280_ops.inc` and leaves the store
destination untouched. The fixture checks that transformation and
idempotence. The fixture uses
synthetic CPU values solely to test the capture tool; it does not model game
behavior or supply game data.

The patched Mednafen 1.32.1 PCE Fast source rebuilt on TRV2. Its executable
SHA-256 is `3215d8e0ab93b6bccf3464fc97a8e54d2903323c4c7e94327b57a83a974e3372`. After adding the SET `$F4` observer, the isolated PCE Fast source rebuilt
on TRV2 again (executable SHA-256 `d2d78f52946f434437ce2a8b21c158ccec1f9ac083edcfd50108030e521fc131`).
The local real-data directory contains authentic Japanese Rev. 1
`TQJP02.bin` (MD5 `b7afb338ad31be1025b53f9aff12d73a`). Authentic cold run 11
recorded the `$D528 LDA ($C5),Y` pointer-byte reads at logical `$20C5/$20C6`,
physical `$1F00C5/$1F00C6`, with values `$1F/$78` at events 3,236,146–3,236,147;
this confirms the direct-page hook fires in an authentic runtime. Cold run 12
used the same instrumented build and exact physical `$1F00C8` consumer/writer
filters, but hit its 1,048,576-read ceiling before the retained `$D534` writes.
Run 13 raised the limit to 2,097,152 but ended before its `$D534` writes.
Run 14 used the rebuilt observer for 600 seconds. Its exact `$1F00C8`
consumer filter retained one initial read, stayed below its limit with no
target-range truncation, and recorded no later read through the final
`$D534` write at event 4,539,519. The broad consumer stream separately
truncated at unrelated offset `$0241`; its last event preceded the final
write. This is bounded negative evidence for the observed route and capture,
not a claim about all states or editions. See the [run 14 report](theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md),
[run 13 report](theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md),
and [run 12 report](theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md).

## Remaining evidence

Run 14 does not establish a game handoff, `$C8` gameplay meaning, movement
effect, or native parity. Continue with the `$D52E` classifier-return route
and bind the loaded source to an exact Track 02 LBA-to-RAM occurrence before
assigning semantics. See the [run 14 report](theron-disassembly/theron-jp-d334-c8-consumer-capture-run14-20261203.md),
[run 13 report](theron-disassembly/theron-jp-d334-c8-consumer-capture-run13-20261203.md),
[run 12 report](theron-disassembly/theron-jp-d334-c8-consumer-capture-run12-20261203.md),
[D334 run 8 report](theron-disassembly/theron-jp-d334-cold-up-run8-20261203.md),
[capture readiness](../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../TODO-theron.md).
