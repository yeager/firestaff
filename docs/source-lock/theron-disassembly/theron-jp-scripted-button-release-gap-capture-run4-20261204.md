# JP scripted Button I release-gap capture — run 4 — 2026-12-04

## Scope and input plan

This diagnostic replay used authentic Japanese Rev. 1 media and System Card
v3.0 with Mednafen PCE Fast. It extended the run 3 capture to 240 seconds so
the later scheduled Button I presses could be observed:

```text
run@120:300,i@480:300,i@840:300,i@1200:60,i@1320:60,i@1440:60,i@1560:60,i@1680:60,i@1800:60,i@1920:60,i@2040:60,i@2160:60,i@2280:60,i@2400:60,i@2520:60
```

All 15 planned `scripted_pce_input_event` records are present, including the
last Button I event at frame 2520. The input trace does not by itself prove a
matching controller read for every event.

## Capture limit and evidence boundary

The output watchdog stopped the process at 500,060,823 bytes against its
500,000,000-byte budget. At that point the input script had advanced to frame
2579. The wrapper did not produce its final transition receipt or complete its
input-consumption verifier. The System Card decision trace also reached its
8,192-row cap; its captured prefix includes repeated `$E900`, `$E9C5`, `$E1C0`,
`$E1C2`, `$E1C4`, `$E1E8`, and `$E1EA` rows, but no `$E11D` row. Because that
trace was truncated, this does not prove that the branch was absent later.

This run therefore improves scheduled-input coverage over run 3, but remains
inconclusive about controller consumption, BIOS handoff, game launch, and
gameplay. It establishes no map, pose, rendering, or native parity behavior.

## Trace identities and archive

The authentic Track 02 raw BIN SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.

| Artifact | SHA-256 |
| --- | --- |
| Scripted input trace | `da1509eb1ad5caca7dffd34ad4510e49df20d0b5464b66eed008648503897703` |
| System Card decision trace | `8fcc05c73b13943483e592d75692536535d41eede42a584b0a6653ef37754489` |
| Output-budget receipt | `717c94812deba9ee33adfccd8e8d5cdb7001f619fcdd1785e071cc58e232416b` |
| System Card I/O/RAM trace | `0ee5e09edb46e889f2e08458f28a32e7835078c3ee8794da0989316e4e5d0387` |
| Compressed capture archive | `d7ca245e58d7a3e78dcc63bec6ce05d029bf3eb99e28347f99cf42dc3b8d59b5` |

The archive is on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-src-20261204/.codex-scratch/ea9c-startup-hold5-run4-output-budget-exceeded.tar.gz`.
It passed `gzip -t` before the raw capture directory was removed. The local
source tree was not modified by the capture.
