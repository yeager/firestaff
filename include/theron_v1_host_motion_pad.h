#ifndef THERON_V1_HOST_MOTION_PAD_H
#define THERON_V1_HOST_MOTION_PAD_H

#include <stdbool.h>
#include <stdint.h>
#include "menu_input_m12.h"

/* Optional desktop binding for the four directional controls. Keyboard and
 * the host mouse panel already produce these M12 tokens. This returns one
 * physical pad bit, not a movement command. The source consumer still
 * decides what the sample does using its live state.
 *
 * Strafe and all other tokens are unsupported. Failure leaves out unchanged.
 * The caller owns held controls, simultaneous input, release/focus handling,
 * and the time of the source pad sample. */
bool theron_v1_host_motion_pad_bit(M12_MenuInput input, uint8_t *out);
#endif
