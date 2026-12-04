# JP scripted Button I release-gap capture — run 3 — 2026-12-04

## Scope and input plan

This diagnostic replay used the authentic Japanese Rev. 1 CUE, raw Track 02,
and retail System Card v3.0 with Mednafen PCE Fast. It tested whether distinct
Button I presses, separated by a one-second release, would advance the BIOS
and game startup route. The input plan was:

```text
run@120:300,i@480:300,i@840:300,i@1200:60,i@1320:60,i@1440:60,i@1560:60,i@1680:60,i@1800:60,i@1920:60,i@2040:60,i@2160:60,i@2280:60,i@2400:60,i@2520:60
```

The 60-frame gaps between the short Button I holds explicitly release the
button. This differs from run 2, whose adjacent 60-frame holds had no release
interval and were therefore one continuous asserted mask in the scripted
input implementation.

## Result

The wrapper authenticated Track 02 source binding and System Card identity.
Its transition receipt recorded capture ID
`c9bc2fbfc2a74eb6aa064ceb132219e9`, raw BIN SHA-256
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`, zero CD
IRQ callbacks, zero non-System-Card reads, zero game `$E009` dispatches, zero
loader TII transfers, and `transition=missing`. The BIOS `$E11D` carry branch
was not observed. Thus the release-gap schedule improved event delivery but
did not establish a BIOS-to-game handoff or a gameplay transition.

The receipt counted 13 scripted PCE input events, ending at frame 2280; it
expected 15. The trace ends before the scheduled frame 2400 and 2520 events.
Therefore this run does not establish that all scheduled inputs were
consumed. The trace also hit configured main-RAM consumer and target-write
sample caps. It is not complete route, map, pose, rendering, or parity
evidence.

## Trace identities

| Artifact | SHA-256 |
| --- | --- |
| Transition receipt | `d2b45c22fe42bf1820990c8dd5c7c4f0040ed77414f84f7238b73c8c4c4f75b0` |
| Scripted input trace | `b523a1e32121ba6ada583fb5b6bcc079a8d2614a545f2af0b3ad42c06671d8ae` |

The full capture is archived on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-src-20261204/.codex-scratch/ea9c-startup-hold5-run3.tar.gz`
(SHA-256
`4cc51ee99a4c1919dbc9fac6ddc460a028d0f863549527f41a81d1727d987368`;
`gzip -t` passed). The raw capture directory was removed after the archive
integrity check to recover disk space.
Only the receipt and input trace are copied to the local ignored
`.codex-scratch/ea9c-startup-hold5-run3` directory. No production runtime
behavior is changed by this experiment.
