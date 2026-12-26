#include "csb_v22_shared_dragon.h"
#include "dm1_modern_creature_mesh.h"

#include <math.h>
#include <stdlib.h>

int csb_v22_shared_dragon_build(int delta, int attack, float *vertices,
                               size_t capacity, int *vertex_count)
{
    static const float cosine[4] = {-1, 0, 1, 0};
    static const float sine[4] = {0, 1, 0, -1};
    DM1ModernCreatureMesh *mesh;
    float cs, sn;
    if (!vertices || !vertex_count || delta < 0 || delta > 3 ||
        (attack != 0 && attack != 1)) return 0;
    mesh = (DM1ModernCreatureMesh *)malloc(sizeof(*mesh));
    if (!mesh) return 0;
    if (!dm1_modern_creature_mesh_build_pose(24, 0, (float)attack, mesh) ||
        mesh->indexCount > CSB_V22_ACTOR_PACKET_EXTENDED_MAX_VERTICES ||
        capacity < (size_t)mesh->indexCount * 8u) {
        free(mesh);
        return 0;
    }
    cs = cosine[delta];
    sn = sine[delta];
    /* F31 M618+81 front has a height of 94 pixels. The nominal Mummy
     * reference is 82 pixels for 0.9 scene units. */
    const float scale = (0.9f * 94.0f / 82.0f) / 1.8f;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        const unsigned index = mesh->indices[i];
        if (index >= mesh->vertexCount) { free(mesh); return 0; }
        const DM1ModernCreatureVertex *v = &mesh->vertices[index];
        float *out = vertices + (size_t)i * 8u;
        if (v->material >= 4 || !isfinite(v->u) || !isfinite(v->v)) {
            free(mesh);
            return 0;
        }
        out[0] = scale * (cs*v->x + sn*v->z);
        out[1] = scale * v->y;
        out[2] = scale * (-sn*v->x + cs*v->z);
        out[3] = (v->material*144.0f + 1.5f +
                  141.0f*fminf(1, fmaxf(0, v->u))) / 576.0f;
        out[4] = (1.5f + 381.0f*fminf(1, fmaxf(0, v->v))) / 384.0f;
        out[5] = cs*v->nx + sn*v->nz;
        out[6] = v->ny;
        out[7] = -sn*v->nx + cs*v->nz;
    }
    *vertex_count = (int)mesh->indexCount;
    free(mesh);
    return 1;
}

int csb_v22_shared_dragon_texture(uint8_t *rgba, size_t capacity)
{
    /* F31 M618+81 front contains gold scales, tan highlights, black mouth
     * and red markings. The fine scale pattern is an interpretation. */
    static const uint8_t colors[4][3] = {
        {255,182,0}, {219,146,109}, {0,0,0}, {255,0,0}
    };
    if (!rgba || capacity < CSB_V22_DRAGON_TEXTURE_BYTES) return 0;
    for (int y = 0; y < 384; ++y) for (int x = 0; x < 576; ++x) {
        int material = x / 144;
        float u = (float)(x % 144) / 143.0f, v = (float)y / 383.0f;
        float row = floorf(v*34.0f);
        float a = fabsf(sinf(3.14159265f * (u*23.0f + fmodf(row, 2.0f)*0.5f)));
        float b = fabsf(sinf(3.14159265f * v*34.0f));
        float seam = fminf(a, b);
        float shade = material < 2 ? 0.88f + 0.12f*fminf(1, seam*3.0f) : 1;
        float fleck = 0;
        if (material == 0) {
            /* The F31 front has scattered red markings on the gold body.
             * Use smooth dots so the marks survive filtering at distance. */
            float sx = u*36.0f, sy = v*70.0f;
            unsigned ix = (unsigned)floorf(sx), iy = (unsigned)floorf(sy);
            unsigned hash = (ix*73856093u) ^ (iy*19349663u);
            hash ^= hash >> 13;
            hash *= 1274126177u;
            if ((hash & 255u) < 54u) {
                float dx = (sx-floorf(sx)-0.5f)*2.8f;
                float dy = (sy-floorf(sy)-0.5f)*2.8f;
                fleck = fmaxf(0, 1.0f-dx*dx-dy*dy);
            }
        }
        size_t dst = ((size_t)y * 576u + (size_t)x) * 4u;
        for (int c = 0; c < 3; ++c) {
            float base = colors[material][c]*shade;
            float red = c == 0 ? 255.0f : c == 1 ? 36.0f : 0.0f;
            rgba[dst+c] = (uint8_t)(base*(1-fleck) + red*fleck);
        }
        rgba[dst+3] = 255;
    }
    return 1;
}
