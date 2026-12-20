#ifndef M11_CSB_ATARI_ENTRANCE_VIEWPORT_H
#define M11_CSB_ATARI_ENTRANCE_VIEWPORT_H
#include <stddef.h>
#include <string.h>

/* ENTRANCE.C F0438 draws the current boxes before moving their edges.
 * The left source combines the precomputed four-pixel phase with the
 * sixteen-pixel group offset. Closed doors use G0010/G0011 instead. */
typedef struct {
    int left_source_x;
    int left_width;
    int right_x;
    int right_width;
} M11_CsbAtariEntranceDoors;

static inline M11_CsbAtariEntranceDoors m11_csb_atari_st_entrance_doors(int step)
{
    M11_CsbAtariEntranceDoors doors;
    if (step <= 0) {
        doors.left_source_x = 0;
        doors.left_width = 105;
        doors.right_x = 105;
        doors.right_width = 127;
    } else {
        const int displacement = (step - 1) * 4;
        doors.left_source_x = step * 4;
        doors.left_width = 101 - displacement;
        doors.right_x = 109 + displacement;
        doors.right_width = 123 - displacement;
        if (doors.left_width < 0) doors.left_width = 0;
        if (doors.right_width < 0) doors.right_width = 0;
    }
    return doors;
}

/* F0441 hides the pointer after its switch delay for F0438.
 * F0442 hides it before the credits fade, and F0441 shows it again only
 * after the entrance has been redrawn and faded in. */
static inline int m11_csb_atari_st_entrance_pointer_hidden(
    int entrance_active, int opening_active, int opening_step,
    int credits_active, int credits_transition)
{
    return entrance_active &&
        ((opening_active && opening_step > 0) ||
         credits_active || credits_transition);
}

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
