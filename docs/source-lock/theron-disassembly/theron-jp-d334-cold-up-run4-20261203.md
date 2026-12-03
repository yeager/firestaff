# Theron JP D334 Cold UP Run 4: D4EC BCC Route (2026-12-03)

## Scope and evidence source

This reference-emulator capture extends the authentic JP Rev. 1 cold UP path
from the previously observed `$D4EC` call entry through its first conditional
branches. It does not establish a Firestaff gameplay result or a complete
game handoff.

The capture ran on TRV2 with Mednafen 1.32.1 PCE Fast and the authentic media:

| Input | SHA-256 or MD5 |
| --- | --- |
| JP Rev. 1 raw `TQJP02.bin` | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| JP Rev. 1 projected `TQJP02.iso` | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card 3 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Captured Mednafen binary | SHA-256 `e47e087546937ca1c4999f9499c0ad5765896eac1b2931e6cfb3979024b5505d` |

The cold run used capture ID `7f31303f2af14fa2901ce164547cf7a3`. The retained
TRV2 bundle is
`/home/trv2/.cache/firestaff-theron-d334-follow-20261203/captures/d334-d4ec-branch-v1/`.
The D334 sidecar SHA-256 is
`222702ff5970598435115c8886209dd72ec55b5c830c9a4739d8c76668654117`;
the 24-event input trace SHA-256 is
`91fe54a96f8ee860e75a0f39d61af93f256b6add6dc638d9cd73b36cf81ef912`.
The same-run main-RAM consumer, filtered physical target-writer, and input
receipt hashes are `cf9e86871f92cd2d20f4fb9e218e88b5ca4a3455151fdace2fea67051604b0ae`,
`ef7efe6b830a6841165d2e6b877300e67b0d318ff27033d7b324c3481dae0c0f`, and
`5c54510314484e7c8143fe6ff5ac4dc21020af3704668ce54cf8d8faf7d9eccb`,
respectively. The instrumented binary and complete trace bundle remain on
TRV2; the independent input receipt records that all 24 scheduled events
were applied and read during their active holds (19 System Card polls and
five non-System-Card poll reads).

## Observed route

The V3 observer matched the `$D349` arm and JP `$D334` reader bytes, then
verified the prior `$D339-$D341` route into `$D4EC`. At physical PC `$0D74EC`
(logical `$D4EC`, MPR2 `$68`), it matched the full entry bytes
`AD 0D 29 F0 0D C9 0D 90`. The following fetched instructions and decisions
were:

| Observation | Evidence | Result |
| --- | --- | --- |
| `$D4EF BEQ $D4FE` | Lazy `ZNFlags=$00000002`; next fetch `$D4F1` | Not taken |
| `$D4F1 CMP #$0D` | `A=$02`; carry clear at the next branch | Compare completed |
| `$D4F3 BCC $D515` | `P=$94`; predicted successor `$D515` | Taken |
| `$D515` | Fetched opcode `$0A` (`ASL A`), `X=$01` | Immediate successor verified |

The observer ended after 27,045 guest instruction fetches with
`status=d4ec_branch_d515 route=bcc`. This run bypassed `$D4F5 LDX $DB`; the
recorded `X=$01` is the register value at `$D515` and is not evidence that
`$DB` was read. The captured V3 binary used the earlier terminal label
`x_loaded_from_db` for that register value. The instrumenter now labels it
`x_at_successor`; the BCC control-flow result is unchanged. The BNE route
that executes `$D4F5` remains unobserved in this cold capture. A follow-up
isolated TRV2 build of the corrected observer completed with binary SHA-256
`a0e0ef9d87cf09a33d3585c4793183901f575fd211e1f6ae11fc08e6530d1f42`; its
strings confirm the V3 marker and corrected terminal field. That follow-up
binary was not used for this run.

The physical writer sidecar retained 3,115 rows without reaching its cap.
The broader main-RAM consumer sidecar retained 26,664 rows but reported its
per-offset cap at offset `0241`; this does not invalidate the independently
matched bounded D4EC instruction path. No exact Track 02 LBA-to-RAM join
selects one of the seven identical source copies.

## Capture boundary

The wrapper accepted the scoped System Card status, callback-state, I/O/RAM,
decision, and scripted-input checks. It did not accept a cold game handoff:
the BIOS `$E11D` launch branch and CD IRQ were absent, dynamic CD-to-RAM
receipts were incomplete, and the transition verifier reported
`transition=missing`. The CD-RAM writer-PC trace reached its 131,072-row
sample cap.
This capture therefore establishes the observed branch route only. It does
not establish what the routine means for gameplay, whether the scripted UP
input caused the route, what state `$290D` represents, or native parity.

The next trace can follow the selected `$D515` path with source checks and
bounded register/RAM receipts. Any source ownership claim still requires an
exact same-run LBA-to-RAM load join. See the [D4EC disassembly](theron-jp-d4ec-cold-callee-disassembly-20261203.md),
[V3 observer contract](theron-jp-d334-follow-trace-tool-20261203.md),
[run 3 call-entry report](theron-jp-d334-cold-up-run3-20261203.md), and
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
