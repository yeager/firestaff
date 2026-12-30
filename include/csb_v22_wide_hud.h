#ifndef FIRESTAFF_CSB_V22_WIDE_HUD_H
#define FIRESTAFF_CSB_V22_WIDE_HUD_H

#include <stddef.h>
#include <stdint.h>

typedef struct CSB_V22_HudRect {
    int x, y, width, height;
} CSB_V22_HudRect;

typedef struct CSB_V22_WideHud {
    int width, height;
    /* Source and destination rectangles for the top, bottom and right HUD. */
    CSB_V22_HudRect source[3], destination[3];
} CSB_V22_WideHud;

/* Three rectangles partition at most seven horizontal bands, each with
 * at most four uncovered spans. */
enum { CSB_V22_HUD_MAX_WORLD_RECTS = 28 };

/* Return the disjoint world spans outside the three HUD rectangles.
 * Output is unchanged on invalid input or insufficient capacity. */
int csb_v22_wide_hud_world_rects(const CSB_V22_WideHud *layout,
    CSB_V22_HudRect *rects, int capacity, int *count);

/* Layout for the F31 Modern full-screen world. Source page
 * coordinates remain 320x200 with the C007 aperture at (0,31) or (0,33).
 * HUD strips retain their height-relative scale and the right panel is
 * anchored to the display edge. The message area stays contiguous at
 * the left edge, 320 source columns for F31E and 224 for F31J. */
int csb_v22_wide_hud_layout(int width, int height, int viewport_y,
                            CSB_V22_WideHud *output);

/* Translate only HUD pixels to original logical coordinates. A world pixel
 * has no HUD hit. Outputs remain unchanged on a miss. */
int csb_v22_wide_hud_hit(const CSB_V22_WideHud *layout, int x, int y,
                         int *source_x, int *source_y);

/* Overlay the three source HUD strips onto an already rendered RGBA world.
 * Source and destination must not alias. Strides are in bytes. */
int csb_v22_wide_hud_composite(const CSB_V22_WideHud *layout,
                               const uint8_t *source, size_t source_size,
                               int source_stride, uint8_t *destination,
                               size_t destination_size, int destination_stride);

/* An enlarged source page, 320*scale by 200*scale tightly packed sRGB RGBA8.
 * Its strips sit where the source page's strips sit, so layout and pointer
 * mapping do not depend on it. Destination pixels take the page pixel at
 * their center. Borrowed by every function that accepts it. */
typedef struct CSB_V22_HudPage {
    const uint8_t *rgba;
    int scale; /* 2..16 */
} CSB_V22_HudPage;

/* Page scale at least as fine as the display, 2..16. */
int csb_v22_wide_hud_page_scale(int height);

int csb_v22_wide_hud_composite_page(const CSB_V22_WideHud *layout,
    const CSB_V22_HudPage *page, uint8_t *destination,
    size_t destination_size, int destination_stride);
/* Linear Rec.709 variants. Counts are in components, as below. */
int csb_v22_wide_hud_composite_page_hdr(const CSB_V22_WideHud *layout,
    const CSB_V22_HudPage *page, float *rgba, size_t count);
int csb_v22_wide_hud_composite_page_hdr_half(const CSB_V22_WideHud *layout,
    const CSB_V22_HudPage *page, uint16_t *rgba, size_t count);

/* Overlay the indexed HUD onto a top-down linear Rec.709 float RGBA world.
 * Palette components are original six-bit sRGB values. Count is in floats. */
int csb_v22_wide_hud_composite_hdr(const CSB_V22_WideHud *layout,
    const uint8_t *indices, const uint8_t palette[256][3],
    float *rgba, size_t count);

/* Binary16 variant. Count is in uint16_t components. */
int csb_v22_wide_hud_composite_hdr_half(const CSB_V22_WideHud *layout,
    const uint8_t *indices, const uint8_t palette[256][3],
    uint16_t *rgba, size_t count);

#endif
