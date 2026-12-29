#include "csb_v22_shared_chest.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

int csb_v22_shared_chest_build(int mirror, float *vertices, size_t capacity,
                               int *vertex_count)
{
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(9, 0);
    if (!asset || !vertices || !vertex_count || (mirror != 0 && mirror != 1) ||
        asset->rest->indexCount > capacity / 8u) return 0;
    const DM1ModernCreatureMesh *mesh = asset->rest;
    /* F31 native bitmap 498 measures 47 by 27. The shared chest is
     * normalized to 1.8 units high and the Mummy reference is 82 rows. */
    const float scale = (0.9f * 27.0f / 82.0f) / 1.8f;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        unsigned corner = !mirror || i % 3u == 0 ? i :
                          i % 3u == 1u ? i + 1u : i - 1u;
        const DM1ModernCreatureVertex *v = mesh->vertices + mesh->indices[corner];
        const DM1ModernCreatureSurface *s = asset->surfaces + asset->corners[corner];
        float *out = vertices + i * 8u;
        float luminance = fminf(1, fmaxf(0, 0.2126f*s->baseColor[0] +
            0.7152f*s->baseColor[1] + 0.0722f*s->baseColor[2]));
        out[0] = (mirror ? -v->x : v->x) * scale;
        out[1] = v->y * scale;
        out[2] = v->z * scale;
        /* The shared asset stores linear color. Lift its dark wood values
         * into the F31 brown range before sampling the CSB palette ramp. */
        float value = sqrtf(luminance);
        float roughness = 0.72f - 0.37f*fminf(1, fmaxf(0, (value-0.50f)*4.0f));
        out[3] = (0.5f + 126.0f*value) / 128.0f;
        out[4] = (0.5f + 62.0f*roughness) / 64.0f;
        out[5] = mirror ? -v->nx : v->nx;
        out[6] = v->ny;
        out[7] = v->nz;
    }
    *vertex_count = (int)mesh->indexCount;
    return 1;
}

int csb_v22_shared_chest_textures(const uint8_t palette[16][3],
                                  uint8_t *color, uint8_t *detail,
                                  size_t capacity)
{
    static const int stops[5] = {0, 3, 5, 11, 15};
    if (!palette || !color || !detail || capacity < CSB_V22_CHEST_TEXTURE_BYTES)
        return 0;
    for (int i = 0; i < 16; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    for (int y = 0; y < 64; ++y) for (int x = 0; x < 128; ++x) {
        float position = (float)x * 4.0f / 127.0f;
        int segment = (int)position;
        if (segment > 3) segment = 3;
        float fraction = position - segment;
        size_t i = ((size_t)y * 128u + x) * 4u;
        for (int c = 0; c < 3; ++c)
            color[i+c] = (uint8_t)((palette[stops[segment]][c] * (1-fraction) +
                palette[stops[segment+1]][c] * fraction) * (255.0f/63.0f) + 0.5f);
        color[i+3] = 255;
        detail[i] = detail[i+1] = 128;
        detail[i+2] = 255;
        detail[i+3] = (uint8_t)((float)y * 255.0f / 63.0f + 0.5f);
    }
    return 1;
}

typedef struct { float x, y, z; } Point;
#include "csb_v22_chest_far_mesh.inc"

int csb_v22_distant_chest_build(int mirror, float *vertices, size_t capacity,
                                int *vertex_count)
{
    /* Match the lifted wood and gold ramp of the close mesh. */
    static const float uv[][2] = {{0.36f,0.71f}, {0.10f,0.71f},
                                  {0.71f,0.42f}, {0.89f,0.36f}};
    size_t faces = sizeof(chest_far_faces)/sizeof(chest_far_faces[0]);
    if (!vertices || !vertex_count || (mirror != 0 && mirror != 1) ||
        capacity < faces*24u) return 0;
    for (size_t i = 0; i < faces; ++i) {
        Point p[] = {chest_far_points[chest_far_faces[i].a],
                     chest_far_points[chest_far_faces[i].b],
                     chest_far_points[chest_far_faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float length = sqrtf(x*x+y*y+z*z);
        if (!(length > 0) || !isfinite(length)) return 0;
        const float *sample = uv[chest_far_faces[i].material];
        for (int j = 0; j < 3; ++j) {
            float *v = vertices + i*24u + j*8u;
            Point q = p[mirror && j ? 3-j : j];
            v[0] = (mirror ? -q.x : q.x)*0.001f;
            v[1] = q.y*0.001f;
            v[2] = q.z*0.001f;
            v[3] = sample[0];
            v[4] = sample[1];
            v[5] = (mirror ? -x : x)/length;
            v[6] = y/length;
            v[7] = z/length;
        }
    }
    *vertex_count = (int)faces*3;
    return 1;
}
