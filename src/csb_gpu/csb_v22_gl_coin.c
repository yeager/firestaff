#include "csb_v22_coin.h"

#include <math.h>

int csb_v22_coin_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 graphics 503 and 582 are shallow circular coins. The raised
     * rim follows their light upper edge and dark lower edge. */
    static const float radius[] = {0, 3.8f, 4.1f, 4.5f, 5, 5, 4.6f, 0};
    static const float height[] = {0.72f, 0.72f, 0.9f, 0.95f, 0.72f, 0.12f, 0, 0};
    enum { SIDES = 32, RINGS = sizeof(radius)/sizeof(radius[0]) };
    const int count = (RINGS-1)*SIDES*6;
    const float unit = 0.9f/82.0f;
    if (!vertices || !vertex_count || capacity < (size_t)count*8u) return 0;
    for (int ring = 0; ring < RINGS-1; ++ring) {
        float dr = radius[ring+1]-radius[ring];
        float dy = height[ring+1]-height[ring];
        float length = sqrtf(dr*dr+dy*dy);
        float nr = -dy/length, ny = dr/length;
        int material = ring == 1 || ring == 4 ? 2 : ring == 2 || ring == 3 ? 1 : 0;
        for (int side = 0; side < SIDES; ++side) {
            static const int corners[6][2] = {
                {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
            };
            for (int c = 0; c < 6; ++c) {
                int r = ring+corners[c][0], a = side+corners[c][1];
                float angle = 6.28318530718f*a/SIDES;
                float dx = cosf(angle), dz = sinf(angle);
                float *out = vertices + ((ring*SIDES+side)*6+c)*8;
                out[0] = radius[r]*dx*unit;
                out[1] = height[r]*unit;
                out[2] = radius[r]*dz*unit;
                out[3] = (32.0f*material+16.0f)/128.0f;
                out[4] = (0.5f+62.0f*(ring == 4 ? 0.55f : 0.32f))/64.0f;
                out[5] = nr*dx; out[6] = ny; out[7] = nr*dz;
            }
        }
    }
    *vertex_count = count;
    return 1;
}

int csb_v22_coin_textures(int silver, const uint8_t palette[16][3],
                          uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[2][4] = {{11, 9, 5, 0}, {15, 13, 1, 0}};
    if (silver < 0 || silver > 1 || !palette || !color || !detail ||
        capacity < CSB_V22_CHEST_TEXTURE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[silver][x/32]][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f+0.5f);
    }
    return 1;
}
