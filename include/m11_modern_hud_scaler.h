#ifndef FIRESTAFF_M11_MODERN_HUD_SCALER_H
#define FIRESTAFF_M11_MODERN_HUD_SCALER_H

#include <stddef.h>
#include <stdint.h>

/* Modern-mode enlargement of an indexed source page. Every output pixel is
 * derived from the source page alone, so the HUD arrangement, text, language
 * and animation state stay those of the original frame. Original mode must
 * not call this. */

enum { M11_HUD_SCALE_MIN = 2, M11_HUD_SCALE_MAX = 16, M11_HUD_FLOWING = 2 };

typedef struct M11_HudRect { int x, y, width, height; } M11_HudRect;

/* Keeps the last enlarged page so that unchanged pixels are only copied.
 * Zero-initialize before first use and release with _destroy. */
typedef struct M11_ModernHudScaler {
    int width, height, scale;
    int partitioned;
    M11_HudRect partition;
    M11_HudRect strips[3]; /* All zero when unused. */
    M11_HudRect flowing[M11_HUD_FLOWING]; /* Large pictures whose lines are followed. */
    float *flow; /* The direction of the lines there, two numbers a source pixel. */
    uint8_t palette[256][3];
    uint8_t *source; /* Last page, then the state, ink and tint of each source pixel. */
    uint8_t *rgba;
    float *weights;
    unsigned rendered; /* Source pixels redrawn by the last call. */
} M11_ModernHudScaler;

/* Enlarge a tightly packed indexed page into width*scale by height*scale
 * RGBA8. Colors never blend across the edge of the optional partition, which
 * separates the dungeon viewport from the HUD around it. With skipPartition
 * its pixels are neither read nor written. A null rgba only updates the
 * scaler's own tightly packed image, for callers that read it there. It
 * stays valid until the scale changes. Returns zero without writing on
 * invalid arguments or allocation failure. */
int m11_modern_hud_scaler_draw(M11_ModernHudScaler *scaler,
    const uint8_t *indexed, int width, int height,
    const uint8_t palette[256][3], const M11_HudRect *partition,
    int skipPartition, int scale, uint8_t *rgba, size_t stride);

void m11_modern_hud_scaler_destroy(M11_ModernHudScaler *scaler);

/* Parts of the page that the display shows apart from each other. Colors do
 * not blend between them. NULL joins the page again. Call before drawing. */
void m11_modern_hud_scaler_set_strips(M11_ModernHudScaler *scaler,
                                      const M11_HudRect strips[3]);

/* Enlarge a complete 320x200 DM1 or CSB page into 320*scale by 200*scale
 * RGBA8. Disabled control boxes are shown dimmed instead of dotted. The
 * 224x136 viewport is at (0,33), or (0,31) on the Japanese FM Towns page. */
int m11_modern_hud_draw_page(M11_ModernHudScaler *scaler,
    const uint8_t *indexed, const uint8_t palette[256][3],
    int viewportX, int viewportY, int skipViewport, int scale, uint8_t *rgba);

/* FIRESTAFF_MODERN_HUD_SMOOTH=0 restores the earlier EPX enlargement. */
int m11_modern_hud_smooth_enabled(void);

#endif
