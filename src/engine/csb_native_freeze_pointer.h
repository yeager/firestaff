#ifndef CSB_NATIVE_FREEZE_POINTER_H
#define CSB_NATIVE_FREEZE_POINTER_H
#include "dm1_v1_mouse_routes_pc34_compat.h"
/* COMMAND.C G0447/G0451: C147 owns the bottom-left two pixels
 * while playing. C148 owns the full screen while frozen.
 * Return 1 to toggle, -1 to consume, or 0 to continue routing. */
static inline int csb_native_freeze_pointer_route(
    int frozen, int resting, int x, int y, int buttons)
{
    if (frozen) {
        if (x >= 0 && x < 320 && y >= 0 && y < 200 &&
            (buttons & (DM1_V1_MOUSE_MASK_LEFT_PC34 |
                        DM1_V1_MOUSE_MASK_RIGHT_PC34))) return 1;
        return -1;
    }
    if (!resting && (buttons & DM1_V1_MOUSE_MASK_LEFT_PC34) &&
        x >= 0 && x <= 1 && y >= 198 && y <= 199) return 1;
    return 0;
}
#endif
