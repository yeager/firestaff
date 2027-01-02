#include "csb_v22_gl_scan.h"

#include "dm1_modern_creature_skin.h"
#include "dm1_modern_fittings.h"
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
 * one at the upper corner. Whole cells fill each quarter of the page. */
enum { CELL = 9, SMALL_CELL = 7,
       CAPACITY = (CSB_V22_SCAN_TEXTURE_SIZE / 4 / CELL * 4) *
                  (CSB_V22_SCAN_TEXTURE_SIZE / CELL) * 2 };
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
 * texels one step outside the edges repeat the nearest edge colour. Fibre
 * holds the corner positions of a wooden or woven object, for finer grain. */
static void paint(CSB_V22_Scan *scan, int size, int cell, int upper,
                  const DM1ModernCreatureSurface *const s[3], const float glow[3],
                  const float (*fibre)[3], int cloth, float uv[3][2])
{
    const int per_quarter = CSB_V22_SCAN_TEXTURE_SIZE / 4 / size, leg = size - 3;
    const int column = cell % (per_quarter * 4), row = cell / (per_quarter * 4);
    const int left = column / per_quarter * (CSB_V22_SCAN_TEXTURE_SIZE / 4) +
                     column % per_quarter * size;
    const int top = row * size;
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            if ((x + y >= size) != upper) continue;
            const size_t at = ((size_t)(top + y) * CSB_V22_SCAN_TEXTURE_SIZE +
                               (size_t)(left + x)) * 4u;
            float b = (float)(upper ? size - 1 - x : x) / leg;
            float c = (float)(upper ? size - 1 - y : y) / leg;
            b = fminf(b, 1.0f);
            c = fminf(c, 1.0f);
            if (b + c > 1.0f) {
                const float over = b + c;
                b /= over;
                c /= over;
            }
            const float a = 1.0f - b - c;
            float gain = 1.0f;
            if (fibre) {
                float at_point[3];
                for (int k = 0; k < 3; ++k)
                    at_point[k] = a * fibre[0][k] + b * fibre[1][k] + c * fibre[2][k];
                gain += cloth ? 0.14f * dm1_modern_cloth_grain(at_point)
                              : 0.5f * dm1_modern_wood_grain(at_point);
            }
            for (int k = 0; k < 3; ++k)
                scan->color[at + (size_t)k] = srgb(gain * (a * s[0]->baseColor[k] +
                    b * s[1]->baseColor[k] + c * s[2]->baseColor[k]));
            scan->color[at + 3] = (uint8_t)(255.0f - 127.0f *
                fminf(1.0f, a * glow[0] + b * glow[1] + c * glow[2]));
            scan->detail[at] = scan->detail[at + 1] = 127;
            scan->detail[at + 2] = 255;
            scan->detail[at + 3] = (uint8_t)(255.0f * fminf(1.0f,
                a * s[0]->roughness + b * s[1]->roughness + c * s[2]->roughness));
        }
    for (int k = 0; k < 3; ++k) {
        const int x = k == 1 ? leg : 0, y = k == 2 ? leg : 0;
        uv[k][0] = ((float)(left + (upper ? size - 1 - x : x)) + 0.5f) /
                   CSB_V22_SCAN_TEXTURE_SIZE;
        uv[k][1] = ((float)(top + (upper ? size - 1 - y : y)) + 0.5f) /
                   CSB_V22_SCAN_TEXTURE_SIZE;
    }
}

/* The fine surface maps of a floor item, halved to the size of a page. */
typedef struct Fine { uint16_t *uv; float *maps; } Fine;

static void fine_free(Fine *fine)
{
    free(fine->uv);
    free(fine->maps);
    fine->uv = NULL;
    fine->maps = NULL;
}

