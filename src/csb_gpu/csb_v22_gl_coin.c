#include "csb_v22_coin.h"

#include "dm1_modern_item_mesh.h"
#include <math.h>

typedef struct { float x, y, z; } Point;
#include "csb_v22_coin_stamp_mesh.inc"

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

/* G0237:214–216 identifies the three G045 dies. G0209:1428,1507
 * selects G503 for Sar/Gor and G582 for silver. Both span eight
 * columns after excluding transparent padding and cast shadow. */
int csb_v22_f31_coin_build(int subtype, float *vertices, size_t capacity,
                           int *vertex_count)
{
    if (!vertices || !vertex_count || subtype < 6 || subtype > 8) return 0;
    /* DM1 adds milling and a concentric die ring to the common radial
     * profile above. Keep the profile builder independent of this import. */
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, subtype);
    if (!asset) return 0;
    const DM1ModernCreatureMesh *mesh = asset->rest;
    const int variant = subtype-6;
    enum { FACES = sizeof(coin_stamp_faces)/sizeof(coin_stamp_faces[0]) };
    int count = (int)mesh->indexCount;
    for (int i = 0; i < FACES; ++i)
        if (coin_stamp_faces[i].material == variant) count += 3;
    if (capacity < (size_t)count*8u) return 0;
    const float unit = (0.9f/82.0f)*0.8f;
    const float scale = unit*10.0f/1.8f;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
        float *v = vertices + i*8;
        v[0] = p->x*scale; v[1] = p->y*scale; v[2] = p->z*scale;
        v[3] = (p->material+0.5f)*0.25f;
        v[4] = (0.5f+62.0f*asset->materials[p->material].roughness)/64.0f;
        v[5] = p->nx; v[6] = p->ny; v[7] = p->nz;
    }
    int n = (int)mesh->indexCount;
    for (int i = 0; i < FACES; ++i) {
        if (coin_stamp_faces[i].material != variant) continue;
        Point p[] = {coin_stamp_points[coin_stamp_faces[i].a],
                     coin_stamp_points[coin_stamp_faces[i].b],
                     coin_stamp_points[coin_stamp_faces[i].c]};
        Point a = {p[1].x-p[0].x, p[1].y-p[0].y, p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x, p[2].y-p[0].y, p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        for (int j = 0; j < 3; ++j) {
            float *v = vertices + n++*8;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            v[3] = 0.875f; v[4] = 0.38f;
            v[5] = x*inv; v[6] = y*inv; v[7] = z*inv;
        }
    }
    *vertex_count = n;
    return n == count;
}

int csb_v22_coin_textures(int silver, const uint8_t palette[16][3],
                          uint8_t *color, uint8_t *detail, size_t capacity)
{
    static const int colors[2][4] = {{11, 9, 5, 8}, {15, 13, 2, 1}};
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
