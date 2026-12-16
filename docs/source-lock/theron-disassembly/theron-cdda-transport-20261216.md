# CDDA playback transport

The source sequence emits CD_PLAY with A=$83, BH=$80, DH=$83 and
BCD start/end pairs $13/$14 or $17/$18. The transport accepts those
requests and resolves the selected track using the verified Track 02
edition and its paired CUE. It starts the existing SDL PCM/Vorbis stream
in finite mode. The stream drains its queued output after reaching the
end of the selected file. Existing callers retain looping by default.

The caller must provide the authenticated Track 02 MD5 and the matching
CUE. The adapter rejects nonzero INDEX 01 offsets because it does not
yet bound playback against a following index in a shared file. Failed
replacement leaves the previous stream running.

The adapter does not schedule the source sequence or infer gameplay
event routing. Source IRQ timing and fade progression remain
caller-owned before binding this transport to the game loop.

The focused test exercises finite PCM queue draining using SDL's dummy
audio driver. Set FIRESTAFF_THERON_CDDA_TEST_CUE and
FIRESTAFF_THERON_CDDA_TEST_MD5 to a paired original CUE and its
already-verified Track 02 MD5 to exercise actual track 13/17 playback.

## Status and controls

System Card 3's $E01E jumps to $EFBF, which issues $DD and reads ten
bytes through the caller's pointer. $E018 jumps to $EF94, which checks
the first subQ byte and issues $DA only when it is zero. $E02D jumps
to $F379, which writes the low nibble of A to $180F.

The bounded transport exposes the first status byte used by the source
sequence. It follows Mednafen 1.32.1's PCE SCSI $DD model in
`src/cdrom/scsicd.cpp` (playing 0, paused 2, stopped 3). The remaining
subQ bytes are outside this interface. Before a disc has been bound,
the status reports failure. Pause uses SDL's device pause and a later
play request replaces the paused stream.

Fade commands $0C and $00 select and cancel the CDDA fade control.
The caller supplies timed normalized gains through
`theron_v1_cdda_transport_set_fade_gain`. Cancel restores unity.
The adapter does not establish hardware fade timing or implement the
full $180F register behavior. The caller must schedule the gain updates.

Set FIRESTAFF_THERON_SYSCARD3_RAW to the private 512-byte-header
System Card 3 image to verify the BIOS instruction paths. The verifier
returns 77 when the firmware is absent.