static int fine_load(Fine *fine, unsigned graphic, unsigned corners)
{
    enum { SIDE = CSB_V22_SCAN_TEXTURE_SIZE, STEP = DM1_MODERN_ITEM_SKIN_SIZE / SIDE };
    uint8_t *pages = NULL;
    fine->uv = dm1_modern_item_skin_corners(graphic, corners);
    if (fine->uv) pages = dm1_modern_item_skin_load(graphic);
    if (pages) fine->maps = calloc((size_t)SIDE * SIDE * 6u, sizeof(float));
    for (int y = 0; fine->maps && y < SIDE * STEP; ++y)
        for (int x = 0; x < SIDE * STEP; ++x) {
            const uint8_t *a = pages + ((size_t)y * SIDE * STEP + (size_t)x) * 4u;
            const uint8_t *b = a + DM1_MODERN_ITEM_SKIN_BYTES;
            float *out = fine->maps + ((size_t)(y / STEP) * SIDE + (size_t)(x / STEP)) * 6u;
            /* The torch is yellower here than in DM1 Modern, for which the
             * maps are painted. It turned steel and linen brown. */
            static const float torch[3] = {1.0f, 1.2f, 1.6f};
            for (int k = 0; k < 3; ++k)
                out[k] += torch[k] * 4.0f / 65025.0f * a[k] * a[k] / (STEP * STEP);
            out[3] += ((float)a[3] - 127.0f) / 255.0f / (STEP * STEP);
            for (int k = 0; k < 2; ++k) out[4 + k] += (float)b[k] / (STEP * STEP);
        }
    free(pages);
    if (fine->maps) return 1;
    fine_free(fine);
    return 0;
}

/* Fill the patch of one triangle where the maps have it, and two texels
 * around it that no other triangle has painted. */
static void paint_fine(CSB_V22_Scan *scan, const Fine *fine, uint8_t *owned,
                       const DM1ModernCreatureSurface *const s[3], const uint16_t *corner,
                       int metal, float uv[3][2])
{
    enum { SIDE = CSB_V22_SCAN_TEXTURE_SIZE };
    const int left = metal && scan->width > SIDE ? SIDE : 0;
    float p[3][2];
    for (int k = 0; k < 3; ++k) {
        for (int c = 0; c < 2; ++c) p[k][c] = (float)corner[2 * k + c] / 65535.0f * SIDE;
        uv[k][0] = ((float)left + p[k][0]) / (float)scan->width;
        uv[k][1] = p[k][1] / SIDE;
    }
    const float area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) -
                       (p[1][1] - p[0][1]) * (p[2][0] - p[0][0]);
    const int x0 = (int)fmaxf(0.0f, fminf(p[0][0], fminf(p[1][0], p[2][0])) - 2.0f);
    const int y0 = (int)fmaxf(0.0f, fminf(p[0][1], fminf(p[1][1], p[2][1])) - 2.0f);
    const int x1 = (int)fminf(SIDE - 1, fmaxf(p[0][0], fmaxf(p[1][0], p[2][0])) + 2.0f);
    const int y1 = (int)fminf(SIDE - 1, fmaxf(p[0][1], fmaxf(p[1][1], p[2][1])) + 2.0f);
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x) {
            const size_t at = (size_t)y * (size_t)scan->width + (size_t)(left + x);
            const float dx = (float)x + 0.5f - p[0][0], dy = (float)y + 0.5f - p[0][1];
            float w[3] = {1.0f, 0.0f, 0.0f}, sum = 0.0f;
            if (fabsf(area) > 1e-6f) {
                w[1] = (dx * (p[2][1] - p[0][1]) - dy * (p[2][0] - p[0][0])) / area;
                w[2] = (dy * (p[1][0] - p[0][0]) - dx * (p[1][1] - p[0][1])) / area;
                w[0] = 1.0f - w[1] - w[2];
            }
            const int inside = w[0] >= 0.0f && w[1] >= 0.0f && w[2] >= 0.0f;
            if (owned[at] > (inside ? 1 : 0)) continue;
            owned[at] = inside ? 2 : 1;
            for (int k = 0; k < 3; ++k) sum += w[k] = fmaxf(w[k], 0.0f);
            const float *map = fine->maps + ((size_t)y * SIDE + (size_t)x) * 6u;
            float rough = map[3];
            for (int c = 0; c < 3; ++c) {
                float value = 0.0f;
                for (int k = 0; k < 3; ++k) value += w[k] / sum * s[k]->baseColor[c];
                scan->color[at * 4u + (size_t)c] = srgb(value * map[c]);
            }
            for (int k = 0; k < 3; ++k) rough += w[k] / sum * s[k]->roughness;
            scan->color[at * 4u + 3u] = 255;
            scan->detail[at * 4u] = (uint8_t)(map[4] + 0.5f);
            scan->detail[at * 4u + 1u] = (uint8_t)(map[5] + 0.5f);
            scan->detail[at * 4u + 2u] = 255;
            scan->detail[at * 4u + 3u] = (uint8_t)(255.0f * fminf(1.0f, fmaxf(0.2f, rough)));
        }
}

