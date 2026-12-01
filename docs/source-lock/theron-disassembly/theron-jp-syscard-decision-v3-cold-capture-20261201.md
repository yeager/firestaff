# Theron JP System Card Decision Trace v3 Cold Capture — 2026-12-01

## Result

The authentic JP cold capture completed without truncating the System Card decision trace. Schema v3 removes the frequently repeated `$E900` and `$E9C5` status-poll PCs from that sidecar; the dedicated status trace remains responsible for those observations. The decision sidecar contains 3,893 rows across 16 PCs, with no `decision_truncated` record. Its sole `$E206` observation is not followed by `$E209`, and the BIOS `$E11D` launch branch is absent. Thus the trace-cap failure is resolved, but the service return and game handoff are still unproven.

The capture wrapper accepted the bounded status, callback-state, and System Card I/O/RAM sidecars: status 65,536 rows; callback-state 25,231 rows; I/O/RAM 854,658 rows. The complete package was nevertheless rejected because the launch verifier did not observe the `$E11D` BIOS carry branch. The scripted-input verifier also rejected event frame 2,880: no controller-port read exposed that event's mask before the next event frame. It scheduled 22 events and observed 1,041,108 input reads, below its 8,388,608-row limit.

## Provenance and limits

This was a fresh, state-free authentic JP Track 02 run using Mednafen 1.32.1 PCE Fast as a reference instrument. It used the real JP CUE/Track 02 and System Card, a bounded 180-second capture, the `boot-exchange` filter, and the 22-event replay plan. Emulator output is reference/debug evidence only; Firestaff's supported runtime remains native.

No `$E209` completion, `$E11D` handoff, game-owned input consumer, or gameplay state is established. The `$E206` hit alone does not establish a successful command response. The run did not produce source-bound gameplay evidence. Preserve the capture bundle and its media; neither is checked into this report.

## Follow-up

Trace the service path around `$2B26` and its return into the System Card decision flow using authentic disassembly and a narrowly scoped follow trace. Keep the independent status trace for hot poll PCs. Retain the frame-2,880 guest-read check and `$E11D` branch as acceptance gates.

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
source offset, under the observed MPR mapping. This is an instruction/source
join for the observed run, not a decoded meaning for the compared string or
an explanation for why the System Card selected this route.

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
