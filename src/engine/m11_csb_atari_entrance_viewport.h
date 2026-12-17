#ifndef M11_CSB_ATARI_ENTRANCE_VIEWPORT_H
#define M11_CSB_ATARI_ENTRANCE_VIEWPORT_H
#include <stddef.h>
#include <string.h>

/* F0439 calls F0097, whose VBlank handler copies the viewport to y=33.
 * The temporary runtime page places that viewport at (48,33). */
static inline void m11_csb_atari_st_blit_entrance_viewport(
    const unsigned char *page, unsigned char *framebuffer, int stride)
{
    for (int row = 0; row < 136; ++row)
        memcpy(framebuffer + (size_t)(33 + row) * (size_t)stride,
               page + (size_t)(33 + row) * 320u + 48u, 224u);
}
#endif
