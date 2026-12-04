# JP System Card wait-flag trace — run 11 — 2026-12-04

## Capture and trace evidence

Run 11 replayed the run 10 cold JP input plan against authentic Japanese Rev. 1
media and the normalized Japanese System Card. The plan was
`run@120:300,i@480:300,i@840:300,i@1200:60,i@1320:60,i@1440:60,i@1620:60,i@1740:60,i@1860:60,i@1980:60,i@2100:60,i@2220:60,i@2340:60,i@2460:60,i@2580:60`.
The raw Track 02 MD5 was `b7afb338ad31be1025b53f9aff12d73a`; the normalized
System Card MD5 was `38179df8f4ac870017db21ebcbf53114`.

The bounded TIA sidecar contains 67,024 System Card flag-access records. It
records 58,874 reads at logical `$0000` from PC `$FCBF`; all use MPR0 `$FF` and
map to physical `$1FE000`. The wait value was `$00` on 58,864 rows and `$20` on
10 rows. These observations match the disassembly's `LDA $0000; AND #$20;
BEQ $FCBF` loop and show the tested bit becoming set during the capture.

The observer also retained 4,532 writes setting bit `$20` through logical
`$2000`, all mapped by MPR1 `$F8` to physical `$1F0000`. It observed no
bit-setting writes through logical `$0000`. These are candidates only: the
trace includes System Card code-copy activity, and it does not join any
candidate write to the read byte or identify the flag's writer or meaning.

The same TIA trace passed
`verify_theron_tia_transfer_trace.py`: 96 complete TIA moves, 6,144 byte rows,
384 direct-page rows, and no truncation. This independently validates the
retained trace's row sequence, mapping, and transfer structure. The 10,309,887
byte trace has SHA-256
`3a92b6245cbd660d71c3098b8fa008442c4e817cf33ab16a77079f8271191f7f`.

## Capture limit and evidence boundary

The overall live-capture wrapper stopped the reference process group when its
512 MiB output budget was exceeded at 537,148,696 bytes. The wrapper therefore
rejected the capture package before its full input, System Card status, and
handoff gates completed. This report uses only the independently verified TIA
sidecar and makes no claim that the cold run launched the game or reached
gameplay.

The selected trace files and watchdog receipt are archived on TRV2 at
`/home/trv2/.cache/firestaff-theron-syscard-zp-20261204/verified-syscard-trace-run11.tar.gz`.
The archive passed an integrity readback and has SHA-256
`b81cb071404158c313fa5cae05c169122e68a1e8f515f66f40aee081b826d971`.
Raw capture and build scratch files were removed after archiving to reclaim
TRV2 disk space.

Next, reduce unrelated reference trace volume while preserving the authentic
input and handoff gates, then repeat a complete cold capture. Continue to
source-bind a bit-setting write to the physical `$1FE000` byte before assigning
flag semantics or using it to implement native startup.
