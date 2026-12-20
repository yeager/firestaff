#include "csb_v1_atari_st_cursor.h"
#include <stdio.h>

static int check_planar_decode(void)
{
    unsigned char item[1826] = {0};
    CsbStCursor cursor;
    int which, y, x, plane;
    /* Generate synthetic colors across every plane, byte boundary and row. */
    for (which = 0; which < 2; ++which) {
        unsigned char *src = item + (which ? 480 : 608);
        for (y = 0; y < 16; ++y) for (x = 0; x < 16; ++x) {
            unsigned int color = (unsigned int)(x + 3*y + 7*which) & 15u;
            for (plane = 0; plane < 4; ++plane)
                if (color & (1u << plane))
                    src[y*8 + plane*2 + x/8] |= (unsigned char)(0x80u >> (x%8));
        }
    }
    if (!csb_st_cursor_decode(item, sizeof(item), &cursor) ||
        csb_st_cursor_decode(item, sizeof(item)-1, &cursor) ||
        csb_st_cursor_decode(NULL, sizeof(item), &cursor)) return 0;
    for (which = 0; which < 2; ++which) {
        const unsigned char *pixels = which ? cursor.hand : cursor.arrow;
        for (y = 0; y < 16; ++y) for (x = 0; x < 16; ++x)
            if (pixels[y*16+x] != ((x + 3*y + 7*which) & 15)) return 0;
    }
    return 1;
}

int main(void)
{
    if (!check_planar_decode() ||
        csb_st_cursor_type(0,6,1,0,0,0)!=CSB_ST_CURSOR_ARROW ||
        csb_st_cursor_type(0,7,1,0,0,0)!=CSB_ST_CURSOR_HAND ||
        csb_st_cursor_type(0,7,1,1,0,0)!=CSB_ST_CURSOR_ARROW ||
        csb_st_cursor_type(42,28,1,0,0,0)!=CSB_ST_CURSOR_HAND ||
        csb_st_cursor_type(43,28,1,0,0,0)!=CSB_ST_CURSOR_HAND ||
        csb_st_cursor_type(69,6,2,0,0,0)!=CSB_ST_CURSOR_ARROW ||
        csb_st_cursor_type(223,168,1,0,0,1)!=CSB_ST_CURSOR_OBJECT ||
        csb_st_cursor_type(224,168,1,0,0,1)!=CSB_ST_CURSOR_ARROW ||
        csb_st_cursor_type(0,169,1,0,0,1)!=CSB_ST_CURSOR_ARROW ||
        csb_st_cursor_type(0,50,1,0,-1,0)!=CSB_ST_CURSOR_ARROW ||
        csb_st_cursor_type(-1,50,1,0,0,0)!=CSB_ST_CURSOR_ARROW ||
        csb_st_cursor_type(320,50,1,0,0,0)!=CSB_ST_CURSOR_ARROW) return 1;
    puts("PASS synthetic planar decode and native cursor zones");
    return 0;
}
