#ifndef M11_CSB_ATARI_ENTRANCE_VIEWPORT_H
#define M11_CSB_ATARI_ENTRANCE_VIEWPORT_H
#include <stddef.h>
#include <string.h>

/* BASE.C:975-986 copies G0296 to screen + 5280 bytes (0,33).
 * M11's private working page retains its (48,33) aperture. */
static inline void m11_csb_atari_st_present_viewport(
    unsigned char *framebuffer, int stride)
{
    for (int row = 33; row < 169; ++row) {
        unsigned char *line = framebuffer + (size_t)row * (size_t)stride;
        memmove(line, line + 48, 224u);
        memset(line + 224, 0, 48u);
    }
}

/* F0439 uses the same VBlank destination. Keep the entrance screen's
 * non-viewport pixels intact. */
static inline void m11_csb_atari_st_blit_entrance_viewport(
    const unsigned char *page, unsigned char *framebuffer, int stride)
{
    for (int row = 0; row < 136; ++row)
        memcpy(framebuffer + (size_t)(33 + row) * (size_t)stride,
               page + (size_t)(33 + row) * 320u + 48u, 224u);
}
#endif
