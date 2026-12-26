#include "csb_v22_shared_gem.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

int csb_v22_shared_gem_build(int subtype, float *vertices, size_t capacity,
                             int *vertex_count)
{
    static const int heights[3] = {8, 8, 13};
    if (subtype < 26 || subtype > 28 || !vertices || !vertex_count) return 0;
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, subtype);
    if (!asset || asset->rest->indexCount > capacity / 8u) return 0;
    float scale = (0.9f * heights[subtype-26] / 82.0f) / 1.8f;
    for (unsigned i = 0; i < asset->rest->indexCount; ++i) {
        const DM1ModernCreatureVertex *v = asset->rest->vertices + asset->rest->indices[i];
        const DM1ModernCreatureSurface *s = asset->surfaces + asset->corners[i];
        float *out = vertices + i*8u;
        out[0] = v->x*scale; out[1] = v->y*scale; out[2] = v->z*scale;
        out[3] = 0.5f; /* The palette is selected by gem identity. */
        out[4] = (0.5f + 62.0f*fminf(1, fmaxf(0, s->roughness))) / 64.0f;
        out[5] = v->nx; out[6] = v->ny; out[7] = v->nz;
    }
    *vertex_count = (int)asset->rest->indexCount;
    return 1;
}

int csb_v22_shared_gem_textures(int subtype, const uint8_t palette[16][3],
                                uint8_t *color, uint8_t *detail,
                                size_t capacity)
{
    /* F31 G0237 identifies the three colors. Select their closest active
     * palette entry to the reviewed shared material in linear RGB. */
    if (subtype < 26 || subtype > 28 || !palette || !color || !detail ||
        capacity < CSB_V22_CHEST_TEXTURE_BYTES) return 0;
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, subtype);
    if (!asset) return 0;
    const float *target = asset->materials[0].baseColor;
    int nearest = 0;
    float best = INFINITY;
    for (int i = 0; i < 16; ++i) {
        float error = 0;
        for (int c = 0; c < 3; ++c) {
            if (palette[i][c] > 63) return 0;
            float s = palette[i][c] / 63.0f;
            float linear = s <= 0.04045f ? s/12.92f : powf((s+0.055f)/1.055f, 2.4f);
            float d = linear-target[c];
            error += d*d;
        }
        if (error < best) { best = error; nearest = i; }
    }
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        for (int c = 0; c < 3; ++c) color[i+c] = (uint8_t)(palette[nearest][c]*255.0f/63.0f + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f + 0.5f);
    }
    return 1;
}
