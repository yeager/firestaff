#ifndef CSB_NATIVE_REST_POINTER_H
#define CSB_NATIVE_REST_POINTER_H
#include "dm1_v1_mouse_routes_pc34_compat.h"
/* COMMAND.C G0450 uses inclusive C007 viewport bounds. Atari's
 * right-button row uses C002; Amiga and F31 use C007. */
static inline int csb_native_rest_pointer_wakes(
    int right_full_screen, int vx, int vy, int x, int y, int buttons)
{
    int viewport = x >= vx && x < vx + 224 && y >= vy && y < vy + 136;
    int screen = x >= 0 && x < 320 && y >= 0 && y < 200;
    return ((buttons & DM1_V1_MOUSE_MASK_LEFT_PC34) && viewport) ||
           ((buttons & DM1_V1_MOUSE_MASK_RIGHT_PC34) &&
            (right_full_screen ? screen : viewport));
}
#endif
