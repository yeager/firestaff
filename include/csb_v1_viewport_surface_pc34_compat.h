#ifndef FIRESTAFF_CSB_V1_VIEWPORT_SURFACE_PC34_COMPAT_H
#define FIRESTAFF_CSB_V1_VIEWPORT_SURFACE_PC34_COMPAT_H

#include <stddef.h>
#include <stdint.h>

/*
 * PC 3.4 CSB presents its source-owned F0128 bitmap in the 320x200 game
 * page at (48,33).  The bitmap itself remains the ReDMCSB C224 x C136
 * viewport surface; callers must not treat the top-left of the full page as
 * its origin, because that overwrites status/HUD source material.
 *
 * ReDMCSB: VIEWPORT.C:21-23,62-96 (M091_BITPLANE_SIZE(224,136)).
 * CSBWin: Viewport.cpp screen viewport rectangle (48,33,224,136).
 */
enum {
    CSB_V1_VIEWPORT_SCREEN_X_PC34 = 48,
    CSB_V1_VIEWPORT_SCREEN_Y_PC34 = 33,
    CSB_V1_VIEWPORT_SCREEN_WIDTH_PC34 = 224,
    CSB_V1_VIEWPORT_SCREEN_HEIGHT_PC34 = 136
};

/* Resolve the source viewport sub-surface inside an indexed full screen.
 * Returns zero without changing outputs when the supplied screen cannot
 * contain the complete original rectangle. */
int csb_v1_viewport_screen_surface_pc34(
    uint8_t *screen_pixels, size_t screen_byte_count,
    int screen_width, int screen_height,
    uint8_t **out_viewport_pixels, int *out_stride);

/* Draw a C10-keyed projectile into the local F0128 aperture. The pointer
 * already addresses its top-left pixel and stride belongs to the owner. */
int csb_v1_viewport_surface_blit_projectile_pc34(
    uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y,
    int draw_width, int draw_height, int flip_flags);

/* F31 F0675/F0129 scaled bitmap, followed by F0791 viewport clipping. */
int csb_v1_fmtowns_f0115_blit_scaled(
    uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y,
    int draw_width, int draw_height, int transparent_color,
    const uint8_t palette[16], int bitmap_flip);

/* The same with the F0129 of Amiga 3.x when `amiga` is set. */
int csb_v1_media720_f0115_blit_scaled(
    int amiga, uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y,
    int draw_width, int draw_height, int transparent_color,
    const uint8_t palette[16], int bitmap_flip);

/* Copy a native C3200 creature bitmap into the local F0128 aperture.
 * Stride belongs to the enclosing page. Pixels outside C004 are preserved. */
int csb_v1_viewport_surface_blit_creature_pc34(
    uint8_t *viewport, int stride, const uint8_t *source,
    int source_width, int source_height, int x, int y, int mirror,
    int transparent_color, const uint8_t palette[16]);

const char *csb_v1_viewport_screen_surface_source_evidence_pc34(void);

#endif
