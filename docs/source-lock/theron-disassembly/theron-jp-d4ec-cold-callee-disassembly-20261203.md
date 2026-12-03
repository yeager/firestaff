# Theron JP D4EC Cold Callee Disassembly (2026-12-03)

## Source and scope

This static disassembly uses the authentic JP Rev. 1 raw `TQJP02.bin` whose
MD5 is `b7afb338ad31be1025b53f9aff12d73a`. Run 3 observed the cold call entry
at `$D4EC`; runs 5 and 8 follow the direct BCC route through `$D534`. Run 8
joins the `$D534` BaseRAM write receipt and `$D536` successor. The static decode
below remains distinct from those runtime observations and from any gameplay
interpretation.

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

Static instruction decode is not runtime branch evidence. `$2912` and `$2920`
remain opaque fields; the helper's clear is a source fact, not a proven
gameplay meaning.

## Bounded runtime result

Authentic cold UP run 4 matched the `$D4EC` entry bytes at logical `$D4EC` /
physical `$0D74EC`. `LDA $290D` left `A=$02`; lazy `HuCPU.ZNFlags=$00000002`
made `$D4EF BEQ $D4FE` fall through to `$D4F1`. `CMP #$0D` left carry clear,
so `$D4F3 BCC $D515` selected `$D515`. The immediate `$D515` fetch matched
opcode `$0A` (`ASL A`) with `X=$01`. This path bypassed `$D4F5 LDX $DB`; X at
the successor is not evidence that `$DB` was read. The run followed the earlier
D334 continuation and stopped after 27,045 guest instruction fetches.

The complete cold handoff remained blocked: BIOS `$E11D`, CD IRQ, complete
dynamic CD-to-RAM receipts, and a transition receipt were absent. Run 8 records the direct `$D534` write at physical `$1F00C8` and the expected
`$D536` fetch; the classifier-return, `$D4FE`, and `$D4F5/$D4F7` routes remain
unobserved. Run 4's V3 binary used the earlier terminal field name `x_loaded_from_db`
for the register value at `$D515`; the instrumenter now calls this
`x_at_successor`. This string correction does not change the branch logic or
recorded route. The `$D4FE` and `$D4F5/$D4F7` `$DB`-dependent routes remain
unobserved.

The next trace should follow bounded consumers of `$1F00C8` and surrounding
descriptor bytes, and separately exercise the classifier-return route. A
source-copy claim still requires an exact same-run Track 02 LBA-to-RAM load
join. No gameplay meaning follows from the observed byte effect. See
[run 8](theron-jp-d334-cold-up-run8-20261203.md), [run 5](theron-jp-d334-cold-up-run5-20261203.md), [run 4](theron-jp-d334-cold-up-run4-20261203.md), [run 3](theron-jp-d334-cold-up-run3-20261203.md), [D334 observer contract](theron-jp-d334-follow-trace-tool-20261203.md), [capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and [Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return).
