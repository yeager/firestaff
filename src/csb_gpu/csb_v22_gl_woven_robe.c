#include "csb_v22_woven_robe.h"

#include <math.h>

typedef struct { float x, y, z; } RobePoint;

/* Bob coordinates are exported in native pixels with Y up.
 * ReDMCSB G0237 and G0209 select G523 for C06 cloth subtypes. */
#include "csb_v22_woven_robe_mesh.inc"

int csb_v22_woven_robe_build(float *vertices, size_t capacity, int *vertex_count)
{
    size_t faces = sizeof(woven_robe_faces)/sizeof(woven_robe_faces[0]);
    const float unit = 0.9f/82.0f;
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        const RobePoint p[] = {
            woven_robe_points[woven_robe_faces[i].a],
            woven_robe_points[woven_robe_faces[i].b],
            woven_robe_points[woven_robe_faces[i].c]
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
            float t = ay >= ax && ay >= az ? p[c].z : p[c].y - 2;
            v[0] = p[c].x*unit; v[1] = p[c].y*unit; v[2] = p[c].z*unit;
            v[3] = (woven_robe_faces[i].material + 0.08f +
                    0.84f*fminf(1,fmaxf(0,(u+30)/60))) / 4;
            v[4] = 0.02f + 0.96f*fminf(1,fmaxf(0,(t+12)/24));
            v[5] = n[0]/length; v[6] = n[1]/length; v[7] = n[2]/length;
        }
    }
    *vertex_count = (int)(faces*3u);
    return 1;
}

static int robe_textures(int blue, const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity)
{
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int trim = x >= 32;
        float warp = sinf(x*2.7f), weft = sinf(y*2.7f);
        float thread = warp*weft;
        for (int c = 0; c < 3; ++c) {
            float value = blue ? (trim ? palette[4][c] : palette[14][c]) :
                (trim ? 0.75f*palette[15][c]+0.25f*palette[10][c] :
                 0.45f*palette[15][c]+0.55f*palette[13][c]);
            color[i+c] = (uint8_t)(value*(0.93f+0.045f*thread)*255.0f/63.0f+0.5f);
        }
        color[i+3] = 255;
        detail[i] = (uint8_t)(128 + 9*cosf(x*2.7f)*weft);
        detail[i+1] = (uint8_t)(128 + 9*warp*cosf(y*2.7f));
        detail[i+2] = 254;
        detail[i+3] = (uint8_t)(202 + 8*thread);
    }
    return 1;
}

int csb_v22_woven_robe_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity)
{
    return robe_textures(0, palette, color, detail, capacity);
}

int csb_v22_blue_robe_textures(const uint8_t palette[16][3],
    uint8_t *color, uint8_t *detail, size_t capacity)
{
    return robe_textures(1, palette, color, detail, capacity);
}
