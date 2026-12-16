#include "theron_v1_host_motion_pad.h"
#include "theron_v1_host_pad_adapter.h"

bool theron_v1_host_motion_pad_bit(M12_MenuInput input, uint8_t *out)
{
    uint8_t bit;
    if (!out) return false;
    switch (input) {
    case M12_MENU_INPUT_UP: bit=THERON_PAD_UP; break;
    case M12_MENU_INPUT_DOWN: bit=THERON_PAD_DOWN; break;
    case M12_MENU_INPUT_TURN_LEFT: bit=THERON_PAD_LEFT; break;
    case M12_MENU_INPUT_TURN_RIGHT: bit=THERON_PAD_RIGHT; break;
    default: return false;
    }
    *out=bit;
    return true;
}
