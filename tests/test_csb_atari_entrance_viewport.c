#include <stdio.h>
#include <string.h>
#include "m11_csb_atari_entrance_viewport.h"

int main(void)
{
    unsigned char page[320 * 200], screen[400 * 200], expected[400 * 200];
    int failures = 0;
    /* F0441 keeps the pointer visible during its switch delay.
     * F0442 hides it through both fades and the credits page, until
     * F0439 has restored the entrance. */
    if (m11_csb_atari_st_entrance_pointer_hidden(1, 0, 0, 0, 0) ||
        m11_csb_atari_st_entrance_pointer_hidden(1, 1, 0, 0, 0) ||
        !m11_csb_atari_st_entrance_pointer_hidden(1, 1, 1, 0, 0) ||
        !m11_csb_atari_st_entrance_pointer_hidden(1, 1, 31, 0, 0) ||
        !m11_csb_atari_st_entrance_pointer_hidden(1, 0, 0, 0, 1) ||
        !m11_csb_atari_st_entrance_pointer_hidden(1, 0, 0, 1, 1) ||
        !m11_csb_atari_st_entrance_pointer_hidden(1, 0, 0, 1, 0) ||
        !m11_csb_atari_st_entrance_pointer_hidden(1, 0, 0, 0, 1) ||
        m11_csb_atari_st_entrance_pointer_hidden(0, 0, 32, 0, 0) ||
        m11_csb_atari_st_entrance_pointer_hidden(0, 1, 32, 1, 1)) ++failures;
    {
        M11_CsbAtariEntranceDoors closed = m11_csb_atari_st_entrance_doors(0);
        int left_width = 101, right_x = 109, right_width = 123;
        if (closed.left_source_x != 0 || closed.left_width != 105 ||
            closed.right_x != 105 || closed.right_width != 127) ++failures;
        /* F0438 starts at 1 and increments each edge after the blit. */
        for (int step = 1; step < 32; ++step) {
            M11_CsbAtariEntranceDoors doors =
                m11_csb_atari_st_entrance_doors(step);
            if (doors.left_source_x != step * 4 ||
                doors.left_width != (left_width > 0 ? left_width : 0) ||
                doors.right_x != right_x ||
                doors.right_width != (right_width > 0 ? right_width : 0))
                ++failures;
            left_width -= 4;
            right_x += 4;
            right_width -= 4;
        }
    }
    for (int i = 0; i < (int)sizeof(page); ++i)
        page[i] = (unsigned char)((i / 320 * 7 + i % 320) & 255);
    for (int stride = 320; stride <= 400; stride += 80) {
        memset(screen, 0xA5, sizeof(screen));
        memset(expected, 0xA5, sizeof(expected));
        for (int row = 0; row < 136; ++row)
            memcpy(expected + (33 + row) * stride,
                   page + (33 + row) * 320 + 48, 224);
        m11_csb_atari_st_blit_entrance_viewport(page, screen, stride);
        if (memcmp(screen, expected, sizeof(screen))) ++failures;
        /* The working page is moved left before native HUD composition.
         * Neither the remaining HUD strip nor row padding may be moved. */
        memset(screen, 0xA5, sizeof(screen));
        memset(expected, 0xA5, sizeof(expected));
        for (int row = 33; row < 169; ++row) {
            memcpy(screen + row * stride, page + row * 320, 320);
            memcpy(expected + row * stride, page + row * 320 + 48, 224);
            memset(expected + row * stride + 224, 0, 48);
            memcpy(expected + row * stride + 272, page + row * 320 + 272, 48);
        }
        m11_csb_atari_st_present_viewport(screen, stride);
        if (memcmp(screen, expected, sizeof(screen))) ++failures;
    }
    fprintf(stderr, "Atari entrance viewport failures %d\n", failures);
    return failures != 0;
}
