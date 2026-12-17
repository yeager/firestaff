# Authenticated ADPCM sector transfer

The sector bridge copies a caller-selected window from an authenticated
Track 02 image into the logical ADPCM buffer. It accepts disc LBA and
an offset within the 2048-byte user payload. It verifies the complete
image identity before writing. It accepts the JP and US raw BIN and
INDEX 01 ISO variants.

The raw MODE1 headers encode MSF, with disc LBA equal to the frame
number minus 150. The authenticated JP INDEX 01 starts at LBA 3590
and follows 224 raw pregap sectors. US INDEX 01 starts at LBA 3234
and follows 225 raw pregap sectors. The tests verify these headers
and compare BIN and ISO payloads. An ISO reconstructed in test memory
must pass the full expected ISO MD5 before use.

The [existing CD transport capture](theron-runtime-spawn-capture.md#2026-08-10--external-capture-3-adpcm-transport-receipt)
records 2048 paired FIFO reads and ADPCM RAM writes from US LBA 4860.
The test exercises the corresponding sector and the same relative
sector in JP. This does not establish a JP live transfer or an
event-to-sample mapping.

The caller supplies the command, destination and timing. The bridge
performs an immediate copy and does not model CD DMA latency, IRQs
or register side effects. It does not publish playback. A live
playback owner must establish the transfer sequence, playback
request and sample clock. The SDL audio transport can accept PCM,
but its existing queue does not establish these source events.

The test reads FIRESTAFF_THERON_TRACK02_JP_RAW and/or
FIRESTAFF_THERON_TRACK02_RAW. Optional corresponding
FIRESTAFF_THERON_TRACK02_JP_ISO and FIRESTAFF_THERON_TRACK02_US_ISO
paths can supply the ISO directly. Without a raw image it returns 77.
