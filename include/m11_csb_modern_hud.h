#ifndef FIRESTAFF_M11_CSB_MODERN_HUD_H
#define FIRESTAFF_M11_CSB_MODERN_HUD_H

#include "m11_modern_hud_scaler.h"

/* Smooth enlargement of a CSB source page for Modern mode, with the original
 * six-bit palette. The output is 320*scale by 200*scale RGBA8. */
int M11_CsbModernDrawHud(const uint8_t *indexed, const uint8_t palette[256][3],
    int viewportX, int viewportY, int skipViewport, int scale, uint8_t *rgba);

/* The page for a display that shows the three strips apart from each other.
 * The viewport part is undefined. The image is reused between frames and
 * stays valid until a call with another scale. NULL when unavailable. */
const uint8_t *M11_CsbModernHudStrips(const uint8_t *indexed,
    const uint8_t palette[256][3], int viewportY, const M11_HudRect strips[3],
    int scale);

#endif
