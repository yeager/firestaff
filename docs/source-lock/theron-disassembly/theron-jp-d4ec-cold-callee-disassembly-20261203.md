# Theron JP D4EC Cold Callee Disassembly (2026-12-03)

## Source and scope

This static disassembly uses the authentic JP Rev. 1 raw `TQJP02.bin` whose
MD5 is `b7afb338ad31be1025b53f9aff12d73a`. It follows the authentic cold UP
run 3 call-entry observation at `$D4EC`. The runtime capture itself stopped
at the first opcode fetch at `$D4EC`; this report describes source bytes and a
bounded next trace, not execution beyond that fetch.

The exact eight-byte entry window is `AD 0D 29 F0 0D C9 0D 90`. The
`$D4EC-$D615` span is 0x12A bytes and has SHA-256
`d3bd0a8636a5be778a21c4e4ce3f0ca19b7137d844e3e243ec15d6e0d92b7a05`.
That span was verified at all seven byte-identical Track 02 candidate offsets:
`0x9d12c`, `0xe692c`, `0x13012c`, `0x17992c`, `0x1c312c`, `0x20c92c`, and
`0x25612c`. These matches do not identify which occurrence the cold loader
copied into runtime memory. Exact LBA-to-RAM provenance is still required for
a source-ownership claim.

## Decoded control flow

| Address | Instruction | Meaning for the next trace |
| --- | --- | --- |
| `$D4EC` | `LDA $290D` | Read the dispatch/state byte. |
| `$D4EF` | `BEQ $D4FE` | Zero selects the direct setup path. |
| `$D4F1` | `CMP #$0D` | For nonzero values, compare against 13. |
| `$D4F3` | `BCC $D515` | Carry clear selects the indexed/table path. |
| `$D4F5` | `LDX $DB` | On the other route, load the state byte at `$DB`. |
| `$D4F7` | `BNE $D515` | Nonzero X selects the indexed/table path. |
| `$D4F9` | `LDA #$00` | Otherwise prepare to clear `$290D`. |
| `$D4FB` | `STA $290D` | Clear the state byte before falling into `$D4FE`. |
| `$D4FE-$D514` | setup, `JSR $D588`, `RTS` | Set `$C9=$02`, X=`$0C`, call `$D588`, populate `$C8/$C7/$CA`, set `$2911=$50`, then return. |
| `$D515` | indexed/table path | Begins with `ASL A`, `TAX`, and `LDA $77CE,X`; follows an indexed pointer and reads through `($C5),Y`. |
| `$D5E3` | `BSR $D60F` | Later shared span invokes a helper. |
| `$D60F` | `STZ $2912` | Clear `$2912`, then `$D612` calls `$D2F9`; `$D615` returns. |

Static instruction decode is not runtime branch evidence. In particular,
neither the `$290D` branch nor the `$DB` branch has yet been observed in a
source-bound cold continuation. `$2912` and `$2920` remain opaque fields; the
helper's clear is a source fact, not a proven gameplay meaning.

## Bounded runtime follow-up

The next observer should continue only after the already verified `$D4EC`
entry and stop at the immediate selected successor `$D4FE` or `$D515`. It
should check the fetched source bytes at each instruction and derive branch
outcomes from the PCE Fast CPU implementation: lazy `HuCPU.ZNFlags` for BEQ
and BNE, and carry for BCC. Record guest registers and PC for `$DB`, and use
a filtered physical main-RAM read/write receipt for `$1F090D-$1F0920` so
`$290D`, `$2911`, `$2912`, and `$2920` are retained without unrelated
per-offset saturation.

Only after that bounded branch trace is verified should a separate continuation
follow the selected path to `$D60F/$D2F9` and join the `$2912` clear or any
`$2920` change. A source-copy claim additionally requires an exact same-run
Track 02 LBA-to-RAM load join. The run 3 capture remains limited to the
`$D4EC` call-entry fetch; its complete cold handoff wrapper remains rejected
without BIOS `$E11D`, CD IRQ, and authenticated dynamic CD-to-RAM receipts.

See the [run 3 capture](theron-jp-d334-cold-up-run3-20261203.md), [D334
observer contract](theron-jp-d334-follow-trace-tool-20261203.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md#2026-12-03--follow-the-d4ec-cold-callee-branch).
