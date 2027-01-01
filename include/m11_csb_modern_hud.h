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

/* Remember a 16x16 object icon that was just drawn on a 320x200 page, with
 * color 12 around it. The functions above then show it lit, for as long as
 * the page keeps the same pixels there. The number of the icon finds its picture
 * in m11_modern_item_pictures.h; -1 when it is unknown. */
void M11_CsbModernNoteIcon(const uint8_t *page, int width, int height, int icon, int x, int y);
/* The same for an icon on a ground that is not one plain colour: `ground` holds
 * the 16x16 pixels that were there before, `drawn` points at the icon's first
 * pixel, and x and y are its place on the whole page. Without a picture, the
 * page keeps its enlarged icon. */
void M11_ModernNoteIconOn(const uint8_t *drawn, int stride, int icon, int x, int y,
    const uint8_t ground[256]);
void M11_CsbModernForgetIcons(void);

#endif
