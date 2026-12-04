# Theron JP D334/C8 directional state-only trace (2026-12-04)

## Scope and inputs

Three isolated Mednafen 1.32.1 PCE Fast replays used the same emulator-
generated first-person state and authenticated Japanese Rev. 1 media. Each
replay ran for eight seconds with one scripted input at frame 61 held for 120
frames: three `up` runs and three `down` controls. This state is an analysis
fixture; its zero preview remains rejected by Firestaff's ordinary state
inspector. It is not a cold boot or a gameplay capture.

The raw JP Track 02 BIN is MD5
`b7afb338ad31be1025b53f9aff12d73a`; the matching CUE-projected ISO Track 02
has MD5 `62a39bbf43415c9739c41c2481080a49`. The System Card image has MD5
`ff1a674273fe3540ccef576376407d1d`. The generated state SHA-256 is
`212a58e41a90c284588e47240eccb938ff2c67e3fd8dc0d842243bf5d9a3553e`; it is the same state already
documented in the [r22 state report](theron-jp-map-reader-consumer-context-state-only-r22-20261202.md).
The observed Mednafen binary SHA-256 is
`d2d78f52946f434437ce2a8b21c158ccec1f9ac083edcfd50108030e521fc131`.
All source and state artifacts remained on TRV2; this report records hashes
and bounded observations, not the private artifacts.

## Repeated observations

The scripted-input receipts verify that each event was applied and read at
guest poll PC `$44C1`; the first UP and DOWN input masks are respectively
`$10` and `$40`. The poll receipt proves input consumption, not that the
guest's later state changes were caused by that input.

| Input | Trace SHA-256 | D334 V5 result | Writes to physical `$1F00C8` | Final BaseRAM `$C8` |
| --- | --- | --- | ---: | ---: |
| UP 1 | `6987c7ddaf4ef62340a92f533fc21c8865f538851862e26e68388ffcb56728f5` | `$D334` arm, reader, branch and `$D534` dispatch observed | 104: one from `$D507`, 103 from `$D534` | `$FF` |
| UP 2 | `2b29cfc3f2f56a15916c069d118cdeffa8bacaaddd3daab24e12bbac63dad91d` | `$D334` arm, reader, branch and `$D534` dispatch observed | 184: one from `$D507`, 183 from `$D534` | `$FF` |
| UP 3 | `2b29cfc3f2f56a15916c069d118cdeffa8bacaaddd3daab24e12bbac63dad91d` | `$D334` arm, reader, branch and `$D534` dispatch observed | 186: one from `$D507`, 185 from `$D534` | `$FF` |
| DOWN 1 | `8e0096e946c46ae41026afc2a98aed6f41e85d696fba2267ab094bbee3658422` | No D334 follow event | 0 | `$00` |
| DOWN 2 | `8e0096e946c46ae41026afc2a98aed6f41e85d696fba2267ab094bbee3658422` | No D334 follow event | 0 | `$00` |
| DOWN 3 | `2b29cfc3f2f56a15916c069d118cdeffa8bacaaddd3daab24e12bbac63dad91d` | No D334 follow event | 0 | `$00` |

For all UP runs, the V5 observer matched the `$D334` reader bytes and followed
the observed route through `$D4EC`, `$D515`, `$D52C BNE $D534`, and the `$D534`
store dispatch. In the first UP run the recorded store had A=`$FF` and the
next dispatch was `$D536`. The target-write logger covered physical
`$1F00C0-$1F00D0` with a 65,536-event limit and did not report truncation.
The configured consumer sidecar retained no reads of physical `$1F00C8` in
these runs. Its broader stream did truncate at offset `$00D4` after that
offset reached its per-offset limit of 16, so this is not a complete account
of every main-RAM read.

## Evidence boundary

The repeated association between the UP script and `$D534` writes, contrasted
with the DOWN controls, is a useful state-only trace lead. It does not show
that the input caused the writes, identify the purpose of `$C8`, establish
party movement or active-map semantics, or connect a `$C8` read to rendering.
The save state was autoloaded; there is no cold CD-to-RAM source receipt,
accepted game handoff, paired retail frame, or Firestaff-native parity result.
Treat the values as unidentified memory and the captures as emulator
instrumentation evidence. See [capture readiness](../../theron/THERON_CAPTURE_READINESS.md),
[project status](../../PROJECT_STATUS.md), and [open Theron work](../../../TODO-theron.md).
