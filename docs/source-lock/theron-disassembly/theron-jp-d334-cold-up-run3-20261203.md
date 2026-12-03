# Theron JP D334 Cold UP Capture, Run 3 (2026-12-03)

## Result

An authentic JP Rev. 1 cold UP replay verified the D334 V2 continuation from
the source-matched `$D349` arm through the `$D4EC` call-entry fetch. The
`$D341` carry branch was not taken: the observed successor was `$D343`, which
jumped to `$D3BC`; that instruction called `$D4EC`. The V2 observer ended
`status=call_entry` after 27,041 instruction fetches.

This verifies the observed instruction path and same-run RAM joins only. It
does not identify which of seven byte-identical Track 02 source copies supplied
the runtime code, assign gameplay meaning to `$2912` or `$2920`, prove that UP
caused the `$D349` write, establish an effect on game state, or establish native
Theron parity. The complete capture wrapper remains rejected without BIOS
`$E11D` and a complete CD-to-game handoff.

## Authentic media and build

- Module: Mednafen 1.32.1 `pce_fast`, freshly built on TRV2 from the clean
  source tree with the current trace instrumentation.
- Instrumented binary SHA-256:
  `c6e139ca44a6056e2c1081610ac97e9726e5da17a66d86835d0537c16673370a`.
- JP `TQJP02.iso` MD5: `62a39bbf43415c9739c41c2481080a49`.
- Authentic raw `TQJP02.bin` MD5: `b7afb338ad31be1025b53f9aff12d73a`.
- System Card 3.0 MD5: `ff1a674273fe3540ccef576376407d1d`.
- The wrapper authenticated the raw/ISO projection: 3,445 raw sectors,
  3,221 ISO sectors, 224-byte raw prefix and 16-byte user-data offset.

The capture used the same 24-event cold plan as run 2: RUN, Button I holds,
and a final 120-frame UP hold. The independent input-consumption verifier
accepted all 24 events: every event was applied, followed by a controller read,
and read with the matching scripted mask. It observed 19 System Card polls
and five non-System-Card polls. Poll consumption does not establish a gameplay
effect or causality.

## Same-run instruction and RAM joins

The D334 observer arms at event sequence `3,123,889` on logical `$D349`,
physical `$0D7349`, with A=`$10` and bytes `8D 12 29`. The main-RAM target
writer sidecar records the corresponding store at event sequence `3,123,890`:
logical `$2912`, physical `$1F0912`, value `$10`. The exact `$D334` reader
window is fetched at `3,123,912`; the main-RAM consumer sidecar reads
`$2912=$10` at `3,123,913`. At `3,123,914`, the `$D337` BNE fetch records
`HuCPU.ZNFlags=0` and predicts `$D339`; event `3,123,915` is the matching
successor.

| Event sequence | Runtime observation |
| ---: | --- |
| 3,123,916 | `$D339` writes `$01` to `$2920` at physical `$1F0920` |
| 3,123,917 | `$D33C` fetch, bytes `AE 20 29`, `LDX $2920` |
| 3,123,918 | `$D33F` fetch, bytes `E0 0C`, `CPX #$0C`; X=`$01` |
| 3,123,919 | `$D341` fetch, bytes `B0 03`, `BCS $D346`; P=`$94`, carry clear |
| 3,123,920 | Observer predicts the fall-through successor `$D343` |
| 3,123,921 | `$D343` fetch matches `4C BC D3`, `JMP $D3BC` |
| 3,123,922 | `$D3BC` fetch matches `20 EC D4`, `JSR $D4EC` |
| 3,123,923 | First opcode fetch at `$D4EC`, physical `$0D74EC` |
| 3,123,924 | Observer ends `status=call_entry` |

`$D4EC` is a call-entry observation; its operation and any later game-owned
state effect remain unresolved. The main-RAM consumer sidecar retained 23,120
read rows and reports truncation at per-offset limit 16 for offset `0241`; its
separate global limit was 1,048,576. The D334 `$2912` read above is present.
The filtered target-writer sidecar retained 3,097 rows with no truncation for
physical range `1f0912-1f0920`.

The full wrapper rejected the package: `transition=missing`, BIOS `$E11D` was
not observed, there was no CD IRQ, and authenticated dynamic CD-to-RAM receipts
were absent. The scripted-input receipt is valid scoped evidence but does not
close the handoff or gameplay gate.

## Retained evidence

The capture is outside Git at
`/home/trv2/.cache/firestaff-theron-d334-follow-20261203/captures/d334-up-chain-v2-run1/`.

| Artifact | SHA-256 |
| --- | --- |
| `theron.trace.d334-follow` | `78e14b2160173b31bad0c41a0ea77be66db4cedaccc20675d2ed64b1c4731319` |
| `theron.trace.main-ram-consumer` | `2b48457a8763ab95ef3e3090244d8899ae3fe9fab1abfab4225fcdebee273c71` |
| `theron.trace.pce-fast-main-ram-target-write` | `e43c04a59ec654346441e3eb463c9ad388309f09aac5226364e7c89317ee496d` |
| `theron.trace.scripted-input-consumption` | `a7c677573909a3674fcd84c6ef4200a24f7671bb6dc98aa75e5b9986648c51d1` |
| `theron.trace.transition` | `2af55c80d89cfde8ec84e64a0afb22b4629f60ef456f4b22831e38ce0a159180` |

Next, bind the executing `$0D73xx` code pages to an exact Track 02 LBA-to-RAM
load and trace the `$D4EC` callee through its source-checked branch and resulting
state consumer. The authentic static decode at seven byte-identical source
locations and proposed bounded branch trace are in the [D4EC disassembly
report](theron-jp-d4ec-cold-callee-disassembly-20261203.md). Preserve `$2912`
and `$2920` as opaque fields until runtime joins establish their use. See the [D334 tool contract](theron-jp-d334-follow-trace-tool-20261203.md),
[run 2 report](theron-jp-d334-cold-up-run2-20261203.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return).
