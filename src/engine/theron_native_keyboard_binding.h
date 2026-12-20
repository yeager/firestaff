#ifndef THERON_NATIVE_KEYBOARD_BINDING_H
#define THERON_NATIVE_KEYBOARD_BINDING_H

#include <stdbool.h>
#include <stdint.h>
#include "input_remap_m11.h"
#include "theron_v1_host_pad_adapter.h"

/* A true result owns this key, including a zero bit for a former default
 * movement key that has been unbound. Unbound keypad aliases remain available
 * to the existing native mapping. */
static inline bool theron_native_keyboard_motion(int scancode, bool dungeon, uint8_t *bits)
{
    if (!bits) return false;
    /* Dedicated physical Run and Select remain available throughout play. */
    if (scancode==SDL_SCANCODE_R || scancode==SDL_SCANCODE_TAB) return false;
    int action=M11_Input_ActionForScancode((SDL_Scancode)scancode);
    switch (action) {
    case M11_ACTION_MOVE_FORWARD: *bits=THERON_PAD_UP; return true;
    case M11_ACTION_MOVE_BACKWARD: *bits=THERON_PAD_DOWN; return true;
    case M11_ACTION_STRAFE_LEFT: *bits=THERON_PAD_LEFT; return true;
    case M11_ACTION_STRAFE_RIGHT: *bits=THERON_PAD_RIGHT; return true;
    case M11_ACTION_TURN_LEFT: *bits=(dungeon ? THERON_PAD_II : 0)|THERON_PAD_LEFT; return true;
    case M11_ACTION_TURN_RIGHT: *bits=(dungeon ? THERON_PAD_II : 0)|THERON_PAD_RIGHT; return true;
    default: break;
    }
    /* Let the Button I resolver own a rebound Attack before suppressing
     * old movement aliases. */
    if (dungeon && action==M11_ACTION_ATTACK) return false;
    /* A keypad alias explicitly bound to another action must not
     * continue to drive its old movement fallback. */
    if (action!=M11_ACTION_COUNT) {
        switch ((SDL_Scancode)scancode) {
        case SDL_SCANCODE_KP_1: case SDL_SCANCODE_KP_2:
        case SDL_SCANCODE_KP_3: case SDL_SCANCODE_KP_4:
        case SDL_SCANCODE_KP_5: case SDL_SCANCODE_KP_6:
        case SDL_SCANCODE_KP_8:
            *bits=0; return true;
        default: break;
        }
    }
    switch ((SDL_Scancode)scancode) {
    case SDL_SCANCODE_UP: case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_W: case SDL_SCANCODE_A: case SDL_SCANCODE_S:
    case SDL_SCANCODE_D: case SDL_SCANCODE_Q: case SDL_SCANCODE_E:
    case SDL_SCANCODE_HOME: case SDL_SCANCODE_END:
        *bits=0; return true;
    default: return false;
    }
}
/* A turn binding includes Button II on a standard pad. A physical
 * mouse has no direction nibble, so forwarding that chord would turn a
 * keyboard turn into a mouse click. Keep ownership of the key while
 * suppressing its entire pad motion in mouse mode. */
static inline bool theron_native_keyboard_motion_for_device(
    int scancode, bool dungeon, bool mouse, uint8_t *bits)
{
    if (!theron_native_keyboard_motion(scancode,dungeon,bits)) return false;
    if (mouse) *bits=0;
    return true;
}
/* The shared Attack binding already supplies Button I on Space in the
 * dungeon. Preserve that physical mapping when Attack is rebound.
 * Other native button aliases remain available independently. */
static inline bool theron_native_keyboard_button_i(int scancode, bool dungeon, uint8_t *bits)
{
    if (!bits || !dungeon || scancode==SDL_SCANCODE_R || scancode==SDL_SCANCODE_TAB) return false;
    int action=M11_Input_ActionForScancode((SDL_Scancode)scancode);
    if (action==M11_ACTION_ATTACK) { *bits=THERON_PAD_I; return true; }
    if (scancode==SDL_SCANCODE_SPACE) { *bits=0; return true; }
    return false;
}
#endif
