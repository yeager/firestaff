# JP combined PCE Fast frame-3800 cold capture (run 3, 2026-12-04)

## Scope and media identity

This is a diagnostic reference capture from authentic Japanese Rev. 1 media.
The complete exact-frame bundle is valid, but the cold boot did not reach an
accepted game handoff. This report does not claim gameplay, active-map or pose
ownership, renderer semantics, or native Firestaff parity.

The capture used Mednafen PCE Fast, the authentic JP CUE with Track 02 INDEX 01
LBA `3738`, and no loaded save state. The raw BIN MD5 is
`b7afb338ad31be1025b53f9aff12d73a` and its SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`. The
verified MODE1/2048 projection MD5 is `62a39bbf43415c9739c41c2481080a49`.
The System Card v3.0 MD5 is `ff1a674273fe3540ccef576376407d1d`. The combined
instrumented Mednafen binary SHA-256 is
`4685cfdb09e5d33344fd40e648932527e9819ce860f86f205e26c45f011c47c9`.

Capture ID: `79d41e454601454fa9f3e052fb560483`. The 23-event plan was:

```text
run@120:240,i@420:240,i@780:240,i@1140:100,i@1260:100,i@1380:100,i@1500:100,i@1620:100,i@1740:100,i@1860:100,i@1980:100,i@2100:100,i@2220:100,i@2340:100,i@2460:100,i@2580:100,i@2700:100,i@2820:100,i@2940:100,i@3060:100,i@3180:100,i@3300:100,i@3420:100
```

## Exact-frame bundle

The one-shot observer wrote the snapshot immediately after `VDC_RunFrame`.
Its receipt aligns `rendered_frame=3800` and `input_script_frame=3800`, records
shared event sequence `3609825` and CPU timestamp `119665`, and reports a
512×242 surface with a PCE display rectangle of `0,4,341,232`. The receipt
hash is `771173c9ff5ab57b8cf49ef8b2d039672537d3b8c69025457642b18fa95a44a4`.

| Artifact | SHA-256 |
| --- | --- |
| Surface | `6a53a6a787782385d177c63048c6ad74877116ff79947d9d2ce10572245c9dd2` |
| VDC VRAM | `713ba0fba87655cb8f39cc6a86b283e7867894026f8597ed5e993bb6f774cdef` |
| VDC SAT | `c546ac140d8bd70165a4fa6dc45d8fa511b4238911976a7553e9e213fab2439d` |
| VCE palette RAM | `ba02dbd8f03665cce75dae462f53c0120757adc5864d751693d0744e2d0b2875` |
| VDC state | `ffd2a0bbc6610c3ba837fd095b1ba3ca64ae4b4c88d61710a465aa2853147dc3` |

The scripted-input sidecar records all 23 planned events as applied, with each
event followed by a controller read and a matching scripted-mask read. It
classified 19 polls as System Card polls and four as non-System-Card polls.
These observations verify delivery to the emulated controller and polling;
they do not prove an input-caused game transition.

## Source and transition limits

The wrapper's transition receipt reports `transition=missing`, no BIOS `$E11D`
carry branch, zero CD IRQ callbacks, zero game `$E009` dispatches, zero loader
TII transfers, and 256 authenticated CD-to-RAM byte receipts. The PCE Fast CD
data-read stream reached its 65,536-row cap. The VRAM-commit and VCE-write
streams also reached their 65,536-row caps; the merged source-graphics event
stream stopped at its configured limit after 197,397 events. The merger is
explicitly temporal ordering only, has no exact-source-LBA filter, and does
not establish causal data flow. The V5 movement-context stream recorded 719
pose-candidate contexts but hit five per-PC sample caps, so
the source-context verifier rejects it as truncated. These observations do
not identify the loaded code copy or link the frame to an accepted map, pose,
or tile source.

The capture ended at its 300-second timeout. The scripted-input verifier
recorded its 23/23 event and polling summary, but the wrapper's separate
handoff/receipt gate remained blocked; its overall transition is not
accepted. The frame and partial traces remain reference-only diagnostic data.

Selected trace hashes:

| Trace | SHA-256 |
| --- | --- |
| Transition receipt | `34fb88d42a4f100ee974cb777d21787dd47267024dad998afac0964911bd0acc` |
| Scripted-input consumption | `5a9911063e1746260f7beab1bc146733474f032adbbc07413a34b367d733efbd` |
| V5 movement context | `51a3f71f90f70938ae0e997fdce37fd4d7a4f648034781e22c224344bda6c237` |
| VRAM commits | `41fa088a5956b4e2d7966a314ee3642be990254697480784232a34813838e950` |
| VCE writes | `ec558b4de13fc82d11a195b6a41a5552d61692f29a0a7fe2bd94eb2b246c71c4` |
| Merged source-graphics event order | `a729c6024455132ca1899a7099619571baea0893a3c77d90f8dea3649b24e77a` |

The next step remains a bounded cold trace that reaches the BIOS launch branch
and CD IRQ, then follows a selected loaded source copy through map, pose, and
tile consumers. Do not infer native renderer behavior from this capture.
