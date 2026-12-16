#ifndef NEXUS_V1_FIXED_TURN_H
#define NEXUS_V1_FIXED_TURN_H

#include <stdint.h>

typedef struct {
    uint16_t heading;
    uint16_t remaining;
} Nexus_V1_FixedTurnState;

/*
 * Apply the retail SH-2 angular step at 0x06018c04..0x06018c36.
 * Rate and remaining are signed 16-bit words. The heading wraps at 16 bits.
 * Input decoding and acceleration are separate from this step.
 */
int nexus_v1_fixed_turn_step(Nexus_V1_FixedTurnState *state,
                              uint16_t rate, uint16_t ticks);

#endif
