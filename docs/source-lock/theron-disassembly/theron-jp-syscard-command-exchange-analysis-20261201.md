# Theron JP System Card command exchange analysis (2026-12-01)

## Evidence and scope

This analysis revisits the authentic System Card 3.0 status and I/O/RAM traces
from the rejected December 1 cold JP capture. It corrects the interpretation
of recurring status `$90` and identifies which command-exchange events the
existing `run-path` filter omits. It does not establish a game handoff or
assign undocumented meaning to command bytes.

The status trace reached its 65,536-row cap. Its observed values were `$90`:
65,419, `$D0`: 104, `$C8`: 11, and `$D8`: 2. The sequence includes `$D0`,
`$D8`, `$C8`, `$D0`, `$90`, followed by later `$C8`/`$D0` phases. Therefore
`$90` recurs during this run; the trace does not support describing it as a
continuous permanent stall. The cap also means this histogram is not a full
run census.

## Source-bound System Card behavior

The authentic System Card 3.0 disassembly at
[`theron-system-card3-cd-status-e95e.asm`](theron-system-card3-cd-status-e95e.asm)
shows the following control flow:

- `$E95E` reads status from `$1800`, masks the value, and branches to `$E97A`
  when the masked byte is `$D0`.
- At `$E97A`, the BIOS performs an indexed read from `$224C,X`, increments X,
  and writes the byte to `$1801` at `$E97E`, then calls `$EA27` and returns to
  `$E95E`.
- Other values are masked with `$B8`; `$98`, `$88`, and `$80` branch to
  `$E98A`, while other values loop back to `$E95E`. Thus `$C8` masks to `$88`
  and follows the `$E98A` path.

This establishes an indexed RAM read followed by an I/O write in the BIOS
listing. It does not show whether the loop serves a request, whether `$EA27`
leaves X unchanged, the byte's higher-level purpose, or the CD device's full
exchange semantics. The separate boot sequence at `$E900` waits for `$22A4`, writes
`$81` to `$1801`, checks `$1800`, writes `$FF`, then proceeds into status
polling; see the authentic listing in
[`theron-system-card3-ec05-e209-20261031.asm`](theron-system-card3-ec05-e209-20261031.asm).

## Instrumentation gap and next capture

The current System Card I/O/RAM `run-path` filter admits only `$EA4D`,
`$EA50`, and `$E162` (plus its callback target `$2259`). It is intentionally
not a command-exchange trace. The December 1 capture retained only 22 I/O/RAM
rows, so it cannot show the boot writes at `$E90A`/`$E92A`, the indexed read
at `$E97A`, or its `$E97E` write to `$1801`.

Add a separate `boot-exchange` trace mode while preserving the existing
`run-path` contract. It should retain the source-verified BIOS PCs for boot
setup, status reads, indexed reads, and I/O writes, along with X-register and
RAM values needed to relate the `$E97A`/`$E97E` instructions. Preserve their
ordering with the shared `event_sequence`; do not assume the byte is a request
or infer command semantics from its value. An authentic capture
must still demonstrate `$E11D` and a game-owned poll before it can support
gameplay or active-map claims.

The underlying cold capture was rejected before the game handoff and recorded
no LBA 3674 read, CD IRQ callback, or authenticated CD-to-RAM receipt. See the
[cold active-map capture report](theron-jp-active-map-cold-capture-20261201.md)
and the maintained [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
