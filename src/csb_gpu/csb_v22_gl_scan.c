#include "csb_v22_gl_scan.h"

#include "dm1_modern_item_mesh.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* The 82-pixel Mummy graphic is 0.9 squares high in this scene. */
#define SCAN_PIXEL (0.9f / 82.0f)
/* The models are fitted to the graphics as DM1 Modern shows them, 55 degrees
 * from above. This camera sees the nearest floor cells from about 16
 * degrees. A lower and deeper model keeps the outline close to the graphic,
 * and a round shield that lies down is then about as deep as it is wide. */
#define SCAN_RISE 0.68f
#define SCAN_DEPTH 2.0f

/* Two triangles share a cell: one with its right angle at the lower corner,
 * one at the upper corner. Fourteen cells fill a quarter of the page. */
enum { CELL = 9, LEG = 6, PER_QUARTER = CSB_V22_SCAN_TEXTURE_SIZE / 4 / CELL,
       COLUMNS = PER_QUARTER * 4, ROWS = CSB_V22_SCAN_TEXTURE_SIZE / CELL,
       CAPACITY = COLUMNS * ROWS * 2 };
_Static_assert(CAPACITY * 3 == CSB_V22_SCAN_MAX_VERTICES, "scan page capacity");

typedef struct Face { unsigned index; float shade; int metal; } Face;

static int compare_faces(const void *a, const void *b)
{
    const Face *x = a, *y = b;
    if (x->metal != y->metal) return x->metal - y->metal;
    if (x->shade != y->shade) return x->shade < y->shade ? -1 : 1;
    return x->index < y->index ? -1 : x->index > y->index;
}

static uint8_t srgb(float linear)
{
    const float value = linear <= 0.0031308f ? 12.92f * linear
        : 1.055f * powf(linear, 1.0f / 2.4f) - 0.055f;
    return (uint8_t)(255.0f * fminf(1.0f, fmaxf(0.0f, value)) + 0.5f);
}

void csb_v22_scan_free(CSB_V22_Scan *scan)
{
    if (!scan) return;
    free(scan->color);
    free(scan->vertices);
    memset(scan, 0, sizeof(*scan));
}

void csb_v22_scan_mirror(float *vertices, int vertex_count)
{
    for (int i = 0; i + 2 < vertex_count; i += 3) {
        float *corner = vertices + i * 8, hold[8];
        for (int k = 0; k < 3; ++k) {
            corner[k * 8] = -corner[k * 8];
            corner[k * 8 + 5] = -corner[k * 8 + 5];
        }
        memcpy(hold, corner + 8, sizeof(hold));
        memcpy(corner + 8, corner + 16, sizeof(hold));
        memcpy(corner + 16, hold, sizeof(hold));
    }
}

/* Fill the patch of one triangle and return the corner coordinates. The
 * texels one step outside the edges repeat the nearest edge colour. */
static void paint(CSB_V22_Scan *scan, int cell, int upper,
                  const DM1ModernCreatureSurface *const s[3], const float glow[3],
                  float uv[3][2])
{
    const int column = cell % COLUMNS, row = cell / COLUMNS;
    const int left = column / PER_QUARTER * (CSB_V22_SCAN_TEXTURE_SIZE / 4) +
                     column % PER_QUARTER * CELL;
    const int top = row * CELL;
    for (int y = 0; y < CELL; ++y)
        for (int x = 0; x < CELL; ++x) {
            if ((x + y >= CELL) != upper) continue;
            const size_t at = ((size_t)(top + y) * CSB_V22_SCAN_TEXTURE_SIZE +
                               (size_t)(left + x)) * 4u;
            float b = (float)(upper ? CELL - 1 - x : x) / LEG;
            float c = (float)(upper ? CELL - 1 - y : y) / LEG;
            b = fminf(b, 1.0f);
            c = fminf(c, 1.0f);
            if (b + c > 1.0f) {
                const float over = b + c;
                b /= over;
                c /= over;
            }
            const float a = 1.0f - b - c;
            for (int k = 0; k < 3; ++k)
                scan->color[at + (size_t)k] = srgb(a * s[0]->baseColor[k] +
                    b * s[1]->baseColor[k] + c * s[2]->baseColor[k]);
            scan->color[at + 3] = (uint8_t)(255.0f - 127.0f *
                fminf(1.0f, a * glow[0] + b * glow[1] + c * glow[2]));
            scan->detail[at] = scan->detail[at + 1] = 127;
            scan->detail[at + 2] = 255;
            scan->detail[at + 3] = (uint8_t)(255.0f * fminf(1.0f,
                a * s[0]->roughness + b * s[1]->roughness + c * s[2]->roughness));
        }
    for (int k = 0; k < 3; ++k) {
        const int x = k == 1 ? LEG : 0, y = k == 2 ? LEG : 0;
        uv[k][0] = ((float)(left + (upper ? CELL - 1 - x : x)) + 0.5f) /
                   CSB_V22_SCAN_TEXTURE_SIZE;
        uv[k][1] = ((float)(top + (upper ? CELL - 1 - y : y)) + 0.5f) /
                   CSB_V22_SCAN_TEXTURE_SIZE;
    }
}

