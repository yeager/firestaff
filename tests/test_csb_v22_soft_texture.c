#include "csb_v22_soft_texture.h"

#include <stdio.h>

/* The shader of the carved stone knows the paint of a portrait by its alpha of
 * 254. The smooth, larger texture has to keep it, and only there. */
int main(void)
{
    enum { W = 12, H = 10, S = CSB_V22_SOFT_SCALE };
    uint8_t art[W * H * 4];
    uint8_t *soft;
    int bad = 0, paint = 0;
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        uint8_t *c = art + (y * W + x) * 4;
        c[0] = (uint8_t)(40 + 10 * x); c[1] = 90; c[2] = (uint8_t)(20 * y);
        c[3] = x < 2 ? 0 : x >= 5 && x < 9 && y >= 3 && y < 7 ? 254 : 255;
    }
    soft = csb_v22_soft_texture(art, W, H, CSB_V22_SOFT_CUTOUT);
    if (!soft) return 1;
    for (int y = 0; y < H * S; ++y) for (int x = 0; x < W * S; ++x) {
        const int from = art[((y / S) * W + x / S) * 4 + 3];
        const int to = soft[(y * W * S + x) * 4 + 3];
        if (from == 254) { ++paint; bad |= to != 254; }
        else bad |= to == 254;
    }
    free(soft);
    if (bad || paint != 16 * S * S) {
        fprintf(stderr, "the paint of a portrait is lost\n");
        return 1;
    }
    puts("portraits keep their mark");
    return 0;
}
