# Theron JP TII observer audit of the RAM-code TAI window, run 20 (2026-12-03)

## Scope and media

This reference-only cold capture used the authentic Japanese Rev. 1 Track 02
(`TQJP02.bin`, MD5 `b7afb338ad31be1025b53f9aff12d73a`) and the PCE Fast module
in Mednafen 1.32.1. The goal was to check execution of the bytes copied to
logical `$3809–$3810` in run 18. Emulator instrumentation is kept outside
Firestaff's native runtime.

## Observations

The focused main-RAM write trace records CD-reader writes at logical
`$3809–$3810` / physical `$1F1809–$1F1810`, shared events `2528024–2528038`
with stride 2. Values are `F3 85 39 00 20 DC 00 F3`. The matching data-port
reads are attributed to authentic Track 02 LBA 3740, user offsets 9–16, at
events `2528023–2528037`; each read precedes its corresponding write by one
shared event. The eight-byte sequence occurs once in the local authentic raw
BIN at offset `0x81C79` (raw sector 226, within-sector offset 25, payload
offset 9). It disassembles at `$3809` as:

```text
$3809: TAI $3985, $2000, $00DC
$3810: TAI $3985, $2702, $10FE
```

The second instruction continues past the copied eight-byte window; its
remaining operand bytes come from the surrounding authentic raw image. These
results confirm the bounded source-read/write join already reported in run 18
and add no transfer semantics.

Post-capture disassembly audit corrected run 18's opcode classification: the
bytes at `$3809/$3810` are `TAI` instructions (`$F3`), not `TII` (`$73`). The
run 20 installer instrumented `BMT_TII` and its exact-PC predicate required
opcode `$73`; it did not instrument `BMT_TAI`. Therefore the lack of
`tii_start`/`tii_byte` rows at `$3809/$3810` says nothing about whether either
TAI executed. The general TII candidate-start stream reached its 4,096-row
limit, which also bounds conclusions about later TII candidates.

A distinct TII at `$3836` repeatedly copied eight bytes from `$201E` or
`$2026` to `$20F8`. Its code bytes `73 1E 20 F8 20 08 00` occur once in the
authentic raw BIN at offset `0x2BC906` (raw sector 1220, within-sector offset
70, payload offset 54; Track 02 LBA 4734). Static uniqueness does not bind
that source occurrence to the runtime transfer or identify the destination
data's meaning.

The `$D365` sidecar independently records a complete instruction follow at
events `3652171–3652174`, ending at the not-taken `$D36B` successor. The full
wrapper did not accept the `$D365` data join: the reduced general RAM-consumer
quota did not retain the `$20C9` read required by its verifier. Therefore this
run does not replace the accepted focused run-14 `$D365` result.

## Evidence boundary and next step

Run 20 is a rejected capture package. Its TII-only observer does not establish
whether the copied `$3809` TAI instructions execute. It also does not establish
a CD-to-loader handoff or prove gameplay or native parity. Correct the
reference observer to cover TAI's alternating source reads and destination
writes, then capture the target window and its consumer while preserving the
`$D365` operand read through its verifier. Do not assign buffer semantics or
use candidate-only code as retail runtime proof.

The retained small sidecars are outside Git at
`.codex-scratch/theron-run20-tii-source-window-20261203/`. SHA-256:

| Sidecar | SHA-256 |
| --- | --- |
| `theron.trace.tii-source-window` | `c7d151d8f3792204fd37e1d58004b84c582174507087ee380a2b4a19bc6a067c` |
| `theron.trace.pce-fast-main-ram-target-write` | `97e7178b8ee4620b01badca472962d0d96bd53a7c7ada72ee113c4ddd2efe3a2` |
| `theron.trace.d365-follow` | `9ab134faa73719b277bc207c8d3d820358cd34f377ee03c6bf7d0b803f8afbfd` |

See the [run 18 source-window report](theron-jp-ram-code-source-window-run18-20261203.md),
[capture observer](../../../scripts/instrument_mednafen_theron_pce_fast_tii_source_window.py),
and [Theron TODO](../../../TODO-theron.md).
