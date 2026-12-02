# Theron System Card branch-successor trace tool


**Status (2026-12-02):** the branch-successor instrumenter, wrapper integration,
and verifier are implemented. The callback run's decision and branch sidecars
passed their scoped checks. The `$E1C2` compare joins also retain scoped evidence.
The 74 `$E1E8` scan rows from run 2 and callback run 1 are invalid: source opcode
bytes `B2 EC` decode as HuC6280 `LDA ($EC)`, while the later observer and verifier
used `pointer + Y`. The instrumenter and verifier now use the unindexed pointer address in v2,
and a fixture rejects the old `pointer + Y` calculation. CI and a replacement
authentic capture remain pending; old scan rows remain invalid. The complete cold
captures remain rejected without `$E209`/`$E11D` and a game-owned poll; no handoff
or gameplay is established. See the [run 2 report](theron-disassembly/theron-jp-syscard-exchange-operands-run2-20261202.md),
[callback capture report](theron-disassembly/theron-jp-syscard-callback-branches-run1-20261202.md),
and [run 1 report](theron-disassembly/theron-jp-syscard-exchange-operands-run1-rejected-20261202.md).

## Latest authentic callback and operand capture

Callback-branch run 1 is the latest capture containing the exchange-operand
trace. Its 1,237 `$E1C2` comparison rows joined source-checked decisions and actual
successors. The 74 `$E1E8` rows are invalid operand evidence because the
observer used `pointer + Y` although opcode `B2 EC` is `LDA ($EC)`. The same
run recorded 1,314
branch rows and all 11 scheduled inputs at System Card polls. The scoped
validators pass, but the full wrapper was not rerun after fixing a stale
verifier copy and the package remains unaccepted: `$E209`/`$E11D` and a
game-owned poll were absent. Run 7 is a rejected capture with accepted partial evidence: its bounded
sidecars passed, but it stopped before game-owned polling or handoff.

## Callback-boundary branch extension

The v2 successor sidecar also records the source-authenticated callback
branches at `$E166` (BNE) and `$E16B` (BCS). The two branch sites record the callback path: `$E166` branches to `$E176`
or `$E168`, and `$E16B` branches to `$E174` or `$E16D`. This avoids deriving
carry or zero from the logged status byte. The decision scope
includes these two PCs, and the verifier requires each successor to join its
preceding source-checked decision row. Authentic callback-branch run 1 observed
`$E166 → $E168`, `$E16B → $E16D`, and `$E166 → $E176`; it did not observe
`$E16B → $E174`. These actual next PCs do not assign meaning to
`$2259`/`$226B` or `$1801` values, or establish game handoff.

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
`$E11D/$E166/$E16B/$E1C4/$E1EA`, excluding hot polling PCs. Authentic run 5
predates the callback extension and exercised the earlier v1 scope. Callback-
branch run 1 exercised the new v2 scope: 2,625 decision rows and 1,314 joined
successors passed their individual verifiers. Its 11 input events all reached
System Card polls, but `$E209`/`$E11D` and game-owned polling were absent, so
the full package remains unaccepted. The instrumenter is installed by
`scripts/build_mednafen_theron_irq2_trace.sh` into an isolated Mednafen source
copy; it adds no guest memory reads.

The v2 sidecar is bounded to 8,192 rows and carries the capture ID, a shared
event sequence, logical and physical instruction PCs, actual next PC, and all
eight MPR values. It records only the selected BIOS branch instructions:

| Instruction PC | Opcode path | Accepted next PCs |
| --- | --- | --- |
| `$E11D` | BCC | `$E12C`, `$E11F` |
| `$E166` | BNE | `$E176`, `$E168` |
| `$E16B` | BCS | `$E174`, `$E16D` |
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
zero-page pointers and the pointed-to bytes; the v1 sidecar recorded the pointer, Y-indexed address, mapped byte and
remaining count. That address calculation is wrong for opcode `B2 EC`
(`LDA ($EC)`). The v2 implementation now reads at the pointer itself and the
verifier rejects Y-indexed addresses. Its tests and CI are pending, and an
authentic v2 trace must pass before scan rows are accepted. Both row types include the eight MPRs,
logical/physical mappings, shared event sequence and capture ID. The observer
reads only the already mapped pointer and data locations; it does not change
guest memory or synthesize an exchange result. It is installed by
`scripts/build_mednafen_theron_irq2_trace.sh` and writes at most 8,192 rows.

Run `scripts/verify_theron_syscard_exchange_operands.py` with the operand,
decision and branch-successor sidecars and the capture ID. The verifier currently checks source-verified instruction rows, actual
successor rows, operand/data mapping, comparison/scan relation, order and
truncation, but its `$E1E8` address model is wrong. It must be corrected to
validate the unindexed pointer address before scan rows can be trusted. This can explain
the observed compare and scan outcomes for that capture; it does not identify
the device protocol, prove game ownership, or replace the handoff and
game-owned-input gates. See the [current Theron TODO](../../TODO-theron.md#2026-12-02--capture-operands-for-the-jp-system-card-response-branches).
