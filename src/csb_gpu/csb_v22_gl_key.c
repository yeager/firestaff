#include "csb_v22_key.h"

#include <math.h>

static void key_vertex(float *v, float x, float y, float z,
                       float nx, float ny, float nz, int material)
{
    const float unit = 0.9f/82.0f;
    v[0] = x*unit; v[1] = y*unit; v[2] = z*unit;
    v[3] = (32.0f*material+16.0f)/128.0f;
    v[4] = (0.5f+62.0f*0.35f)/64.0f;
    v[5] = nx; v[6] = ny; v[7] = nz;
}

int csb_v22_key_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 517 and 561 show a bow, shaft and two teeth. The keys lie
     * horizontally on the floor. The bow has a bevel on both faces. */
    static const float r[] = {1.15f,1.35f,1.9f,2.1f,2.1f,1.9f,1.35f,1.15f,1.15f};
    static const float h[] = {0.25f,0.5f,0.5f,0.3f,-0.3f,-0.5f,-0.5f,-0.25f,0.25f};
    enum { SIDES = 24, RINGS = sizeof(r)/sizeof(r[0]), BOXES = 3 };
    const int count = (RINGS-1)*SIDES*6 + BOXES*36;
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)count*8u) return 0;
    for (int ring = 0; ring < RINGS-1; ++ring) {
        float dr = r[ring+1]-r[ring], dy = h[ring+1]-h[ring];
        float inv = 1.0f/sqrtf(dr*dr+dy*dy);
        for (int side = 0; side < SIDES; ++side) {
            static const int corners[6][2] = {
                {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
            };
            for (int c = 0; c < 6; ++c) {
                int k = ring+corners[c][0], a = side+corners[c][1];
                float angle = 6.28318530718f*a/SIDES;
                float dx = cosf(angle), dz = sinf(angle);
                key_vertex(vertices+n++*8, -5.8f+r[k]*dx, 0.5f+h[k],
                    r[k]*dz, -dy*inv*dx, dr*inv, -dy*inv*dz, ring == 3 ? 2 : 0);
            }
        }
    }
    /* Boxes join the bow to the shaft and form the two short teeth. */
    static const float boxes[BOXES][6] = {
        {-4.2f, 6.7f, 0.2f, 0.8f, -0.5f, 0.5f},
        {2.1f, 3.2f, 0.2f, 0.8f, 0.4f, 1.8f},
        {5.2f, 6.6f, 0.2f, 0.8f, 0.4f, 1.8f}
    };
    static const int faces[6][4] = {
        {0,2,3,1},{4,5,7,6},{0,1,5,4},
        {2,6,7,3},{0,4,6,2},{1,3,7,5}
    };
    static const float normals[6][3] = {
        {0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{-1,0,0},{1,0,0}
    };
    static const int tri[6] = {0,1,2,0,2,3};
    for (int b = 0; b < BOXES; ++b) for (int f = 0; f < 6; ++f)
        for (int c = 0; c < 6; ++c) {
            int k = faces[f][tri[c]];
            key_vertex(vertices+n++*8, boxes[b][(k&1) ? 1 : 0],
                boxes[b][(k&2) ? 3 : 2], boxes[b][(k&4) ? 5 : 4],
                normals[f][0], normals[f][1], normals[f][2], 0);
        }
    *vertex_count = n;
    return n == count;
}

int csb_v22_key_textures(int gold, const uint8_t palette[16][3],
                         uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[2][4] = {{13,15,1,0},{11,9,5,0}};
    if (gold < 0 || gold > 1 || !palette || !color || !detail ||
        capacity < CSB_V22_CHEST_TEXTURE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[gold][x/32]][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f+0.5f);
    }
    return 1;
}
