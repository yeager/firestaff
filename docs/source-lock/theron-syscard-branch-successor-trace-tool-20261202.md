# Theron System Card branch-successor trace tool

**Status (2026-12-02):** the bounded PCE Fast instrumenter, capture-wrapper
integration, and verifier are implemented. The focused instrumenter/verifier
tests passed three consecutive loops. The live-capture wrapper regression
passed three consecutive loops before the final I/O instrumentation regression
fix; that focused I/O regression passed after the fix. The complete isolated
TRV2 PCE Fast build for the branch-successor hook finished and installed the
Mednafen executable. A read-only check confirmed that the binary contains the
branch-successor trace hook string. Authentic run 4 exercised the all-PC
sidecar, recording `$E1C4` and `$E1EA` successors but no `$E11D` row; its
capped decision stream prevented the required source-joined verifier from
passing. This is rejected diagnostic evidence, not an accepted handoff
capture. The opt-in exchange-operand observer/verifier was corrected after
authentic run 1 showed that `$E1E8` uses `LDA ($EC),Y`; the first version
omitted Y and treated pre-instruction A as the loaded byte. The corrected
tooling passed three focused loops and the isolated TRV2 rebuild. Authentic
run 2 passed all 1,311 operand rows and their source-decision/branch joins
(1,237 compares and 74 scans). Its full capture remains rejected: `$E11D` and
`$E209` were absent, CD IRQ and `$E009` counts were zero, and only 10 of 11
inputs were emitted. A separate input check verified those 10 events at BIOS
polls. See the [run 2 report](theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md)
and [run 1 correction report](theron-disassembly/theron-jp-syscard-exchange-operands-run1-rejected-20261202.md).

## Latest authentic operand capture

Run 2 is the latest operand capture: its 1,237 `$E1C2` comparisons and 74
Y-indexed `$E1E8` scans joined source-checked decisions and actual successors.
The full cold package was rejected because it emitted only 10 of 11 planned
inputs and lacked `$E209`/`$E11D`, CD IRQ, and game-owned polling. Run 7 remains
the latest accepted handoff-oriented capture; it verified all 11 inputs at
System Card polls but also stopped before game-owned polling or handoff.

## Capture contract

Enable the route with
`THERON_CAPTURE_PCE_FAST_SYSCARD_BRANCH_SUCCESSOR_TRACE=1`. It requires
`THERON_CAPTURE_PCE_FAST_SYSCARD_RETURN_FOLLOW_TRACE=1`,
`THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast`, and a cold capture. The wrapper
accepts authentic Japanese raw Track 02 or its sector-verified MODE1/2048 ISO
projection, using the raw BIN for source-byte joins. State-only autoload and
other module/media routes are rejected by the wrapper. The optional
`THERON_CAPTURE_PCE_FAST_SYSCARD_DECISION_SCOPE=branch-successor` additionally
requires branch-successor tracing and limits the decision stream to
`$E11D/$E1C4/$E1EA`, excluding hot polling PCs. Authentic run 5 exercised this
scope: 1,311 decisions and 1,311 joined successors passed their verifiers,
but the complete capture was rejected for missing `$E209`/`$E11D` and
incomplete guest-input consumption. The instrumenter is installed by
`scripts/build_mednafen_theron_irq2_trace.sh` into an isolated Mednafen source
copy; it adds no guest memory reads.

The v1 sidecar is bounded to 8,192 rows and carries the capture ID, a shared
event sequence, logical and physical instruction PCs, actual next PC, and all
eight MPR values. It records only the selected BIOS branch instructions:

| Instruction PC | Opcode path | Accepted next PCs |
| --- | --- | --- |
| `$E11D` | BCC | `$E12C`, `$E11F` |
| `$E1C4` | BNE | `$E209`, `$E1C6` |
| `$E1EA` | BNE | `$E209`, `$E1EC` |

The verifier in `scripts/verify_theron_syscard_branch_successor.py` checks the
exact header and capture ID, row schema and contiguous indexes, strictly
increasing shared event sequence, allowed source/successor pairs, BIOS MPR7
mapping, logical-to-physical address mapping, non-empty untruncated bounded
output, and a preceding source-verified matching decision row for every
successor row. The wrapper validates the sidecar and includes the accepted row
count in its capture summary.

## Evidence boundary

The successor is the CPU's actual post-branch PC, so it avoids inferring lazy
N/Z outcomes from the logged status register. It identifies which branch path
executed in that capture; it does not explain the BIOS/device decision, prove
game ownership, or by itself verify the `$E209`/`$E11D` handoff. An accepted
capture must also retain complete scripted controller-read consumption and
the other source/mapping receipts. Run 5 did not observe `$E209`/`$E11D` and
its input verifier rejected frame 2,400. Run 7 later verified all 11 inputs at
System Card polls, but observed no game-owned poll or handoff; see the [run 7
report](theron-disassembly/theron-jp-bounded-return-follow-run7-20261202.md).
No gameplay or native parity claim follows from this reference-only
instrumentation.

## Optional exchange-operand observer

The separate `THERON_CAPTURE_PCE_FAST_SYSCARD_EXCHANGE_OPERAND_TRACE=1`
route supplements branch successors with bounded samples immediately before
the BIOS instructions at `$E1C2` and `$E1E8`. At `$E1C2` it records A, both
zero-page pointers and the pointed-to bytes; at `$E1E8` it records the scan
pointer, Y-indexed effective address, mapped byte and remaining count. Both row types include the eight MPRs,
logical/physical mappings, shared event sequence and capture ID. The observer
reads only the already mapped pointer and data locations; it does not change
guest memory or synthesize an exchange result. It is installed by
`scripts/build_mednafen_theron_irq2_trace.sh` and writes at most 8,192 rows.

Run `scripts/verify_theron_syscard_exchange_operands.py` with the operand,
decision and branch-successor sidecars and the capture ID. The verifier checks
the source-verified instruction rows, actual successor rows, operand/data
mapping, comparison/zero-scan relation, order and truncation. This can explain
the observed compare and scan outcomes for that capture; it does not identify
the device protocol, prove game ownership, or replace the handoff and
game-owned-input gates. See the [current Theron TODO](../../TODO-theron.md#2026-12-02--capture-operands-for-the-jp-system-card-response-branches).
