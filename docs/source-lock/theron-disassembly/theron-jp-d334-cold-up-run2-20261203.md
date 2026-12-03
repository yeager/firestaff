# Theron JP D334 Cold UP Capture, Run 2 (2026-12-03)

## Result

The authentic JP Rev. 1 cold UP replay reached the source-matched `$D349`
store, the exact `$D334` compare window, and its immediate BNE successor. The
same-run sidecars join the `$2912` write and read by the capture event
sequence. The consumer read observed `$2912=$10`; PCE Fast recorded lazy
`HuCPU.ZNFlags=0` at `$D337`, and the very next opcode fetch was `$D339`, the
fall-through selected by the source BNE handler.

This establishes the traced read, observed compare route, and immediate code
successor for this run. It does not assign gameplay meaning to `$2912`, prove
that the UP event caused the earlier store, identify which of seven identical
Track 02 copies supplied the runtime bytes, or establish native Firestaff
parity.

## Authentic static continuation

The same 0x40-byte block at each of the seven source offsets continues:

| Logical address | Instruction | Direct control/data flow |
| ---: | --- | --- |
| `$D339` | `INC $2920` | Fall-through after the observed equality route |
| `$D33C` | `LDX $2920` | Loads the updated byte into X |
| `$D33F` | `CPX #$0C` | Compares X with immediate `$0C` |
| `$D341` | `BCS $D346` | Branches to `$D346` when carry is set |
| `$D343` | `JMP $D3BC` | Otherwise jumps to `$D3BC` |
| `$D346` | `STZ $2920` | Shared threshold/mismatch path |
| `$D349` | `STA $2912` | Stores A to `$2912` |
| `$D34C` | `TII $290D,$290F,$0002` | Copies two bytes from `$290D` to `$290F` |
| `$D353` | `LDA $28B8` | Starts a later mask/condition sequence |

The runtime observer ended after the first fetch at `$D339`; it did not record
`$D33C-$D343`, the `$D341` outcome, or the `$D3BC` call path. The static
continuation therefore does not establish which path was taken after `$D339`
in this run or what any of these fields mean. The next capture should continue
through `$D341` and the selected successor, record `$2920` reads/writes and
the call at `$D3BC`, and bind the executing `$0D73xx` page to its exact
Track 02 LBA-to-RAM load occurrence.

## Authentic inputs and replay

- Module: Mednafen 1.32.1 `pce_fast`, freshly built on TRV2 with the corrected
  D334 observer. Binary SHA-256:
  `705dce21b94a93f2371247e787b8056d6e9e3307fe704352d651d9090c3bb2a2`.
- JP Track 02 projection: `TQJP02.iso`, MD5
  `62a39bbf43415c9739c41c2481080a49`; the original JP CUE was used.
- System Card 3.0: MD5 `ff1a674273fe3540ccef576376407d1d`.
- The scripted controller-consumption verifier accepted all 24 planned
  events. Each event had a following controller read and matching scripted
  mask. It observed 19 System Card polls and five non-System-Card poll reads;
  the latter are not classified here as game-owned.

The bounded input plan used RUN, Button I, and a final 120-frame UP hold. After
the scheduled inputs and D334 successor were recorded, the capture continued
to frame 5,435 and Mednafen was stopped with SIGTERM before its configured
900-second duration limit. Its wrapper checks finished with `transition=missing`:
BIOS `$E11D`, CD IRQ, raw-sector spans, and the complete CD-to-game handoff were
not observed. The complete wrapper therefore rejected the package; the D334
sidecar and input-consumption receipt are scoped evidence only.

## Same-run event joins

| Event sequence | Observation |
| ---: | --- |
| 3,122,396 | `$D334` main-RAM consumer read `$2912=$00` in the preceding loop iteration |
| 3,122,397 | Observer arms on the `$D349` fetch, A=`$10`, bytes `8D 12 29` |
| 3,122,398 | `$D349` writes `$10` to logical `$2912`, physical `$1F0912` |
| 3,122,419 | Exact `$D334` reader bytes `CD 12 29 D0 0D EE 20 29` fetched |
| 3,122,420 | Same-run consumer sidecar reads `$2912=$10` at `$D334` |
| 3,122,421 | `$D337` BNE fetch; P=`$95`, lazy `ZNFlags=0`, expected successor `$D339` |
| 3,122,422 | Immediate next opcode fetch is `$D339`, bytes `EE 20 29 AE 20 29 E0 0C` |

The D334 observer ended `status=target_successor` after 27,035 instruction
fetches. The target-writer filter was the physical address range
`1f0912-1f0912`; the resulting sidecar recorded 372 writes without truncation.
The general main-RAM consumer sidecar contains 23,205 read rows and reports
truncation at per-offset limit 16 for offset `0241`; its separate global limit
was 65,536. The relevant D334 read is present and joined to the observer by
event sequence.

## Retained evidence

The capture directory is outside Git at
`/home/trv2/.cache/firestaff-theron-d334-follow-20261203/captures/d334-up-lazyzn-run2/`.

| Artifact | SHA-256 |
| --- | --- |
| `theron.trace.d334-follow` | `ed87652b1476d201e60749d128e5ba454529df2b75b5807b9d11039a894615ac` |
| `theron.trace.main-ram-consumer` | `c84ad42de86e7d3f278820b20f2d194d51b779e5d7f6dfd377d94cf773829e09` |
| `theron.trace.pce-fast-main-ram-target-write` | `f560c29d6ff9108e7c4464898996b05fc5bdcc29b256360c088cce5039f79b63` |
| `theron.trace.scripted-input-consumption` | `7c6e8dedb54e3077bcec931f9105fa19ea7b00c16986ffe59efa80462186cd1f` |
| `theron.trace.transition` | `6785b37b578d8a19b0e198bf39c7dfe0ddc98f085df98b8c24c8f9460543d0fd` |

See the [D334 tool contract](theron-jp-d334-follow-trace-tool-20261203.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md#2026-12-03--capture-the-d334-consumer-branch-successor).
