#include "csb_v22_shared_potion.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

int csb_v22_shared_potion_build(float *vertices, size_t capacity,
                                int *vertex_count)
{
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(8, 0);
    if (!asset || !vertices || !vertex_count ||
        asset->rest->indexCount > capacity / 8u) return 0;
    /* Build at native 501 height. Native 567 is one pixel shorter. */
    const float scale = (0.9f * 18.0f / 82.0f) / 1.8f;
    for (unsigned i = 0; i < asset->rest->indexCount; ++i) {
        const DM1ModernCreatureVertex *v = asset->rest->vertices + asset->rest->indices[i];
        const DM1ModernCreatureSurface *s = asset->surfaces + asset->corners[i];
        if (v->material >= 3) return 0;
        float *out = vertices + i*8u;
        out[0] = v->x*scale; out[1] = v->y*scale; out[2] = v->z*scale;
        out[3] = (32.0f*v->material + 16.0f) / 128.0f;
        out[4] = (0.5f + 62.0f*fminf(1, fmaxf(0, s->roughness))) / 64.0f;
        out[5] = v->nx; out[6] = v->ny; out[7] = v->nz;
    }
    *vertex_count = (int)asset->rest->indexCount;
    return 1;
}

/* Revolve a bounded interpretation of the native 566 potion silhouette.
 * Profile coordinates are in source pixels, measured from the base.
 * The detached pixels to the right of the source body are its shadow. */
int csb_v22_shared_round_potion_build(float *vertices, size_t capacity,
                              int *vertex_count)
{
    static const float radius[] = {
        0.0f, 3.2f, 4.7f, 5.5f, 5.9f, 6.0f, 6.0f, 5.8f,
        5.1f, 4.0f, 2.1f, 1.8f, 1.8f, 1.8f, 3.5f, 4.0f,
        3.5f, 0.0f
    };
    enum { SIDES = 24, RINGS = sizeof(radius)/sizeof(radius[0]) };
    const int count = (RINGS - 1) * SIDES * 6;
    const float unit = 0.9f / 82.0f;
    if (!vertices || !vertex_count || capacity < (size_t)count * 8u)
        return 0;
    for (int ring = 0; ring < RINGS - 1; ++ring) {
        for (int side = 0; side < SIDES; ++side) {
            static const int corners[6][2] = {
                {0,0}, {1,1}, {1,0}, {0,0}, {0,1}, {1,1}
            };
            for (int corner = 0; corner < 6; ++corner) {
                int r = ring + corners[corner][1];
                int a = side + corners[corner][0];
                float angle = 6.28318530718f * (float)a / SIDES;
                float dx = cosf(angle), dz = sinf(angle);
                int lo = r > 0 ? r - 1 : r;
                int hi = r + 1 < RINGS ? r + 1 : r;
                float slope = (radius[hi] - radius[lo]) / (float)(hi - lo);
                float scaled_slope = slope * (17.0f / 18.0f);
                float normal = 1.0f / sqrtf(1.0f + scaled_slope*scaled_slope);
                int material = ring >= 14 ? 1 : ring >= 10 ? 2 : 0;
                float *out = vertices + ((ring * SIDES + side) * 6 + corner) * 8;
                out[0] = radius[r] * dx * unit;
                out[1] = r * (18.0f / 17.0f) * unit;
                out[2] = radius[r] * dz * unit;
                out[3] = (32.0f * material + 16.0f) / 128.0f;
                out[4] = (material == 0 ? 20.5f : 30.5f) / 64.0f;
                out[5] = dx * normal;
                out[6] = -slope * (17.0f / 18.0f) * normal;
                out[7] = dz * normal;
            }
        }
    }
    *vertex_count = count;
    return 1;
}

int csb_v22_shared_potion_textures(int variant, const uint8_t palette[16][3],
                                   uint8_t *color, uint8_t *detail,
                                   size_t capacity)
{
    /* F31 native 501 uses blue, 567 uses red and 579 uses grey.
     * Native 566 is a green potion. Retain the source palette roles
     * for body, stopper and outline. */
    static const int colors[4][4] = {
        {14, 13, 3, 0}, {8, 13, 11, 0}, {13, 15, 1, 0},
        {6, 2, 7, 0}
    };
    if (variant < 0 || variant > 3 || !palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[colors[variant][x/32]][c]*255.0f/63.0f + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f + 0.5f);
    }
    return 1;
}
