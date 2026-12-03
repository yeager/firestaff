# Theron skill-rank runtime trace tool (2026-12-01)

**Capture status (updated 2026-12-03):** three bounded JP PCE Fast replays of
the authentic Akutuba F5 save state verified autoload and observed active
mapped Theron/Stage-2 selector execution. The rank sidecar contained no
complete candidate window in any loop, and the loaded runtime was not bound to
a same-run Track 02 source occurrence. Runs 2 and 3 observed controller polls
and scheduled input delivery, without a rank consumer join. A later bounded
state-only probe opened the status screen and visibly displayed four
Apprentice ranks. Probe 17 aligned the display with a bounded frame-340
instruction window. Probe 18 added a separately bounded BaseRAM consumer
range: two `$D588` fetches join to reads from `$2E7A=$45` and two `$D59F`
fetches join to `$2E1C=$00`, each at adjacent shared event sequences. The
targeted range was complete even though the broader consumer stream capped at
`$00B4`. These observations do not connect either field to XP, prove the
`$D534` `$C8` store reached memory, or establish which repeated Track 02 code
copy was loaded. The skill-rank candidate sidecar remains header-only without
complete `$66A7`/`$6EBA` windows. Next, bind authentic XP fields and their
consumer to the visible ranks, capture the relevant memory writes and text/tile
reads, and establish same-run source ownership before deriving native levels.
See the [probe 18 report](theron-jp-skill-display-memory-trace-probe18-20261203.md),
[probe 17 report](theron-jp-skill-display-state-probe-20261203.md), and the
[autoload capture report](theron-jp-skill-rank-autoload-state-capture-run1-20261203.md).

Earlier US cold retries delivered RUN and Button I to BIOS polls, including
four-second host holds, but produced no `$E11D` handoff or game-owned poll. A
separate scripted input replay applied four events but failed to prove that
Button I was consumed before the next event.

## Purpose

The authenticated US and JP static evaluator candidates combine persistent
and temporary skill experience, then repeatedly halve the total while
comparing it with 500. Their runtime bank, category helpers, return contract
and downstream rank consumer remain unresolved. This tool adds a bounded
reference-emulator trace so those execution details can be observed in one
session before implementing native class-level derivation.

## Capture contract

`scripts/instrument_mednafen_theron_pce_fast_skill_rank_trace.py` instruments
the isolated Mednafen 1.32.1 PCE Fast HuC6280 instruction observer. The
existing build script applies it after the shared PCE Fast instruction
observer. Tracing is opt-in through
`THERON_CAPTURE_PCE_FAST_SKILL_RANK_TRACE=1` on
`scripts/capture_theron_mednafen_live_trace.sh`; the capture wrapper rejects
other modules and binaries that do not contain the hook marker. With the
option disabled, no rank trace file is requested.

The hook starts a window on US logical PC `$6EBA` or JP `$66A7`. Each window
contains at most 4,096 instruction rows; at most eight windows and 32,768 rows
are emitted. Rows include logical and MPR-derived physical PC, instruction
bytes, CPU registers, return PC, all eight MPR values, zero-page `$B1-$BA`,
and the shared capture event sequence. The verifier checks the capture ID,
window completeness and bounds, row schema, sequence order, logical/physical
mapping, and the known three entry bytes (`B9 CC 2A` US; `B9 CB 2A` JP).

The current hook compiled and linked in the isolated TRV2 PCE Fast source
tree after the duplicate blocks from an earlier instrumentation pass were
removed. The instrumenter now fails closed if asked to run on source that
already contains a skill-rank hook; use a clean source tree for each build.

## Evidence boundary

The verifier's success means only that a bounded runtime window began at a
known static candidate and was internally consistent. It does not prove that
the candidate bytes came from a particular media bank, identify helper
semantics, assign meaning to zero-page values, or bind a computed rank to a
display or gameplay consumer. A missing or capped window is not evidence that
the evaluator is unused. No accepted authentic gameplay capture has exercised
this trace contract yet, and no native XP-to-class-level formula is claimed.

Next evidence should use authentic regional media and a real save with
nonzero experience, then correlate the candidate window, helper calls and
returns, and the downstream rank consumer using shared event order and MPRs.
Only after that contract is source-bound should Firestaff derive class levels
from experience. See the [static candidate report](theron-skill-level-evaluator-static-candidates-20261201.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md#derive-native-skill-levels-from-authenticated-experience).
