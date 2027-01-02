/* The jointed creatures and the scanned items of DM1 and CSB, placed in a
 * DM2 view. See docs/dm1/modern-creature-skins.md for the models. */
#include "dm2_modern_bodies.h"

#include "dm1_modern_creature_sculpt.h"
#include "dm1_modern_creature_skin.h"
#include "dm1_modern_item_mesh.h"

#include <SDL3/SDL.h>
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

/* The fine surface of a scanned item. */
static struct { int tried; uint16_t *uv; uint8_t *pages; } s_items[DM2_ITEM_FILES];

/* The body, or the maps of an item, that another thread reads. Only that
 * thread touches them until it is finished. */
static struct {
    SDL_Thread *thread;
    SDL_AtomicInt finished;
    int file, item; /* one of them is 0 */
} s_reader;

static Body *read_body(int file);

/* Files from 300 on share the files of another body and have colors of their
 * own. Most are those of the editions with sixteen colors, Amiga and FM Towns. */
static int body_source(int file)
{
    static const uint16_t shared[][2] = { {300, 100}, {309, 109}, {310, 109}, {313, 113}, {314, 213}, {316, 8}, {328, 128},
        {329, 129}, {330, 131}, {331, 131}, {332, 14}, {344, 44}, {345, 44}, {366, 166} };
    for (size_t i = 0; i < sizeof(shared) / sizeof(shared[0]); ++i)
        if (shared[i][0] == file) return shared[i][1];
    return file;
}

static float between(float x, float low, float high)
{
    const float t = fminf(1.0f, fmaxf(0.0f, (x - low) / (high - low)));
    return t * t * (3 - 2 * t);
}

