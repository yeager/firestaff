#include <stdio.h>
#include <string.h>
#include "m11_csb_atari_entrance_viewport.h"

int main(void)
{
    unsigned char page[320 * 200], screen[400 * 200], expected[400 * 200];
    int failures = 0;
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
    }
    fprintf(stderr, "Atari entrance viewport failures %d\n", failures);
    return failures != 0;
}
