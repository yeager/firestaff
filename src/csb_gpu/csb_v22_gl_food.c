#include "csb_v22_shared_food.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>

typedef struct { float x, y, z; } Point;
#include "csb_v22_corn_husk_mesh.inc"

/* ReDMCSB DUNGEON.C G0237:238 (C169, aspect 28), DUNVIEW.C G0209:1452
 * and F0115:4927-4933 select G527. Both F31 editions show the tapered
 * cob in columns 0..21 and three splayed green points at 14, 19 and 26.
 * Keep the shared DM1 kernels and replace its compact husk. */
static int corn_build(const DM1ModernCreatureMesh *mesh, float *vertices,
                      size_t capacity, int *vertex_count)
{
    enum { FACES = sizeof(corn_husk_faces)/sizeof(corn_husk_faces[0]) };
    const float unit = 0.9f/82;
    size_t count = FACES*3u, n = 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i)
        if (!mesh->vertices[mesh->indices[i]].material) ++count;
    if (count > capacity/8u) return 0;
    for (unsigned i = 0; i < mesh->indexCount; ++i) {
        const DM1ModernCreatureVertex *p = mesh->vertices + mesh->indices[i];
        if (p->material) continue;
        float *v = vertices+8u*n++;
        float col = 10.4f + p->x*(2.28f/0.18f);
        float y = p->y/0.18f;
        /* Fit the taper to the source rows. The slope feeds the
         * inverse transpose so the raised kernels keep their highlights. */
        static const struct { float col, top, scale; } fit[] = {
            {-1,10.43f,0.60f},{3,9.92f,0.63f},{5,9.81f,0.62f},{6,9.64f,0.61f},
            {10,9.12f,0.57f},{13,8.86f,0.55f},{17,8.5f,0.58f},
            {22,8,0.58f}
        };
        size_t k = 1;
        while (k+1 < sizeof(fit)/sizeof(fit[0]) && col > fit[k].col) ++k;
        float span = fit[k].col-fit[k-1].col;
        float ds = (fit[k].scale-fit[k-1].scale)/span;
        float dt = (fit[k].top-fit[k-1].top)/span;
        float sy = fit[k-1].scale+ds*(col-fit[k-1].col);
        float slope = dt+ds*(y-10);
        float height = sy*(y-10)+fit[k-1].top+dt*(col-fit[k-1].col);
        float ny = p->ny/sy, nx = p->nx/2.28f-slope*ny;
        float inv = 1.0f/sqrtf(nx*nx+ny*ny+p->nz*p->nz);
        v[0] = (col-13)*unit; v[1] = fminf(10,height)*unit; v[2] = p->z*unit/0.18f;
        /* bake_dm1_food.py corn() emits a 25 by 21 cob grid before
         * its 48 individual kernels. Use brown in exposed crevices. */
        v[3] = mesh->indices[i] < 25*21 ? 0.625f : 0.125f;
        v[4] = 0.37f;
        v[5] = nx*inv; v[6] = ny*inv; v[7] = p->nz*inv;
    }
    /* At the poles of the kernel ellipsoids the source mesh can use
     * an upward fallback normal even on a downward-facing triangle. */
    for (size_t i = 0; i < n; i += 3) {
        float *p = vertices+8*i;
        Point a = {p[8]-p[0],p[9]-p[1],p[10]-p[2]};
        Point b = {p[16]-p[0],p[17]-p[1],p[18]-p[2]};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        for (int j = 0; j < 3; ++j) {
            float *v = p+j*8;
            if (v[5]*x+v[6]*y+v[7]*z < 0) {
                v[5] = -v[5]; v[6] = -v[6]; v[7] = -v[7];
            }
        }
    }
    for (unsigned i = 0; i < FACES; ++i) {
        Point p[] = {corn_husk_points[corn_husk_faces[i].a],
                     corn_husk_points[corn_husk_faces[i].b],
                     corn_husk_points[corn_husk_faces[i].c]};
        Point a = {p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        Point b = {p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        float x = a.y*b.z-a.z*b.y, y = a.z*b.x-a.x*b.z, z = a.x*b.y-a.y*b.x;
        float inv = 1.0f/sqrtf(x*x+y*y+z*z);
        for (int j = 0; j < 3; ++j) {
            float *v = vertices+8u*n++;
            v[0] = p[j].x*unit; v[1] = p[j].y*unit; v[2] = p[j].z*unit;
            v[3] = z < 0 ? 0.875f : 0.375f;
            v[4] = 0.63f;
            v[5] = x*inv; v[6] = y*inv; v[7] = z*inv;
        }
    }
    *vertex_count = (int)n;
    return n == count;
}

int csb_v22_shared_food_build(int subtype, float *vertices, size_t capacity,
                              int *vertex_count)
{
    static const int height[8] = {13,10,16,15,24,23,11,10};
    if (subtype < 29 || subtype > 36 || !vertices || !vertex_count) return 0;
    const DM1ModernItemImport *asset = dm1_modern_item_import_checked(10, subtype);
    if (!asset || asset->rest->indexCount > capacity / 8u ||
        asset->materialCount > 4) return 0;
    if (subtype == 30) return corn_build(asset->rest, vertices, capacity, vertex_count);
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
    if (subtype == 30) {
        /* Native G527 kernels, husk, exposed cob and leaf undersides. */
        nearest[0] = 11; nearest[1] = 7; nearest[2] = 5; nearest[3] = 6;
    } else for (unsigned m = 0; m < asset->materialCount; ++m) {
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
