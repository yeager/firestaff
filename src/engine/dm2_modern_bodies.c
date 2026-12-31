/* The jointed creatures and the scanned items of DM1 and CSB, placed in a
 * DM2 view. See docs/dm1/modern-creature-skins.md for the models. */
#include "dm2_modern_bodies.h"

#include "dm1_modern_creature_sculpt.h"
#include "dm1_modern_creature_skin.h"
#include "dm1_modern_item_mesh.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* One pixel of a picture one square ahead: FOCAL / (1 + EYE) = 125. DM1's
 * Mummy is 82 pixels high there, and DM2 draws its people at the same size. */
#define BODY_PIXEL (1.0f / 125.4f)
/* As csb_v22_gl_scan.c: the item models are fitted to a view from 55
 * degrees above, and this camera sees them from about 16. */
#define ITEM_RISE 0.68f
#define ITEM_DEPTH 2.0f

typedef struct Body {
    int tried;
    DM1ModernCreatureSculpt sculpt;
    float (*pose)[6];
    uint8_t *skin;
    float scale;
} Body;

static Body s_bodies[DM2_BODY_FILES];

static Body *load_body(int file)
{
    Body *body;
    if (file < 0 || file >= DM2_BODY_FILES) return NULL;
    body = &s_bodies[file];
    if (!body->tried) {
        float top = 0;
        body->tried = 1;
        /* The three merchants (34, 67 and 68) differ only in their colors. */
        if (!dm1_modern_creature_sculpt_load(file == 167 || file == 168 ? 134 : file,
                                             &body->sculpt)) return NULL;
        body->pose = malloc((size_t)body->sculpt.vertexCount * sizeof(*body->pose));
        body->skin = body->pose ? dm1_modern_creature_skin_load(file) : NULL;
        if (!body->skin || !dm1_modern_creature_sculpt_pose(&body->sculpt, 0, 0, body->pose)) {
            free(body->skin);
            free(body->pose);
            dm1_modern_creature_sculpt_free(&body->sculpt);
            memset(body, 0, sizeof(*body));
            body->tried = 1;
            return NULL;
        }
        body->scale = BODY_PIXEL * body->sculpt.span *
            (body->sculpt.frame > 0 ? body->sculpt.frame : 64.0f);
        for (unsigned i = 0; i < body->sculpt.vertexCount; ++i)
            top = fmaxf(top, body->pose[i][1]);
        /* Nobody stands through the ceiling. The Tree Gorgon grows outdoors. */
        if (file != 118 && body->scale * top > 0.68f) body->scale = 0.68f / top;
    }
    return body->pose ? body : NULL;
}

static const DM1ModernItemImport *load_item(const DM2_ModernBody *body,
                                            float scale[3])
{
    float rise = 0, both[2] = { 1, 1 };
    const DM1ModernItemImport *model = dm1_modern_floor_graphic_import(
        (unsigned)body->item, (unsigned)body->subtype, (unsigned)body->graphic, &rise);
    scale[0] = BODY_PIXEL;
    scale[1] = BODY_PIXEL * rise * ITEM_RISE;
    scale[2] = BODY_PIXEL * ITEM_DEPTH;
    if (model) return model;
    model = dm1_modern_floor_authored_import((unsigned)body->item,
        (unsigned)body->subtype, (unsigned)body->graphic, both);
    scale[0] = scale[2] = BODY_PIXEL * both[0];
    scale[1] = BODY_PIXEL * both[1];
    return model;
}

int dm2_modern_body_known(const DM2_ModernBody *body)
{
    float scale[3];
    if (!body) return 0;
    return body->kind ? load_item(body, scale) != NULL : load_body(body->model) != NULL;
}

/* Model z leads along the body's way and model x to its left. */
static void place(const DM2_ModernBody *body, const float turn[2], const float p[3],
                  const float n[3], DM2_ModernMeshVertex *v)
{
    v->at[0] = body->x + p[2] * turn[0] - p[0] * turn[1];
    v->at[1] = body->y + p[1];
    v->at[2] = body->z + p[2] * turn[1] + p[0] * turn[0];
    v->normal[0] = n[2] * turn[0] - n[0] * turn[1];
    v->normal[1] = n[1];
    v->normal[2] = n[2] * turn[1] + n[0] * turn[0];
}

/* Clear glass is painted: a hard shine, light that gathers low in the drink
 * and a darker empty part above it. */
