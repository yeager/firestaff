# Theron JP System Card command exchange analysis (2026-12-01)

## Evidence and scope

This analysis revisits the authentic System Card 3.0 status and I/O/RAM traces
from the rejected December 1 cold JP captures. It corrects the interpretation
of recurring status `$90` and identifies which command-exchange events the
earlier `run-path`-only capture omitted. It does not establish a game handoff or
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

## Capture status and next evidence

The System Card I/O/RAM `run-path` filter admits only `$EA4D`,
`$EA50`, and `$E162` (plus its callback target `$2259`). It is intentionally
not a command-exchange trace. The December 1 capture retained only 22 I/O/RAM
rows, so it cannot show the boot writes at `$E90A`/`$E92A`, the indexed read
at `$E97A`, or its `$E97E` write to `$1801`.

The capture wrapper now offers a separate
`THERON_CAPTURE_SYSTEM_CARD_IO_RAM_PC_FILTER=boot-exchange` mode while
preserving the `run-path` contract. Its whitelist covers source-verified boot
setup, status, queue-byte and I/O access PCs from `$E900` through `$E9AC`,
along with the three previously traced callback PCs. Schema v3 adds the
captured X register and the source-bound `$2241` index and `$2248` gate reads.
The verifier checks that `$E97A`'s effective address agrees with X and pairs
the indexed read with the later `$E97E` write to `$1801` by shared event order
and byte value. It also checks instruction bytes and MPR mapping against the
authenticated System Card. The first cold capture exposed a stale register in
the instrumentation: `HuC6280_Run()` keeps X in `X_local` during instruction
execution and copies it to `HuCPU.X` only at `SAVE_LOCALS()`. The `RdMem()` hook
therefore recorded a previous X value even though its address argument was the
effective address produced by `GetABI()` and `LD_ABX()`.

The hook now snapshots `X_local` immediately before opcode fetch and emits
schema v4 with `register_context=instruction-x`. A second cold authentic JP
capture passed the full I/O/RAM verifier: 202,493 rows, including 122 paired
`$E97A` reads and `$E97E` writes. Its first reads were `$224C` at X=`$00`,
`$224D` at X=`$01`, `$224E` at X=`$02`, and `$224F` at X=`$03`; the fetched
bytes were `BD 4C 22 E8` (`LDA $224C,X; INX`). The paired write bytes matched
the read values. This source-locked trace proves the BIOS indexed-read and
following I/O-write sequence in this run. The verified private trace sidecar's
SHA-256 is `202b909adcc71d683f4c5e293f758627755e082b63c745de80f717ab761489f7`;
the trace itself remains outside Git. It does not assign command meaning.

The overall cold-capture package remains rejected: it did not observe the
`$E11D` carry branch to the `$4000` launch path, and the wrapper reported no CD
IRQ callbacks. The run did contain 256 authenticated CD-RAM write receipts, but
did not enable the exact-LBA 3674 filter or join those writes to a game-owned
consumer. Its scripted `run@480:300` input was independently verified at the
System Card `$E4C5` poll: active-low value `$37` was returned during frames
480–779, and the input verifier found one matching System Card poll with no
game-owned poll. In BIOS flow `$E11B` → `$E14C`, the `$E162` callback read
`$2259=$00` at event 11291 and `$2259=$04` at event 11976. The next `$E166`
branch reached `$E176`, then `$E179` called `$CC17`; the bootstrap trace later
reached the `$E95E` status loop, with no `$E11D`, `$E12C`, or `$E130` fetch.
Thus this held RUN event took the set-bit service path and does not prove a
game handoff.

A separate cold control with no scripted input was rejected because it
produced no `$1800` reads in the System Card status trace. That control never
reached the BIOS exchange path and does not test the `$E174` clear-carry return.
Next, preserve the verified BIOS exchange while tracing the callback/service
route through its return condition; then obtain the `$E11D` → `$E12C` → `$E130`
handoff and a game-owned poll. After that, trace authenticated LBA 3674 bytes
through their RAM destination and active-map consumer. Do not treat the
exchange byte as a request.

The separate December 1 exact-LBA active-map capture was rejected before the
game handoff and recorded no LBA 3674 read, CD IRQ callback, or authenticated
CD-to-RAM receipt. The exchange capture above is a distinct run and did not
enable the exact-LBA filter. See the
[cold active-map capture report](theron-jp-active-map-cold-capture-20261201.md)
and the maintained [capture readiness](../../theron/THERON_CAPTURE_READINESS.md).

## Decision-trace tooling update (2026-12-02)

The v4 sidecars prove the byte-level service selection `$1801=$04` →
`$2259=$04` → `$E176`, but do not show the `$E168/$E16B` compare, carry at
`$E174`, or the service return at `$E209`. The callback-state trace already
contains `$226A/$226B` accesses. The decision trace schema is now v2 and adds
source-locked instruction windows at `$E166/$E168/$E16B/$E16D/$E172`,
`$E174/$E176/$E17C`, and `$E1C0/$E1C2/$E1C4/$E1E8/$E1EA/$E206/$E209`.
Its source-byte verifier and bounded-hook tests passed three loops. An earlier
authentic cold run exercised schema v2 but the wrapper rejected it after the
8,192-row decision trace cap. The later v6 capture passed the decision sidecar
at 3,955 rows, so the old cap is no longer the active blocker; it still lacked
`$E209` and `$E11D`, and the wrapper stopped before guest-input verification.
The source-checked v6 sidecar has 1,237 rows each at `$E1C0/$E1C2/$E1C4` and
74 each at `$E1E8/$E1EA`, with no `$E209` row. Treat these as PC counts only:
the recorded `p` byte does not expose the HuC6280 lazy N/Z flags used by the
branch operations. Keep the current schema and allowlist. The next run should
use a source-bound successor trace for the comparison branches toward
`$E209`/`$E11D`, retain callback-state and boot-exchange evidence, and require
a complete controller-read receipt. See the [historical rejection report](theron-jp-syscard-decision-v2-cold-capture-20261201.md)
and [v6 capture report](theron-jp-bootstrap-follow-v6-capture-20261201.md).
