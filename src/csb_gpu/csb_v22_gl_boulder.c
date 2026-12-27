#include "csb_v22_boulder.h"

#include <math.h>

typedef struct { float x, y, z; } BoulderPoint;

/* Bob coordinates are exported in native pixels with Y up. */
#include "csb_v22_boulder_mesh.inc"

int csb_v22_boulder_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(boulder_faces)/sizeof(boulder_faces[0]);
    const float unit = 0.9f/82.0f;
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        const BoulderPoint p[] = {
            boulder_points[boulder_faces[i].a],
            boulder_points[boulder_faces[i].b],
            boulder_points[boulder_faces[i].c]
        };
        float a[3] = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        float b[3] = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float n[3] = {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],
                      a[0]*b[1]-a[1]*b[0]};
        float length = sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
        if (!(length > 0) || !isfinite(length)) return 0;
        for (int c = 0; c < 3; ++c) {
            float *v = vertices + i*24u + c*8u;
            float ax = fabsf(n[0]), ay = fabsf(n[1]), az = fabsf(n[2]);
            float u = ax > ay && ax > az ? p[c].z : p[c].x;
            float t = ay >= ax && ay >= az ? p[c].z : p[c].y - 7;
            v[0] = p[c].x*unit; v[1] = p[c].y*unit; v[2] = p[c].z*unit;
            v[3] = 0.02f + 0.21f*fminf(1,fmaxf(0,(u+13)/26));
            v[4] = 0.02f + 0.96f*fminf(1,fmaxf(0,(t+13)/26));
            v[5] = n[0]/length; v[6] = n[1]/length; v[7] = n[2]/length;
        }
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

int csb_v22_boulder_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity)
{
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        /* Periodic mineral grain and broad veins in a nonmetallic stone. */
        const float tau = 6.28318530718f;
        float u = tau*x/128.0f, v = tau*y/64.0f;
        float grain = sinf(17*u+13*v)*cosf(11*u-19*v);
        float vein = sinf(3*u+2*v+0.65f*sinf(5*v-u));
        float value = 0.58f + 0.13f*vein + 0.07f*grain;
        for (int c = 0; c < 3; ++c) {
            float base = 0.65f*palette[10][c] + 0.35f*palette[12][c];
            color[i+c] = (uint8_t)(base*value*255.0f/63.0f+0.5f);
        }
        color[i+3] = 255;
        detail[i] = (uint8_t)(128 + 19*cosf(17*u+13*v)*cosf(11*u-19*v));
        detail[i+1] = (uint8_t)(128 + 19*sinf(17*u+13*v)*sinf(11*u-19*v));
        detail[i+2] = 250;
        detail[i+3] = (uint8_t)(211 + 17*grain);
    }
    return 1;
}
