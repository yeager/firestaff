# Theron JP D334 Cold UP Run 8: D534 BaseRAM Write Join (2026-12-03)

## Scope and authentic inputs

This cold reference-emulator capture joins the source-checked D334 control-flow
trace to the direct PCE Fast BaseRAM write performed by `$D534 STA $C8`. The
trace confirms the byte value, physical destination and event order through the
next instruction fetch. It does not establish a gameplay meaning, a unique
loaded source copy, or a complete game handoff.

The capture used Mednafen 1.32.1 PCE Fast on TRV2 with authentic JP Rev. 1
media and System Card 3:

| Input | Identity |
| --- | --- |
| `TQJP02.bin` | MD5 `b7afb338ad31be1025b53f9aff12d73a` |
| Projected `TQJP02.iso` | MD5 `62a39bbf43415c9739c41c2481080a49` |
| System Card 3 | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Mednafen binary | SHA-256 `2e66d05c25b16d1ef0834d004bbbd1ae1c69ba3c9e5527d8047208383e9751ad` |

Capture ID: `0a39ad29aa24433c8de6bbd2ab501c08`. The retained bundle is
`/home/trv2/.cache/firestaff-theron-d334-follow-20261203/captures/d334-d534-base-ram-write-run8-v1/`.
The CPU trace SHA-256 is
`3786887d8953035ebfaa20e9e6bc7b57d52a073a7b9b8dad7c095cc7c20a4b3b`; the
D334 V5 sidecar is
`1e5d1a67d9d034f900d9983702c7e46dbde877730748e0247a9ed7adfade30b3`; and the
filtered target-write sidecar is
`db583ff0909dff731378f262e114f08a64945b8bc1f81198c4aca0a388504fa0`. The
24-event input trace hash is
`b09d08b6534289bfbbb16d5cc2f8acf62122c0ea700c97acc32fdc999fbf3724`; its
scripted-consumption receipt hash is
`6255f6c9bd7d2e28c989f2fe0413521920a15165fdf11fd00749e3f39e2a8219`.

## Source-checked control flow and write receipt

The V5 instruction observer matched the `$D349` arm and exact JP `$D334`
reader bytes, then followed the source-checked route through `$D4EC` and the
taken `$D4F3 BCC $D515`. At `$D52C`, lazy `ZNFlags=$00000001` predicted the
taken `BNE $D534`. The relevant ordered events are:

| Event sequence | Observation | Result |
| ---: | --- | --- |
| `1424716` | `$D52C BNE $D534` fetch | Source match; branch taken |
| `1424717` | `$D534 STA $C8` fetch | A=`$FF`; opcode bytes `85 C8` |
| `1424718` | Direct BaseRAM writer receipt | Logical `$00C8`, physical `$1F00C8`, value `$FF`, writer PC `$D534` |
| `1424719` | Next fetch `$D536` | Bytes `AE 0E 29`; source and expected-successor match |

PCE Fast implements this zero-page store with its `ST_ZP` direct page write,
which bypasses the generic `WrMem` hook. Run 8's direct-write sidecar explicitly
covers that fast path. The destination follows MPR1=`$F8` to BaseRAM physical
`$1F00C8`. The target-write trace retained 2,700 rows without reaching its
4,096-row cap; the D334 observer ended
`status=d4ec_descriptor_d534_store_dispatched route=bcc_direct` after 27,059
guest instruction fetches.

All 24 scheduled replay events were followed by matching controller reads:
19 System Card polls and five non-System-Card polls. This verifies polling in
the reference emulator, not that UP caused the branch or byte value. The
separate filtered consumer trace recorded one `$1F00C8` read before the D334
arm and no later read in its observed window; it does not rule out reads via
direct zero-page opcodes that bypass the `RdMem()` hook. A later source audit
confirmed that `LD_ZP*`, `RMW_ZP*`, and pointer setup macros read `HU_Page1`
directly. The new [direct-page observer note](../theron-pce-fast-direct-page-consumer-read-20261203.md)
documents the trace coverage fix; run 8's absence of later `$C8` reads is not
an exhaustive consumer result. Authentic run 12 used that observer and exact
`$1F00C8` filters, but the consumer stream hit its 1,048,576-read limit before
the first retained `$D534` write. It therefore supplies no post-store consumer
result; see the [run 12 report](theron-jp-d334-c8-consumer-capture-run12-20261203.md).

## Capture boundary

The full wrapper remained blocked: BIOS `$E11D` and CD IRQ were absent, only
256 authenticated CD-RAM receipts were available, and no accepted transition
receipt was produced. The capture process was stopped after the matched
`$D536` fetch to retain bounded trace artifacts. The observed write is an
emulated BaseRAM byte effect joined to authentic JP instruction bytes; it does
not identify which of seven byte-identical Track 02 source copies was loaded,
what `$C8` means to gameplay, whether the scripted UP caused this route, or
whether Firestaff has native parity.

Next, repeat the bounded consumer capture with an exact physical `$1F00C8`
filter and a read limit above two million, then separately exercise the
`$D52E` classifier-return path.
Keep source-copy provenance tied to an exact Track 02 LBA-to-RAM join. See the
[V5 observer contract](theron-jp-d334-follow-trace-tool-20261203.md),
[run 5 predecessor](theron-jp-d334-cold-up-run5-20261203.md),
[D4EC disassembly](theron-jp-d4ec-cold-callee-disassembly-20261203.md), and
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
