# Theron CDDA sequence

The original JP $43D7–$447A and US $43DA–$4480 implement a
seven-phase CDDA request and polling sequence. The request entry starts
track 13 from phase 0 or 3. From phase 4 or 5 it increments the phase,
sets the $96 fade delay and calls CD_FADE with A=$0C. Other supported
phases leave the sequence unchanged.

The polling entry first checks the $42BA delay (US $42BD), then arms
it to 10. Phases 1–4 call CD_SUBQ. An error clears the phase. In
phases 1 and 3 a zero first status byte advances the phase. In phases
2 and 4 a nonzero first byte starts track 17 and sets phase 3.
Phases 5 and 6 wait for the $42BB delay (US $42BE) to reach zero,
then call CD_PAUSE and CD_FADE with A=0. Phase 5 also starts track 13.

The source supplies BH=$80, DH=$83 and BCD AL/CL=$13/$14 or
$17/$18 for the play requests. The eligible IRQ path decrements the
two nonzero delays at JP $42D0 or US $42D3. The caller owns the
actual interrupt schedule, CD_SUBQ operation, playback and fade.
It must preserve command ordering. The model does not assert which
gameplay events invoke the request entry.

The optional verifier checks the original JP/US Track 02 identity,
sequence span, IRQ decrement and CD_SUBQ instructions. It accepts
FIRESTAFF_THERON_TRACK02_JP_RAW and FIRESTAFF_THERON_TRACK02_RAW
and exits 77 when neither is staged.
