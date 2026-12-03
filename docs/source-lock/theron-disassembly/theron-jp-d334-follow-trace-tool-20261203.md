# Theron JP D334 Consumer-Follow Trace Tool (2026-12-03)

## Purpose and evidence boundary

The cold `$D349` post-store window does not follow the later `$D334` consumer
path. This companion observer arms at the source-matched `$D349` instruction
fetch and waits independently for the later input comparison, without
increasing the unrelated D349 row window. The arm is a fetch observation, not
proof that the store completed; join it with the same-run main-RAM writer
record for `$2912`.

The observer is reference instrumentation only. It does not establish a
gameplay effect, movement, coordinate semantics, rendering, a complete boot
handoff, or native Theron parity. `$2912` remains an opaque field until its
read, branch, and resulting game-owned state transition are joined.

## Contract

`scripts/instrument_mednafen_theron_pce_fast_d334_follow_trace.py` installs a
separate sidecar at the PCE Fast opcode dispatch. The current V5 implementation
arms only after logical PC
`$D349` is fetched with A=`$10`, opcode `$8D`, and bytes `8D 12 29`. It then
waits for logical PC `$D334` with opcode `$CD` and the complete byte window
`CD 12 29 D0 0D EE 20 29`. It records that reader fetch and the pre-execution
fetch of the `$D337` BNE with bytes `D0 0D`. Mednafen 1.32.1 PCE Fast keeps
N/Z lazily in `HuCPU.ZNFlags`; its BNE handler in
`src/pce_fast/huc6280_ops.inc` tests the low byte, not the `P_local` Z bit. The
observer records both fields and predicts `$D346` when `ZNFlags & 0xFF` is
nonzero, or fall-through `$D339` when it is zero. A match at the immediate next
fetch verifies that BNE route. For `$D339`, V2 continues through `$D33C`
(`LDX $2920`), `$D33F` (`CPX #$0C`), and `$D341` (`BCS $D346`). It predicts
the BCS successor from PCE Fast's carry bit, verifies the exact successor
opcode bytes, and then ends `threshold_taken` at `$D346` or follows `$D343`
(`JMP $D3BC`) and the `$D3BC` JSR `$D4EC` through its call-entry fetch, ending
`call_entry`. V3 then source-checks the `$D4EC` entry and follows
`$D4EF BEQ $D4FE`, `$D4F1 CMP #$0D`, and `$D4F3 BCC $D515` using lazy
`HuCPU.ZNFlags` for BEQ and the carry bit for BCC. It stops at the selected
immediate successor `$D4FE` or `$D515`; the alternate `$D4F5 LDX $DB` /
`$D4F7 BNE $D515` and clear-to-`$D4FE` route are also represented and source
checked when taken. V4 continues a selected `$D515` route instead of stopping
at the entry. It checks each JP instruction from `$D515 ASL A` through the
indexed reads at `$D517/$D51C`, the indirect reads at `$D523/$D528`, and the
`$D52C BNE $D534`. A taken BNE is checked at common join `$D534`. The
fall-through route checks `$D52E LDX #$0C`, `$D530 BSR $D588`, and the
`$D588-$D5A6` helper with source bytes and predicted successors. BEQ/BNE use
lazy ZN flags, BCC uses carry, and BPL uses the lazy sign bit. The `$D5A6 RTS`
must return to `$D532 LDY #$02` before reaching `$D534`; the V4 ended at the `$D534` fetch with terminal status
`d4ec_descriptor_d534`. V5 also waits for the next fetch at `$D536`, checks bytes
`AE 0E 29`, and emits `d4ec_descriptor_d534_store_dispatched` only when the
expected successor matches. This successor observation alone does not prove
the store effect; join it with the direct PCE Fast BaseRAM writer receipt.
The seven JP source copies remain indistinguishable and the helper's gameplay
meaning is not claimed. A bounded loop that exceeds the existing instruction
limit remains explicitly `instruction_limit`.

