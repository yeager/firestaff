# Theron System Card branch-successor trace tool

**Status (2026-12-02):** the bounded PCE Fast instrumenter, capture-wrapper
integration, and verifier are implemented. The focused instrumenter/verifier
tests passed three consecutive loops. The live-capture wrapper regression
passed three consecutive loops before the final I/O instrumentation regression
fix; that focused I/O regression passed after the fix. The complete isolated
TRV2 PCE Fast build finished and installed the Mednafen executable. A
read-only check confirmed that the binary contains the branch-successor trace
hook string. Authentic run 4 exercised the all-PC sidecar, recording `$E1C4`
and `$E1EA` successors but no `$E11D` row; its capped decision stream
prevented the required source-joined verifier from passing. This is rejected
diagnostic evidence, not an accepted handoff capture.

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
