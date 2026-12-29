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

/* Periodic value noise keeps the stone relief continuous at texture edges. */
static float boulder_sample(int x, int y, int period)
{
    unsigned h = (unsigned)(x % period) * 0x45d9f3bu ^
                 (unsigned)(y % period) * 0x27d4eb2du;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    return (float)(h & 65535u) / 65535.0f;
}

static float boulder_noise(float u, float v, int period)
{
    float x = u * period, y = v * period;
    int ix = (int)x, iy = (int)y;
    float a = x - ix, b = y - iy;
    a = a*a*(3.0f-2.0f*a);
    b = b*b*(3.0f-2.0f*b);
    float lo = boulder_sample(ix, iy, period)*(1-a) +
               boulder_sample(ix+1, iy, period)*a;
    float hi = boulder_sample(ix, iy+1, period)*(1-a) +
               boulder_sample(ix+1, iy+1, period)*a;
    return lo*(1-b) + hi*b;
}

static float boulder_height(float u, float v)
{
    /* Wrap coordinates before sampling, including finite differences at edges. */
    u -= floorf(u);
    v -= floorf(v);
    return 0.53f*boulder_noise(u, v, 4) + 0.30f*boulder_noise(u, v, 11) +
           0.17f*boulder_noise(u, v, 23);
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
        float u = (float)x/128.0f, v = (float)y/64.0f;
        float h = boulder_height(u, v);
        float dx = boulder_height(u+1.0f/128.0f, v) -
                   boulder_height(u-1.0f/128.0f, v);
        float dy = boulder_height(u, v+1.0f/64.0f) -
                   boulder_height(u, v-1.0f/64.0f);
        float nx = -2.0f*dx, ny = -2.0f*dy;
        float inv = 1.0f/sqrtf(1.0f+nx*nx+ny*ny);
        /* ReDMCSB DUNVIEW.C F0115:4927-4935 selects the floor graphic.
         * F0133 masks ink 10. F31 G575 uses inks 0, 1, 2 and 13.
         * The continuous relief is inferred from this neutral stone palette. */
        for (int c = 0; c < 3; ++c) {
            float base = (1.0f-h)*palette[1][c] + h*palette[13][c];
            color[i+c] = (uint8_t)(base*255.0f/63.0f+0.5f);
        }
        color[i+3] = 255;
        detail[i] = (uint8_t)(127.5f*(1+nx*inv)+0.5f);
        detail[i+1] = (uint8_t)(127.5f*(1+ny*inv)+0.5f);
        detail[i+2] = (uint8_t)(127.5f*(1+inv)+0.5f);
        detail[i+3] = (uint8_t)(192+28*h);
    }
    return 1;
}
