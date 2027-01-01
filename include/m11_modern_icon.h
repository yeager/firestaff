#ifndef FIRESTAFF_M11_MODERN_ICON_H
#define FIRESTAFF_M11_MODERN_ICON_H

#include <stdint.h>

/* Modern-mode picture of a 16x16 object icon. The original pixels decide the
 * outline and the colors. The shape is rounded and lit from the upper left,
 * so that it sits beside the icons made from 3D models. */

enum { M11_MODERN_ICON_SIDE = 192 };

/* Draw a tightly packed indexed icon into RGBA8 with straight alpha. Pixels
 * of the background index are clear. Returns zero, leaving rgba undefined,
 * when the icon is empty or memory runs out. */
int m11_modern_icon_draw(const uint8_t icon[256], uint8_t background,
    const uint8_t palette[256][3],
    uint8_t rgba[M11_MODERN_ICON_SIDE * M11_MODERN_ICON_SIDE * 4]);

#endif
