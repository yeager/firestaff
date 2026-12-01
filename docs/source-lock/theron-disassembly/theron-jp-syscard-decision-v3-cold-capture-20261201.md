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

Next, disassemble and source-map the complete `$2B26` string comparison and
the `$E009/$EC05` dispatch path, then determine what state or input is needed
to reach the BIOS `$E11D` branch. Keep the controller-read and handoff gates.