The terminal register field is `x_at_successor`; a BCC route to `$D515`
bypasses `$D4F5`, so it must not be interpreted as a `$DB` read. Only the BNE
path emits `d334_follow_d4ec_db_state` after `LDX $DB`.
An unexpected PC, opcode, or instruction bytes end as
`continuation_mismatch`; the independently verified initial BNE route ends as
`target_successor` when it takes `$D346`. The observer uses the existing shared
event sequence and records logical/physical PCs and CPU registers for each
continuation step. The main-RAM consumer sidecar remains the source for the
`$2912` read value; the instruction observer does not add a side-effecting RAM
read. The V1–V5 focused harnesses exercise their consumer, threshold, D4EC branch,
direct `$D534` join, expected `$D536` successor, and bounded classifier-return
paths. Authentic run 3 verified the V2 continuation through `$D4EC`; authentic
run 4 verified the V3 BCC route to `$D515`. The V3 cold path did not take
`$D4F5 LDX $DB`, and the BNE `$DB` route remains unobserved. Authentic run 5 verified the direct BNE join at `$D534`; run 8 additionally
verified the direct BaseRAM write receipt at physical `$1F00C8` and the expected
`$D536` fetch in the same event sequence. Neither run entered the classifier
helper, identifies the loaded source copy, or establishes a game handoff. See
[run 8](theron-jp-d334-cold-up-run8-20261203.md), [historical run 5](theron-jp-d334-cold-up-run5-20261203.md), and
[run 4](theron-jp-d334-cold-up-run4-20261203.md)
and the [D4EC disassembly report](theron-jp-d4ec-cold-callee-disassembly-20261203.md).

The capture wrapper exposes
`THERON_CAPTURE_PCE_FAST_D334_FOLLOW_LIMIT`. Zero disables the observer;
values `1` through `1000000` bound guest instruction fetches after the D349
trigger. The independent receipt distinguishes `target_successor`,
`threshold_taken`, `call_entry`, `d4ec_branch_d4fe`, `d4ec_branch_d515`,
`d4ec_descriptor_d534`, `d4ec_descriptor_d534_store_dispatched`,
`continuation_mismatch`, `instruction_limit`,
`branch_mismatch`, `unexpected_successor`, `observer_error`, and an unobserved
trace, and records the sidecar SHA-256. An
enabled observer requires
`THERON_CAPTURE_MEDNAFEN_MODULE=pce_fast`.

The eight-byte reader window appears at seven identical offsets in the
authentic JP raw BIN: `0x9cf74`, `0xe6774`, `0x12ff74`, `0x179774`, `0x1c2f74`,
`0x20c774`, and `0x255f74`. Matching those bytes at runtime does not identify
which source copy was loaded. Bind the executing bytes to a unique cold
CD-to-RAM load before making source-ownership claims.

## Verification

The focused instrumenter test compiles the installed trace block in a small
synthetic CPU harness to exercise lazy-ZN routes, the `$D341` BCS taken and
fall-through routes, the `$D3BC` call entry, D4EC BEQ/BCC/BNE and clear routes,
and unexpected immediate successors. V4 added tests for the direct `$D52C` BNE
join and a classifier return through BCC/BPL/BNE to `$D532/$D534`; V5 adds the
expected `$D536` fetch and dispatched terminal. It also
covers unique fetch/dispatch and source
anchors, idempotent installation, the D349 A=`$10`/`STA $2912` byte arm, exact
reader-byte matching, the one-million-instruction bound, and build/wrapper
wiring; it passed three loops. The harness is a tool-behavior fixture. Authentic JP run 4 verifies the V3 BCC route to `$D515`, but the complete
handoff and gameplay effect remain unverified. Run 8 verifies the direct
`$D534` BaseRAM write join and `$D536` successor; it did not enter the classifier
helper. The run 4 binary used the previous terminal label `x_loaded_from_db` for X at the selected successor; the instrumenter now
emits `x_at_successor`, with a regression assertion that the terminal label
does not claim a `$DB` load. See the [run 4 report](theron-jp-d334-cold-up-run4-20261203.md),
[run 3 report](theron-jp-d334-cold-up-run3-20261203.md), and [run 2 report](theron-jp-d334-cold-up-run2-20261203.md).
It also rejects missing and duplicate source anchors. The wrapper test covers
the configured limit boundary and leading-zero decimal parsing. These tests
verify instrumentation contracts. The V1 authentic cold observer and same-run
`$2912` writer/read joins are recorded in the [run 2 report](theron-jp-d334-cold-up-run2-20261203.md);
the V2 continuation capture is in the [run 3 report](theron-jp-d334-cold-up-run3-20261203.md).
The seven identical source candidates remain unresolved, as do gameplay
semantics and the BIOS `$E11D` handoff.
