# JP System Card wait-flag capture — run 15 — 2026-12-04

## Authentic cold replay

Run 15 used the authentic Japanese Rev. 1 CUE and Track 02 source, plus the
normalized Japanese System Card. Track 02's raw source MD5 was
`b7afb338ad31be1025b53f9aff12d73a`; the capture receipt verified its ISO
projection (`62a39bbf43415c9739c41c2481080a49`) and binding. The System Card
runtime MD5 was `38179df8f4ac870017db21ebcbf53114`. The replay used the 15-event
plan listed in [run 11](theron-jp-syscard-wait-flag-capture-run11-20261204.md)
and a 300-second capture window.

The scripted-input consumption receipt verifies all 15 events: each was
applied, followed by a controller read and a scripted-mask read. All 15 reads
were System Card polls at `$E4C5`; no game or non-System-Card poll was observed.
The input trace recorded 1,173,278 reads below its 1,300,000 limit. TIA
verification passed with 96 complete moves, 6,144 byte rows, 384 direct-page
rows, and no truncation.

## Bounded execution results

The System Card status trace passed with 65,536 rows. Callback-state passed
with 95,870 rows (84 reads and 95,786 writes); I/O/RAM passed with 119,393 rows
(119,389 reads and four writes, across two addresses); and the branch-successor
trace passed with 1,314 joined decisions across four distinct PCs. The return
follow recorded 45 source-mapped rows and one post-call row, with no nonzero
result RTS, `$E209`, or `$E11D` observation; its terminal was an indirect target
at `$4000`.

The BIOS-to-game `$E11D` launch branch was absent. The transition receipt says
`transition=missing`, `host_keys=0`, `cd_irq_callbacks=0`, and
`non_system_card_pcecd_reads=0`. There were 256 authenticated CD-to-RAM origin
receipts, but no byte-exact FIFO/RAM destination receipts, SCSI read commands,
or game `$E009` dispatches. Main-RAM consumer tracing reached its 65,536-row
sample limit and was truncated, so its negative counts are not global absence
claims. The `$A1A9` sidecar did not contain initializer instructions and was
not used as evidence.

Run 15 therefore verifies delivery of the scripted input to the System Card
poll path, not game handoff or gameplay. It neither identifies the `$FCBF`
wait-flag writer nor proves native Theron parity.

## Archived evidence

Selected traces and receipts are archived on TRV2 at
`/home/trv2/.cache/firestaff-theron-syscard-zp-20261204/verified-syscard-trace-run15.tar.gz`.
The archive passed `gzip -t`; SHA-256:
`0a3829b98b5a3650ec9e9514f35832f61e2e3d3d48809f018bc5151666ff5c07`.
The archived TIA trace SHA-256 is
`5ee8ae7209cd9fcf4732336a7ec8b98c70ab834ea6311d02acb294c8641e4195`.
After archiving, the 409 MiB raw capture directory was removed; the archive
and unrelated TRV2 processes were preserved.

Next, trace the System Card wait-byte writer and the CD BIOS handoff with
bounded, source-linked observers. Do not assign flag semantics or implement
startup behavior from this capture alone.
