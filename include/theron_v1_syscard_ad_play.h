#ifndef THERON_V1_SYSCARD_AD_PLAY_H
#define THERON_V1_SYSCARD_AD_PLAY_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t start;
    uint16_t length;
    uint8_t rate;
    bool reuse_parameters;
    bool repeat;
} Theron_V1_SyscardAdPlayRequest;

/* Decode the documented AD_PLAY input at System Card RAM $20F8..$20FF.
 * Only the documented mode bits and rate range are admitted. With bit 0 set,
 * start, length and rate are ignored and returned as zero. The caller owns
 * previous parameters, device state, execution and the returned status.
 * Failure leaves the output unchanged. */
bool theron_v1_syscard_ad_play_request(uint16_t vector,
    const uint8_t zp_f8_ff[8], Theron_V1_SyscardAdPlayRequest *out);

#endif
