# Theron JP System Card Decision Trace v3 Cold Capture — 2026-12-01

## Result

The authentic JP cold capture completed without truncating the System Card decision trace. Schema v3 removes the frequently repeated `$E900` and `$E9C5` status-poll PCs from that sidecar; the dedicated status trace remains responsible for those observations. The decision sidecar contains 3,893 rows across 16 PCs, with no `decision_truncated` record. Its sole `$E206` observation is not followed by `$E209`, and the BIOS `$E11D` launch branch is absent. Thus the trace-cap failure is resolved, but the service return and game handoff are still unproven.

The capture wrapper accepted the bounded status, callback-state, and System Card I/O/RAM sidecars: status 65,536 rows; callback-state 25,231 rows; I/O/RAM 854,658 rows. The complete package was nevertheless rejected because the launch verifier did not observe the `$E11D` BIOS carry branch. The scripted-input verifier also rejected event frame 2,880: no controller-port read exposed that event's mask before the next event frame. It scheduled 22 events and observed 1,041,108 input reads, below its 8,388,608-row limit.

## Provenance and limits

This was a fresh, state-free authentic JP Track 02 run using Mednafen 1.32.1 PCE Fast as a reference instrument. It used the real JP CUE/Track 02 and System Card, a bounded 180-second capture, the `boot-exchange` filter, and the 22-event replay plan. Emulator output is reference/debug evidence only; Firestaff's supported runtime remains native.

No `$E209` completion, `$E11D` handoff, game-owned input consumer, or gameplay state is established. The `$E206` hit alone does not establish a successful command response. The run did not produce source-bound gameplay evidence. Preserve the capture bundle and its media; neither is checked into this report.

## Follow-up

