# Theron JP D349 UP Cold Capture — Run 4 (2026-12-02)

## Capture identity

This was a cold Mednafen PCE Fast replay on authentic JP Rev. 1 Track 02 and
the canonical JP System Card, with no save state. It replayed the same 24
scheduled inputs and enabled the status-aware D349 observer with an 8,192-row
fail-safe ceiling. The System Card I/O/RAM observer used the `run-path` filter.
Raw game media and firmware remain on TRV2 and are not included in this
repository.

| Input | Identity |
|---|---|
| Raw JP Track 02 BIN | MD5 `b7afb338ad31be1025b53f9aff12d73a`; SHA-256 `d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb` |
| MODE1/2048 projection | MD5 `62a39bbf43415c9739c41c2481080a49` |
| Canonical JP System Card | MD5 `ff1a674273fe3540ccef576376407d1d` |
| Capture ID | `d9f246689327402882ba215e73bd7ff9` |
| Instrumented Mednafen | MD5 `bd2c6840ddb9991c83d4a55d5ac4b331`; SHA-256 `f41c8d920667e63841a84ea6578a6a0e4b2fe9f223cbfedbb9bb5b07163c9cb4` |
| D349 follow SHA-256 | `579de8f56e5bb77b10c3a3d8d7418f0e07c9551678bc14538eb886d8de19e1fd` |
| Input-consumption receipt SHA-256 | `05b4b890715d56b90eca6ea26d56dc6a922943ecc29e865b77bad1804edc6148` |
| Transition receipt SHA-256 | `5a809523be2e126f1a66a34f998a185e801d92f989cad91bf049d0ee73ffebff` |

## Observed trace

The scripted-input verifier receipt reports 24 scheduled events applied, all
24 followed by matching controller reads, and all 24 seen at scripted-mask
reads. It records 19 System Card polls and five non-System-Card polls. This
verifies scoped input consumption only.

The D349 hook triggered at logical PC `$D349`, physical PC `$0D7349`, with
A=`$10` and MPR6=`$6B`. It emitted rows 0 through 8191 with strictly
increasing shared event-sequence values. All 8,192 recorded logical-to-
physical PC mappings passed validation. The final row is at logical PC
`$5145`, physical PC `$0D1145`. None of `$D334`, `$D337`, `$D339`, or `$D346`
occurs in the emitted instruction rows. The trace ended explicitly with
`d349_follow_end rows=8192 status=row_limit`; it did not record the targeted
BNE or its actual successor. The D349 code bytes in row 0 are
`8d1229730d290f29`.

The companion main-RAM consumer trace reports 23,234 reads and is truncated
at its 65,536-sample limit. It cannot extend the instruction-follow window or
identify the missing branch path. The earlier eight-event shared-sequence gap
from a capped window still does not bound intervening instruction fetches.

## Rejection and limits

The full wrapper ended at its 420-second timeout and rejected the package.
The BIOS `$E11D` launch handoff and completed transition receipts were absent;
CD IRQ callbacks were zero and authenticated CD/RAM receipts remained 256.
The passing input receipt does not establish a game handoff, gameplay effect,
movement, or native Theron parity. This run also does not bind the loaded code
to one of the repeated raw-BIN candidates.

Capture artifacts are retained outside Git under
`/home/trv2/.cache/firestaff-theron-d349-successor-20261202/captures/up-8192-run1/`.
See the [trace-tool contract](theron-jp-d349-follow-trace-tool-20261202.md),
[4,096-row UP capture](theron-jp-d349-up-cold-run3-20261202.md),
[consumer-read correlation](theron-jp-d349-input-consumer-read-20261202.md),
and [current Theron TODO](../../../TODO-theron.md#2026-12-03--continue-from-d534-and-the-classifier-return).
