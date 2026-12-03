# Theron JP D334 Cold UP Run 5: D534 Descriptor Join (2026-12-03)

## Scope

This authentic JP Rev. 1 cold reference-emulator capture extends run 4 from
`$D515` through the direct `$D52C BNE $D534` path. It verifies source bytes,
fetch order, and the predicted lazy-flag branch outcome in Mednafen PCE Fast.
It is not a Firestaff gameplay result and does not establish a complete game
handoff.

The capture used Mednafen 1.32.1 PCE Fast on TRV2, the authentic raw Track 02
image, its projected ISO, and System Card 3:

| Input | Identity |
| --- | --- |
| `TQJP02.bin` | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| `TQJP02.iso` | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card 3 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Mednafen binary | SHA-256 `3af21f8b64e28b8d45d4089902ec05e52009542992e044b72639909e8ecb4615` |

The capture ID is `8841c68858e3471bb23a9ab88eadacb2`. The retained TRV2 bundle
is `/home/trv2/.cache/firestaff-theron-d334-follow-20261203/captures/d334-d534-cold-run5-v1/`.
The complete CPU trace SHA-256 is
`56c41277b619ba1506fc980de67bab9507e8c1bd16b1871a555f137a57ab5f87`; the V4
D334 sidecar SHA-256 is
`bcb1e79f9bae1089d09496de4b30a70889a779a504e55a17acbf53a49c9e1778`. The
input trace hash is
`971725fd0f91ae327910e8ac09e6881c440fd06c37b6f179cbc812fe571eb812`, and the
scripted-input receipt hash is
`12ab9c3cdeb287b132f1075f070abc6dd61e15cfa63fab02c7784ade23161324`.

## Observed route

The V4 observer matched its `$D349` arm and exact `$D334` reader bytes, then
followed the same source-checked route as run 4 through `$D4EC` and the taken
`$D4F3 BCC $D515`. The V4 bounded continuation then recorded:

| Logical PC | Instruction | Observed result |
| --- | --- | --- |
| `$D515` | `ASL A` | `A=$02` became `$04` |
| `$D516` | `TAX` | `X=$04` |
| `$D517/$D51C` | indexed pointer-byte loads | `$C5=$1F`, `$C6=$78` |
| `$D523/$D528` | indirect indexed reads | first byte `$FF`; second byte `$FF` |
| `$D52A` | `CMP #$FE` | lazy `ZNFlags=$00000001` at next fetch |
| `$D52C` | `BNE $D534` | taken; expected successor `$D534` |
| `$D534` | `STA $C8` | fetched at physical `$0D7534`, match=1 |

The terminal status is `d4ec_descriptor_d534`, route `bcc_direct`, after
27,058 guest instruction fetches. This cold run did not enter the `$D52E`
classifier helper or its `$D588-$D5A6` routine. It also bypassed `$D4F5 LDX
$DB`, so the observed `$D515` X value is not evidence of a `$DB` read. Seven
byte-identical JP source copies remain possible; no unique loaded copy is
claimed.

All 24 scheduled replay events were applied and followed by a matching
controller read while active. The receipt recorded 19 System Card polls and
five non-System-Card polls. This proves input polling in the reference emulator,
not causality between UP and the observed route or a gameplay effect.

## Capture boundary

The scoped D334 observer reached `$D534`, but the complete capture wrapper
returned `BLOCKED`: the BIOS-to-`$4000` `$E11D` launch branch and CD IRQ were
not observed, dynamic CD-to-RAM receipts were incomplete (`authenticated_cd_ram=256`),
and no accepted transition receipt was produced. The capture process was
stopped after the D334 terminal row so unbounded System Card sidecars would not
continue growing; shutdown snapshots were retained. Thus the report establishes
the bounded branch trace only, not a game handoff, dungeon state, input effect,
or native parity.

Next work should follow `$D534` and the descriptor writes with bounded
same-run receipts, and separately continue the classifier-return branch. A
source-ownership claim still requires an exact LBA-to-RAM load join. See the
[V4 observer contract](theron-jp-d334-follow-trace-tool-20261203.md),
[run 4 report](theron-jp-d334-cold-up-run4-20261203.md),
[D4EC disassembly](theron-jp-d4ec-cold-callee-disassembly-20261203.md), and
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
