# Theron JP D334 `$C8` consumer capture (run 14, 2026-12-03)

## Scope and media

Run 14 repeated the authentic Japanese Rev. 1 cold PCE Fast capture for 600
seconds with exact physical consumer and write filters at `$1F00C8`. It used
the 2,097,152 consumer sample limit and the reference module rebuilt after
adding the direct SET `$F4` read hook. The input was authentic `TQJP02.bin`
(MD5 `b7afb338ad31be1025b53f9aff12d73a`), its matching CUE, and verified
Japanese System Card v3.0. The raw/ISO projection identity check passed.

## Observed events

- The D334 follow trace completed the taken `$D52C BNE $D534` path, `$D534`
  store dispatch, and `$D536` successor. Its terminal status was
  `d4ec_descriptor_d534_store_dispatched route=bcc_direct`.
- The exact-range target-write trace retained 17,448 writes to physical
  `$1F00C8`, including repeated `$D534 STA $C8` stores of `$FF`. The final
  write was at shared event 4,539,519. The 65,536-row writer limit was not
  reached and the writer trace had no truncation marker.
- The exact-range consumer filter retained one `$1F00C8` read: the initial
  event 201 read with value `$00`. It retained no later read through the final
  `$D534` writes. Its configured target-range limit was 2,097,152 and
  `main_ram_consumer_target_range_truncated=0`.
- The broader consumer stream retained 1,388,042 reads and ended at event
  4,532,355, before the final target write. It emitted a per-offset truncation
  marker for unrelated offset `$0241` with limit 16. The exact `$1F00C8`
  target-range stream is separately counted and did not truncate.

## Conclusion and boundary

With the SET `$F4` direct read added, run 14 provides bounded negative
evidence: no consumer read of physical `$1F00C8` was observed after the
recorded writes during this 600-second authentic capture. The selected
address filter remained untruncated. This does not prove that the byte is
never read in other routes, game states, or editions, and it does not identify
`$C8` gameplay meaning.

The wrapper rejected a complete handoff because the BIOS-to-`$4000` launch
branch at `$E11D` was absent. No CD IRQ or accepted transition was produced.
The trace does not establish input causality, loaded-source identity, or
native parity. Continue with the `$D52E` classifier-return route and an exact
Track 02 LBA-to-RAM source join before assigning semantics.

Trace SHA-256 values on TRV2:

- D334 follow: `ff01a45e9e21e172bdf3f12c210ccb88fc4a5da271abd0ef71ab5d5acc300e7c`
- Main-RAM consumer: `ee310b28c575c651453cd413098b1dde76969728085fe58665200cc20f04e521`
- `$1F00C8` target writes: `2fac8a9ae0843396f5f4d83a874a441ee3d9766183427537053e4bc81994b632`

See the [run 13 report](theron-jp-d334-c8-consumer-capture-run13-20261203.md),
[run 12 report](theron-jp-d334-c8-consumer-capture-run12-20261203.md),
[direct-page observer note](../theron-pce-fast-direct-page-consumer-read-20261203.md),
[D334 observer contract](theron-jp-d334-follow-trace-tool-20261203.md), and
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md).