The later [return-follow capture](#return-follow-capture--2026-12-01) resolves
the `$EC05 → $2CCA → $2CD1 → $4000` path. Remaining acceptance work is to
trace the target/System Card continuation through `$E209` and the BIOS
`$E11D` branch, and to obtain the missing frame-2,880 guest controller read.
Keep both checks as capture gates.

## Targeted `$E206` service follow-up — 2026-12-01

A second fresh authentic JP PCE Fast run enabled the bounded instruction
follow hook at `$E206`. It recorded 505 instruction fetches from `$2B26`
through the terminal `$EC05` fetch. The sequence includes `$E009`, whose
fetched bytes are `4C 05 EC` (a jump to `$EC05`); it contains no `$E209`
fetch. The hook reached its selected terminal PC with no trace truncation.

The first 27 fetched bytes at `$2B26` occur exactly once in the hash-verified
JP Track 02 raw BIN (MD5 `b7afb338ad31be1025b53f9aff12d73a`) at raw offset
`0x80D36`. Across the service-code window `$2B26–$2CC7`, all 2,009 captured
opcode-byte observations match the corresponding bytes at that authentic
source offset, under the observed MPR mapping. At the time of this capture,
the operand bytes had not yet been recorded; the later MPR1-aware operand
capture identifies them as the CD-ROM identification string (see
[Operand capture](#operand-capture--2026-12-01)). The reason the System Card
selected this route remains unknown.

The source-bound verifier passed three consecutive loops. The capture still
failed the independent launch/input gates: no `$E11D` BIOS carry branch was
observed, and scripted event frame 2,880 had no matching controller-port read
before the next event. The decision sidecar had 3,894 rows and did not hit its
cap. The full instruction sidecar remains private on TRV2 at
`/home/trv2/.codex-scratch/firestaff-theron-service-follow-20261201/capture/service-follow.trace`
(SHA-256
`6fa8f6214dccb70b69dd3ef78d5206e6eb6a1a1d8fc400f2ff639a370c28bdfe`). The
Mednafen reference binary and raw game media are not checked into the
repository.

## Source-bound bootstrap prefix — 2026-12-01

The paired bootstrap-follow trace from the same authentic JP cold run contains
128 target rows, the configured cap. Within those rows, 95 instruction-fetch
windows have PCs in `$4000-$4041`; every four-byte window matches authentic JP
Track 02 at raw BIN offset `0x2973a0 + (PC - $4000)`. The Track 02 image has MD5
`b7afb338ad31be1025b53f9aff12d73a`. The first `$42` source bytes at raw offset
`0x2973a0` have SHA-256
`76062840b0a7bab3b41dba7c7c6a9d748403162d8f46af663b5986d422dabc16`.
The offset is derived from the authenticated CUE's +148 absolute-LBA origin:
CUE LBA 4669 is raw Track 02 sector 4521, user-data offset 16. The captured
target used MPR2=`$80`; logical `$4000` maps to physical `$100000`, consistent
with the source-matched bytes.

Added `scripts/verify_theron_jp_bootstrap_target_source.py` to make this
comparison repeatable. It requires the authenticated JP Track 02 MD5, checks
the source-window hash and every valid captured byte in each `$4000-$4041`
fetch window, and enforces the MPR2/physical mapping. The tool passed three
consecutive loops against the retained compressed trace and authentic raw BIN.

Independent same-run CD data-port and CD-RAM write receipts also source-join
17 bytes at physical `$100000-$100010` and 18 bytes at `$1000D2-$1000E3` to
authentic CUE LBA 4669. Each bounded source-join range passed three verifier
loops. These receipts and instruction windows establish source-bound execution
of a JP Track 02 bootstrap prefix, rather than only a target dispatch or a
four-byte prefix match.

The dynamic follow trace reaches only PC `$4040` at its 128-row cap, within
the `$403A-$4041` zero-clear loop. It does not record the later `$4046` BIOS
call, the `$4050-$4069` MPR/copy setup, or the `$4080/$40A9` loader path seen
in a static decode. Static code alone does not establish those instructions
executed or determine their higher-level role. The full capture remains
rejected: `$E209`, BIOS `$E11D`, and the scripted frame-2,880 guest input read
are still absent. No completed loader handoff or gameplay is established.

The next targeted capture should raise the target-follow bound to at least
4,096 rows (8,192 preferred), enough to pass the repeated clear loop and
observe subsequent BIOS/loader behavior. It must retain the existing launch,
guest-input, and package-acceptance gates. This source-lock addendum documents
the captured prefix without treating a static listing or screen state as proof
of a successful game start.

## Static source disassembly

MAME `unidasm -arch h6280` decoded the authentic raw Track 02 bytes at
`0x80D36` through logical `$2CC7`. The listing is checked in as
[`theron-jp-e206-service-follow-20261201.asm`](theron-jp-e206-service-follow-20261201.asm).
At `$2B26`, `CLY` and `LDX #$4A` initialize a 74-byte comparison loop:
`($3020),Y` is compared with `($DFB6),Y`; equal bytes increment Y and
decrement X, while the first mismatch returns at `$2B3F`. That is control-flow
structure only. The runtime sidecar records all 74 loop iterations taking
`BEQ $2B40`, no fetch at the mismatch `RTS $2B3F`, and loop exit at `$2B44`
after X reaches zero. The initial service-follow trace proved only equal branch outcomes; it did
not record the runtime operands. The later operand capture below identifies
the matched byte sequence.
The following code branches on fields at `$300D-$3018`, calls System Card
helpers, and eventually reaches the `$E009` vector. In the observed run
`$E009` contains `JMP $EC05`, and the trace terminates at `$EC05` without
observing `$E209`.

The listing is a static sequential decode. Its runtime comparison is supported
by source-matched observed opcode bytes, but the event-sampled sidecar omits
instructions between CD-shared events; it is not full instruction coverage.
The verifier now also requires the 74-iteration equal-branch sequence and
successful `$2B44` loop exit. It was copied with the authentic trace and raw
BIN to the external-disk scratch workspace and passed three consecutive loops
there, then passed three additional loops after the stronger comparison check.

## Operand capture — 2026-12-01

A fresh authentic JP PCE Fast replay captured the comparison operands after
correcting the zero-page mapping. The first attempt is invalid and must not be
used as evidence: its hook read `$FA-$FD` through MPR0, while HuC6280 maps
zero-page accesses through `HU_Page1` and MPR1. The corrected v2 hook reads
through `HU_Page1` and records those physical pointer addresses.

The v2 trace contains all 74 left/right byte pairs at `$2B3B`, with pointers
`$3020` and `$DFB6`, valid MPR mappings, 74 equal comparison branches, the
loop exit at `$2B44`, and terminal `$EC05`. Each byte pair is equal. The
74-byte sequence uniquely matches authentic JP Track 02 raw BIN offset
`0x81360` (media MD5 `b7afb338ad31be1025b53f9aff12d73a`):
`PC Engine CD-ROM SYSTEM\0Copyright HUDSON SOFT / NEC Home Electronics,Ltd.\0`.
The runtime left operand mapped from physical `$1F1020-$1F1069`; the right
operand mapped from `$03FFB6-$03FFFF`. This establishes a successful
System Card identification-string comparison in this run; it does not
establish game launch or gameplay.

The operand verifier passed three consecutive loops against the captured
trace and hash-identified raw media. The trace remains private on TRV2 at
`/home/trv2/.codex-scratch/firestaff-theron-compare-operands-r2-20261201/capture/compare-operands.trace`
(SHA-256
`4d8655668e04b3da1191283c882cec8e25a1f11675509536dffe0d37cb544f5b`). The
full capture wrapper still rejected the run: it observed neither the BIOS
`$E11D` carry-branch handoff nor a controller-port read exposing the scripted
frame-2,880 input before the next event. Keep both gates in place.

## Authentic Track 02 return continuation

A further source-bound decode continues the mapped routine after `$2CC7`.
The 11 bytes at raw offset `0x80EDA` occur uniquely in the hash-identified
JP Track 02 image. After `JSR $E009` returns, `$2CCA` compares A with zero:
nonzero branches to `$2CD4` and `RTS`; zero resets SP with `LDX #$FF; TXS`
and jumps indirectly through `$2007`. The extended listing is
[here](theron-jp-e206-service-follow-20261201.asm).

The authentic operand run's follow hook stopped at the first `$EC05` entry.
It did not record the helper's return A, the `$2CCA` branch, `$2007`'s target,
or the subsequent `$E209` carry result. Therefore the decoded zero-result
branch cannot yet be called a launch path. The next trace must join `$EC05`
return → `$2CCA` A/next PC → `$2007` target if selected → `$E209` and the
caller branch at `$E11D`, while preserving the missing frame-2,880 guest-read
gate.

## Return-follow capture v1 — 2026-12-01

A bounded follow capture joined the service return to its indirect target in
one authentic JP run. The trace observed `$EC05` return to `$2CCA` with
`A=$00`, then `$2CCC` fell through to `$2CCE`; `$2CCE/$2CD0` reset the stack,
and `$2CD1 JMP ($2007)` resolved to logical `$4000`, physical `$100000`, with
MPR2=`$80`. A separate bootstrap-follow sidecar from that same run records
the first `$4000` dispatch at event 160214; the return-follow target receipt
is event 160215 and agrees on logical and physical addresses. This establishes
the observed control transfer and same-run join, not the ownership or meaning
of the target code.

The same capture's CD data-port and RAM-write receipts source the first four
bytes at physical `$100000-$100003` from authentic CUE LBA 4669 at user offsets
0-3 (`64 00 73 00`). The source-join verifier passed three loops for eight
read-to-write joins across LBAs 4669-4737. The target trace sampled subsequent
code through `$4040`, but no `$E209` or `$E11D` was observed. The complete
capture was rejected: the launch handoff and scripted frame-2,880 guest-read
gate both remain unmet. `$4000` execution here is therefore not a verified
game launch or gameplay state.

The source-bound return-follow verifier passed three loops on the captured
trace and authenticated JP Track 02/System Card images. Its trace reached the
2,048-row bound during later BIOS polling, so it is a bounded prefix. The
follow tool was subsequently extended to stop after the indirect-target
sample; the new schema and capture are documented below. The v1 trace remains
in the external-disk capture workspace, not in the repository.

## Return-follow capture v2 — 2026-12-01

A fresh state-free authentic JP PCE Fast run used the v2 bounded return hook,
the 22-event replay plan, authentic JP CUE/Track 02 and System Card, and a
240-second timeout. The return-follow trace now terminates after the target
dispatch instead of continuing into BIOS status polling. Its 45
source-mapped instruction rows show `$EC05` returning to `$2CCA` with A=`$00`,
then `$2CCC → $2CCE → $2CD0 → $2CD1`; `$2CD1 JMP ($2007)` resolves to logical
`$4000`, physical `$100000`, under MPR2=`$80`. The target receipt at event
159708 matches the bootstrap-follow's first `$4000` dispatch at event 159707.
The hardened source verifier passed three loops, including this same-run
target join and the observed zero-result branch.

The same run's comparison trace again verified all 74 equal operand pairs
against the unique authentic Track 02 identification string; its verifier
passed three loops. The CD data-port trace passed five verification loops
with 65,536 source-matched bytes and 2,048 reads at LBA 4669. The source-join
verifier now supports an event-sequence bound; through the first `$4000`
dispatch at event 160214, it joined each of the first four writes to physical
`$100000-$100003` to its immediately preceding authentic CD read from LBA
4669. Three source-join loops passed.

The full wrapper run remained rejected. Its decision trace recorded 3,894
rows, status 65,536 rows, callback-state 26,847 rows, and I/O/RAM 887,324
rows. It scheduled all 22 scripted events and recorded
1,054,474 input reads, but no controller-port read exposed the frame-2,880
mask before the next event. It also observed neither `$E209` nor the BIOS
`$E11D` launch branch. The transfer to `$4000` is source- and trace-mapped,
but its target ownership and game behavior remain unresolved; this capture
does not establish launch or gameplay.

The return-follow trace is retained at
`/home/trv2/.codex-scratch/firestaff-theron-return-follow-v2-20261201/capture/return-follow-v2/return-follow.trace`
(SHA-256
`e375364cef1e03e8fa47ecb1b2c03bcb6f178c717ffe1c2f4c5d0c2f2fa36113`). The
same-run bootstrap-follow, operand, CD read, and RAM write sidecars remain in
that capture directory; game media and BIOS are not checked into the
repository.

## Follow-up target capture — v6 (2026-12-01)

The 128-row target-follow limit described above was later raised to 8,192 in
an isolated PCE Fast build. The fresh authentic JP run passed `$4046` and
reached BIOS PC `$FCC2` at the target cap. It source-matched 2,081 captured
instruction windows in `$4000-$40E3` to authentic Track 02 bytes and MPR2
physical mapping. Both the 65,536-row bootstrap stream and 8,192-row target
stream reached their limits. The run did not observe `$E209` or `$E11D`; the
wrapper rejected it at the required `$E11D` launch gate before checking
scripted-input consumption. Thus the original cap issue is resolved, while
launch, complete input consumption, loader completion and gameplay remain
unproven. See the [v6 capture report](theron-jp-bootstrap-follow-v6-capture-20261201.md)
for the verifier loops, authentic media identities, retained trace hashes and
next evidence gate.
