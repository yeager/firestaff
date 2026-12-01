# Theron JP System Card Decision Trace v3 Cold Capture — 2026-12-01

## Result

The authentic JP cold capture completed without truncating the System Card decision trace. Schema v3 removes the frequently repeated `$E900` and `$E9C5` status-poll PCs from that sidecar; the dedicated status trace remains responsible for those observations. The decision sidecar contains 3,893 rows across 16 PCs, with no `decision_truncated` record. Its sole `$E206` observation is not followed by `$E209`, and the BIOS `$E11D` launch branch is absent. Thus the trace-cap failure is resolved, but the service return and game handoff are still unproven.

The capture wrapper accepted the bounded status, callback-state, and System Card I/O/RAM sidecars: status 65,536 rows; callback-state 25,231 rows; I/O/RAM 854,658 rows. The complete package was nevertheless rejected because the launch verifier did not observe the `$E11D` BIOS carry branch. The scripted-input verifier also rejected event frame 2,880: no controller-port read exposed that event's mask before the next event frame. It scheduled 22 events and observed 1,041,108 input reads, below its 8,388,608-row limit.

## Provenance and limits

This was a fresh, state-free authentic JP Track 02 run using Mednafen 1.32.1 PCE Fast as a reference instrument. It used the real JP CUE/Track 02 and System Card, a bounded 180-second capture, the `boot-exchange` filter, and the 22-event replay plan. Emulator output is reference/debug evidence only; Firestaff's supported runtime remains native.

No `$E209` completion, `$E11D` handoff, game-owned input consumer, or gameplay state is established. The `$E206` hit alone does not establish a successful command response. The run did not produce source-bound gameplay evidence. Preserve the capture bundle and its media; neither is checked into this report.

## Follow-up

Trace the service path around `$2B26` and its return into the System Card decision flow using authentic disassembly and a narrowly scoped follow trace. Keep the independent status trace for hot poll PCs. Retain the frame-2,880 guest-read check and `$E11D` branch as acceptance gates.
