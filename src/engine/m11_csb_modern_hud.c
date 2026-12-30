#include "m11_csb_modern_hud.h"

static int expand_palette(const uint8_t palette[256][3], uint8_t colors[256][3])
{
    if (!palette || !m11_modern_hud_smooth_enabled()) return 0;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c) {
            const uint8_t v = palette[i][c];
            if (v > 63) return 0;
            colors[i][c] = (uint8_t)((v << 2) | (v >> 4));
        }
    return 1;
}

int M11_CsbModernDrawHud(const uint8_t *indexed, const uint8_t palette[256][3],
    int viewportX, int viewportY, int skipViewport, int scale, uint8_t *rgba)
{
    /* Whole pages and the dungeon HUD can alternate at different scales. Keep
     * a cache for each so neither discards the other. */
    static M11_ModernHudScaler scalers[2];
    uint8_t colors[256][3];
    return rgba && expand_palette(palette, colors) &&
        m11_modern_hud_draw_page(&scalers[skipViewport != 0], indexed,
            (const uint8_t (*)[3])colors, viewportX, viewportY, skipViewport, scale, rgba);
}

const uint8_t *M11_CsbModernHudStrips(const uint8_t *indexed,
    const uint8_t palette[256][3], int viewportY, const M11_HudRect strips[3],
    int scale)
{
    static M11_ModernHudScaler scaler;
    uint8_t colors[256][3];
    if (!expand_palette(palette, colors)) return NULL;
    m11_modern_hud_scaler_set_strips(&scaler, strips);
    return m11_modern_hud_draw_page(&scaler, indexed, (const uint8_t (*)[3])colors,
        0, viewportY, 1, scale, NULL) ? scaler.rgba : NULL;
}
