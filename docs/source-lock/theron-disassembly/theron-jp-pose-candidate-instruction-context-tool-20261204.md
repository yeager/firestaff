# Theron JP Pose-Candidate Instruction Context Observer (2026-12-04)

## Purpose and evidence boundary

The movement-context observer now has a version 5 trace format with bounded
instruction contexts for ten static reader/callee candidate PCs:
`$C5AE`, `$C5DC`, `$A007`, `$A097`, `$5D5C`, `$5D5F`, `$C160`, `$506A`,
`$50F1`, and `$59A3`. Each PC has an independent sample counter and truncation
marker, so a hot caller cannot consume the budget for a candidate callee.

Each `pose_candidate_instruction_context` row records the logical PC, active
MPR and physical PC; a 64-byte instruction window; A/X/Y, raw status and lazy
ZN flags; stack pointer; all eight MPR values; selected Page1 bytes; the MPR1
stack mapping and physical addresses of the two return-candidate bytes; their
raw values; and the derived candidate return PC. The derived value is only a
debugging candidate. Stack contents do not prove a call relationship.

The offline [V5 source-window verifier](../../../scripts/verify_theron_jp_pose_candidate_context_source.py)
checks the shared-sequence header, rejects truncated candidate rows, validates
unique fields, decimal sequence/frame values, logical PC/MPR/physical-PC
consistency, and the 64-byte window. It also checks the logged stack MPR against
MPR1, the `$2100 + S+1/S+2` logical stack addresses and their physical mapping,
and the derived return-PC candidate. Each complete code window is then matched
against the hash-authenticated JP MODE1/2048 projection from the raw BIN. It
prints every matching projection offset, candidate LBA and raw BIN offset.
The candidate LBA depends on the matching CUE's Track 02 INDEX 01 LBA. Pass
`--track02-start-lba` from that CUE; for the current `TQJP.cue`, use
`--track02-start-lba 3738`. The default `3590` is retained only for legacy
reference geometry and must not label a capture from a different CUE. Raw BIN
offsets are independent of this LBA choice.
Focused parser regression cases cover valid rows, duplicate/missing fields,
and malformed stack bytes. Repeated source matches remain ambiguous: this
check does not join CD reads to RAM writes, prove that a matching copy was
loaded, or assign meaning to the observed fields.

These sites were selected from static reader/caller analysis and an audit of
repeated JP Track 02 code copies. This observer adds no runtime capture result
and does not identify which copy was loaded. It assigns no meaning to any
BaseRAM field and proves no map, coordinate, heading, tile, input, gameplay,
rendering, cold-handoff, or native-parity behavior. Do not use these rows to
open the native first-floor fallback gate.

## Build and capture contract

The observer is inserted by
`scripts/instrument_mednafen_theron_pce_fast_movement_context_trace.py` when
building the isolated PCE Fast reference emulator with
`scripts/build_mednafen_theron_irq2_trace.sh`. Set
`FIRESTAFF_THERON_PCE_FAST_MOVEMENT_CONTEXT_TRACE` to a dedicated output path
when running the emulator. The file begins with
`source=mednafen-pce-fast-theron-movement-context-v5` and shares the CD trace
event sequence. Existing consumers accept both v4 and v5 headers.

On 2026-12-04 the instrumented PCE Fast source compiled on TRV2. A separate
clean build completed successfully, produced the Mednafen executable, and its
strings include the V5 observer marker and row name. A later bounded replay
from an emulator-generated state exercised the separate map-index contexts
`$50D2`, `$50D6`, `$50E4`, and `$4FA7`; the caller/callee return-stack join is
documented in the [locator analyzer report](theron-jp-map-locator-read-analyzer-20261203.md).
The focused parser and instrumenter tests cover source-window and caller/stack
constraints. This remains state-only evidence and does not establish a cold
source load, active map, pose, tile, rendering, or native parity.

Run 8 of a bounded cold authentic JP capture now joins all 64 bytes of the
`$5D5F` window at physical `$105D5F-$105D9E` to authentic Track 02 reads at
LBA 4748 using the matching `TQJP.cue` geometry. This is a source-identity
join for those bytes only. The wrapper rejected the run because the BIOS
`$E11D` launch branch, CD IRQ, and accepted handoff were absent. The join does
not establish that `$5D5F` is a gameplay reader, identify its caller, or bind
map/pose/tile consumers. Next, capture the downstream consumer and an accepted
cold transition, then join active-map, pose, and tile state. Until those joins
exist, retain candidate labels without semantic names. See the [run 8 report](theron-jp-5d5f-cold-source-join-run8-20261204.md).