/* DM1 draws the flasks as clear glass. Here only an empty one is clear, so
 * paint what a full one shows: a hard shine, light that gathers low in the drink
 * and a darker empty part above its surface. */
static float glass(DM1ModernCreatureSurface *s, float height)
{
    const float strongest = fmaxf(s->baseColor[0], fmaxf(s->baseColor[1], s->baseColor[2]));
    const float weakest = fminf(s->baseColor[0], fminf(s->baseColor[1], s->baseColor[2]));
    const int drink = strongest > 2.0f * weakest + 0.02f;
    if (height > 0.80f) return 0.0f; /* The cork. */
    s->roughness = 0.10f;
    if (height > 0.46f) {
        for (int k = 0; k < 3; ++k)
            s->baseColor[k] = 0.10f * s->baseColor[k] + 0.055f;
        return 0.0f;
    }
    for (int k = 0; k < 3; ++k)
        s->baseColor[k] *= drink ? 1.25f - 1.1f * height : 0.8f;
    return drink ? 0.28f * (1.0f - height / 0.46f) : 0.0f;
}

/* Put the glass of an empty flask after its stopper. The caller blends it over
 * the finished scene. */
static int glass_last(CSB_V22_Scan *scan, float stopper)
{
    const size_t face = 24u * sizeof(float);
    float *sorted = malloc((size_t)scan->vertex_count * 8u * sizeof(float));
    int at = 0;
    if (!sorted) return 0;
    for (int pass = 0; pass < 2; ++pass) {
        if (pass) scan->clear_from = at;
        for (int i = 0; i < scan->vertex_count; i += 3) {
            const float *v = scan->vertices + (size_t)i * 8u;
            if ((v[1] + v[9] + v[17] > 3.0f * stopper) == !pass) {
                memcpy(sorted + (size_t)at * 8u, v, face);
                at += 3;
            }
        }
    }
    memcpy(scan->vertices, sorted, (size_t)scan->vertex_count * 8u * sizeof(float));
    free(sorted);
    if (scan->clear_from == scan->vertex_count) scan->clear_from = 0;
    return 1;
}

/* Round and upright things get their solid shape back, from the scales with
 * which tools/import_dm1_weapon_glb.py fits them to their picture. Flat on
 * the floor an apple is a pancake. */
static int round_thing(int graphic, float *rise, float *depth)
{
    static const struct { int graphic; float rise, depth; } rows[] = {
        {501, 0.90f, 1.14f}, {566, 0.85f, 1.21f}, {567, 0.85f, 1.21f}, {579, 0.90f, 1.12f},
        {526, 1.09f, 1.17f}, {569, 1.16f, 1.24f}, {570, 1.18f, 1.33f}, {562, 1.12f, 1.23f},
        {578, 1.14f, 1.25f}, {504, 1.16f, 1.27f}, {508, 1.17f, 1.65f},
        {551, 1.25f, 1.34f}, {552, 1.20f, 1.44f}};
    for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i)
        if (rows[i].graphic == graphic) {
            *rise = rows[i].rise;
            *depth = rows[i].depth;
            return 1;
        }
    return 0;
}