int csb_v22_scan_load(CSB_V22_Scan *scan, int type, int subtype, int native_graphic)
{
    float rise = 0.0f;
    const DM1ModernItemImport *model;
    unsigned faces, metal = 0;
    Face *order;
    if (!scan || type < 0 || subtype < 0 || native_graphic < 0) return 0;
    model = dm1_modern_floor_graphic_import((unsigned)type, (unsigned)subtype,
                                            (unsigned)native_graphic, &rise);
    if (!model) return 0;
    if (scan->source) return scan->source == model && scan->vertices;
    scan->source = model;
    if (model->rest->indexCount / 3u > (unsigned)CAPACITY) return 0;
    faces = model->rest->indexCount / 3u;
    order = malloc(faces * sizeof(*order));
    scan->vertices = malloc((size_t)faces * 24u * sizeof(float));
    scan->color = calloc(2, CSB_V22_SCAN_TEXTURE_BYTES);
    if (!order || !scan->vertices || !scan->color) {
        free(order);
        csb_v22_scan_free(scan);
        scan->source = model;
        return 0;
    }
    scan->detail = scan->color + CSB_V22_SCAN_TEXTURE_BYTES;
    for (unsigned i = 0; i < faces; ++i) {
        float metallic = 0.0f, shade = 0.0f;
        for (unsigned k = 0; k < 3; ++k) {
            const DM1ModernCreatureSurface *s = model->surfaces + model->corners[i * 3 + k];
            metallic += s->metallic;
            shade += s->baseColor[0] + s->baseColor[1] + s->baseColor[2];
        }
        order[i].index = i;
        order[i].shade = shade;
        order[i].metal = metallic > 0.45f;
        metal += (unsigned)order[i].metal;
    }
    /* Neighbours in the page have like colours, which keeps the smaller
     * mipmaps clean. */
    qsort(order, faces, sizeof(*order), compare_faces);
    /* Metal takes whole quarters at the right. Drop the palest use of it
     * when the page has no room for that. */
    const unsigned quarter = (unsigned)(PER_QUARTER * ROWS * 2);
    unsigned bands = (metal + quarter - 1u) / quarter;
    if (metal * 20u < faces || faces - metal > (4u - bands) * quarter) bands = 0;
    const unsigned plain = bands ? faces - metal : faces;
    for (unsigned b = 4u - bands; b < 4u; ++b) scan->metallic_bands |= 1u << b;
    for (unsigned i = 0; i < faces; ++i) {
        const int first = i < plain ? 0 : (int)(4u - bands) * PER_QUARTER;
        const int width = i < plain ? (int)(4u - bands) * PER_QUARTER : COLUMNS - first;
        const int slot = (int)(i < plain ? i : i - plain);
        const int cell = slot / 2 / width * COLUMNS + first + slot / 2 % width;
        const DM1ModernCreatureSurface *surfaces[3];
        float uv[3][2], glow[3];
        for (unsigned k = 0; k < 3; ++k) {
            const unsigned corner = order[i].index * 3u + k;
            const DM1ModernCreatureVertex *v = model->rest->vertices + model->rest->indices[corner];
            const float *emissive = model->materials[v->material].emissive;
            float *out = scan->vertices + (size_t)(i * 3u + k) * 8u;
            surfaces[k] = model->surfaces + model->corners[corner];
            glow[k] = emissive[0] + emissive[1] + emissive[2];
            out[0] = v->x * SCAN_PIXEL;
            out[1] = v->y * rise * SCAN_RISE * SCAN_PIXEL;
            out[2] = v->z * SCAN_DEPTH * SCAN_PIXEL;
            out[5] = surfaces[k]->normal[0];
            out[6] = surfaces[k]->normal[1] / (rise * SCAN_RISE);
            out[7] = surfaces[k]->normal[2] / SCAN_DEPTH;
            const float length = sqrtf(out[5] * out[5] + out[6] * out[6] + out[7] * out[7]);
            for (int c = 5; c < 8; ++c) out[c] /= length;
            scan->height = fmaxf(scan->height, out[1]);
        }
        paint(scan, cell, slot & 1, surfaces, glow, uv);
        for (unsigned k = 0; k < 3; ++k)
            memcpy(scan->vertices + (size_t)(i * 3u + k) * 8u + 3, uv[k], sizeof(uv[k]));
    }
    scan->vertex_count = (int)(faces * 3u);
    free(order);
    return 1;
}

CSB_V22_Scan *csb_v22_scan_tone(CSB_V22_Scan scans[CSB_V22_SCAN_TONES], int type,
                                int subtype, int native_graphic)
{
    for (int tone = 0; tone < CSB_V22_SCAN_TONES; ++tone)
        if (csb_v22_scan_load(&scans[tone], type, subtype, native_graphic))
            return &scans[tone];
    return NULL;
}
