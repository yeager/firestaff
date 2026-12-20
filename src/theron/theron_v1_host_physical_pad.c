#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"

bool theron_v1_host_physical_pad_add(TheronV1HostPadMode mode,M12_MenuInput input,
    uint8_t held,uint8_t *out)
{
    uint8_t bit;
    if (!out || mode<THERON_HOST_PAD_TITLE_RUN || mode>THERON_HOST_PAD_DUNGEON)
        return false;
    switch (input) {
    case M12_MENU_INPUT_ACCEPT:
        if (mode==THERON_HOST_PAD_DUNGEON) return false;
        bit=mode==THERON_HOST_PAD_TITLE_RUN ? THERON_PAD_RUN : THERON_PAD_I; break;
    case M12_MENU_INPUT_ACTION: bit=THERON_PAD_I; break;
    case M12_MENU_INPUT_BACK: bit=THERON_PAD_II; break;
    case M12_MENU_INPUT_LEFT: case M12_MENU_INPUT_STRAFE_LEFT: bit=THERON_PAD_LEFT; break;
    case M12_MENU_INPUT_RIGHT: case M12_MENU_INPUT_STRAFE_RIGHT: bit=THERON_PAD_RIGHT; break;
    case M12_MENU_INPUT_TURN_LEFT:
        bit=THERON_PAD_LEFT | (mode==THERON_HOST_PAD_DUNGEON ? THERON_PAD_II : 0); break;
    case M12_MENU_INPUT_TURN_RIGHT:
        bit=THERON_PAD_RIGHT | (mode==THERON_HOST_PAD_DUNGEON ? THERON_PAD_II : 0); break;
    case M12_MENU_INPUT_UP: bit=THERON_PAD_UP; break;
    case M12_MENU_INPUT_DOWN: bit=THERON_PAD_DOWN; break;
    default: return false;
    }
    *out=(uint8_t)(held|bit); return true;
}
bool theron_v1_host_native_pad_add(TheronV1HostPadMode mode,M12_MenuInput input,
    uint8_t held,uint8_t *out)
{
    if (mode==THERON_HOST_PAD_DUNGEON && input==M12_MENU_INPUT_ACCEPT)
        input=M12_MENU_INPUT_ACTION;
    return theron_v1_host_physical_pad_add(mode,input,held,out);
}
bool theron_v1_host_native_system_pad(TheronV1HostSystemButton button,
    M12_MenuInput mapped,uint8_t held,uint8_t *out)
{
    uint8_t bit;
    if (!out) return false;
    switch (button) {
    case THERON_HOST_SYSTEM_START:
        if (mapped!=M12_MENU_INPUT_INVENTORY_TOGGLE) return false;
        bit=THERON_PAD_RUN;
        break;
    case THERON_HOST_SYSTEM_BACK:
        if (mapped!=M12_MENU_INPUT_REST_TOGGLE) return false;
        bit=THERON_PAD_SELECT;
        break;
    default: return false;
    }
    *out=(uint8_t)(held|bit);
    return true;
}
bool theron_v1_host_mouse_button_add(TheronV1HostPadMode mode,M12_MenuInput input,
    uint8_t held,uint8_t *out)
{
    if (input!=M12_MENU_INPUT_ACCEPT && input!=M12_MENU_INPUT_ACTION &&
        input!=M12_MENU_INPUT_BACK) return false;
    return theron_v1_host_physical_pad_add(mode,input,held,out);
}
bool theron_v1_host_native_mouse_button_add(TheronV1HostPadMode mode,M12_MenuInput input,
    uint8_t held,uint8_t *out)
{
    if (mode==THERON_HOST_PAD_DUNGEON && input==M12_MENU_INPUT_ACCEPT)
        input=M12_MENU_INPUT_ACTION;
    return theron_v1_host_mouse_button_add(mode,input,held,out);
}
uint8_t theron_v1_host_mouse_buttons(uint8_t held,bool left,bool right)
{
    /* PCE mouse wire order is right, left, Select, Run. Held
     * keyboard/gamepad bits already use the game's physical nibble. */
    return (uint8_t)((held&15u)|(left ? 2u : 0u)|(right ? 1u : 0u));
}
bool theron_v1_host_physical_pad_publish(TheronV1ScenePhysicalPad *pad,
    uint8_t held,bool focused)
{
    if (!pad) return false;
    pad->held=focused ? held : 0;
    return true;
}

uint8_t theron_v1_host_native_mouse_pad(TheronV1HostPadMode mode,uint8_t held,
    uint8_t panel,bool left,bool right,bool focused)
{
    if (!focused) return held;
    if (right) held|=THERON_PAD_II;
    if (left) held|=panel ? panel :
        mode==THERON_HOST_PAD_TITLE_RUN ? THERON_PAD_RUN : THERON_PAD_I;
    return held;
}

uint8_t theron_v1_host_native_direction_chord(uint8_t held,bool left,bool right,
    bool focused)
{
    if (focused && (held&0xf0u)) {
        if (left) held|=THERON_PAD_I;
        if (right) held|=THERON_PAD_II;
    }
    return held;
}
