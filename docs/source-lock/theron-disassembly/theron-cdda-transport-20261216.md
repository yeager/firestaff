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

The adapter does not schedule the source sequence, implement CD_SUBQ,
CD_PAUSE or CD_FADE, or infer gameplay event routing. Those commands
remain caller-owned. Source IRQ timing and hardware status must be
established before binding this transport to the game loop.

The focused test exercises finite PCM queue draining using SDL's dummy
audio driver. Set FIRESTAFF_THERON_CDDA_TEST_CUE and
FIRESTAFF_THERON_CDDA_TEST_MD5 to a paired original CUE and its
already-verified Track 02 MD5 to exercise actual track 13/17 playback.
