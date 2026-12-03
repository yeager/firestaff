# Theron JP D334 `$C8` consumer capture (run 13, 2026-12-03)

## Scope

Run 13 repeated the authentic Japanese Rev. 1 cold PCE Fast capture with the
exact physical consumer and write filters set to `$1F00C8`. The reference
consumer sample limit was raised to 2,097,152. This was capture-tooling work;
it does not change Firestaff runtime behavior.

The input media was the authenticated JP raw image (`TQJP02.bin`, MD5
`b7afb338ad31be1025b53f9aff12d73a`) and its matching CUE projection, with the
verified Japanese System Card v3.0. The capture ran for the wrapper's 360
second bound and Mednafen received SIGTERM at the bound. The wrapper did not
produce its final transition receipt, so this report uses only the trace rows
that were flushed to disk.

## Observations

- The D334 follow trace reached the taken `$D52C BNE $D534`; it recorded the
  `$D534 STA $C8` instruction with A=`$FF` at shared event 4,486,871 and the
  `$D536` dispatch at event 4,486,873. The follow trace ended with
  `d4ec_descriptor_d534_store_dispatched route=bcc_direct`.
- The exact `$1F00C8` write sidecar recorded `$D534` writes of `$FF` at events
  4,508,848 and 4,508,849.
- The consumer sidecar retained 1,387,942 reads, below its configured
  2,097,152 sample limit. Its last retained event was 4,507,679, before the
  two writes above. Of its rows, only the initial `$1F00C8` read (event 201,
  value `$00`) matched the exact physical address. No later `$1F00C8` read was
  retained before the sidecar ended.
- The consumer sidecar emitted a per-offset truncation marker for offset
  `$0241` with limit 16. This is separate from the `$1F00C8` target range. The
  360 second capture bound, however, ended the consumer stream before the
  relevant `$D534` writes.

## Conclusion and next step

Run 13 confirms the increased sample budget is accepted and records the
authentic D334 store/dispatch and later `$1F00C8` write receipts. It does not
answer whether a consumer reads `$1F00C8` after those writes: the consumer
stream ends first. The missing read is not evidence that no such read occurs.
The capture also lacks a final wrapper transition receipt and does not prove a
game handoff, `$C8` gameplay meaning, input causality, or native parity.

A subsequent opcode audit found that SET opcode `$F4` reads
`HU_Page1[HU_X]` directly and can access `$1F00C8`; the run 13 build did not
cover this path. A capture-only hook and fixture were added, and the isolated
Mednafen PCE Fast module rebuilt on TRV2. The longer run 14 then used that
hook: the exact `$1F00C8` sidecar did not truncate and retained no post-store
read through the final write. See the [run 14 report](theron-jp-d334-c8-consumer-capture-run14-20261203.md). Keep reference instrumentation out of Firestaff runtime code.

Trace SHA-256 values on TRV2:

- D334 follow: `5771bb6738dcf68f103fad9727c29d0c9f120c57d49537fbe4b4d2258a1df156`
- Main-RAM consumer: `bea96baf42c401fdf416c6b5fa06de28038a2b9f5a75f509856ffb9d1c7c402a`
- `$1F00C8` target writes: `7564fa90a5eac280f781f23c68033363cdb509f5a1a4d0b876f8b6e42e23b867`

See the [run 12 report](theron-jp-d334-c8-consumer-capture-run12-20261203.md),
[direct-page observer note](../theron-pce-fast-direct-page-consumer-read-20261203.md),
[D334 observer contract](theron-jp-d334-follow-trace-tool-20261203.md), and
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
