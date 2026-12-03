# Theron JP D334 `$C8` consumer capture (run 12, 2026-12-03)

## Scope and media

Run 12 used the cold PCE Fast capture wrapper with authentic Japanese Rev. 1
media, the 24-event UP replay, the reference-only direct-page consumer hook,
and matching physical target filters for `$1F00C8`. Its capture ID is
`2538e864b3c742c0b536eaf2e9da8456`. The hook build and authentic media
identities are recorded in the [direct-page observer note](../theron-pce-fast-direct-page-consumer-read-20261203.md).

## Observed events

The D334 follow observer completed with
`d4ec_descriptor_d534_store_dispatched route=bcc_direct` after 27,059
instructions. The exact-range target-writer sidecar joined `$D534` stores of
`$FF` to physical `$1F00C8`; its first retained D334 store was event 4,147,768.
The same capture's main-RAM consumer sidecar stopped at its configured
1,048,576-read limit. Its final retained read event was 3,984,562, and it
reported `main_ram_consumer_truncated=main_ram_sample_limit`. Therefore the
consumer stream ended before the D334 store sequence. No post-store `$C8`
consumer read, or absence of such a read, can be concluded from run 12.

The exact target writer trace retained 1,865 rows and remained below its
65,536-row limit. This isolated the consumer-side quota as the reason the
read/write join remains unresolved. The direct-page observer's presence does
not remove the global read limit.

The capture wrapper also remained blocked. Its BIOS bootstrap trace did not
observe the `$E11D` launch carry branch; no CD IRQ was recorded, and only 256
authenticated dynamic CD-to-RAM receipts were available. System Card status,
callback-state, I/O/RAM, and decision sidecars passed their scoped checks, but
no accepted game transition or complete handoff was produced.

## Capture boundary

The D334 path and `$C8` writes are reference-emulator observations, not proof
of `$C8` gameplay meaning, input causality, a unique loaded Track 02 source
copy, a completed game handoff, or Firestaff parity. The wrapper did not
produce an accepted transition. The wrapper and reference hook now accept a
consumer sample limit up to 2,097,152. Run 13 used that limit with the exact
`$1F00C8` filters. It recorded later `$D534` writes, but its consumer stream
ended before them; post-store consumption remains unresolved. See the
[run 13 report](theron-jp-d334-c8-consumer-capture-run13-20261203.md).
Source-copy identity and full cold handoff remain separate open checks.

See the [run 8 D334 report](theron-jp-d334-cold-up-run8-20261203.md),
[direct-page observer note](../theron-pce-fast-direct-page-consumer-read-20261203.md),
[capture readiness](../../theron/THERON_CAPTURE_READINESS.md), and
[Theron TODO](../../../TODO-theron.md).
