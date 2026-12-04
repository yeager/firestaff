# JP scripted Button I release-gap capture — run 9 — 2026-12-04

## Scope and input plan

This diagnostic replay used authentic Japanese Rev. 1 Track 02 and System Card
v3.0 with Mednafen PCE Fast. It retained the filtered branch-successor setup,
raised the input-read ceiling to 1,200,000, and extended runtime to 300 seconds.
Track 02 raw/ISO identity and JP System Card runtime identity passed. The
transition receipt records capture ID `d639ad86675d4e3985a460543aa841d4`.

## First missing controller poll and verifier correction

The run scheduled all 15 events and recorded 1,185,898 controller reads, below
the 1,200,000 limit. An independent pass over the authentic input trace found
no selected-port read exposing the scripted Button I mask for the event at
frame 1560 within its 60-frame hold. It found matching reads for the later
frame-2400 and frame-2520 events. The input gate therefore remains correctly
rejected at frame 1560.

The unmodified verifier had reported frame 2400 because later event frames
overwrote the first missing-read failure after the verifier had stopped
accepting input reads. The verifier now preserves its first failure. Replaying
the authentic run 9 input trace with that correction reports frame 1560, the
first missing controller poll. This is a tooling diagnosis only: the run has
`transition=missing`, no BIOS `$E11D` carry branch, no CD IRQ callback, no game
`$E009` dispatch, and no loader TII transfer. It proves neither launch nor
gameplay, map, party pose, rendering, or native parity.

## Trace identities and archive

The authentic Track 02 raw BIN SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.

| Artifact | SHA-256 |
| --- | --- |
| Scripted input trace | `aa87d18613e6fa4e5c0a636ad6b7a5c92b36c65abf69e2f4cd12e5ecc1039c2a` |
| System Card decision trace | `4fe5eb9a169d45b260603b2e00354977d67f5008bc5d22f0696d0c29197ff795` |
| System Card branch-successor trace | `0df2c990ad06d27de16c6398872520bab67ee7e4a315462c9e1d969506021f03` |
| Transition receipt | `69808d2f73f9a7be7d769c74eda0292b2a0b4c62f06172298e75e7b4ff02c5c9` |
| System Card I/O/RAM trace | `8df57b2a818bdbab926a11075898c3467d09a761cb6aa52082309d96fd77e4ab` |
| Compressed capture archive | `5992cc7752c854fc2b0a307549db8ff6eb10f11df1a61a12ea7d71e1909ad972` |

The archive is on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-src-20261204/.codex-scratch/ea9c-startup-hold5-run9-full-input-1200k.tar.gz`.
It passed `gzip -t`; the raw capture directory was removed after archiving.
