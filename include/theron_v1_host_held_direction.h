#ifndef THERON_V1_HOST_HELD_DIRECTION_H
#define THERON_V1_HOST_HELD_DIRECTION_H
#include <stdbool.h>
#include <stdint.h>
#include "menu_input_m12.h"

/* Add one normalized desktop direction to a physical held-pad snapshot.
 * STRAFE_LEFT/RIGHT denote the unmodified direction keys. TURN_LEFT/RIGHT
 * denote the desktop shortcut for Button II plus that direction.
 * The caller adds any independently held buttons and owns sample timing.
 * Unsupported controls leave out unchanged. */
bool theron_v1_host_held_direction_add(M12_MenuInput input,uint8_t held,
    uint8_t *out);
/* Add the independently held Button I desktop action to a pad snapshot.
 * ACCEPT remains a desktop wait shortcut and is intentionally excluded.
 * The caller owns focus and physical-key sampling. */
bool theron_v1_host_held_button_add(M12_MenuInput input,uint8_t held,
    uint8_t *out);
#endif
