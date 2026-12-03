# Theron JP cold code-source capture rejection — run 26

Run 26 is rejected as a source-capture attempt. Its exact-LBA filter targeted
LBA 3964 after the raw Track 02 payload offset had been mistaken for an ISO
projection offset. The corrected projection places the unique eight-byte
`F3 85 39 00 20 DC 00 F3` window at raw user-data offset `0x71009`, ISO
projection offset `0x1009`, raw BIN byte offset `0x81C79`, or LBA 3740 user
offset 9. See the [run 18 source-window report](theron-jp-ram-code-source-window-run18-20261203.md)
and [run 25 TAI report](theron-jp-ram-code-tai-execution-run25-20261203.md).

The capture observed those eight bytes being written to BaseRAM `$1F1809–$1F1810`
by runtime writer `$EA9C` at events 2,252,356–2,252,363, but its LBA 3964
filter retained no matching CD-port reads. It therefore supplies no source-to-
RAM join and does not supersede run 18, which already proves that copy in its
own event sequence. The capture also recorded 24/24 scheduled controller polls,
no host input keys, no BIOS `$E11D` or CD IRQ handoff, and ended with
`transition=missing`. Polling is not gameplay or input-effect evidence.

The run was stopped after the filter mismatch was identified. Its temporary
capture output was removed from TRV2 shared memory; no run 26 trace artifacts
are retained in the repository. Do not treat this run as a valid source
capture or infer the code's transfer-buffer meaning from it.
