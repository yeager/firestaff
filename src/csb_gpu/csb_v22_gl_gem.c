#include "csb_v22_shared_gem.h"

#include <math.h>

typedef struct { float x, y, z; } Point;
#include "csb_v22_gem_mesh.inc"

/* ReDMCSB DUNGEON.C G0237:234-236 and DUNVIEW.C G0209:1427,1484-1485,
 * F0115:4927-4933 select G502, G559 and G560. Both F31 editions show
 * the same 11 by 8 cut with the table offset to the left. */
int csb_v22_shared_gem_build(int subtype, float *vertices, size_t capacity,
                             int *vertex_count)
{
    size_t faces = sizeof(gem_faces)/sizeof(gem_faces[0]);
    if (subtype < 26 || subtype > 28 || !vertices || !vertex_count ||
        capacity < faces*24u) return 0;
    const float unit = 0.9f/82;
    for (size_t i = 0; i < faces; ++i) {
        Point p[] = {gem_points[gem_faces[i].a], gem_points[gem_faces[i].b],
                     gem_points[gem_faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float length = sqrtf(x*x+y*y+z*z);
        if (!(length > 0) || !isfinite(length)) return 0;
        for (int j = 0; j < 3; ++j) {
            float *v = vertices + i*24u + j*8u;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            v[3] = (gem_faces[i].material+0.5f)/4;
            v[4] = 0.5f;
            v[5] = x/length; v[6] = y/length; v[7] = z/length;
        }
    }
    *vertex_count = (int)faces*3;
    return 1;
}

int csb_v22_shared_gem_textures(int subtype, const uint8_t palette[16][3],
                                uint8_t *color, uint8_t *detail,
                                size_t capacity)
{
    /* Body, reflection, lower facets and bottom edge in G502/559/560. */
    static const int pigments[3][4] = {{4,15,14,12},{8,11,5,12},{7,15,6,12}};
    static const uint8_t roughness[4] = {41,28,47,56};
    if (subtype < 26 || subtype > 28 || !palette || !color || !detail ||
        capacity < CSB_V22_CHEST_TEXTURE_BYTES) return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int band = x/32, index = pigments[subtype-26][band];
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[index][c]*255.0f/63.0f + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = roughness[band];
    }
    return 1;
}
