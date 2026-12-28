#include "csb_v22_amulet.h"
#include "csb_v22_shared_gem.h"

#include <math.h>

int csb_v22_amulet_build(float *vertices, size_t capacity, int *vertex_count)
{
    /* F31 514 shows an elongated chain and a red pendant. Interlocking
     * links interpret the small source outline. The pendant reuses the
     * reviewed faceted gem geometry. */
    enum { LINKS = 24, MAJOR = 8, MINOR = 4, CHAIN = LINKS*MAJOR*MINOR*6 };
    const float unit = 0.9f/82.0f;
    int gem_count = 0;
    if (!vertices || !vertex_count || capacity < (CHAIN+912u)*8u ||
        !csb_v22_shared_gem_build(26, vertices + CHAIN*8u,
                                 capacity - CHAIN*8u, &gem_count) ||
        gem_count != 912) return 0;
    int n = 0;
    static const int corners[6][2] = {
        {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
    };
    for (int link = 0; link < LINKS; ++link) {
        float t = 6.28318530718f*link/LINKS;
        float cx = 13.8f*cosf(t), cz = 3.8f*sinf(t);
        float tx = -13.8f*sinf(t), tz = 3.8f*cosf(t);
        float inv = 1.0f/sqrtf(tx*tx+tz*tz);
        tx *= inv; tz *= inv;
        float sx = -tz, sz = tx;
        float tilt = (link & 1) ? 0.65f : -0.65f;
        float ct = cosf(tilt), st = sinf(tilt);
        for (int a = 0; a < MAJOR; ++a) for (int b = 0; b < MINOR; ++b)
            for (int c = 0; c < 6; ++c) {
                float u = 6.28318530718f*(a+corners[c][0])/MAJOR;
                float v = 6.28318530718f*(b+corners[c][1])/MINOR;
                float du = cosf(u), dv = sinf(u);
                float cv = cosf(v), sv = sinf(v);
                float along = (1.45f+0.28f*cv)*du;
                float across = (0.85f+0.28f*cv)*dv;
                float rise = 0.28f*sv;
                float across_xz = across*ct-rise*st;
                float across_y = across*st+rise*ct;
                /* The link has an elliptical centreline. The circular-torus
                 * normal is not perpendicular to its surface tangents. */
                float inv_a = 1.0f/(1.45f+0.28f*cv);
                float inv_b = 1.0f/(0.85f+0.28f*cv);
                float normal_t = cv*du*inv_a;
                float normal_across = cv*dv*inv_b;
                float normal_rise = sv*(du*du*inv_a+dv*dv*inv_b);
                float normal_xz = normal_across*ct-normal_rise*st;
                float normal_y = normal_across*st+normal_rise*ct;
                float nx = tx*normal_t+sx*normal_xz;
                float nz = tz*normal_t+sz*normal_xz;
                float invn = 1.0f/sqrtf(nx*nx+normal_y*normal_y+nz*nz);
                float *out = vertices + n++*8;
                out[0] = (cx+tx*along+sx*across_xz)*unit;
                out[1] = (1.1f+across_y)*unit;
                out[2] = (cz+tz*along+sz*across_xz)*unit;
                out[3] = 0.25f; out[4] = 0.33f;
                out[5] = nx*invn; out[6] = normal_y*invn; out[7] = nz*invn;
            }
    }
    /* Lay the shared gem flat, with its lowest point on the floor. */
    float min_y = 0;
    for (int i = 0; i < gem_count; ++i)
        min_y = fminf(min_y, vertices[(CHAIN+i)*8+2]*0.45f);
    for (int i = 0; i < gem_count; ++i) {
        float *v = vertices+(CHAIN+i)*8;
        float y = v[1], z = v[2], ny = v[6], nz = v[7];
        v[0] *= 0.45f;
        v[1] = z*0.45f-min_y+0.3f*unit;
        v[2] = -y*0.45f+6.0f*unit;
        v[3] = 0.75f;
        v[6] = nz; v[7] = -ny;
    }
    *vertex_count = CHAIN+gem_count;
    return n == CHAIN;
}

int csb_v22_amulet_textures(const uint8_t palette[16][3],
                           uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[4] = {5, 11, 3, 8};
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
