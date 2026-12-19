# Native CD drive subset

The drive owns the CD SCSI bus handshake and timed data transfer. The host
supplies a resolved full-disc TOC in LBA coordinates and immutable authenticated
Track 02 and, optionally, Track 19 media. The drive borrows both media objects.
Keep them alive until the drive is discarded. No game data is embedded.

Route physical $1FF800–$1FF804 and $1FF808 to the drive where supported, and
route other registers to their actual owners. Advance the drive using elapsed
master ticks. Merge its pending IRQ with other CD-device IRQ sources. In
particular, the other ADPCM and CDDA IRQ bits and CDDA commands require their
own owners. A failed operation indicates an unsupported command/range or an
invalid state. The host must stop or explicitly rebind rather than return a
fabricated successful response.

Supported commands include TEST UNIT READY, REQUEST SENSE, READ(6) within the
bound data tracks, GET DIRECTORY INFO modes 0, 1, and 2 for numbered tracks,
and the bound CD-DA commands. Unknown commands and reads beyond leadout return
guest-visible sense conditions. Leadout directory control, raw audio-sector
validation, and physical pregap reads remain limited. Track 19 US raw tail sectors are excluded from the authored
payload, consistent with the existing Track 19 inventory. The TOC must be
resolved from the actual CUE or equivalent source; no guessed track locations
are generated here.

The PCE reference model uses a 126000-byte/s sector transfer rate, three sector
periods before the first sector, and a 45-master-tick automatic ACK delay.
These are model timing assumptions, not measured physical drive latency.
Reference behavior was checked against the pinned Mednafen PCE CD sources
at libretro/beetle-pce-libretro commit
974fe085a9842be2069afc95beaf469a90e9ae44, files
mednafen/cdrom/scsicd.cpp, scsicd-pce-commands.inc and
mednafen/pce/pcecd.cpp. This implementation was written independently.

The standalone test accepts a Track 02 file, its recognized MD5, a resolved
TOC text file, and optionally the authenticated JP Track 19 ISO. The text
format starts with track count and leadout LBA, followed by one line per
track containing decimal track number, control nibble and INDEX 01 LBA.
It checks exact user bytes, timing and bus phases for two sectors, the
directory response, IRQs, and optional Track 19 data. It requires the caller's
real media. The test does not establish a complete native boot or full CD drive.

CTest runs the JP test using the pinned original CUE and Track 02 BIN from
`FIRESTAFF_THERON_JP_CUE` and `FIRESTAFF_THERON_TRACK02_JP_RAW`. The test
resolves the CUE's PCM and data lengths and explicit pregaps, and skips when
the required files are absent. This test-only layout reader is not a runtime
disc resolver.

The native drive also exposes the original US P-W subchannel symbols through
the bounded subchannel FIFO. The Japanese CUE does not supply raw P-W symbols.
The native IRQ2 owner models the System Card `$F5F5` callback using its live
parameters and ADPCM port accesses. These focused paths do not establish
complete CD or gameplay parity.

System Card `$F38C` clears the selected CD interrupt enables with `TRB $1802`.
The loaded native path preserves the unselected bits, matching the reset path.
