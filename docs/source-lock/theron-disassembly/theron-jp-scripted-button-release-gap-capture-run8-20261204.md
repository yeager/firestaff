# JP scripted Button I release-gap capture — run 8 — 2026-12-04

## Scope and input plan

This diagnostic replay used authentic Japanese Rev. 1 Track 02 and System Card
v3.0 with Mednafen PCE Fast. It retained the filtered branch-successor setup
from [run 7](theron-jp-scripted-button-release-gap-capture-run7-20261204.md),
raised the controller-read limit to 900,000, and kept the 240-second runtime.
Raw Track 02 binding passed with MD5
`b7afb338ad31be1025b53f9aff12d73a` and MODE1/2048 projection MD5
`62a39bbf43415c9739c41c2481080a49`.

## Capture limit and evidence boundary

The input trace filled at 900,000 reads around frame 2360, before the
frame-2400 event could be matched to a controller-port read. The run emitted
14 of the 15 planned event records before the runtime ended, so the final
frame-2520 event was not reached. The wrapper rejected the input gate and
reported `transition=missing`.

The 1,314-row System Card decision trace again had no `$E11D` BIOS carry
branch. No CD IRQ callback, game `$E009` dispatch, or loader TII transfer was
observed. The 441,624-row filtered I/O/RAM trace and 256 authenticated CD-RAM
receipts establish neither game handoff nor gameplay, active map, party pose,
rendering, or native parity. The next capture needs both a larger input-read
limit and more runtime, while retaining the per-event consumption gate.

## Trace identities and archive

The authentic Track 02 raw BIN SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.

| Artifact | SHA-256 |
| --- | --- |
| Scripted input trace | `752648349e1197c9c588c7f9143e7106e1e0c200c3c28b7579aff1cd0f6cd74b` |
| System Card decision trace | `4fe5eb9a169d45b260603b2e00354977d67f5008bc5d22f0696d0c29197ff795` |
| System Card branch-successor trace | `3edef0284e045aa3c0a10e39af319e802f6397605120a4b0d785cde2e492e2ab` |
| Transition receipt | `af083a8219ea1552ceda1a5ba40b9674ca1d3d8747489d7f28fb31b71b0eafd0` |
| System Card I/O/RAM trace | `42ad7145c3c6058a64435bb8b33cc6b2090ad2b8df06dc47fb0d7afa2cdc3dad` |
| Compressed capture archive | `b98bf172057b5aa077acaa3588b43433676adf14f1b7987adf3d18ecfdf5138e` |

The archive is on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-src-20261204/.codex-scratch/ea9c-startup-hold5-run8-input-cap-900k.tar.gz`.
It passed `gzip -t` before the raw capture directory was removed.
