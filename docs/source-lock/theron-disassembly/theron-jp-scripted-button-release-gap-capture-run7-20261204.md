# JP scripted Button I release-gap capture — run 7 — 2026-12-04

## Scope and input plan

This diagnostic replay used authentic Japanese Rev. 1 Track 02 and System Card
v3.0 with Mednafen PCE Fast. It repeated the 15-event plan from
[run 6](theron-jp-scripted-button-release-gap-capture-run6-20261204.md),
retained the `boot-exchange` System Card I/O filter and branch-successor
observers, and raised the controller-read trace ceiling to 600,000 records.
The capture authenticated raw Track 02 MD5
`b7afb338ad31be1025b53f9aff12d73a` against its MODE1/2048 projection MD5
`62a39bbf43415c9739c41c2481080a49`; the canonical JP System Card runtime
image MD5 was `38179df8f4ac870017db21ebcbf53114`.

## Capture limit and evidence boundary

All 15 scripted input events were scheduled. The controller-read trace reached
its 600,000-row cap at about frame 1964, before the frame-2400 event could be
matched to a controller-port read. The wrapper rejected the input gate
(`events=15/15`, `input_reads=600000`, `read_limit=600000`) and recorded
`transition=missing`.

The bounded System Card decision trace again has 1,314 rows and no `$E11D`
BIOS carry branch; no CD IRQ callback, game `$E009` dispatch, or loader TII
transfer was observed. The 519,524-row filtered I/O/RAM trace and 256
authenticated CD-RAM receipts do not prove a game-owned handoff. This run
establishes neither launch nor gameplay, active map, party pose, rendering, or
native parity. It shows that the 600,000-read ceiling is insufficient for the
selected cold input plan; the next capture must increase or selectively bound
controller-read logging while preserving per-event consumption checks.

## Trace identities and archive

The authentic Track 02 raw BIN SHA-256 is
`d076b2dd64476256803e84985f10c1b4460364dd064ba351c2b7bc89d70d09fb`.

| Artifact | SHA-256 |
| --- | --- |
| Scripted input trace | `3b1e40e4254517a119450d7f75b78cb486ebb5dd6fb7e3142e705c16b81e51e4` |
| System Card decision trace | `4fe5eb9a169d45b260603b2e00354977d67f5008bc5d22f0696d0c29197ff795` |
| System Card branch-successor trace | `6b17405e00222ffa804e7a4b2d72fab1596413f41317b2fdd57532ae184bee3d` |
| Transition receipt | `286c8c4fe70390dea0326e0bb02bc3600f05c436ede246914c224672357c7b4b` |
| System Card I/O/RAM trace | `eb98b93379d48e4e3d5ed8708b188e800e90c46e6142583710019ced71e72554` |
| Compressed capture archive | `842c4d05ff73994dc40c387386bd079fea0c3256084e5dce707363c8a72e238f` |

The archive is on TRV2 at
`/home/trv2/.cache/firestaff-theron-capture-src-20261204/.codex-scratch/ea9c-startup-hold5-run7-input-cap-600k.tar.gz`.
It passed `gzip -t` before the raw capture directory was removed.
