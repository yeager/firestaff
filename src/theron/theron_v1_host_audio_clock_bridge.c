#include "theron_v1_host_audio_clock_bridge.h"

bool theron_v1_host_audio_clock_bind(TheronV1HostAudioClockBridge *b,
    TheronV1HostLineClock *line,TheronV1AdpcmSchedule *audio)
{
    if (!b || !line || !line->bound || line->busy || line->faulted || !audio)
        return false;
    TheronV1AdpcmSchedule probe=*audio;
    if (theron_v1_adpcm_schedule_advance(&probe,0)!=THERON_V1_ADPCM_ADVANCE_OK)
        return false;
    *b=(TheronV1HostAudioClockBridge){.line=line,.audio=audio};
    return true;
}
TheronV1HostAudioClockResult theron_v1_host_audio_clock_advance(
    TheronV1HostAudioClockBridge *b,uint64_t ticks,uint64_t budget,uint64_t *used)
{
    if (!used) return THERON_V1_CLOCK_BRIDGE_INVALID;
    *used=0;
    if (!b || !b->line || !b->audio || b->busy || b->faulted ||
        b->line->busy || b->line->faulted)
        return THERON_V1_CLOCK_BRIDGE_INVALID;
    if (ticks && b->adpcm_dma && (*b->adpcm_dma&3u) && b->line->cd &&
        b->line->cd->phase==THERON_CD_DATA_IN && b->line->cd->req &&
        !b->line->cd->ack)
        return THERON_V1_CLOCK_BRIDGE_ADPCM_BOUNDARY;
    TheronV1AdpcmSchedule probe=*b->audio;
    switch (theron_v1_adpcm_schedule_advance(&probe,ticks)) {
    case THERON_V1_ADPCM_ADVANCE_OK: break;
    case THERON_V1_ADPCM_ADVANCE_QUEUE_FULL:
        return THERON_V1_CLOCK_BRIDGE_BACKPRESSURE;
    case THERON_V1_ADPCM_ADVANCE_OVERFLOW:
        return THERON_V1_CLOCK_BRIDGE_OVERFLOW;
    default: return THERON_V1_CLOCK_BRIDGE_INVALID;
    }
    b->busy=true;
    TheronV1HostLineClockResult line_result=theron_v1_host_line_clock_advance(
        b->line,ticks,budget,used);
    /* The line owner can consume time before reporting a callback failure.
     * Account that time even when it did not complete the requested span. */
    if (*used>ticks ||
        theron_v1_adpcm_schedule_advance(b->audio,*used)!=THERON_V1_ADPCM_ADVANCE_OK) {
        b->faulted=true; b->busy=false;
        return THERON_V1_CLOCK_BRIDGE_FAILED;
    }
    b->busy=false;
    switch (line_result) {
    case THERON_HOST_LINE_CLOCK_ADVANCED: return THERON_V1_CLOCK_BRIDGE_ADVANCED;
    case THERON_HOST_LINE_CLOCK_FRAME: return THERON_V1_CLOCK_BRIDGE_FRAME;
    case THERON_HOST_LINE_CLOCK_INVALID: return THERON_V1_CLOCK_BRIDGE_INVALID;
    default: b->faulted=true; return THERON_V1_CLOCK_BRIDGE_FAILED;
    }
}
bool theron_v1_host_audio_clock_next_frame(TheronV1HostAudioClockBridge *b)
{
    if (!b || !b->line || !b->audio || b->busy || b->faulted) return false;
    return theron_v1_host_line_clock_next_frame(b->line);
}
