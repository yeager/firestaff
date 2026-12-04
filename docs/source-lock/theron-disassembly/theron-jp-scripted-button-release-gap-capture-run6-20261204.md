# JP scripted Button I release-gap capture — run 6 — 2026-12-04

## Scope and input plan

This diagnostic replay used authentic Japanese Rev. 1 Track 02 and System Card
v3.0 with Mednafen PCE Fast. It retained the 15-event release-gap plan from
[run 4](theron-jp-scripted-button-release-gap-capture-run4-20261204.md) and
raised the controller-read trace ceiling from 65,536 to 131,072 records.
The authentic Track 02 binding passed. The transition receipt records
`track02_md5=62a39bbf43415c9739c41c2481080a49` and
`track02_source_md5=b7afb338ad31be1025b53f9aff12d73a`.

## Capture limit and evidence boundary

All 15 scripted input events were scheduled, but the capture reached the
131,072-read input trace ceiling before it could observe a controller-port
read corresponding to the event at frame 2400. The independent wrapper
therefore rejected input consumption (`events=15/15`, `input_reads=131072`,
`read_limit=131072`). The transition receipt says `transition=missing`.

The run observed no BIOS `$E11D` carry branch, CD IRQ callback, game `$E009`
dispatch, main-RAM loader TII transfer, or runtime-window trace rows. The
bounded System Card decision trace contains 1,314 rows and ends at an
indirect target `$4000`; its source-mapped subset has 45 rows and does not
prove a game-owned handoff. Only 256 byte-exact authenticated CD-RAM receipts
were available. These results establish neither launch nor gameplay and do
not establish map, party pose, rendering, or native parity.

## Trace identities and archive

The authentic Track 02 raw BIN SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.

| Artifact | SHA-256 |
| --- | --- |
| Scripted input trace | `7514635698bd90e2befb880228ecd7e2f7c38655f0b705023656489d5fbca2ea` |
| System Card decision trace | `4fe5eb9a169d45b260603b2e00354977d67f5008bc5d22f0696d0c29197ff795` |
| System Card branch-successor trace | `1640b24e9ce6267c14a072a7eabe9ce6e41621b6bd7e16bfa287f6dce75e410f` |
| Transition receipt | `809fa11c01bc0d81eb3680929676b9c4bd08df47b882b42a9f20c6c6795f46a9` |
| System Card I/O/RAM trace | `e43ce3436008be52d3238d473d41c089faf95bbb06d6d558c362e290eaae9de3` |
| Compressed capture archive | `78347d8a69fe2fee4455b0d172f862a7e6dd90bd29f52416a8e033bc4f0ee05c` |

The archive is on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-src-20261204/.codex-scratch/ea9c-startup-hold5-run6-input-cap.tar.gz`.
It passed `gzip -t` before the raw capture directory was removed. The local
source tree was not modified by the capture.