int csb_v22_scan_load(CSB_V22_Scan *scan, int type, int subtype, int native_graphic)
{
    /* The authored models are solid, so they keep their proportions. */
    float rise = 0.0f, scale[2] = {1.0f, 0.0f}, squash = SCAN_RISE, deepen = SCAN_DEPTH;
    float gain = 1.0f;
    const DM1ModernItemImport *model;
    unsigned faces, metal = 0;
    const int cloth = type == 6 && (native_graphic == 506 || native_graphic == 523 ||
                                    native_graphic == 568);
    Face *order;
    if (!scan || type < 0 || subtype < 0 || native_graphic < 0) return 0;
    /* G550 is the Conduit in DM1, but a green snake here. */
    const int serpent = type == 5 && native_graphic == 550;
    model = serpent ? dm1_modern_serpent_staff_import(&rise)
                    : dm1_modern_floor_graphic_import((unsigned)type, (unsigned)subtype,
                                                      (unsigned)native_graphic, &rise);
    if (serpent) squash = deepen = 1.0f;
    if (!model) {
        model = dm1_modern_floor_authored_import((unsigned)type, (unsigned)subtype,
                                                 (unsigned)native_graphic, scale);
        rise = scale[1];
        squash = deepen = 1.0f;
        gain = 1.6f; /* DM1 lights its floor more strongly. */
    }
    if (cloth) gain = 1.6f;
    if (!model) return 0;
    float shape[2];
    if (dm1_modern_scan_solid((unsigned)native_graphic, shape)) {
        squash = shape[0];
        deepen = shape[1];
    }
    if (gain == 1.0f) (void)round_thing(native_graphic, &squash, &deepen);
    if (scan->source) return scan->source == model && scan->vertices;
    scan->source = model;
    if (model->rest->indexCount / 3u > (unsigned)CAPACITY) return 0;
    faces = model->rest->indexCount / 3u;
    /* Flasks are glass and flames glow. Both keep their vertex colours. */
    Fine fine = {0};
    unsigned plain_role = type != 8;
    for (unsigned i = 0; i < model->rest->vertexCount; ++i)
        if (model->rest->vertices[i].material) plain_role = 0;
    if (plain_role && dm1_modern_scan_graphic(model))
        (void)fine_load(&fine, dm1_modern_scan_graphic(model), faces * 3u);
    order = malloc(faces * sizeof(*order));
    scan->vertices = malloc((size_t)faces * 24u * sizeof(float));
    scan->width = CSB_V22_SCAN_TEXTURE_SIZE * (fine.maps ? 2 : 1);
    const size_t bytes = (size_t)scan->width * CSB_V22_SCAN_TEXTURE_SIZE * 4u;
    scan->color = calloc(2, bytes);
    uint8_t *owned = fine.maps ? calloc(1, bytes / 4u) : NULL;
    if (!order || !scan->vertices || !scan->color || (fine.maps && !owned)) {
        free(order);
        free(owned);
        fine_free(&fine);
        csb_v22_scan_free(scan);
        scan->source = model;
        return 0;
    }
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
    /* One page is enough when nearly all of the item is metal or none is. */
    if (fine.maps && (metal * 20u < faces || metal * 20u > 19u * faces)) {
        scan->width = CSB_V22_SCAN_TEXTURE_SIZE;
        scan->metallic_bands = metal * 20u < faces ? 0u : 15u;
    } else if (fine.maps) scan->metallic_bands = 12u;
    scan->detail = scan->color + (size_t)scan->width * CSB_V22_SCAN_TEXTURE_SIZE * 4u;
    /* Neighbours in the page have like colours, which keeps the smaller
     * mipmaps clean. */
    qsort(order, faces, sizeof(*order), compare_faces);
    /* Metal takes whole quarters at the right. Use smaller
     * cells when the page has no room for that. */
    int size = CELL, per_quarter;
    unsigned bands;
    for (;; size = SMALL_CELL) {
        per_quarter = CSB_V22_SCAN_TEXTURE_SIZE / 4 / size;
        const unsigned quarter =
            (unsigned)(per_quarter * (CSB_V22_SCAN_TEXTURE_SIZE / size) * 2);
        bands = (metal + quarter - 1u) / quarter;
        if (metal * 20u < faces) bands = 0;
        if (!bands || (bands < 4u && faces - metal <= (4u - bands) * quarter)) break;
        if (size == SMALL_CELL) {
            bands = 0;
            break;
        }
    }
    const int columns = per_quarter * 4;
    const unsigned plain = bands ? faces - metal : faces;
    for (unsigned b = 4u - bands; !fine.maps && b < 4u; ++b) scan->metallic_bands |= 1u << b;
    for (unsigned i = 0; i < faces; ++i) {
        const int first = i < plain ? 0 : (int)(4u - bands) * per_quarter;
        const int width = i < plain ? (int)(4u - bands) * per_quarter : columns - first;
        const int slot = (int)(i < plain ? i : i - plain);
        const int cell = slot / 2 / width * columns + first + slot / 2 % width;
        const DM1ModernCreatureSurface *surfaces[3];
        DM1ModernCreatureSurface tinted[3];
        float uv[3][2], glow[3], fibre[3][3];
        for (unsigned k = 0; k < 3; ++k) {
            const unsigned corner = order[i].index * 3u + k;
            const DM1ModernCreatureVertex *v = model->rest->vertices + model->rest->indices[corner];
            const float *emissive = model->materials[v->material].emissive;
            float *out = scan->vertices + (size_t)(i * 3u + k) * 8u;
            fibre[k][0] = v->x * scale[0] / 47.0f;
            fibre[k][1] = v->y * rise / 47.0f;
            fibre[k][2] = v->z * scale[0] / 47.0f;
            surfaces[k] = model->surfaces + model->corners[corner];
            glow[k] = emissive[0] + emissive[1] + emissive[2];
            tinted[k] = *surfaces[k];
            surfaces[k] = &tinted[k];
            for (int c = 0; c < 3; ++c) tinted[k].baseColor[c] *= gain;
            if (type == 8 && subtype == 20 && v->y <= 0.80f * 1.8f) {
                /* Clear glass: nearly all that is seen of it is its shine. */
                for (int c = 0; c < 3; ++c) tinted[k].baseColor[c] *= 0.16f;
                tinted[k].roughness = 0.10f;
                glow[k] = 0.0f;
            } else if (type == 8) glow[k] = glass(&tinted[k], v->y / 1.8f);
            out[0] = v->x * scale[0] * SCAN_PIXEL;
            out[1] = v->y * rise * squash * SCAN_PIXEL;
            out[2] = v->z * scale[0] * deepen * SCAN_PIXEL;
            const float *n = surfaces[k]->normal;
            const int own = n[0] * n[0] + n[1] * n[1] + n[2] * n[2] > 0.0f;
            out[5] = (own ? n[0] : v->nx) / scale[0];
            out[6] = (own ? n[1] : v->ny) / (rise * squash);
            out[7] = (own ? n[2] : v->nz) / (scale[0] * deepen);
            const float length = sqrtf(out[5] * out[5] + out[6] * out[6] + out[7] * out[7]);
            for (int c = 5; c < 8; ++c) out[c] /= length;
            scan->height = fmaxf(scan->height, out[1]);
        }
        if (fine.maps)
            paint_fine(scan, &fine, owned, surfaces, fine.uv + order[i].index * 6u,
                       order[i].metal, uv);
        else
            paint(scan, size, cell, slot & 1, surfaces, glow,
                  cloth || (type == 9 && !order[i].metal) ? fibre : NULL, cloth, uv);
        for (unsigned k = 0; k < 3; ++k)
            memcpy(scan->vertices + (size_t)(i * 3u + k) * 8u + 3, uv[k], sizeof(uv[k]));
    }
    scan->vertex_count = (int)(faces * 3u);
    free(order);
    free(owned);
    fine_free(&fine);
    /* ReDMCSB DEFS.H C20_POTION_EMPTY_FLASK. */
    return type != 8 || subtype != 20 ||
        glass_last(scan, 0.80f * 1.8f * rise * squash * SCAN_PIXEL);
}

