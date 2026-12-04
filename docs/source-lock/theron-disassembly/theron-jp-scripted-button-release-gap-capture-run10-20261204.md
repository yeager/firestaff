# JP scripted Button I release-gap capture — run 10 — 2026-12-04

## Scope and input plan

This 300-second cold replay used authentic Japanese Rev. 1 Track 02 and System
Card media in the instrumented Mednafen PCE Fast reference core. Run 9 showed
that the Button I hold scheduled at frame 1560 fell wholly inside a
controller-poll-free interval (frames 1548–1619). This run moved that press to
the first subsequent controller poll at frame 1620 and moved later presses by
60 frames, retaining 60-frame Button I holds and release intervals:

```text
run@120:300,i@480:300,i@840:300,i@1200:60,i@1320:60,i@1440:60,i@1620:60,i@1740:60,i@1860:60,i@1980:60,i@2100:60,i@2220:60,i@2340:60,i@2460:60,i@2580:60
```

The capture identified itself as `2ed3270eef6644d4aca680976c966573`. The
authentic raw BIN MD5 was `b7afb338ad31be1025b53f9aff12d73a`, its complete
MODE1/2048 projection MD5 was `62a39bbf43415c9739c41c2481080a49`, the runtime
System Card MD5 was `38179df8f4ac870017db21ebcbf53114`, and the instrumented
Mednafen executable MD5 was `eee772f6f93debee8fce06f9f430b573`.

## Input delivery and handoff boundary

The capture scheduled and applied all 15 input events. Every event was followed
by a selected-port controller read whose returned button mask matched the
scripted hold. The trace recorded 1,187,938 reads below its 1,300,000-row cap;
the independent event receipt reports `controller_poll_boundary=verified`.
Replaying the archived input trace through the current event verifier passed
three loops with identical 15/15 event, poll, and mask counts.
All 15 matched reads were still System Card polls (`$E4C5`), with zero
non-System-Card polls. This confirms delivery through the observable BIOS poll
boundary only; it does not establish that the game consumed an action.

The cold handoff remains absent: `transition=missing`, no System Card `$E11D`
carry branch, no game `$E009`, no CD IRQ callback, and no loader TII transfer.
The run captured 256 authenticated CD-RAM write receipts, which is not a
complete source-to-RAM transfer. Its System Card decision trace contains 1,314
rows across four PCs and terminates at indirect target `$4000`; the branch-
successor trace joins all 1,314 decisions. The wrapper rejected the run at its
300-second timeout. It does not establish launch, gameplay, map, pose,
rendering, audio, or native parity.

## Follow-up disassembly target

The recorded indirect target `$4000` enters a System Card wait at logical
`$FCBF`: bytes `AD 00 00 29 20 F0 F9` decode as `LDA $0000; AND #$20; BEQ
$FCBF`. `AD` is absolute `LDA`, so the relevant access is logical `$0000`
through MPR0, not the HuC6280 direct-page window at `$2000`. The trace
repeatedly reaches the branch with the masked value clear. The current capture
does not identify a write to the same physical flag byte or establish what the
flag represents.

The optional reference instrumentation now records absolute reads at `$0000`
from `$FCBF`, plus candidate writes through logical `$0000` and the direct-page
alias `$2000` when the written value sets bit `$20`. Each record includes its
MPR and physical mapping; the verifier checks these fields. Build the
instrumented PCE Fast core with
`FIRESTAFF_THERON_PCE_FAST_TIA_TRACE_SUPPORT=1`, enable
`THERON_CAPTURE_PCE_FAST_TIA_TRACE=1`, and run the authenticated JP cold
capture again. Use
`scripts/verify_theron_tia_transfer_trace.py` to validate the wait-flag rows;
match the exact runtime System Card image before assigning source semantics.

## Trace archive and hashes

The compressed trace package is retained outside the repository on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-run10-20261204/.codex-scratch/ea9c-startup-hold5-run10-shifted-1300k.tar.gz`.
It passed `gzip -t`; its SHA-256 is
`90efc1e31ba92ef8a2cb2a1f9d7273e2df344b4bfe8514c245ae9cff5912a0e9`.

| Artifact | SHA-256 |
| --- | --- |
| Scripted input trace | `68fb223addcc36db00636d0ae6a13510cf09ddde4b8330dc719e07516a4d86bd` |
| Transition receipt | `5d62da8b7ea7289440f44d7c90935814ff2258a02e70c151f6f3e05eaed5e1d2` |
| System Card decision trace | `4fe5eb9a169d45b260603b2e00354977d67f5008bc5d22f0696d0c29197ff795` |
| System Card branch-successor trace | `8b8a2af72b39d505f3dabdb09f38f24b7669192a426c999600a5cb73cfbb2f58` |
| System Card I/O/RAM trace | `b7b427e36cbb166f363123a725e0b076ab221ffb6916ba5e4e695488948afbf0` |
| Main capture trace | `e9c276786b9717e041920c43a80b5ff9b496d6ca61d0081bb6bc377313530176` |

The raw capture directory was removed after the archive passed its integrity
check. Only this diagnostic report and the compressed reference trace are
retained; no game media or emulator state was added to the repository.
