#include "csb_v22_shared_food.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

int csb_v22_shared_food_build(int subtype, float *vertices, size_t capacity,
                              int *vertex_count)
{
    static const int height[8] = {13,10,16,15,24,23,11,10};
    if (subtype < 29 || subtype > 36 || !vertices || !vertex_count) return 0;
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, subtype);
    if (!asset || asset->rest->indexCount > capacity / 8u ||
        asset->materialCount > 4) return 0;
    float scale = (0.9f * height[subtype-29] / 82.0f) / 1.8f;
    for (unsigned i = 0; i < asset->rest->indexCount; ++i) {
        const DM1ModernCreatureVertex *v = asset->rest->vertices + asset->rest->indices[i];
        const DM1ModernCreatureSurface *s = asset->surfaces + asset->corners[i];
        float *out = vertices + i*8u;
        if (v->material >= 4) return 0;
        float luma = fminf(1, fmaxf(0, 0.2126f*s->baseColor[0] +
            0.7152f*s->baseColor[1] + 0.0722f*s->baseColor[2]));
        out[0] = v->x*scale; out[1] = v->y*scale; out[2] = v->z*scale;
        out[3] = (32.0f*v->material + 0.5f + 30.0f*luma) / 128.0f;
        out[4] = (0.5f + 62.0f*fminf(1, fmaxf(0, s->roughness))) / 64.0f;
        out[5] = v->nx; out[6] = v->ny; out[7] = v->nz;
    }
    *vertex_count = (int)asset->rest->indexCount;
    return 1;
}

int csb_v22_shared_food_textures(int subtype, const uint8_t palette[16][3],
                                 uint8_t *color, uint8_t *detail,
                                 size_t capacity)
{
    if (subtype < 29 || subtype > 36 || !palette || !color || !detail ||
        capacity < CSB_V22_CHEST_TEXTURE_BYTES) return 0;
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, subtype);
    if (!asset || asset->materialCount > 4) return 0;
    int nearest[4] = {0};
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c) if (palette[i][c] > 63) return 0;
    for (unsigned m = 0; m < asset->materialCount; ++m) {
        float best = INFINITY;
        for (int i = 0; i < 16; ++i) {
            float error = 0;
            for (int c = 0; c < 3; ++c) {
                float s = palette[i][c] / 63.0f;
                float linear = s <= 0.04045f ? s/12.92f : powf((s+0.055f)/1.055f, 2.4f);
                float d = linear-asset->materials[m].baseColor[c];
                error += d*d;
            }
            if (error < best) { best = error; nearest[m] = i; }
        }
    }
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        size_t i = ((size_t)y*128u+x)*4u;
        int material = x / 32;
        float shade = 0.72f + 0.28f*(float)(x % 32)/31.0f;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)(palette[nearest[material]][c]*255.0f/63.0f*shade + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128; detail[i+2] = 255;
        detail[i+3] = (uint8_t)(y*255.0f/63.0f + 0.5f);
    }
    return 1;
}
