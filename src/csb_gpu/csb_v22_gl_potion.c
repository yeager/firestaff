#include "csb_v22_shared_potion.h"

#include <math.h>

int csb_v22_shared_potion_build(float *vertices, size_t capacity,
                                int *vertex_count)
{
    /* F31 G0209 bitmap 501 is 16 by 18 pixels. Its rightmost
     * detached pixels are the projected shadow. Revolve the bottle body,
     * neck and stopper rather than relying on an optional DM1 import. */
    static const float radius[] = {
        0.0f,2.4f,3.8f,4.7f,5.3f,5.7f,6.0f,6.0f,6.0f,6.0f,6.0f,
        5.9f,5.5f,4.7f,3.3f,2.0f,1.8f,1.8f,1.8f,2.8f,3.0f,2.7f,0.0f
    };
    enum { SIDES = 32, RINGS = sizeof(radius)/sizeof(radius[0]),
           COUNT = (RINGS-1)*SIDES*6 };
    const float unit = 0.9f/82.0f, step = 18.0f/(RINGS-1);
    if (!vertices || !vertex_count || capacity < (size_t)COUNT*8u) return 0;
    for (int ring = 0; ring < RINGS-1; ++ring)
        for (int side = 0; side < SIDES; ++side) {
            static const int corners[6][2] = {
                {0,0},{1,1},{1,0},{0,0},{0,1},{1,1}
            };
            for (int corner = 0; corner < 6; ++corner) {
                int r = ring+corners[corner][1], a = side+corners[corner][0];
                int lo = r ? r-1 : r, hi = r+1 < RINGS ? r+1 : r;
                float angle = 6.28318530718f*a/SIDES;
                float dx = cosf(angle), dz = sinf(angle);
                float slope = (radius[hi]-radius[lo])/((hi-lo)*step);
                float inv = 1.0f/sqrtf(1.0f+slope*slope);
                int material = ring >= 19 ? 1 : ring >= 15 ? 2 : 0;
                float *out = vertices + ((ring*SIDES+side)*6+corner)*8;
                out[0] = radius[r]*dx*unit; out[1] = r*step*unit;
                out[2] = radius[r]*dz*unit;
                out[3] = (32.0f*material+16.0f)/128.0f;
                out[4] = (material == 0 ? 20.5f : 30.5f)/64.0f;
                out[5] = dx*inv; out[6] = -slope*inv; out[7] = dz*inv;
            }
        }
    *vertex_count = COUNT;
    return 1;
}

/* ReDMCSB DUNGEON.C G0237:83-88,99-102 and DUNVIEW.C G0209:1491-1492
 * select G566 and G567. Both have sixteen visible rows after removing
 * the top padding from G566 and the projected shadows from both. */
typedef struct { float x, y, z; } Point;
#include "csb_v22_round_potion_mesh.inc"

#include "csb_v22_round_potion_far_mesh.inc"

static int round_bottle_build(int distant, float *vertices, size_t capacity,
                              int *vertex_count)
{
    size_t faces = distant ? sizeof(round_potion_far_faces)/sizeof(round_potion_far_faces[0])
                           : sizeof(round_potion_faces)/sizeof(round_potion_faces[0]);
    const Point *points = distant ? round_potion_far_points : round_potion_points;
    if (!vertices || !vertex_count || capacity < faces*24u) return 0;
    const float unit = 0.9f/82;
    for (size_t i = 0; i < faces; ++i) {
        unsigned a0, a1, a2, band;
        if (distant) {
            a0 = round_potion_far_faces[i].a;
            a1 = round_potion_far_faces[i].b;
            a2 = round_potion_far_faces[i].c;
            band = round_potion_far_faces[i].material;
        } else {
            a0 = round_potion_faces[i].a;
            a1 = round_potion_faces[i].b;
            a2 = round_potion_faces[i].c;
            band = round_potion_faces[i].material;
        }
        Point p[] = {points[a0], points[a1], points[a2]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float len = sqrtf(x*x+y*y+z*z);
        if (!(len > 0) || !isfinite(len)) return 0;
        for (int j = 0; j < 3; ++j) {
            float *v = vertices + i*24u + j*8u;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            v[3] = (band+0.5f)/8;
            v[4] = 0.5f;
            v[5] = x/len; v[6] = y/len; v[7] = z/len;
        }
    }
    *vertex_count = (int)faces*3;
    return 1;
}

int csb_v22_shared_round_potion_build(float *vertices, size_t capacity,
                                      int *vertex_count)
{
    return round_bottle_build(0, vertices, capacity, vertex_count);
}

int csb_v22_distant_round_potion_build(float *vertices, size_t capacity,
                                       int *vertex_count)
{
    return round_bottle_build(1, vertices, capacity, vertex_count);
}

int csb_v22_shared_potion_textures(int variant, const uint8_t palette[16][3],
                                   uint8_t *color, uint8_t *detail,
                                   size_t capacity)
{
    /* The long flasks use four bands. Round bottles have a separate
     * shoulder reflection, edge, foot and four closure colours. */
    static const int colors[4][8] = {
        {14, 3, 15, 13}, {8, 11, 5, 3, 1, 2, 13, 15},
        {13, 3, 15, 13}, {6, 7, 1, 12, 1, 2, 13, 15}
    };
    static const uint8_t roughness[8] = {43,29,53,62,126,91,49,32};
    int round = variant == 1 || variant == 3;
    if (variant < 0 || variant > 3 || !palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int band = x/(round ? 16 : 32);
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[variant][band]][c]*255.0f/63.0f + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = round ? roughness[band] : (uint8_t)(y*255.0f/63.0f + 0.5f);
    }
    return 1;
}