int csb_v22_scan_load_fitting(CSB_V22_Scan *scan, unsigned kind)
{
    const Dm1ModernFittingMesh *mesh = dm1_modern_fitting_mesh(kind);
    Fine fine = {0};
    unsigned metal = 0;
    if (!scan || !mesh) return 0;
    if (scan->source) return scan->source == mesh && scan->vertices;
    scan->source = mesh;
    const unsigned faces = mesh->indexCount / 3u;
    if (faces > (unsigned)CAPACITY || !fine_load(&fine, mesh->skin, faces * 3u)) return 0;
    for (unsigned i = 0; i < faces; ++i) {
        unsigned metallic = 0;
        for (unsigned k = 0; k < 3; ++k)
            metallic += mesh->vertices[mesh->indices[i * 3u + k]].metallic;
        metal += metallic > 382u;
    }
    const int mixed = metal * 20u >= faces && metal * 20u <= 19u * faces;
    scan->width = CSB_V22_SCAN_TEXTURE_SIZE * (mixed ? 2 : 1);
    scan->metallic_bands = mixed ? 12u : metal * 20u < faces ? 0u : 15u;
    const size_t bytes = (size_t)scan->width * CSB_V22_SCAN_TEXTURE_SIZE * 4u;
    scan->vertices = malloc((size_t)faces * 24u * sizeof(float));
    scan->color = calloc(2, bytes);
    uint8_t *owned = calloc(1, bytes / 4u);
    if (!scan->vertices || !scan->color || !owned) {
        free(owned);
        fine_free(&fine);
        csb_v22_scan_free(scan);
        scan->source = mesh;
        return 0;
    }
    scan->detail = scan->color + bytes;
    const float turn = mesh->upsideDown ? -1.0f : 1.0f;
    for (unsigned i = 0; i < faces; ++i) {
        DM1ModernCreatureSurface surface[3] = {{0}};
        const DM1ModernCreatureSurface *surfaces[3];
        unsigned metallic = 0;
        float uv[3][2];
        for (unsigned k = 0; k < 3; ++k) {
            const Dm1ModernFittingVertex *v = mesh->vertices + mesh->indices[i * 3u + k];
            float *out = scan->vertices + (size_t)(i * 3u + k) * 8u;
            for (int c = 0; c < 3; ++c) {
                const float way = c < 2 ? turn : 1.0f;
                out[c] = way * v->position[c] / DM1_MODERN_FITTING_UNIT;
                out[5 + c] = way * v->normal[c] / 127.0f;
                surface[k].baseColor[c] = CSB_V22_FITTING_GAIN * mesh->gain *
                    v->color[c] * v->color[c] / 65025.0f;
            }
            surface[k].roughness = v->roughness / 255.0f;
            metallic += v->metallic;
            surfaces[k] = &surface[k];
        }
        paint_fine(scan, &fine, owned, surfaces, fine.uv + i * 6u, metallic > 382u, uv);
        for (unsigned k = 0; k < 3; ++k)
            memcpy(scan->vertices + (size_t)(i * 3u + k) * 8u + 3, uv[k], sizeof(uv[k]));
    }
    scan->vertex_count = (int)(faces * 3u);
    scan->height = 1.0f;
    for (int i = 0; i < scan->vertex_count; ++i)
        scan->half_width = fmaxf(scan->half_width, fabsf(scan->vertices[i * 8]));
    free(owned);
    fine_free(&fine);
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
