#include "csb_v22_waterskin.h"

#include <math.h>

static void skin_vertex(float *v, float x, float y, float z,
                        float nx, float ny, float nz, int material)
{
    const float unit = 0.9f/82.0f;
    v[0] = x*unit; v[1] = y*unit; v[2] = z*unit;
    v[3] = (32.0f*material+16.0f)/128.0f;
    v[4] = (0.5f+62.0f*(material == 2 ? 0.35f : 0.78f))/64.0f;
    v[5] = nx; v[6] = ny; v[7] = nz;
}

int csb_v22_waterskin_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 graphic 505 shows a leather body, a closure and an outer strap.
     * Dimensions are an interpretation of its 40x13 source silhouette. */
    enum { LAT = 16, SIDE = 32, STRAP = 48, CAP = 24 };
    const int count = LAT*SIDE*6 + STRAP*6 + CAP*9;
    int n = 0;
    if (!vertices || !vertex_count || capacity < (size_t)count*8u) return 0;
    static const int corners[6][2] = {
        {0,0},{1,0},{1,1},{0,0},{1,1},{0,1}
    };
    for (int lat = 0; lat < LAT; ++lat) for (int side = 0; side < SIDE; ++side)
        for (int c = 0; c < 6; ++c) {
            float a = -1.57079632679f + 3.14159265359f*(lat+corners[c][0])/LAT;
            float b = 6.28318530718f*(side+corners[c][1])/SIDE;
            float dx = cosf(a)*cosf(b), dy = sinf(a), dz = cosf(a)*sinf(b);
            float nx = dx/13.0f, ny = dy/4.0f, nz = dz/6.0f;
            float inv = 1.0f/sqrtf(nx*nx+ny*ny+nz*nz);
            skin_vertex(vertices+n++*8, -2+13*dx, 4+4*dy, 6*dz,
                        nx*inv, ny*inv, nz*inv, lat == 7 ? 1 : 0);
        }
    /* A narrow leather strap follows the perimeter on the floor. */
    for (int side = 0; side < STRAP; ++side)
        for (int c = 0; c < 6; ++c) {
            float a = 6.28318530718f*(side+corners[c][0])/STRAP;
            float d = corners[c][1] ? 0.45f : -0.45f;
            skin_vertex(vertices+n++*8, (19+d)*cosf(a), 0.35f,
                        (8+d)*sinf(a), 0, 1, 0, 1);
        }
    /* The closure projects from the narrow end of the pouch. */
    for (int side = 0; side < CAP; ++side) for (int c = 0; c < 6; ++c) {
        static const int cap_corners[6][2] = {
            {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
        };
        float a = 6.28318530718f*(side+cap_corners[c][1])/CAP;
        float dy = cosf(a), dz = sinf(a);
        skin_vertex(vertices+n++*8, 10.0f+5.0f*cap_corners[c][0],
                    4+1.6f*dy, 1.6f*dz, 0, dy, dz, 2);
    }
    for (int side = 0; side < CAP; ++side) {
        skin_vertex(vertices+n++*8, 15, 4, 0, 1, 0, 0, 2);
        for (int corner = 0; corner < 2; ++corner) {
            float a = 6.28318530718f*(side + corner)/CAP;
            skin_vertex(vertices+n++*8, 15, 4+1.6f*cosf(a),
                        1.6f*sinf(a), 1, 0, 0, 2);
        }
    }
    *vertex_count = n;
    return n == count;
}

int csb_v22_waterskin_textures(const uint8_t palette[16][3],
                              uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[4] = {5, 3, 12, 0};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[x/32]][c]*255.0f/63.0f+0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f+0.5f);
    }
    return 1;
}