static void old_color(int file, float c[3])
{
    const float light = 0.30f * c[0] + 0.59f * c[1] + 0.11f * c[2];
    const float top = fmaxf(c[0], fmaxf(c[1], c[2])), low = fminf(c[0], fminf(c[1], c[2]));
    const float strong = top > 0.02f ? (top - low) / top : 0;
    const float warm = c[0] / fmaxf(c[1], 0.01f);
    float to[3] = { c[0], c[1], c[2] }, part = 1;
    switch (file) {
    case 300: { /* brown with green patches */
        const float patch = between(c[1] / fmaxf(c[0], 0.01f), 0.80f, 0.95f) * between(strong, 0.25f, 0.45f);
        to[0] = c[0] * (1.18f - 0.88f * patch);
        to[1] = c[1] * (0.96f + 0.02f * patch);
        to[2] = c[2] * (0.72f - 0.30f * patch);
        break;
    }
    case 309: { /* black with red veins and yellow eyes */
        const float vein = between(c[2] - c[1], 0.08f, 0.22f), eye = between(c[0] - c[2], 0.25f, 0.45f);
        const float dark = 0.38f * light;
        to[0] = dark + vein * (1.55f * light + 0.10f - dark);
        to[1] = dark + vein * (0.18f * light - dark);
        to[2] = dark + vein * (0.15f * light - dark);
        to[0] += eye * (1.05f * c[0] - to[0]);
        to[1] += eye * (1.00f * c[0] - to[1]);
        to[2] += eye * (0.35f * c[0] - to[2]);
        break;
    }
    case 328: { /* red-brown with gray wings */
        const float skin = between(warm, 1.22f, 1.50f);
        to[0] = light * (1.10f - 0.32f * skin);
        to[1] = light * (0.46f + 0.29f * skin);
        to[2] = light * (0.22f + 0.49f * skin);
        break;
    }
    case 310: { /* PC: black below its purple crown, with orange eyes */
        const float crown = between(c[2] - c[1], 0.08f, 0.20f), eye = between(c[0] - c[2], 0.25f, 0.45f);
        const float keep = 0.42f + 0.45f * fmaxf(crown, eye);
        const float flat = 0.75f * (1 - fmaxf(crown, eye));
        for (int k = 0; k < 3; ++k) to[k] = keep * (c[k] + flat * (light - c[k]));
        to[1] *= 1 - 0.35f * eye;
        for (int k = 0; k < 2; ++k) to[k] *= 1 + 0.5f * eye;
        break;
    }
    case 313: { /* the beaked plant of every edition is green, with a red sprout */
        const float red = between(warm, 1.45f, 1.9f);
        to[0] = light * (0.22f + 1.50f * red);
        to[1] = light * (1.30f - 1.05f * red);
        to[2] = light * (0.20f - 0.05f * red);
        break;
    }
    case 316: /* a gray wraith */
        to[0] = to[1] = to[2] = light;
        break;
    case 329: { /* PC: a green archer with a yellow belly and yellow horns */
        const float belly = between(c[1] - c[2], 0.13f, 0.22f) * between(light, 0.30f, 0.42f);
        to[0] = light * (0.22f + 0.88f * belly);
        to[1] = light * (0.90f + 0.02f * belly);
        to[2] = light * (0.20f - 0.08f * belly);
        part = 1 - between(warm, 1.5f, 1.8f);
        break;
    }
    case 330: /* PC: a gray robe, still with its red and yellow */
        part = 1 - between(strong, 0.45f, 0.65f);
        to[0] = to[1] = 0.60f * light;
        to[2] = 0.56f * light;
        break;
    case 331: /* a dark gray robe, still with its red and yellow */
        part = 1 - between(strong, 0.45f, 0.65f);
        to[0] = 0.24f * light;
        to[1] = 0.28f * light;
        to[2] = 0.25f * light;
        break;
    case 332: /* the mage of every edition has a gray habit */
        to[0] = to[1] = 1.15f * light;
        to[2] = 1.08f * light;
        break;
    case 344: /* PC: a gray wolf, still with its eyes and mouth */
        part = 1 - between(warm, 1.3f, 1.7f) * between(top, 0.20f, 0.35f);
        to[0] = to[1] = to[2] = 0.10f + 1.5f * light;
        break;
    case 345: /* with sixteen colors its coat is an olive gray */
        part = 1 - between(warm, 1.3f, 1.7f) * between(top, 0.20f, 0.35f);
        to[0] = 0.10f + 1.45f * light;
        to[1] = 0.09f + 1.35f * light;
        to[2] = 0.05f + 1.0f * light;
        break;
    case 366: { /* a gray shirt, a black beard and red-brown trousers */
        const float hair = between(warm, 1.75f, 2.1f), cloth = between(warm, 1.38f, 1.50f) * (1 - hair);
        const float shade = light * (1 - 0.62f * hair);
        to[0] = shade * (1 + 0.10f * cloth);
        to[1] = shade * (1 - 0.52f * cloth);
        to[2] = shade * (1 - 0.72f * cloth);
        break;
    }
    default:
        return;
    }
    for (int k = 0; k < 3; ++k) c[k] = fminf(1.0f, fmaxf(0.0f, c[k] + part * (to[k] - c[k])));
}

/* The oak is whole in the Amiga and FM Towns editions: the bark beside each of
 * its two hollows covers their black inside. */
