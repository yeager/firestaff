#include "theron_v1_syscard_ad_play.h"
#include "theron_v1_syscard_audio_source.h"

bool theron_v1_syscard_ad_play_request(uint16_t vector,
    const uint8_t zp[8], Theron_V1_SyscardAdPlayRequest *out)
{
    if (vector != THERON_V1_AUDIO_AD_PLAY || !zp || !out ||
        (zp[6] & 0x7eu)) return false;
    bool reuse = (zp[6] & 1u) != 0;
    if (!reuse && zp[7] > 14u) return false;
    Theron_V1_SyscardAdPlayRequest request = {
        .start = reuse ? 0 : (uint16_t)(zp[2] | ((uint16_t)zp[3] << 8)),
        .length = reuse ? 0 : (uint16_t)(zp[0] | ((uint16_t)zp[1] << 8)),
        .rate = reuse ? 0 : zp[7],
        .reuse_parameters = reuse,
        .repeat = (zp[6] & 0x80u) != 0
    };
    *out = request;
    return true;
}
