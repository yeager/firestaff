#include "theron_v1_host_held_direction.h"
#include "theron_v1_host_motion_pad.h"
#include "theron_v1_host_pad_adapter.h"

bool theron_v1_host_held_direction_add(M12_MenuInput input,uint8_t held,
    uint8_t *out)
{
    uint8_t bit, modifier=0;
    if (!out) return false;
    switch (input) {
    case M12_MENU_INPUT_STRAFE_LEFT: input=M12_MENU_INPUT_TURN_LEFT; break;
    case M12_MENU_INPUT_STRAFE_RIGHT: input=M12_MENU_INPUT_TURN_RIGHT; break;
    case M12_MENU_INPUT_TURN_LEFT:
    case M12_MENU_INPUT_TURN_RIGHT: modifier=THERON_PAD_II; break;
    default: break;
    }
    if (!theron_v1_host_motion_pad_bit(input,&bit)) return false;
    *out=(uint8_t)(held|bit|modifier);
    return true;
}

bool theron_v1_host_held_button_add(M12_MenuInput input,uint8_t held,
    uint8_t *out)
{
    if (!out || input!=M12_MENU_INPUT_ACTION) return false;
    *out=(uint8_t)(held|THERON_PAD_I);
    return true;
}