static void close_hollows(uint8_t *skin)
{
    enum { SIDE = 2048 };
    /* The place of a hollow, and where a strip of bark begins and ends. */
    static const short holes[2][6] = { {398, 610, 1490, 1742, 616, 722}, {896, 1040, 1545, 1792, 898, 812} };
    for (int h = 0; h < 2; ++h) {
        const short *at = holes[h];
        const int wide = abs(at[5] - at[4]), way = at[5] > at[4] ? 1 : -1;
        for (int y = at[2]; y < at[3]; ++y)
            for (int x = at[0]; x < at[1]; ++x) {
                uint8_t *row = skin + 4 * (size_t)y * SIDE, *to = row + 4 * (size_t)x;
                const float dark = 1 - between(fmaxf(to[0], fmaxf(to[1], to[2])) / 255.0f, 0.13f, 0.24f);
                /* There and back again along the strip. */
                const int step = (way > 0 ? at[4] - x : x - at[4]) % (2 * wide);
                const uint8_t *bark = row + 4 * (size_t)(at[4] + way * (step < wide ? step : 2 * wide - step));
                if (to[DM1_MODERN_SKIN_BYTES + 2] < 220) to[DM1_MODERN_SKIN_BYTES + 2] = 220;
                if (step >= 0)
                    for (int k = 0; k < 3; ++k) to[k] = (uint8_t)((float)to[k] + dark * ((float)bark[k] - (float)to[k]));
            }
    }
    /* The deeper ones and the ends of its boughs are dark and shaded. They get
     * the bark of one large piece, there and back again, and lose the shade. */
    enum { LEFT = 385, TOP = 1045, WIDE = 240, TALL = 280 };
    static const short deep[12][4] = {
        {70, 527, 219, 750}, {1097, 1479, 1202, 1694}, {1251, 1624, 1475, 1821}, {1562, 1031, 1747, 1246},
        {1510, 1657, 1646, 1808}, {79, 136, 206, 259}, {1185, 377, 1325, 455}, {812, 640, 1005, 768},
        {1202, 632, 1312, 702}, {500, 1718, 614, 1791}, {710, 1668, 806, 1815}, {645, 1054, 703, 1160} };
    for (int h = 0; h < 12; ++h)
        for (int y = deep[h][1]; y < deep[h][3]; ++y)
            for (int x = deep[h][0]; x < deep[h][2]; ++x) {
                uint8_t *to = skin + 4 * ((size_t)y * SIDE + (size_t)x), *shade = to + DM1_MODERN_SKIN_BYTES + 2;
                const float part = 1 - between(fmaxf(to[0], fmaxf(to[1], to[2])), 90.0f, 140.0f);
                const int i = x % (2 * WIDE), j = y % (2 * TALL);
                const uint8_t *bark = skin + 4 * ((size_t)(TOP + (j < TALL ? j : 2 * TALL - j)) * SIDE +
                                                  (size_t)(LEFT + (i < WIDE ? i : 2 * WIDE - i)));
                for (int k = 0; k < 3; ++k) to[k] = (uint8_t)((float)to[k] + part * (0.9f * (float)bark[k] - (float)to[k]));
                if (*shade < 220) *shade = 220;
            }
}

static uint8_t *load_skin(int file)
{
    uint8_t *skin = dm1_modern_creature_skin_load(body_source(file));
    if (skin && file == 314) close_hollows(skin);
    else if (skin && body_source(file) != file)
        for (size_t i = 0; i < (size_t)DM1_MODERN_SKIN_BYTES; i += 4) {
            float c[3] = { skin[i] / 255.0f, skin[i + 1] / 255.0f, skin[i + 2] / 255.0f };
            old_color(file, c);
            for (int k = 0; k < 3; ++k) skin[i + k] = (uint8_t)(255.0f * c[k] + 0.5f);
        }
    return skin;
}

static int SDLCALL reader(void *unused)
{
    Body *body;
    (void)unused;
    SDL_SetCurrentThreadPriority(SDL_THREAD_PRIORITY_LOW);
    if (s_reader.item) {
        s_items[s_reader.item].pages = dm1_modern_item_skin_load((unsigned)s_reader.item);
        SDL_SetAtomicInt(&s_reader.finished, 1);
        return 0;
    }
    body = read_body(s_reader.file);
    if (body && !body->skin) body->skin = load_skin(s_reader.file);
    SDL_SetAtomicInt(&s_reader.finished, 1);
    return 0;
}

static void wait_for_reader(void)
{
    if (s_reader.thread) SDL_WaitThread(s_reader.thread, NULL);
    s_reader.thread = NULL;
}

static Body *load_body(int file)
{
    if (s_reader.thread && !s_reader.item && s_reader.file == file) wait_for_reader();
    return read_body(file);
}