static void paint_glass(DM2_ModernMeshVertex *v, float height, const float color[3])
{
    const float strongest = fmaxf(v->color[0], fmaxf(v->color[1], v->color[2]));
    const float weakest = fminf(v->color[0], fminf(v->color[1], v->color[2]));
    const int drink = strongest > 2.0f * weakest + 0.02f;
    if (height > 0.80f) return; /* the cork */
    v->surface[0] = 0.12f;
    if (drink) memcpy(v->color, color, sizeof(v->color));
    for (int k = 0; k < 3; ++k)
        v->color[k] = height > 0.46f ? 0.10f * v->color[k] + 0.055f
            : v->color[k] * (drink ? 1.25f - 1.1f * height : 0.8f);
    if (drink && height <= 0.46f) v->surface[2] = 0.10f * (1.0f - height / 0.46f);
}

static int build_item(const DM2_ModernBody *body, const float turn[2],
                      DM2_ModernMeshVertex *out, int capacity)
{
    float scale[3];
    const DM1ModernItemImport *model = load_item(body, scale);
    float size = body->size, low = 1e9f, high = -1e9f;
    if (!model || model->rest->indexCount > (unsigned)capacity) return 0;
    if (body->width != 0) {
        /* As wide as DM2's own picture of the item. */
        for (unsigned i = 0; i < model->rest->indexCount; ++i) {
            const float x = model->rest->vertices[model->rest->indices[i]].x;
            low = fminf(low, x);
            high = fmaxf(high, x);
        }
        if (high <= low) return 0;
        size *= fabsf(body->width) * BODY_PIXEL / ((high - low) * scale[0]);
        if (body->width < 0) scale[0] = -scale[0];
    }
    for (unsigned i = 0; i < model->rest->indexCount; ++i) {
        const DM1ModernCreatureVertex *v = model->rest->vertices + model->rest->indices[i];
        const DM1ModernCreatureSurface *s = model->surfaces + model->corners[i];
        const float *glow = model->materials[v->material].emissive;
        const float *own = s->normal;
        const int mine = own[0] * own[0] + own[1] * own[1] + own[2] * own[2] > 0;
        const float p[3] = { v->x * scale[0] * size, v->y * scale[1] * size,
                             v->z * scale[2] * size };
        float n[3] = { (mine ? own[0] : v->nx) / scale[0], (mine ? own[1] : v->ny) / scale[1],
                       (mine ? own[2] : v->nz) / scale[2] };
        const float length = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
        for (int k = 0; k < 3; ++k) n[k] /= length > 0 ? length : 1;
        memset(&out[i], 0, sizeof(out[i]));
        place(body, turn, p, n, &out[i]);
        memcpy(out[i].color, s->baseColor, sizeof(out[i].color));
        out[i].surface[0] = s->roughness;
        out[i].surface[1] = s->metallic;
        out[i].surface[2] = glow[0] + glow[1] + glow[2];
        if (body->item == THING_TYPE_POTION)
            paint_glass(&out[i], v->y / 1.8f, body->tint);
        else
            for (int k = 0; k < 3; ++k) out[i].color[k] *= body->tint[k];
    }
    return (int)model->rest->indexCount;
}

int dm2_modern_body_build(const DM2_ModernBody *body, DM2_ModernMeshVertex *out,
                          int capacity)
{
    const float turn[2] = { sinf(body->turn), cosf(body->turn) };
    const Body *known;
    float size;
    if (body->kind) return build_item(body, turn, out, capacity);
    known = load_body(body->model);
    if (!known || known->sculpt.indexCount > (unsigned)capacity ||
        !dm1_modern_creature_sculpt_pose(&known->sculpt, body->phase, body->attack,
                                         known->pose)) return 0;
    size = known->scale * body->size;
    for (unsigned i = 0; i < known->sculpt.indexCount; ++i) {
        const unsigned vertex = known->sculpt.indices[i];
        const float *from = known->pose[vertex];
        const float p[3] = { from[0] * size, from[1] * size, from[2] * size };
        memset(&out[i], 0, sizeof(out[i]));
        place(body, turn, p, from + 3, &out[i]);
        memcpy(out[i].uv, known->sculpt.vertices[vertex].uv, sizeof(out[i].uv));
    }
    return (int)known->sculpt.indexCount;
}

const uint8_t *dm2_modern_body_skin(int file)
{
    Body *body = load_body(file);
    /* Dropped after an upload, and wanted again. */
    if (body && !body->skin) body->skin = dm1_modern_creature_skin_load(file);
    return body ? body->skin : NULL;
}

void dm2_modern_body_drop_skin(int file)
{
    if (file < 0 || file >= DM2_BODY_FILES) return;
    free(s_bodies[file].skin);
    s_bodies[file].skin = NULL;
}

void dm2_modern_bodies_free(void)
{
    for (int i = 0; i < DM2_BODY_FILES; ++i) {
        dm1_modern_creature_sculpt_free(&s_bodies[i].sculpt);
        free(s_bodies[i].pose);
        free(s_bodies[i].skin);
    }
    memset(s_bodies, 0, sizeof(s_bodies));
}
