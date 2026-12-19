#include "theron_v1_adpcm_schedule.h"
#include "theron_v1_adpcm_dma.h"
#include <limits.h>

static bool valid(const TheronV1AdpcmSchedule *s)
{
    return s && s->initialized && s->rate && s->rate<=INT_MAX &&
        s->phase<THERON_V1_MASTER_HZ_NUM &&
        s->pending<=THERON_V1_ADPCM_PENDING_MAX;
}
bool theron_v1_adpcm_schedule_init(TheronV1AdpcmSchedule *s,uint32_t rate)
{
    if (!s || !rate || rate>INT_MAX) return false;
    *s=(TheronV1AdpcmSchedule){.rate=rate,.initialized=true};
    return true;
}
TheronV1AdpcmAdvanceResult theron_v1_adpcm_schedule_advance(TheronV1AdpcmSchedule *s,uint64_t ticks)
{
    if (!valid(s)) return THERON_V1_ADPCM_ADVANCE_INVALID;
    const uint64_t denominator=THERON_V1_MASTER_HZ_NUM;
    const uint64_t numerator=(uint64_t)s->rate*THERON_V1_MASTER_HZ_DEN;
    /* A short interval often ends before the next audio frame. The
     * accepted rate and ticks < denominator bound the product below
     * UINT64_MAX, including the existing phase. */
    if (ticks<denominator) {
        uint64_t tail=ticks*numerator+s->phase;
        if (tail<denominator) {
            s->phase=tail;
            return THERON_V1_ADPCM_ADVANCE_OK;
        }
    }
    uint64_t whole=ticks/denominator;
    uint64_t remainder=ticks%denominator;
    uint32_t room=THERON_V1_ADPCM_PENDING_MAX-s->pending;
    if (whole>UINT64_MAX/numerator) return THERON_V1_ADPCM_ADVANCE_OVERFLOW;
    uint64_t frames=whole*numerator;
    /* rate <= INT_MAX, remainder < 236250000, so this product plus
     * phase is below 2^64 even at the largest accepted rate. */
    uint64_t tail=remainder*numerator+s->phase;
    uint64_t extra=tail/denominator;
    if (extra>UINT64_MAX-frames) return THERON_V1_ADPCM_ADVANCE_OVERFLOW;
    if (frames>room || extra>room-frames) return THERON_V1_ADPCM_ADVANCE_QUEUE_FULL;
    s->pending+=(uint32_t)(frames+extra);
    s->phase=tail%denominator;
    return THERON_V1_ADPCM_ADVANCE_OK;
}
bool theron_v1_adpcm_schedule_dispatch(TheronV1AdpcmSchedule *s,uint16_t vector,
    const uint8_t zp[8],Theron_V1_AdpcmDevice *device,
    const TheronV1AdpcmStatReads *reads,TheronV1AdpcmStatRegisters *regs,
    TheronV1AdDispatchResult *result)
{
    if (!valid(s) || !result ||
        (s->pending && vector!=THERON_V1_AUDIO_AD_STAT)) return false;
    *result=theron_v1_syscard_adpcm_dispatch(vector,zp,device,&s->host,
        s->rate,reads,regs);
    return true;
}
size_t theron_v1_adpcm_schedule_mix(TheronV1AdpcmSchedule *s,
    int16_t *stereo,size_t frames)
{
    if (!valid(s) || !stereo) return 0;
    size_t n=frames;
    if (n>THERON_V1_ADPCM_MIX_MAX) n=THERON_V1_ADPCM_MIX_MAX;
    if (n>s->pending) n=s->pending;
    if (s->clocked) {
        int16_t logical[THERON_V1_ADPCM_MIX_MAX*2u]={0};
        (void)theron_v1_adpcm_host_mix(&s->host,logical,n);
        theron_v1_adpcm_dma_mix(s->clocked,s->rate,stereo,logical,n);
    } else (void)theron_v1_adpcm_host_mix(&s->host,stereo,n);
    s->pending-=(uint32_t)n;
    return n;
}