int dm2_modern_body_expect(int file)
{
    const Body *body;
    if (file < 1 || file >= DM2_BODY_FILES) return -1;
    if (s_reader.thread && !SDL_GetAtomicInt(&s_reader.finished)) return 0;
    wait_for_reader();
    body = &s_bodies[file];
    if (body->tried && !body->pose) return -1;
    if (body->tried && body->skin) return 1;
    s_reader.file = file;
    s_reader.item = 0;
    SDL_SetAtomicInt(&s_reader.finished, 0);
    s_reader.thread = SDL_CreateThread(reader, "DM2 creature", NULL);
    return s_reader.thread ? 0 : -1;
}

static Body *read_body(int file)
{
    Body *body;
    if (file < 0 || file >= DM2_BODY_FILES) return NULL;
    body = &s_bodies[file];
    if (!body->tried) {
        float top = 0;
        body->tried = 1;
        /* The three merchants (34, 67 and 68) differ only in their colors. */
        if (!dm1_modern_creature_sculpt_load(file == 167 || file == 168 ? 134 :
                                             file == 467 || file == 468 ? 434 : body_source(file),
                                             &body->sculpt)) return NULL;
        body->pose = malloc((size_t)body->sculpt.vertexCount * sizeof(*body->pose));
        body->skin = body->pose ? load_skin(file) : NULL;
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
        if (file != 118 && (body_source(file) < 207 || file >= 400) && body->scale * top > 0.68f) body->scale = 0.68f / top;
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
    if (model && dm1_modern_scan_solid((unsigned)body->graphic, both)) {
        scale[1] = BODY_PIXEL * rise * both[0];
        scale[2] = BODY_PIXEL * both[1];
    }
    if (model) return model;
    model = dm1_modern_floor_authored_import((unsigned)body->item,
        (unsigned)body->subtype, (unsigned)body->graphic, both);
    scale[0] = scale[2] = BODY_PIXEL * both[0];
    scale[1] = BODY_PIXEL * both[1];
    return model;
}

/* The items that dm2_modern_crafts.inc builds, by GDAT category. Low things
 * lean a little, so that one sees them from above as in their picture. The
 * balls of category 15 are creatures that float about; 1000 more is one with
 * its spikes out. */
float dm2_modern_craft_tilt(int category, int type)
{
    static const struct { uint8_t category, first, last; float tilt; } crafts[] = {
        { 15, 27, 27, 1.0f }, { 15, 42, 43, 1.0f }, { 15, 48, 53, 1.0f },
        { 15, 69, 69, 1.0f }, { 15, 76, 76, 1.0f }, { 15, 87, 87, 1.0f },
        { 16, 7, 7, 0.55f }, { 16, 17, 17, 0.55f }, { 16, 26, 28, 0.55f }, { 16, 29, 29, 0.50f }, { 16, 33, 33, 0.55f }, { 16, 35, 37, 0.50f },
        { 16, 39, 43, 0.55f }, { 17, 0, 1, 0.55f }, { 17, 9, 9, 0.60f }, { 17, 11, 11, 0.50f },
        { 17, 15, 15, 0.50f }, { 17, 19, 19, 0.50f }, { 17, 21, 23, 0.60f }, { 17, 28, 35, 0.55f },
        { 17, 37, 37, 0.50f }, { 17, 42, 48, 0.60f }, { 17, 51, 51, 1.25f }, { 17, 52, 52, 0.55f },
        { 20, 1, 3, 0.55f }, { 20, 8, 11, 0.45f }, { 21, 2, 3, 0.45f }, { 21, 6, 8, 0.55f },
        { 21, 26, 28, 0.60f }, { 21, 30, 30, 0.90f }, { 21, 33, 33, 0.60f }, { 21, 34, 34, 0.90f },
        { 21, 36, 36, 0.28f }, { 21, 37, 41, 0.50f }, { 21, 44, 44, 0.45f }, { 21, 47, 49, 0.55f }, { 21, 50, 50, 1.25f },
        { 21, 51, 51, 0.90f }, { 21, 53, 54, 0.45f }, { 21, 55, 55, 0.80f }, { 21, 56, 56, 0.60f },
        { 21, 57, 57, 1.15f }, { 21, 58, 58, 0.70f }, { 21, 59, 59, 0.80f }, { 21, 60, 60, 1.30f },
        { 21, 61, 64, 0.60f }, { 21, 66, 66, 1.25f } };
    if (category == 14) return 1.5707963f;
    if (category == 15) type %= 1000;
    for (size_t i = 0; i < sizeof(crafts) / sizeof(crafts[0]); ++i)
        if (crafts[i].category == category && type >= crafts[i].first && type <= crafts[i].last)
            return crafts[i].tilt;
    return 0;
}

int dm2_modern_body_known(const DM2_ModernBody *body)
{
    float scale[3];
    if (!body) return 0;
    if (body->kind == 2) return dm2_modern_craft_tilt(body->item, body->subtype) > 0;
    return body->kind ? load_item(body, scale) != NULL : load_body(body->model) != NULL;
}

/* Model z leads along the body's way and model x to its left. It leans about x
 * before it turns. */
static void place(const DM2_ModernBody *body, const float turn[4], const float from[3],
                  const float facing[3], DM2_ModernMeshVertex *v)
{
    const float p[3] = { from[0], from[1] * turn[3] + from[2] * turn[2],
                         from[2] * turn[3] - from[1] * turn[2] };
    const float n[3] = { facing[0], facing[1] * turn[3] + facing[2] * turn[2],
                         facing[2] * turn[3] - facing[1] * turn[2] };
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

int dm2_modern_item_maps(const DM2_ModernBody *body)
{
    float scale[3];
    const DM1ModernItemImport *model;
    int graphic;
    /* Flasks are glass. */
    if (body->kind != 1 || body->item == THING_TYPE_POTION) return 0;
    model = load_item(body, scale);
    graphic = model ? (int)dm1_modern_scan_graphic(model) : 0;
    if (graphic < 1 || graphic >= DM2_ITEM_FILES) return 0;
    if (!s_items[graphic].tried) {
        s_items[graphic].tried = 1;
        /* Neither does anything that glows take the maps. */
        for (unsigned i = 0; i < model->rest->vertexCount; ++i)
            if (model->rest->vertices[i].material) return 0;
        s_items[graphic].uv = dm1_modern_item_skin_corners((unsigned)graphic, model->rest->indexCount);
    }
    return s_items[graphic].uv ? graphic : 0;
}

const uint8_t *dm2_modern_item_skin(int graphic, int wait)
{
    if (graphic < 1 || graphic >= DM2_ITEM_FILES || !s_items[graphic].uv) return NULL;
    if (s_reader.thread && (wait || SDL_GetAtomicInt(&s_reader.finished))) wait_for_reader();
    if (s_reader.thread) return NULL;
    if (!s_items[graphic].pages && !wait) {
        /* A thread that left nothing found no file to read. */
        if (s_reader.item == graphic) {
            free(s_items[graphic].uv);
            s_items[graphic].uv = NULL;
            s_reader.item = 0;
            return NULL;
        }
        s_reader.file = 0;
        s_reader.item = graphic;
        SDL_SetAtomicInt(&s_reader.finished, 0);
        s_reader.thread = SDL_CreateThread(reader, "DM2 item", NULL);
        return NULL;
    }
    if (!s_items[graphic].pages) s_items[graphic].pages = dm1_modern_item_skin_load((unsigned)graphic);
    return s_items[graphic].pages;
}

void dm2_modern_item_drop_skin(int graphic)
{
    if (graphic < 1 || graphic >= DM2_ITEM_FILES) return;
    if (s_reader.thread && s_reader.item == graphic) wait_for_reader();
    free(s_items[graphic].pages);
    s_items[graphic].pages = NULL;
    if (s_reader.item == graphic) s_reader.item = 0;
}

static int build_item(const DM2_ModernBody *body, const float turn[4],
                      DM2_ModernMeshVertex *out, int capacity)
{
    float scale[3];
    const DM1ModernItemImport *model = load_item(body, scale);
    const int graphic = dm2_modern_item_maps(body);
    const uint16_t *uv = graphic ? s_items[graphic].uv : NULL;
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
        for (int k = 0; uv && k < 2; ++k) out[i].uv[k] = (float)uv[2 * i + (unsigned)k] / 65535.0f;
        memcpy(out[i].color, s->baseColor, sizeof(out[i].color));
        out[i].surface[0] = s->roughness;
        out[i].surface[1] = s->metallic;
        out[i].surface[2] = glow[0] + glow[1] + glow[2];
        if (body->item == THING_TYPE_POTION)
            paint_glass(&out[i], v->y / 1.8f, body->tint);
        else
            for (int k = 0; k < 3; ++k) out[i].color[k] *= body->tint[k];
        if (body->band[1] > 0 && high > low) {
            /* A yellow strap across the red plate of the Amiga and FM Towns. */
            static const float gold[3] = { 1.0f, 0.62f, 0.02f };
            const float along = (v->x - low) / (high - low) + body->band[2] * v->z / (high - low);
            const float bright = out[i].color[0] / fmaxf(body->tint[0], 0.01f);
            if (fabsf(along - body->band[0]) < body->band[1])
                for (int k = 0; k < 3; ++k) out[i].color[k] = 1.5f * bright * gold[k];
        }
    }
    return (int)model->rest->indexCount;
}

int dm2_modern_body_build(const DM2_ModernBody *body, DM2_ModernMeshVertex *out,
                          int capacity)
{
    const float turn[4] = { sinf(body->turn), cosf(body->turn), sinf(body->lean), cosf(body->lean) };
    const Body *known;
    float size, mirror, stretch, tall;
    if (body->kind) return build_item(body, turn, out, capacity);
    known = load_body(body->model);
    if (!known || known->sculpt.indexCount > (unsigned)capacity ||
        !dm1_modern_creature_sculpt_pose(&known->sculpt, body->phase, body->attack,
                                         known->pose)) return 0;
    size = known->scale * body->size;
    mirror = body->width < 0 ? -1.0f : 1.0f;
    stretch = body->part > 0 ? body->part : 1.0f;
    tall = body->tall > 0 ? body->tall : 1.0f;
    for (unsigned i = 0; i < known->sculpt.indexCount; ++i) {
        const unsigned vertex = known->sculpt.indices[i];
        const float *from = known->pose[vertex];
        const float p[3] = { mirror * from[0] * size, from[1] * size * tall,
                             from[2] * size * stretch };
        const float n[3] = { mirror * from[3], from[4] / tall, from[5] / stretch };
        memset(&out[i], 0, sizeof(out[i]));
        place(body, turn, p, n, &out[i]);
        memcpy(out[i].uv, known->sculpt.vertices[vertex].uv, sizeof(out[i].uv));
    }
    return (int)known->sculpt.indexCount;
}

const uint8_t *dm2_modern_body_skin(int file)
{
    Body *body = load_body(file);
    /* Dropped after an upload, and wanted again. */
    if (body && !body->skin) body->skin = load_skin(file);
    return body ? body->skin : NULL;
}

void dm2_modern_body_drop_skin(int file)
{
    if (file < 0 || file >= DM2_BODY_FILES) return;
    if (s_reader.thread && !s_reader.item && s_reader.file == file) wait_for_reader();
    free(s_bodies[file].skin);
    s_bodies[file].skin = NULL;
}

void dm2_modern_bodies_free(void)
{
    wait_for_reader();
    for (int i = 0; i < DM2_BODY_FILES; ++i) {
        dm1_modern_creature_sculpt_free(&s_bodies[i].sculpt);
        free(s_bodies[i].pose);
        free(s_bodies[i].skin);
    }
    memset(s_bodies, 0, sizeof(s_bodies));
    for (int i = 0; i < DM2_ITEM_FILES; ++i) {
        free(s_items[i].uv);
        free(s_items[i].pages);
    }
    memset(s_items, 0, sizeof(s_items));
    s_reader.item = 0;
}
