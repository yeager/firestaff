#include "theron_v1_syscard_adpcm_dispatch.h"

TheronV1AdDispatchResult theron_v1_syscard_adpcm_dispatch(
    uint16_t vector, const uint8_t zp[8],
    Theron_V1_AdpcmDevice *d, TheronV1AdpcmHost *h,
    uint32_t rate, const TheronV1AdpcmStatReads *r,
    TheronV1AdpcmStatRegisters *out)
{
    if (vector == THERON_V1_AUDIO_AD_STAT) {
        if (!r || !out) return THERON_V1_AD_DISPATCH_UNSUPPORTED;
        /* System Card F6DB: TAX after the conditional IRQ read, then
         * return the masked control or second status read in A. */
        TheronV1AdpcmStatRegisters value = {
            .x = (r->status_first_180c & 1u) ? 1u : (r->irq_1803 & 4u),
            .a = (r->control_180d & 0x20u) ? 0x20u : (r->status_last_180c & 8u)
        };
        *out = value;
        return THERON_V1_AD_DISPATCH_OK;
    }
    if (!d || !h || (h->device && h->device != d))
        return THERON_V1_AD_DISPATCH_UNSUPPORTED;
    if (vector == THERON_V1_AUDIO_AD_STOP) {
        theron_v1_adpcm_stop(d);
        theron_v1_adpcm_host_reset(h);
        return THERON_V1_AD_DISPATCH_OK;
    }
    if (vector != THERON_V1_AUDIO_AD_PLAY || !rate)
        return THERON_V1_AD_DISPATCH_UNSUPPORTED;
    Theron_V1_SyscardAdPlayRequest request;
    if (!theron_v1_syscard_ad_play_request(vector, zp, &request))
        return THERON_V1_AD_DISPATCH_UNSUPPORTED;
    Theron_V1_AdpcmResult result = theron_v1_adpcm_play(d, &request);
    switch (result) {
    case THERON_V1_ADPCM_BUSY: return THERON_V1_AD_DISPATCH_BUSY;
    case THERON_V1_ADPCM_NO_PARAMETERS: return THERON_V1_AD_DISPATCH_NO_PARAMETERS;
    case THERON_V1_ADPCM_UNLOADED: return THERON_V1_AD_DISPATCH_UNLOADED;
    case THERON_V1_ADPCM_OK:
        /* Validated nonzero rate and successful play guarantee host_begin
         * accepts the device on this single-threaded boundary. */
        if (theron_v1_adpcm_host_begin(h, d, rate))
            return THERON_V1_AD_DISPATCH_OK;
        theron_v1_adpcm_stop(d);
        theron_v1_adpcm_host_reset(h);
        return THERON_V1_AD_DISPATCH_UNSUPPORTED;
    default: return THERON_V1_AD_DISPATCH_UNSUPPORTED;
    }
}
