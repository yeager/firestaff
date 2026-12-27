#include "csb_v22_shared_scroll.h"

#include <math.h>

static void scroll_vertex(float *out, float x, float y, float z,
                          float nx, float ny, float nz, int material,
                          float roughness)
{
    out[0] = x; out[1] = y; out[2] = z;
    out[3] = (32.0f * material + 16.0f) / 128.0f;
    out[4] = (0.5f + 62.0f * roughness) / 64.0f;
    out[5] = nx; out[6] = ny; out[7] = nz;
}

int csb_v22_shared_scroll_build(float *vertices, size_t capacity,
                                 int *vertex_count)
{
    /* The F31 39x8 scroll has a narrow rolled body and a dark binding
     * near its left end. Coordinates are expressed in source pixels. */
    static const float x[] = {-19.5f,-18.5f,-16.0f,-13.0f,-11.0f,
                               -8.0f,0.0f,8.0f,15.0f,18.5f,19.5f};
    static const float radius[] = {2.8f,3.2f,3.1f,2.9f,3.2f,
                                     3.1f,3.0f,3.1f,3.0f,3.2f,2.8f};
    enum { SIDES = 24, RINGS = sizeof(x)/sizeof(x[0]), CAP_RINGS = 4 };
    const int count = ((RINGS-1) + 2*CAP_RINGS) * SIDES * 6;
    const float unit = 0.9f / 82.0f;
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)count * 8u) return 0;
    for (int ring = 0; ring < RINGS-1; ++ring) {
        for (int side = 0; side < SIDES; ++side) {
            static const int corners[6][2] = {
                {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
            };
            for (int c = 0; c < 6; ++c) {
                int r = ring + corners[c][0];
                int a = side + corners[c][1];
                float angle = 6.28318530718f * a / SIDES;
                float ny = cosf(angle), nz = sinf(angle);
                int material = ring == 3 || ring == 4 ? 2 : 0;
                scroll_vertex(vertices + n++*8, x[r]*unit,
                    (3.2f + radius[r]*ny)*unit, radius[r]*nz*unit,
                    0, ny, nz, material, material == 2 ? 0.64f : 0.82f);
            }
        }
    }
    /* Concentric paper layers make the rolled ends readable in 3D. */
    for (int end = 0; end < 2; ++end) {
        for (int ring = 0; ring < CAP_RINGS; ++ring) {
            for (int side = 0; side < SIDES; ++side) {
                static const int corners[6][2] = {
                    {0,0},{1,0},{1,1},{0,0},{1,1},{0,1}
                };
                for (int c = 0; c < 6; ++c) {
                    int k = end ? c : 5-c;
                    int r = ring + corners[k][0];
                    int a = side + corners[k][1];
                    float angle = 6.28318530718f * a / SIDES;
                    float rad = 2.8f * r / CAP_RINGS;
                    scroll_vertex(vertices + n++*8, x[end ? RINGS-1 : 0]*unit,
                        (3.2f + rad*cosf(angle))*unit, rad*sinf(angle)*unit,
                        end ? 1.0f : -1.0f, 0, 0, ring == 1 ? 2 : 1, 0.85f);
                }
            }
        }
    }
    *vertex_count = n;
    return n == count;
}

int csb_v22_shared_scroll_textures(const uint8_t palette[16][3],
                                    uint8_t *color, uint8_t *detail,
                                    size_t capacity)
{
    static const int colors[4] = {15, 13, 5, 0};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y * 128u + x) * 4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[x/32]][c]*255.0f/63.0f + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f + 0.5f);
    }
    return 1;
}
