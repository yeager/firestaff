/* DM2 Modern: turns the recorded V1 view into a 3D scene. The walls, floor
 * and ceiling are built from the map. Everything else is the original
 * picture, enlarged smoothly and placed at the depth of its square, so
 * nothing is lost and every click lands where it does in Original. */
#include "m11_dm2_modern.h"

#include "dm2_modern_tap.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_dungeon_loader.h"
#include "dm2_v1_runtime.h"
#include "m11_csb_modern_hud.h"
#include "m11_modern_hud_scaler.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { VIEW_X = 0, VIEW_Y = 40, VIEW_W = DM2_MODERN_VIEW_W,
       VIEW_H = DM2_MODERN_VIEW_H, PICTURE_SLOTS = 384, NOBODY = 100 };

typedef struct EnlargedPicture {
    uint64_t key;
    uint32_t used;
    int w, h;
    uint8_t *rgba;
} EnlargedPicture;

static DM2_ModernRender s_render;
static DM2_ModernBodyKnown s_known;
static EnlargedPicture s_pictures[PICTURE_SLOTS];
static uint32_t s_clock;
static uint64_t s_milliseconds;
static int s_moving;
static int s_sides; /* squares beside the view that are shown */
static int8_t s_nicheOwner[DM2_SCENE_NICHE_MAX];
static DM2_ModernScene s_scene;

void M11_Dm2Modern_SetRenderer(DM2_ModernRender render)
{
    s_render = render;
    dm2_modern_set_available(render != NULL);
}

int dm2_modern_fixture_known(int type)
{
    switch (type) {
    case 4: case 5: case 6: case 7: case 8: case 19: case 20: case 22: case 25: case 36:
    case 37: case 39: case 45: case 57: case 59: case 60: case 77: case 85:
        return 1;
    default:
        return 0;
    }
}

void M11_Dm2Modern_SetBodies(DM2_ModernBodyKnown known)
{
    s_known = known;
}

void M11_Dm2Modern_SetClock(uint64_t milliseconds)
{
    s_milliseconds = milliseconds;
}

int M11_Dm2Modern_Moving(void)
{
    return s_moving;
}

static float linear6(uint8_t v)
{
    return powf((float)v / 63.0f, 2.2f);
}

/* Enlarge colors and outline apart. Colors spread into the transparent
 * area first, so no key color bleeds into the edge. */
static uint8_t *enlarge(const uint8_t *page, const uint8_t *mask, int w, int h,
                        const uint8_t palette[256][3], int scale)
{
    static const uint8_t outline[256][3] = { {0,0,0}, {255,255,255} };
    M11_ModernHudScaler colors = {0}, edge = {0};
    const size_t size = (size_t)w * (size_t)h;
    const size_t bytes = size * (size_t)scale * (size_t)scale * 4u;
    uint8_t expanded[256][3];
    uint8_t *rgba = malloc(bytes), *alpha = malloc(bytes);
    uint8_t *filled = malloc(size), *known = malloc(size);
    int ok = 0;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c)
            expanded[i][c] = (uint8_t)((palette[i][c] << 2) | (palette[i][c] >> 4));
    if (rgba && alpha && filled && known) {
        memcpy(filled, page, size);
        memcpy(known, mask, size);
        for (int pass = 0; pass < 3; ++pass) {
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x) {
                    static const int8_t near[8][2] = { {-1,0}, {1,0}, {0,-1},
                        {0,1}, {-1,-1}, {1,-1}, {-1,1}, {1,1} };
                    const size_t at = (size_t)y * (size_t)w + (size_t)x;
                    if (known[at]) continue;
                    for (int k = 0; k < 8; ++k) {
                        const int nx = x + near[k][0], ny = y + near[k][1];
                        const size_t from = (size_t)ny * (size_t)w + (size_t)nx;
                        if (nx < 0 || ny < 0 || nx >= w || ny >= h ||
                            !known[from] || known[from] == pass + 2) continue;
                        filled[at] = filled[from];
                        known[at] = (uint8_t)(pass + 2);
                        break;
                    }
                }
        }
        ok = m11_modern_hud_scaler_draw(&colors, filled, w, h,
                 (const uint8_t (*)[3])expanded, NULL, 0, scale, rgba,
                 (size_t)w * (size_t)scale * 4u) &&
             m11_modern_hud_scaler_draw(&edge, mask, w, h, outline, NULL, 0,
                 scale, alpha, (size_t)w * (size_t)scale * 4u);
        if (ok)
            for (size_t i = 0; i < bytes; i += 4) rgba[i + 3] = alpha[i];
    }
    m11_modern_hud_scaler_destroy(&colors);
    m11_modern_hud_scaler_destroy(&edge);
    free(filled);
    free(known);
    free(alpha);
    if (!ok) { free(rgba); rgba = NULL; }
    return rgba;
}

static uint64_t palette_hash(const uint8_t palette[256][3])
{
    uint64_t hash = 1469598103934665603ull;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c) hash = (hash ^ palette[i][c]) * 1099511628211ull;
    return hash;
}

static const EnlargedPicture *picture_image(const DM2_ModernPicture *p,
    const uint8_t palette[256][3], uint64_t palette_key, int output_scale)
{
    const size_t size = (size_t)p->source_w * (size_t)p->source_h;
    EnlargedPicture *slot = &s_pictures[0];
    uint64_t key;
    uint8_t *page, *mask;
    int scale;
    if (p->source_w < 1 || p->source_h < 1 || p->w < 1 || p->h < 1) return NULL;
    scale = (output_scale * p->w + p->source_w - 1) / p->source_w;
    if (scale < 2) scale = 2;
    if (scale > 8) scale = 8;
    key = ((uint64_t)p->hash << 20 ^ palette_key) * 1099511628211ull;
    key = (key ^ (uint64_t)((unsigned)scale | (unsigned)p->source_w << 4 |
                            (unsigned)p->source_h << 16)) * 1099511628211ull;
    for (int i = 0; i < PICTURE_SLOTS; ++i) {
        EnlargedPicture *q = &s_pictures[i];
        if (q->rgba && q->key == key) { q->used = s_clock; return q; }
        if (slot->rgba && (!q->rgba || q->used < slot->used)) slot = q;
    }
    page = malloc(size);
    mask = malloc(size);
    if (page && mask) {
        for (size_t i = 0; i < size; ++i) {
            page[i] = p->map[p->pixels[i]];
            mask[i] = p->key < 0 || p->pixels[i] != (uint8_t)p->key;
        }
        free(slot->rgba);
        memset(slot, 0, sizeof(*slot));
        slot->rgba = enlarge(page, mask, p->source_w, p->source_h, palette, scale);
        slot->w = p->source_w * scale;
        slot->h = p->source_h * scale;
        slot->key = key;
        slot->used = s_clock;
    }
    free(page);
    free(mask);
    return slot->rgba && slot->key == key ? slot : NULL;
}

/* The mean color of a stone picture gives the pigment of its graphics set. */
typedef struct Average { double sum[3], count; } Average;

static void add_average(Average *a, const DM2_ModernPicture *p,
                        const uint8_t palette[256][3])
{
    const int size = p->source_w * p->source_h;
    for (int i = 0; i < size; i += 3) {
        const uint8_t *c;
        if (p->key >= 0 && p->pixels[i] == (uint8_t)p->key) continue;
        c = palette[p->map[p->pixels[i]]];
        for (int k = 0; k < 3; ++k) a->sum[k] += linear6(c[k]);
        a->count += 1.0;
    }
}

static float stone_tint(const Average *a, const float usual[3], float out[3])
{
    float mean[3], luminance;
    if (a->count < 1.0) {
        memcpy(out, usual, 3 * sizeof(float));
        return 0.0f;
    }
    for (int i = 0; i < 3; ++i) mean[i] = (float)(a->sum[i] / a->count);
    luminance = 0.2126f * mean[0] + 0.7152f * mean[1] + 0.0722f * mean[2];
    for (int i = 0; i < 3; ++i) {
        const float hue = luminance > 0.0005f ? mean[i] / luminance : 1.0f;
        out[i] = powf(hue, 0.8f);
        /* The torch reddens orange rock. Take that back in the pigment. */
        if (i == 1 && mean[0] > luminance)
            out[i] *= 1.0f + 0.10f * fminf(mean[0] / luminance - 1.0f, 1.2f);
        /* A few palette steps above black say little about the hue. */
        out[i] = usual[i] + (out[i] - usual[i]) *
            fminf(1.0f, fmaxf(0.0f, (luminance - 0.0015f) / 0.006f));
    }
    return luminance;
}

static int square_is_open(const DM2_V1_DungeonData *dungeon, int map, int x, int y)
{
    int raw, kind;
    if (x < 0 || y < 0 || x >= dungeon->level_widths[map] ||
        y >= dungeon->level_heights[map]) return 0;
    raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
    if (raw < 0) return 0;
    kind = (raw >> 5) & 7;
    /* SKULLWIN c_tim_proc.cpp:3875 ACTUATE_TRICKWALL opens with bit 2. */
    return kind != 0 && kind != 7 && (kind != 6 || (raw & 4));
}

/* SKWINSPX skguivwp.cpp:2660-2679: bit 3 of a stair square is the axis of
 * the flight and bit 2 tells up from down. The entrance is its open end. */
static void add_stairs(const DM2_V1_DungeonData *dungeon, int map,
                       DM2_ModernScene *scene, int row, int column)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    const int d = scene->direction;
    const int ahead = row - DM2_SCENE_BEHIND, side = column - DM2_SCENE_ASIDE;
    const int x = scene->party_x + dx[d] * ahead + dx[(d + 1) & 3] * side;
    const int y = scene->party_y + dy[d] * ahead + dy[(d + 1) & 3] * side;
    int raw;
    if (!scene->cells[row][column]) return;
    raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
    if (((raw >> 5) & 7) != 3) return;
    for (int end = 0; end < 2; ++end) {
        /* Map directions 0 and 2 lie on the axis with bit 3 set. */
        const int way = ((raw & 8) ? 0 : 1) + end * 2;
        if (!square_is_open(dungeon, map, x + dx[way], y + dy[way])) continue;
        scene->cells[row][column] = (uint8_t)(DM2_SCENE_OPEN | DM2_SCENE_STAIRS |
            ((raw & 4) ? DM2_SCENE_STAIRS_UP : 0) |
            (((way - d) & 3) << DM2_SCENE_ENTRANCE_SHIFT));
        return;
    }
}

/* Carves the alcove of a picture into its wall. Returns zero for one that
 * keeps its picture: a machine or the roots of a hedge. */
/* Whether a wall picture lies on the wall beside the way, not across it. */
static int on_side_wall(const DM2_ModernScene *scene, const DM2_ModernPicture *p, int aside)
{
    const int row = p->forward + DM2_SCENE_BEHIND;
    const int column = p->side + aside + DM2_SCENE_ASIDE;
    const int way = column + (p->side > 0 ? -1 : 1);
    const float f = (float)p->forward, s = (float)p->side;
    const float middle = (float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X;
    const float front = DM2_SCENE_FOCAL * s / (f - 0.5f + DM2_SCENE_EYE);
    const float beside = DM2_SCENE_FOCAL * (s - (s > 0 ? 0.5f : -0.5f)) / (f + DM2_SCENE_EYE);
    if (!p->side) return 0;
    if (row > 0 && row < DM2_SCENE_ROWS && column >= 0 && column < DM2_SCENE_COLUMNS &&
        way >= 0 && way < DM2_SCENE_COLUMNS) {
        /* Often only one of the two walls faces an open square. */
        const int before = scene->cells[row - 1][column] != 0;
        const int along = scene->cells[row][way] != 0;
        if (before != along) return along;
    }
    return fabsf(middle - front) > fabsf(middle - beside);
}

static int add_niche(DM2_ModernScene *scene, const DM2_ModernPicture *p, int aside)
{
    /* WALL_GFX 1 is Skullkeep's cut alcove and 38 the hole in a cave wall.
     * Both frames are measured one square ahead, where a square is
     * FOCAL / (0.5 + EYE) = 160 pixels wide. */
    static const DM2_ModernNiche shapes[2] = {
        { 0, 0, 0, 0, 0.281f, -0.334f, 0.016f },
        { 0, 0, 0, 1, 0.200f, -0.265f, 0.000f } };
    const DM2_ModernNiche *shape = p->index == 1 ? &shapes[0]
                                 : p->index == 38 ? &shapes[1] : NULL;
    DM2_ModernNiche niche;
    if (!shape) return 0;
    niche = *shape;
    if (!on_side_wall(scene, p, aside)) {
        niche.row = (int8_t)(p->forward - 1 + DM2_SCENE_BEHIND);
        niche.column = (int8_t)(p->side + aside + DM2_SCENE_ASIDE);
        niche.side = 0;
    } else {
        niche.row = (int8_t)(p->forward + DM2_SCENE_BEHIND);
        niche.column = (int8_t)(p->side + aside + (p->side > 0 ? -1 : 1) + DM2_SCENE_ASIDE);
        niche.side = p->side > 0 ? 1 : 3;
    }
    for (int i = 0; i < scene->niche_count; ++i)
        /* A second picture in the same alcove is a grille or a web, unless
         * it comes from a view beside the one that carved it. */
        if (!memcmp(&scene->niches[i], &niche, sizeof(niche)))
            return s_nicheOwner[i] != aside;
    if (scene->niche_count >= DM2_SCENE_NICHE_MAX) return 0;
    s_nicheOwner[scene->niche_count] = (int8_t)aside;
    scene->niches[scene->niche_count++] = niche;
    return 1;
}

static int compare_quads(const void *a, const void *b)
{
    const DM2_ModernQuad *x = a, *y = b;
    return x->order > y->order ? -1 : x->order < y->order;
}

static int square_solidity(const DM2_ModernScene *scene, const DM2_ModernPicture *p)
{
    const int row = p->forward + DM2_SCENE_BEHIND;
    const int column = p->side + DM2_SCENE_ASIDE;
    return row < 0 || row >= DM2_SCENE_ROWS || column < 0 ||
        column >= DM2_SCENE_COLUMNS || !scene->cells[row][column];
}

/* Where a picture hides behind walls (z) and when it is drawn (order). */
static int place_picture(const DM2_ModernScene *scene, const DM2_ModernPicture *p,
                         int index, DM2_ModernQuad *quad)
{
    const float f = (float)p->forward, step = (float)index * 0.0005f;
    const float foot = (float)(p->y + p->h) - DM2_SCENE_HORIZON;
    const int solid = square_solidity(scene, p);
    /* Rock and leaves stand out from the wall of their square. */
    const float off = scene->style == 2 ? 0.68f : scene->style ? 0.62f : 0.50f;
    float ground;
    switch (p->kind) {
    case DM2_MODERN_PLANE:
        /* Outdoors the ceiling picture is the sky. */
        if (!scene->sky || p->y + p->h / 2 >= VIEW_H / 2) return 0;
        quad->z = 40.0f; quad->order = 50.0f; return 1;
    case DM2_MODERN_ENVIRONMENT:
        quad->z = 30.0f; quad->order = 40.0f - step; return 1;
    case DM2_MODERN_ORNAMENT: case DM2_MODERN_ALCOVE:
        quad->z = f - off - 0.02f; quad->order = f - 0.4f - step; return 1;
    case DM2_MODERN_FLOOR:
        quad->z = f - 0.49f; quad->order = f + 0.55f - step; return 1;
    case DM2_MODERN_STAIRS:
        /* Real steps replace the picture. */
        if (!solid && (scene->cells[p->forward + DM2_SCENE_BEHIND]
                [p->side + DM2_SCENE_ASIDE] & DM2_SCENE_STAIRS)) return 0;
        quad->z = f - 0.49f; quad->order = f + 0.5f - step; return 1;
    case DM2_MODERN_DOOR_FRAME: case DM2_MODERN_DOOR:
        quad->z = f; quad->order = f - step; return 1;
    case DM2_MODERN_ITEM: case DM2_MODERN_CREATURE: case DM2_MODERN_MISSILE:
        /* Something in a wall square lies in its alcove. */
        ground = foot > 1.0f ? DM2_SCENE_GROUND * DM2_SCENE_FOCAL / foot -
            DM2_SCENE_EYE : f;
        if (ground < f - 0.45f || p->kind == DM2_MODERN_MISSILE) ground = f - 0.45f;
        if (ground > f + 0.45f) ground = f + 0.45f;
        quad->z = solid ? f - off - 0.04f : ground;
        quad->order = solid ? f - 0.45f - step : f - step;
        return 1;
    case DM2_MODERN_OTHER:
        quad->z = -DM2_SCENE_EYE; quad->order = -20.0f - step; return 1;
    default:
        return 0; /* stone is built in 3D and markers have no picture */
    }
}

/* The sparks of a teleporter: soft blue motes on two depths of its square,
 * where the Original scatters single blue pixels. */
static void add_haze(DM2_ModernScene *scene, const DM2_ModernPicture *p,
                     uint32_t moment)
{
    enum { SIDE = 192, TALL = 144, FRAMES = 4, MOTES = 150 };
    static uint8_t *frames[FRAMES];
    const uint32_t now = moment % FRAMES;
    const float s = (float)p->side;
    if (square_solidity(scene, p)) return;
    if (!frames[now]) {
        uint32_t seed = 7919u * (now + 1u);
        uint8_t *image = calloc(SIDE * TALL, 4);
        if (!image) return;
        for (int i = 0; i < SIDE * TALL; ++i) {
            image[i * 4] = 70; image[i * 4 + 1] = 110; image[i * 4 + 2] = 255;
            image[i * 4 + 3] = 20;
        }
        for (int i = 0; i < MOTES; ++i) {
            float x, y, r;
            seed = seed * 1664525u + 1013904223u; x = (float)(seed >> 8) / 16777216.0f * SIDE;
            seed = seed * 1664525u + 1013904223u; y = (float)(seed >> 8) / 16777216.0f * TALL;
            seed = seed * 1664525u + 1013904223u; r = 1.0f + (float)(seed >> 8) / 16777216.0f * 2.2f;
            for (int dy = -6; dy <= 6; ++dy)
                for (int dx = -6; dx <= 6; ++dx) {
                    const int px = (int)x + dx, py = (int)y + dy;
                    const float d2 = (float)(dx * dx + dy * dy) / (r * r);
                    const float glow = 235.0f * expf(-d2);
                    uint8_t *to = image + ((size_t)py * SIDE + (size_t)px) * 4u;
                    if (px < 0 || py < 0 || px >= SIDE || py >= TALL ||
                        glow <= (float)to[3]) continue;
                    to[0] = (uint8_t)(70.0f + 0.45f * glow);
                    to[1] = (uint8_t)(110.0f + 0.40f * glow);
                    to[3] = (uint8_t)glow;
                }
        }
        /* The haze thins out at the edges of its square. */
        for (int y = 0; y < TALL; ++y)
            for (int x = 0; x < SIDE; ++x) {
                const float a = fminf(1.0f, (float)(x < SIDE - 1 - x ? x : SIDE - 1 - x) / 14.0f);
                const float b = fminf(1.0f, (float)(y < TALL - 1 - y ? y : TALL - 1 - y) / 14.0f);
                uint8_t *to = image + (y * SIDE + x) * 4;
                to[3] = (uint8_t)((float)to[3] * a * b * 0.7f);
            }
        frames[now] = image;
    }
    for (int layer = 0; layer < 2; ++layer) {
        const float z = (float)p->forward + (layer ? -0.28f : 0.22f);
        const float size = DM2_SCENE_FOCAL / (z + DM2_SCENE_EYE);
        DM2_ModernQuad *quad;
        if (z < -0.9f || scene->quad_count >= DM2_SCENE_QUAD_MAX) continue;
        quad = &scene->quads[scene->quad_count++];
        memset(quad, 0, sizeof(*quad));
        quad->x = DM2_SCENE_CENTER_X + (s - 0.5f) * size;
        quad->y = DM2_SCENE_HORIZON - DM2_SCENE_ROOF * size;
        quad->w = size;
        quad->h = (DM2_SCENE_ROOF + DM2_SCENE_GROUND) * size;
        quad->z = z;
        quad->order = z;
        quad->flip = layer;
        quad->key = 0x7e1e907100000000ull + now;
        quad->rgba = frames[now];
        quad->texture_w = SIDE;
        quad->texture_h = TALL;
    }
}

/* SKWIN QUERY_CREATURE_PICST places a creature by the 5x5 grid of its
 * square. Row 0 is the far side, seen from the party. */
static void creature_place(const DM2_ModernPicture *p, float *x, float *z)
{
    const int spot = p->spot < 25 ? p->spot : 12;
    *x = (float)p->side + 0.2f * (float)(spot % 5 - 2);
    *z = (float)p->forward - 0.2f * (float)(spot / 5 - 2);
}

static void add_blob(DM2_ModernScene *scene, float x, float z, float radius, float strength)
{
    float *blob;
    if (scene->blob_count >= DM2_SCENE_BLOB_MAX) return;
    blob = scene->blobs[scene->blob_count++];
    blob[0] = x; blob[1] = z; blob[2] = radius; blob[3] = strength;
}

static void add_lamp(DM2_ModernScene *scene, float x, float y, float z, float strength,
                     const float tone[3])
{
    const int i = scene->lamp_count;
    if (i >= DM2_SCENE_LAMP_MAX || z < -1.5f) return;
    scene->lamps[i][0] = x;
    scene->lamps[i][1] = y;
    scene->lamps[i][2] = z;
    scene->lamps[i][3] = strength;
    memcpy(scene->lamp_tones[i], tone, sizeof(scene->lamp_tones[i]));
    ++scene->lamp_count;
}

static void add_effect(DM2_ModernScene *scene, int effect, float x, float z,
                       float low, float high, float wide, float shade)
{
    const float size = DM2_SCENE_FOCAL / (z + DM2_SCENE_EYE);
    static const float glow[3] = { 1.0f, 0.52f, 0.20f };
    DM2_ModernQuad *quad;
    if (effect == 1)
        add_lamp(scene, x, 0.6f * high + 0.4f * low - DM2_SCENE_GROUND, z, 0.55f * wide / 0.32f + 0.1f,
                 glow);
    if (z < -0.9f || scene->quad_count >= DM2_SCENE_QUAD_MAX) return;
    quad = &scene->quads[scene->quad_count++];
    memset(quad, 0, sizeof(*quad));
    quad->x = DM2_SCENE_CENTER_X + (x - 0.5f * wide) * size;
    quad->y = DM2_SCENE_HORIZON + (DM2_SCENE_GROUND - high) * size;
    quad->w = wide * size;
    quad->h = (high - low) * size;
    quad->z = quad->order = z;
    quad->effect = effect;
    quad->relight = shade;
}

/* Pillars, tables and the like are built as geometry. */
static int add_fixture(DM2_ModernScene *scene, const DM2_ModernPicture *p)
{
    DM2_ModernFixture *f;
    if (p->category != 15 || !dm2_modern_fixture_known(p->type)) return 0;
    if (scene->fixture_count >= DM2_SCENE_FIXTURE_MAX) return 0;
    f = &scene->fixtures[scene->fixture_count++];
    f->type = p->type;
    f->heading = (p->heading + scene->direction) & 3;
    creature_place(p, &f->x, &f->z);
    add_blob(scene, f->x, f->z, 0.36f, 0.7f);
    if (p->type == 22) add_effect(scene, 1, f->x, f->z, 0.43f, 0.80f, 0.32f, 1.0f);
    if (p->type == 19 || p->type == 37)
        add_effect(scene, p->type == 19 ? 2 : 3, f->x, f->z, 0.13f, 0.72f, 0.78f, 0.7f);
    return 1;
}

/* Whether a wall picture is built (1), or gets built parts around it (2). */
int dm2_modern_wall_fixture_known(int type)
{
    static const uint8_t built[] = { 4, 8, 12, 15, 25, 33, 35, 44, 56, 58, 59, 60, 61, 62, 64, 67,
                                     71, 74, 75, 78, 84, 86, 87, 99, 100, 121, 122, 125 };
    for (size_t i = 0; i < sizeof(built); ++i) if (built[i] == type) return 1;
    return type == 27 || type == 51 || type == 53 || type == 55 || type == 80 || type == 89 ||
        type == 90 || type == 127 ? 2 : 0;
}

/* Ladders, fences, pipes and the like stand out from their wall. */
static int add_wall_fixture(DM2_ModernScene *scene, const DM2_ModernPicture *p, int beside,
                            float out)
{
    const int known = p->category == 9 ? dm2_modern_wall_fixture_known(p->type) : 0;
    DM2_ModernFixture *f;
    if (!known || scene->fixture_count >= DM2_SCENE_FIXTURE_MAX) return 0;
    f = &scene->fixtures[scene->fixture_count++];
    memset(f, 0, sizeof(*f));
    f->type = p->type;
    f->heading = !beside && (p->flip & 1);
    f->wall = !beside ? 1 : p->side > 0 ? 2 : 3;
    f->x = (float)p->side - (!beside ? 0.0f : p->side > 0 ? 0.5f : -0.5f);
    f->z = (float)p->forward - (beside ? 0.0f : 0.5f);
    f->out = out;
    if (p->type == 25 || p->type == 56) {
        const float away = out + (p->type == 25 ? 0.075f : 0.06f);
        const int hearth = p->type == 56;
        add_effect(scene, 1, f->x + (f->wall == 2 ? -away : f->wall == 3 ? away : 0),
                   f->z - (f->wall == 1 ? away : 0), hearth ? 0.035f : 0.385f,
                   hearth ? 0.33f : 0.60f, hearth ? 0.34f : 0.17f, 1.0f);
    }
    return known == 1;
}

/* DM2 creatures that DM1 or CSB draws too. The file is the number in
 * assets-v2/creatures/skins and the tint leads to DM2's colors. */
typedef struct CreatureTwin {
    uint8_t type, file, flames;
    float size, lift, tint[3];
} CreatureTwin;

static const CreatureTwin *creature_twin(int type)
{
    static const CreatureTwin twins[] = {
        { 0, 100, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },   /* Thorn Demon */
        { 9, 109, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },   /* slime */
        { 14, 114, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* barbarian */
        { 15, 115, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* cave crawler */
        { 18, 118, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* Tree Gorgon */
        { 34, 134, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* merchants */
        { 67, 167, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },
        { 68, 168, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },
        { 44, 144, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* horse-headed fighter */
        { 13, 113, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* beaked plant */
        { 23, 123, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* horned warrior */
        { 28, 128, 0, 1.0f, 0.30f, {1.0f, 1.0f, 1.0f} }, /* bats */
        { 35, 128, 0, 1.0f, 0.30f, {1.0f, 1.0f, 1.0f} },
        { 29, 129, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* archer larva */
        { 31, 131, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* mage with tridents */
        { 66, 166, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* axe warriors */
        { 72, 166, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },
        { 82, 182, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* lion man */
        { 56, 156, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* tusk plant */
        { 12, 9, 0, 1.0f, 0.0f, {1.5f, 1.5f, 1.5f} },    /* stone giant, Golem */
        { 16, 8, 0, 0.92f, 0.0f, {0.45f, 1.0f, 0.50f} }, /* green spectre, Ghost */
        { 32, 14, 2, 1.12f, 0.04f, {1.0f, 1.15f, 1.35f} }, /* hooded mage, Vexirk */
        { 38, 10, 1, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },   /* Mummy with burning feet */
        { 65, 12, 0, 1.0f, 0.0f, {1.8f, 1.8f, 1.8f} },   /* Skeleton */
        { 74, 44, 0, 1.0f, 0.0f, {1.6f, 1.6f, 1.7f} } }; /* wolf, Hellhound */
    for (size_t i = 0; i < sizeof(twins) / sizeof(twins[0]); ++i)
        if (twins[i].type == type) return &twins[i];
    return NULL;
}

/* Ease a blow in over 250 ms and out over 350 ms, as in CSB. */
static float strike(uint16_t object, int attacking)
{
    static struct { uint64_t seen; float value; uint16_t object; } strikes[32];
    const float target = attacking ? 1.0f : 0.0f;
    float elapsed;
    int at = 0;
    if (!s_milliseconds) return target;
    for (int i = 0; i < 32; ++i) {
        if (strikes[i].seen && strikes[i].object == object) { at = i; break; }
        if (strikes[i].seen < strikes[at].seen) at = i;
    }
    if (strikes[at].object != object || s_milliseconds < strikes[at].seen ||
        s_milliseconds - strikes[at].seen > 1000u) {
        strikes[at].object = object;
        strikes[at].value = 0;
        strikes[at].seen = s_milliseconds;
    }
    elapsed = (float)(s_milliseconds - strikes[at].seen);
    strikes[at].value = strikes[at].value < target
        ? fminf(target, strikes[at].value + elapsed / 250.0f)
        : fmaxf(target, strikes[at].value - elapsed / 350.0f);
    strikes[at].seen = s_milliseconds;
    return strikes[at].value;
}

static int add_creature(DM2_ModernScene *scene, const DM2_ModernPicture *p)
{
    DM2_ModernBody body = {0};
    const CreatureTwin *twin = p->category == 15 ? creature_twin(p->type) : NULL;
    const double seconds = s_milliseconds ? (double)(s_milliseconds % 4833000u) * 0.001
                                          : (double)scene->generation * 0.166;
    /* SKWIN CCM 08h and 26h are blows, 0Eh and 0Fh throw, 27h and 28h cast. */
    const int hits = p->command == 0x08 || p->command == 0x26 || p->command == 0x0e ||
        p->command == 0x0f || p->command == 0x27 || p->command == 0x28;
    if (!twin || !s_known ||
        square_solidity(scene, p) || scene->body_count >= DM2_SCENE_BODY_MAX) return 0;
    /* The tusk plant waits as a heap (picture 0x23) and then comes out of the
     * ground (0x24 to 0x26). Its pieces (0x33 on) have no model. */
    if (p->type == 56 && (p->field == 0x23 || (p->field >= 0x33 && p->field < 0x60))) return 0;
    creature_place(p, &body.x, &body.z);
    body.model = twin->file;
    body.y = twin->lift - DM2_SCENE_GROUND;
    if (p->type == 56 && p->field >= 0x24 && p->field <= 0x26)
        body.y -= 0.68f * (1.0f - fminf(1.0f, (float)p->source_h / 94.0f));
    body.turn = 1.5707963f * (float)p->heading;
    body.size = twin->size;
    memcpy(body.tint, twin->tint, sizeof(body.tint));
    /* The walk repeats after 4.8 seconds. */
    body.phase = (float)(6.283185307 * fmod(seconds / 4.833 + 0.23 * (double)(p->object & 63u), 1.0));
    body.attack = strike(p->object, hits);
    if (!s_known(&body)) return 0;
    scene->bodies[scene->body_count++] = body;
    add_blob(scene, body.x, body.z, 0.22f, 0.75f);
    /* The Mummy's feet burn in front and the mage rides on a flame. */
    if (twin->flames)
        add_effect(scene, 1, body.x, body.z + (twin->flames == 1 ? -0.09f : 0.05f), -0.01f,
                   twin->flames == 1 ? 0.17f : 0.22f, 0.36f, 1.0f);
    return 1;
}

/* DM2 items that DM1 has a model of: GDAT category and types, then DM1's
 * thing type, subtype and floor graphic. A flask's tint is its drink. The
 * width is given where DM2's picture has a wide shadow beside the item.
 * Item 0 is a model of DM2's own: the graphic is its file, and subtype 1
 * marks a long one that is turned round where DM2 mirrors the picture. */
typedef struct ItemTwin {
    uint8_t category, first, last, item, subtype;
    int8_t mirror;
    int16_t graphic;
    float tint[3];
    uint8_t width;
} ItemTwin;

#define PLAIN {1.0f, 1.0f, 1.0f}
static const ItemTwin s_items[] = {
    { 16, 0, 1, 5, 0, 1, 537, PLAIN, 0 },    /* rings */
    { 16, 2, 2, 5, 2, -1, 534, PLAIN, 0 },   /* torch */
    { 16, 3, 3, 5, 3, 1, 536, PLAIN, 0 },    /* gauntlet */
    { 16, 4, 4, 5, 4, 1, 510, PLAIN, 0 },    /* staff */
    { 16, 5, 6, 5, 5, -1, 511, PLAIN, 0 },   /* swords */
    { 16, 8, 8, 5, 8, 1, 516, PLAIN, 0 },    /* dagger */
    { 16, 9, 14, 5, 5, -1, 511, PLAIN, 0 },
    { 16, 15, 15, 5, 5, -1, 511, {0.35f, 0.50f, 1.6f}, 0 }, /* blue blade */
    { 16, 16, 16, 5, 16, -1, 541, PLAIN, 0 }, /* waved blade */
    { 16, 18, 18, 5, 18, -1, 512, PLAIN, 0 }, /* axes */
    { 16, 19, 19, 5, 18, -1, 512, {1.5f, 0.6f, 0.6f}, 0 },
    { 16, 20, 21, 5, 20, -1, 520, PLAIN, 0 }, /* maces */
    { 16, 22, 22, 5, 22, -1, 532, PLAIN, 0 }, /* morning star */
    { 16, 23, 23, 5, 23, -1, 542, PLAIN, 0 }, /* club */
    { 16, 24, 24, 0, 1, 1, 204, PLAIN, 0 },  /* spiked club */
    { 16, 38, 38, 0, 1, 1, 206, PLAIN, 0 },  /* dragon staff */
    { 16, 25, 25, 5, 25, 1, 513, PLAIN, 0 },  /* bow */
    { 16, 26, 26, 5, 26, 1, 544, PLAIN, 0 },  /* crossbows */
    { 16, 44, 44, 5, 26, 1, 544, PLAIN, 0 },
    { 16, 27, 27, 5, 27, -1, 515, PLAIN, 0 }, /* arrow */
    { 16, 28, 28, 5, 28, -1, 545, PLAIN, 0 }, /* slayer */
    { 16, 30, 30, 5, 30, 1, 546, PLAIN, 12 },  /* rock */
    { 16, 31, 31, 5, 31, -1, 547, {1.6f, 0.35f, 0.3f}, 0 }, /* dart */
    { 16, 32, 32, 5, 32, 1, 548, PLAIN, 0 },  /* throwing star */
    { 16, 33, 34, 5, 33, 1, 549, PLAIN, 0 },  /* sticks */
    { 16, 45, 45, 5, 5, -1, 511, PLAIN, 0 },
    { 17, 2, 2, 6, 9, 1, 568, PLAIN, 0 },     /* blue cloth */
    { 17, 12, 12, 6, 9, 1, 568, {0.4f, 0.4f, 1.0f}, 0 },
    { 17, 20, 20, 6, 9, 1, 568, {0.4f, 0.4f, 1.0f}, 0 },
    { 17, 3, 3, 6, 3, 1, 554, PLAIN, 0 },     /* sandals */
    { 17, 4, 4, 6, 4, 1, 507, PLAIN, 0 },     /* boots */
    { 17, 18, 18, 6, 18, 1, 528, {0.55f, 0.55f, 0.6f}, 0 },
    { 17, 5, 6, 6, 5, 1, 523, {0.06f, 0.06f, 0.07f}, 0 },   /* black cloth */
    { 17, 7, 8, 6, 5, 1, 523, PLAIN, 0 },     /* white cloth */
    { 17, 10, 10, 6, 5, 1, 523, PLAIN, 0 },
    { 17, 13, 14, 6, 5, 1, 523, {0.75f, 0.04f, 0.04f}, 0 }, /* red cloth */
    { 17, 16, 17, 6, 0, 1, 522, PLAIN, 0 },   /* brown cloth */
    { 17, 21, 21, 0, 1, 1, 205, PLAIN, 0 },  /* ring mail */
    { 17, 34, 35, 0, 1, 1, 205, {1.3f, 1.3f, 1.35f}, 0 },
    { 17, 24, 24, 0, 0, 1, 202, {1.2f, 1.1f, 0.85f}, 20 }, /* closed helmets */
    { 17, 26, 27, 0, 0, 1, 202, PLAIN, 18 },
    { 17, 36, 36, 0, 0, 1, 202, PLAIN, 20 },
    { 17, 25, 25, 0, 0, 1, 203, PLAIN, 27 },  /* horned helmet */
    { 17, 28, 28, 0, 1, 1, 201, {1.3f, 0.06f, 0.04f}, 70 },  /* kite shields */
    { 17, 29, 29, 0, 1, 1, 201, {0.10f, 0.50f, 1.50f}, 70 },
    { 17, 30, 30, 0, 1, 1, 201, {0.75f, 0.42f, 0.20f}, 70 },
    { 17, 31, 31, 0, 1, 1, 201, PLAIN, 68 },
    { 17, 42, 42, 0, 1, 1, 201, PLAIN, 68 },
    { 17, 47, 47, 0, 1, 1, 201, {1.2f, 1.2f, 1.2f}, 68 },
    { 17, 52, 52, 0, 1, 1, 201, {1.25f, 0.55f, 0.14f}, 70 },
    { 17, 38, 38, 6, 38, 1, 551, PLAIN, 0 },  /* plate armor */
    { 17, 39, 39, 6, 39, 1, 519, PLAIN, 0 },
    { 17, 49, 49, 6, 39, 1, 519, PLAIN, 0 },
    { 17, 40, 40, 6, 40, 1, 521, PLAIN, 0 },
    { 17, 50, 50, 6, 40, 1, 521, PLAIN, 0 },
    { 17, 41, 41, 6, 41, 1, 555, PLAIN, 0 },
    { 17, 53, 53, 6, 38, 1, 551, {1.1f, 0.07f, 0.05f}, 0 }, /* red plate */
    { 17, 54, 54, 6, 39, 1, 519, {1.1f, 0.07f, 0.05f}, 0 },
    { 17, 55, 55, 6, 40, 1, 521, {1.1f, 0.07f, 0.05f}, 0 },
    { 17, 56, 56, 6, 41, 1, 555, {1.1f, 0.07f, 0.05f}, 0 },
    { 18, 0, 0, 7, 0, 1, 500, PLAIN, 0 },     /* scroll */
    { 19, 3, 3, 8, 0, 1, 566, {0.02f, 0.45f, 0.03f}, 11 },   /* flasks */
    { 19, 6, 6, 8, 6, 1, 501, {0.02f, 0.45f, 0.03f}, 11 },
    { 19, 7, 7, 8, 6, 1, 501, {0.55f, 0.02f, 0.02f}, 11 },
    { 19, 8, 8, 8, 6, 1, 501, {0.03f, 0.45f, 0.50f}, 11 },
    { 19, 9, 9, 8, 20, 1, 579, PLAIN, 11 },
    { 19, 10, 10, 8, 6, 1, 501, {0.02f, 0.45f, 0.03f}, 11 },
    { 19, 11, 11, 8, 6, 1, 501, {0.24f, 0.10f, 0.03f}, 11 },
    { 19, 12, 12, 8, 6, 1, 501, {0.60f, 0.20f, 0.02f}, 11 },
    { 19, 13, 13, 8, 6, 1, 501, {0.55f, 0.45f, 0.03f}, 11 },
    { 19, 14, 14, 8, 6, 1, 501, {0.02f, 0.05f, 0.60f}, 11 },
    { 19, 15, 15, 8, 6, 1, 501, {0.03f, 0.45f, 0.50f}, 11 },
    { 19, 19, 19, 8, 16, 1, 567, {0.55f, 0.02f, 0.02f}, 11 },
    { 19, 20, 20, 8, 20, 1, 579, PLAIN, 11 },
    { 20, 0, 0, 9, 0, 1, 498, PLAIN, 41 },     /* chest */
    { 21, 0, 0, 10, 5, 1, 540, PLAIN, 0 },    /* bones */
    { 21, 52, 52, 10, 5, 1, 540, PLAIN, 0 },
    { 21, 1, 1, 10, 1, 1, 505, PLAIN, 0 },    /* waterskin */
    { 21, 5, 5, 10, 0, 1, 533, PLAIN, 0 },    /* compass */
    { 21, 9, 16, 10, 9, 1, 517, PLAIN, 0 },   /* keys */
    { 21, 17, 24, 10, 17, 1, 561, PLAIN, 0 },
    { 21, 25, 25, 5, 30, 1, 546, PLAIN, 0 },  /* boulder */
    { 21, 29, 29, 10, 29, 1, 526, PLAIN, 17 }, /* food */
    { 21, 31, 31, 10, 31, 1, 524, PLAIN, 0 },
    { 21, 32, 32, 10, 32, 1, 525, PLAIN, 25 },
    { 21, 35, 35, 10, 35, -1, 504, PLAIN, 0 },
    { 21, 36, 36, 10, 36, 1, 565, PLAIN, 0 },
    { 21, 42, 42, 5, 5, -1, 511, PLAIN, 0 },
    { 21, 43, 43, 10, 43, 1, 562, PLAIN, 0 }, /* green box */
    { 21, 45, 45, 10, 45, 1, 571, PLAIN, 0 }  /* rope */
};
#undef PLAIN

/* A loose item on the floor, in the alcove ahead or on a piece of furniture.
 * Depth and height follow the row where DM2 put its foot. */
static int add_item(DM2_ModernScene *scene, const DM2_ModernPicture *p,
                    const DM2_ModernQuad *place, int aside)
{
    DM2_ModernBody body = {0};
    const ItemTwin *twin = NULL;
    const float middle = (float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X;
    const float foot = (float)(p->y + p->h) - DM2_SCENE_HORIZON;
    int laid = 0, wide;
    if (p->category < 16 || p->category > 21 || p->field > 1 || !s_known ||
        scene->body_count >= DM2_SCENE_BODY_MAX) return 0;
    for (size_t i = 0; i < sizeof(s_items) / sizeof(s_items[0]) && !twin; ++i)
        if (s_items[i].category == p->category && p->type >= s_items[i].first &&
            p->type <= s_items[i].last) twin = &s_items[i];
    if (!twin) return 0;
    body.kind = 1;
    body.item = twin->item;
    body.subtype = twin->subtype;
    body.graphic = twin->graphic;
    body.size = 1;
    wide = twin->width ? twin->width : p->source_w;
    body.width = (float)((p->flip & 1 ? -twin->mirror : twin->mirror) * wide);
    memcpy(body.tint, twin->tint, sizeof(body.tint));
    if (!twin->item) {
        body.kind = 0;
        body.model = twin->graphic;
        body.size = (float)wide;
        body.turn = twin->subtype && (p->flip & 1) ? 0.0f : 3.1415927f;
    }
    body.z = place->z;
    body.y = -DM2_SCENE_GROUND;
    if (square_solidity(scene, p)) {
        for (int i = 0; i < scene->niche_count && !laid; ++i) {
            const DM2_ModernNiche *n = &scene->niches[i];
            if (n->side || n->row != p->forward - 1 + DM2_SCENE_BEHIND ||
                n->column != p->side + DM2_SCENE_ASIDE) continue;
            body.z = (float)p->forward - 0.40f;
            body.y = n->low;
            laid = 1;
        }
        if (!laid) return 0;
    } else if (p->kind == DM2_MODERN_CREATURE) {
        for (int i = 0; i < scene->fixture_count && !laid; ++i) {
            const DM2_ModernFixture *f = &scene->fixtures[i];
            if (fabsf(f->x - (float)p->side) > 0.5f ||
                fabsf(f->z - (float)p->forward) > 0.5f) continue;
            body.z = f->z - 0.05f;
            body.y = -foot * (body.z + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
            laid = 1;
        }
        if (!laid) return 0;
    }
    if (body.z < -0.95f) return 0;
    body.x = middle * (body.z + DM2_SCENE_EYE) / DM2_SCENE_FOCAL + (float)aside;
    if (!s_known(&body)) return 0;
    /* DM2 draws the top of a pile last. */
    if (!laid) {
        int under = 0;
        for (int i = 0; i < scene->body_count; ++i) {
            const DM2_ModernBody *b = &scene->bodies[i];
            if ((b->kind || b->model > 200) && fabsf(b->x - body.x) < 0.2f &&
                fabsf(b->z - body.z) < 0.25f) ++under;
        }
        if (under > 4) under = 4;
        body.y += 0.015f * (float)under;
        body.z -= 0.04f * (float)under;
    }
    scene->bodies[scene->body_count++] = body;
    if (!laid) add_blob(scene, body.x, body.z,
                        0.42f * (float)wide / 125.4f + 0.02f, 0.6f);
    return 1;
}

/* A square beside the party can be in several of the recorded views. Each
 * kind of picture there is taken from one of them. */
static int8_t s_owner[DM2_SCENE_ROWS][DM2_SCENE_COLUMNS][DM2_MODERN_TELEPORTER + 2];

static int8_t *owner_of(const DM2_ModernScene *scene, const DM2_ModernPicture *p, int aside)
{
    const int row = p->forward + DM2_SCENE_BEHIND;
    const int column = p->side + aside + DM2_SCENE_ASIDE;
    const int beside = (p->kind == DM2_MODERN_ORNAMENT || p->kind == DM2_MODERN_ALCOVE) &&
        on_side_wall(scene, p, aside);
    if (row < 0 || row >= DM2_SCENE_ROWS || column < 0 || column >= DM2_SCENE_COLUMNS)
        return NULL;
    return &s_owner[row][column][beside ? DM2_MODERN_TELEPORTER + 1 : p->kind];
}

static const DM2_ModernPictures *view_beside(int aside)
{
    return aside ? dm2_modern_tap_pictures_beside(aside) : dm2_modern_tap_pictures();
}

/* A square looks most complete from straight behind it, and the wall beside
 * a way from that way. Take any other view when that one has nothing. */
static void choose_views(const DM2_ModernScene *scene)
{
    memset(s_owner, NOBODY, sizeof(s_owner));
    for (int round = 0; round < 2; ++round)
        for (int step = 0; step <= 2 * s_sides; ++step) {
            const int aside = step & 1 ? (step + 1) / 2 : -step / 2;
            const DM2_ModernPictures *list = view_beside(aside);
            for (int i = 0; list && i < list->count; ++i) {
                const DM2_ModernPicture *p = &list->pictures[i];
                const int square = p->side + aside;
                const int beside = on_side_wall(scene, p, aside) && (p->kind == DM2_MODERN_ORNAMENT ||
                                                       p->kind == DM2_MODERN_ALCOVE);
                int8_t *owner = owner_of(scene, p, aside);
                if (!owner || *owner != NOBODY) continue;
                /* The party's own way is known, also where it is empty. */
                if (!square && aside) continue;
                /* Nobody sees the wall that turns away. */
                if (beside && (square > 0) != (p->side > 0)) continue;
                if (!round && aside != square - (beside ? (square > 0) - (square < 0) : 0))
                    continue;
                *owner = (int8_t)aside;
            }
        }
}

/* The sky, the landscape and the rain go on beside the view as reflections. */
static void spread_out(DM2_ModernScene *scene, const DM2_ModernQuad *quad)
{
    if (!s_sides) return;
    if (quad->w < 200) {
        /* A tower that the edge of the view cuts gets its other half. */
        if (quad->x > 0 || quad->order < 0 ||
            scene->quad_count >= DM2_SCENE_QUAD_MAX) return;
        scene->quads[scene->quad_count] = *quad;
        scene->quads[scene->quad_count].x -= quad->w;
        scene->quads[scene->quad_count++].flip ^= 1;
        return;
    }
    for (int up = 0; up < 3; ++up)
        for (int over = -1; over <= 2; ++over) {
            DM2_ModernQuad *copy;
            if ((!up && !over) || (up == 1 && quad->y > 1) ||
                (up == 2 && quad->order > 0) ||
                scene->quad_count >= DM2_SCENE_QUAD_MAX) continue;
            copy = &scene->quads[scene->quad_count++];
            *copy = *quad;
            copy->x += (float)over * quad->w;
            /* Stretched, because the sky is dark where it meets the walls. */
            if (up == 1) { copy->h *= 1.5f; copy->y -= copy->h; }
            if (up == 2) copy->y += quad->h;
            copy->flip ^= (over & 1) | (up ? 2 : 0);
        }
}

/* Spells in flight shine and light their way. The numbers are those of the
 * GDAT category SPELL_MISSILES: 0 fire, 2 and 4 lightning, 3 cold, 6 poison. */
static void add_spell(DM2_ModernScene *scene, const DM2_ModernPicture *p, DM2_ModernQuad *quad)
{
    static const float tones[4][3] = { { 1.0f, 0.45f, 0.12f }, { 0.30f, 0.65f, 1.0f },
        { 0.35f, 1.0f, 0.22f }, { 0.55f, 0.85f, 1.0f } };
    const int effect = p->type == 0 ? 4 : p->type == 3 ? 5 : p->type == 6 ? 6
                     : p->type == 2 || p->type == 4 ? 7 : 0;
    const float depth = quad->z + DM2_SCENE_EYE;
    const float x = quad->x + 0.5f * quad->w, y = quad->y + 0.5f * quad->h;
    const float half = 0.5f * fmaxf(quad->w, quad->h);
    float size;
    if (!effect) return;
    size = half * depth / DM2_SCENE_FOCAL;
    add_lamp(scene, (x - DM2_SCENE_CENTER_X) * depth / DM2_SCENE_FOCAL,
             (DM2_SCENE_HORIZON - y) * depth / DM2_SCENE_FOCAL, quad->z,
             fminf(0.9f, 0.15f + 7.0f * size), tones[effect - 4]);
    if (effect == 7) {
        DM2_ModernQuad shine = *quad;
        if (scene->quad_count >= DM2_SCENE_QUAD_MAX) return;
        shine.x = x - 1.8f * half; shine.w = 3.6f * half;
        shine.y = y - 1.8f * half; shine.h = 3.6f * half;
        shine.effect = 7;
        shine.relight = 1.0f;
        shine.order += 0.0001f;
        scene->quads[scene->quad_count++] = shine;
        quad->relight = 0.0f;
        return;
    }
    quad->x = x - 1.7f * half; quad->w = 3.4f * half;
    quad->y = y - 1.7f * half; quad->h = 3.4f * half;
    quad->effect = effect;
    quad->relight = 1.0f;
}

/* Adds what one recorded view shows. Views beside the party's own give only
 * the squares that choose_views left to them. */
static int add_view(DM2_ModernScene *scene, int aside, const uint8_t palette[256][3],
                    uint64_t palette_key, int scale)
{
    const DM2_ModernPictures *list = view_beside(aside), *own = dm2_modern_tap_pictures();
    /* As place_picture: how far rock and leaves stand out. */
    const float out = scene->style == 2 ? 0.20f : scene->style ? 0.14f : 0.02f;
    if (!list || list->map != own->map || list->direction != own->direction) return 1;
    for (int i = 0; i < list->count; ++i) {
        DM2_ModernPicture moved = list->pictures[i];
        const DM2_ModernPicture *p = &moved;
        const int8_t *owner = owner_of(scene, p, aside);
        const int beside = on_side_wall(scene, p, aside);
        DM2_ModernQuad quad = {0};
        const EnlargedPicture *image;
        const int distant = p->kind == DM2_MODERN_PLANE || p->kind == DM2_MODERN_OTHER ||
            p->kind == DM2_MODERN_ENVIRONMENT;
        if (distant && aside) continue;
        if (p->kind == DM2_MODERN_ALCOVE && p->pixels && add_niche(scene, p, aside)) continue;
        moved.side = (int8_t)(p->side + aside);
        if (p->pixels && (p->kind == DM2_MODERN_PIT || p->kind == DM2_MODERN_PIT_ROOF) &&
            square_solidity(scene, p) == 0)
            scene->cells[p->forward + DM2_SCENE_BEHIND][p->side + DM2_SCENE_ASIDE] |=
                p->kind == DM2_MODERN_PIT ? DM2_SCENE_PIT : DM2_SCENE_HOLE;
        if (s_sides && p->kind == DM2_MODERN_MISSILE) {
            /* Its square is not recorded, so go by its place. */
            const float x = ((float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X) *
                ((float)p->forward + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
            if (fabsf(x) > 0.5f && dm2_modern_tap_pictures_beside(aside + (x > 0 ? 1 : -1)))
                continue;
            if (aside && fabsf(x) > 0.5f) continue;
        } else if (s_sides && !distant && (!owner || *owner != aside)) continue;
        if (p->kind == DM2_MODERN_TELEPORTER) add_haze(scene, p, own->generation);
        if (!p->pixels) continue;
        if (p->kind == DM2_MODERN_CREATURE &&
            (add_creature(scene, p) || add_fixture(scene, p))) continue;
        if (p->kind == DM2_MODERN_ORNAMENT &&
            add_wall_fixture(scene, p, beside, scene->style ? out : 0.0f)) continue;
        if (!place_picture(scene, p, i, &quad) ||
            scene->quad_count >= DM2_SCENE_QUAD_MAX) continue;
        if ((p->kind == DM2_MODERN_ITEM || p->kind == DM2_MODERN_CREATURE) &&
            add_item(scene, p, &quad, aside)) continue;
        image = picture_image(p, palette, palette_key, scale);
        if (!image) return 0;
        quad.x = p->x; quad.y = p->y; quad.w = p->w; quad.h = p->h;
        quad.flip = p->flip;
        quad.key = image->key;
        quad.rgba = image->rgba;
        quad.texture_w = image->w;
        quad.texture_h = image->h;
        quad.relight = p->kind == DM2_MODERN_ENVIRONMENT || scene->sky ||
            p->kind == DM2_MODERN_OTHER ? 0.0f : 1.0f;
        /* Doors and their posts are solid. A small picture is the button. */
        quad.thick = p->kind == DM2_MODERN_DOOR &&
            (float)p->w * (quad.z + DM2_SCENE_EYE) > 60.0f ? 0.055f
                   : p->kind == DM2_MODERN_DOOR_FRAME ? 0.13f : 0.0f;
        if (aside) {
            quad.aside = (float)aside;
            if (p->kind == DM2_MODERN_FLOOR) {
                quad.lies = DM2_QUAD_FLOOR;
                quad.z = 0.985f;
            } else if (beside && (p->kind == DM2_MODERN_ORNAMENT ||
                                  p->kind == DM2_MODERN_ALCOVE)) {
                quad.lies = DM2_QUAD_WALL;
                quad.plane = (float)p->side - (p->side > 0 ? 0.5f : -0.5f);
                quad.z = 1.0f - out / fmaxf(fabsf(quad.plane), 0.5f);
            } else
                quad.x += (float)aside * DM2_SCENE_FOCAL / (quad.z + DM2_SCENE_EYE);
        }
        if (p->kind == DM2_MODERN_MISSILE && p->category == 13) add_spell(scene, p, &quad);
        if (scene->quad_count >= DM2_SCENE_QUAD_MAX) continue;
        scene->quads[scene->quad_count++] = quad;
        if (distant) spread_out(scene, &quad);
        if ((p->kind == DM2_MODERN_ITEM || p->kind == DM2_MODERN_CREATURE) &&
            quad.z > (float)p->forward - 0.5f) {
            const float depth = quad.z + DM2_SCENE_EYE;
            add_blob(scene, (quad.x + 0.5f * quad.w - DM2_SCENE_CENTER_X) * depth /
                     DM2_SCENE_FOCAL, quad.z,
                     0.45f * quad.w * depth / DM2_SCENE_FOCAL + 0.02f,
                     p->kind == DM2_MODERN_CREATURE ? 0.75f : 0.6f);
        }
    }
    return 1;
}

int M11_Dm2Modern_BuildScene(const M11_GameViewState *view,
    const uint8_t palette[256][3], int scale, DM2_ModernScene *scene)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    /* Walls and floor by GRAPHICSSET, as the pictures look in good light. */
    static const float pigments[6][2][3] = {
        { {1.05f, 1.0f, 0.80f}, {1.03f, 1.0f, 0.80f} },
        { {0.55f, 1.15f, 0.50f}, {0.50f, 1.18f, 0.35f} },
        { {1.85f, 0.80f, 0.33f}, {1.85f, 0.80f, 0.33f} },
        { {1.05f, 1.0f, 0.80f}, {1.03f, 1.0f, 0.80f} },
        { {1.05f, 1.0f, 0.80f}, {1.03f, 1.0f, 0.80f} },
        { {0.95f, 1.05f, 0.42f}, {0.70f, 1.12f, 0.40f} } };
    const DM2_ModernPictures *list = dm2_modern_tap_pictures();
    const DM2_V1_BootProfile *profile;
    const DM2_V1_DungeonData *dungeon;
    Average wall = {{0}, 0}, floor = {{0}, 0}, ceiling = {{0}, 0};
    uint64_t palette_key;
    int map, x, y, direction, planes = 0;
    float brightness;
    const float (*usual)[3];
    if (!view || !scene || !list || list->outdoor ||
        !dm2_v1_runtime_get_party_pose(&map, &x, &y, &direction) ||
        map != list->map || x != list->x || y != list->y ||
        (direction & 3) != list->direction) return 0;
    profile = (const DM2_V1_BootProfile *)view->dm2BootProfile;
    dungeon = profile ? (const DM2_V1_DungeonData *)profile->dungeon_data : NULL;
    if (!dungeon || map < 0 || map >= dungeon->level_count) return 0;
    memset(scene, 0, sizeof(*scene));
    scene->width = VIEW_W * scale;
    scene->height = VIEW_H * scale;
    scene->reach = s_sides ? (float)(320 - VIEW_W) + DM2_SCENE_CENTER_X + DM2_SCENE_SIDE : 0.0f;
    scene->party_x = x;
    scene->party_y = y;
    scene->direction = direction & 3;
    scene->generation = list->generation;
    /* GRAPHICSSET 2 is the caves, 1 and 5 have hedges and grass, and 4 is
     * the battlements, whose parapet ends just below the eye. */
    scene->sky = dm2_v1_dungeon_is_outdoor(dungeon, map);
    scene->style = list->graphicsset == 2 ? 1 : list->graphicsset == 1 ||
        list->graphicsset == 5 ? 2 : 0;
    scene->top = list->graphicsset == 4 ? -0.012f : DM2_SCENE_ROOF;
    for (int row = 0; row < DM2_SCENE_ROWS; ++row)
        for (int column = 0; column < DM2_SCENE_COLUMNS; ++column) {
            const int ahead = row - DM2_SCENE_BEHIND, side = column - DM2_SCENE_ASIDE;
            const int d = direction & 3;
            scene->cells[row][column] = square_is_open(dungeon, map,
                x + dx[d] * ahead + dx[(d + 1) & 3] * side,
                y + dy[d] * ahead + dy[(d + 1) & 3] * side)
                ? DM2_SCENE_OPEN : DM2_SCENE_SOLID;
        }
    for (int row = 0; row < DM2_SCENE_ROWS; ++row)
        for (int column = 0; column < DM2_SCENE_COLUMNS; ++column)
            if (row != DM2_SCENE_BEHIND || column != DM2_SCENE_ASIDE)
                add_stairs(dungeon, map, scene, row, column);
    /* The eye stands behind the party, which may have a wall at its back. */
    scene->cells[DM2_SCENE_BEHIND][DM2_SCENE_ASIDE] = DM2_SCENE_OPEN;
    for (int row = 0; row < DM2_SCENE_BEHIND; ++row)
        scene->cells[row][DM2_SCENE_ASIDE] = DM2_SCENE_OPEN;
    ++s_clock;
    palette_key = palette_hash(palette);
    choose_views(scene);
    for (int aside = -s_sides; aside <= s_sides; ++aside)
        if (!add_view(scene, aside, palette, palette_key, scale)) return 0;
    for (int i = 0; i < list->count; ++i) {
        const DM2_ModernPicture *p = &list->pictures[i];
        if (!p->pixels) continue;
        if (p->kind == DM2_MODERN_WALL) add_average(&wall, p, palette);
        if (p->kind == DM2_MODERN_PLANE)
            add_average(p->y + p->h / 2 < VIEW_H / 2 ? &ceiling : &floor, p, palette);
        planes += p->kind == DM2_MODERN_PLANE;
    }
    if (!planes) return 0;
    s_moving = s_milliseconds != 0 && scene->body_count > 0;
    for (int i = 0; s_milliseconds && i < scene->quad_count; ++i)
        s_moving |= scene->quads[i].effect;
    qsort(scene->quads, (size_t)scene->quad_count, sizeof(scene->quads[0]), compare_quads);
    usual = pigments[list->graphicsset < 6 ? list->graphicsset : 3];
    brightness = stone_tint(&floor, usual[1], scene->floor);
    stone_tint(&ceiling, usual[1], scene->ceiling);
    stone_tint(&wall, usual[0], scene->wall);
    if (scene->style == 2)
        /* The palettes have few greens, so the pictures only lean the hue. */
        for (int i = 0; i < 3; ++i) {
            scene->wall[i] = 0.4f * scene->wall[i] + 0.6f * usual[0][i];
            scene->floor[i] = 0.4f * scene->floor[i] + 0.6f * usual[1][i];
        }
    scene->seconds = s_milliseconds
        ? (float)(s_milliseconds % 3600000u) * 0.001f
        : (float)(scene->generation % 36000u) * 0.1f;
    scene->light = brightness * 17.0f;
    if (scene->light > 0.75f) scene->light = 0.75f;
    if (scene->light < 0.05f) scene->light = 0.05f;
    for (int i = 0; i < 3; ++i) scene->fog[i] = 0.009f * scene->light;
    if (scene->sky) {
        /* The ground picture carries the hour. The torch adds to it. */
        scene->day = 0.035f + brightness * 6.0f;
        scene->light = 0.10f + 0.15f * fminf(1.0f, scene->day);
        for (int i = 0; i < 3; ++i)
            scene->fog[i] = ceiling.count > 0 ?
                0.5f * (float)(ceiling.sum[i] / ceiling.count) : 0.0f;
    }
    return 1;
}

/* Messages, the pointer and whatever else the interface drew over the view. */
static int draw_overlay(const DM2_ModernPictures *list, const uint8_t *indexed,
    const uint8_t palette[256][3], int scale, uint8_t *rgba)
{
    static uint8_t page[VIEW_W * VIEW_H], mask[VIEW_W * VIEW_H];
    const size_t stride = (size_t)(320 * scale) * 4u;
    uint8_t *image;
    int changed = 0;
    for (int row = 0; row < VIEW_H; ++row)
        for (int column = 0; column < VIEW_W; ++column) {
            const int at = row * VIEW_W + column;
            page[at] = indexed[(row + VIEW_Y) * 320 + VIEW_X + column];
            mask[at] = page[at] != list->view[at];
            changed += mask[at];
        }
    if (!changed) return 1;
    if (changed > VIEW_W * VIEW_H / 2) return 0;
    image = enlarge(page, mask, VIEW_W, VIEW_H, palette, scale);
    if (!image) return 0;
    for (int row = 0; row < VIEW_H * scale; ++row) {
        const uint8_t *from = image + (size_t)row * VIEW_W * (size_t)scale * 4u;
        uint8_t *to = rgba + (size_t)(row + VIEW_Y * scale) * stride +
            (size_t)(VIEW_X * scale) * 4u;
        for (int column = 0; column < VIEW_W * scale; ++column, from += 4, to += 4)
            for (int c = 0; c < 3; ++c)
                to[c] = (uint8_t)((from[c] * from[3] + to[c] * (255 - from[3]) + 127) / 255);
    }
    free(image);
    return 1;
}

int M11_Dm2Modern_DrawPage(const M11_GameViewState *view,
    const uint8_t *indexed, const uint8_t palette[256][3], int scale,
    uint8_t *rgba)
{
    const int stride = 320 * scale * 4;
    const char *setting = getenv("FIRESTAFF_DM2_MODERN_3D");
    s_moving = 0;
    if (!view || !indexed || !palette || !rgba ||
        view->sourceKind != M11_GAME_SOURCE_DM2_BOOT) return 0;
    if (s_render && (!setting || strcmp(setting, "0") != 0) &&
        view->dm2LastRuntimeFrameAccepted &&
        M11_Dm2Modern_BuildScene(view, palette, scale, &s_scene) &&
        M11_CsbModernDrawHud(indexed, palette, VIEW_X, VIEW_Y, 1, scale, rgba) &&
        s_render(&s_scene, rgba + (size_t)(VIEW_Y * scale) * (size_t)stride +
                     (size_t)(VIEW_X * scale) * 4u, stride) &&
        draw_overlay(dm2_modern_tap_pictures(), indexed, palette, scale, rgba))
        return 2;
    return M11_CsbModernDrawHud(indexed, palette, VIEW_X, VIEW_Y, 0, scale, rgba);
}

void M11_Dm2Modern_SetSides(int squares)
{
    const char *setting = getenv("FIRESTAFF_DM2_MODERN_SIDES");
    if (!s_render || (setting && !strcmp(setting, "0"))) squares = 0;
    dm2_modern_tap_set_sides(squares);
    s_sides = squares < DM2_MODERN_SIDE_MAX ? squares : DM2_MODERN_SIDE_MAX;
}

static uint64_t mix(uint64_t hash, const void *data, size_t size)
{
    const uint8_t *from = data;
    for (size_t i = 0; i < size; ++i) hash = (hash ^ from[i]) * 1099511628211ull;
    return hash;
}

/* Whether something of this width can be seen outside the 320 columns. */
static int seen_beside(float x, float z, float half)
{
    const float size = DM2_SCENE_FOCAL / fmaxf(z + DM2_SCENE_EYE, 0.3f);
    return DM2_SCENE_CENTER_X + (x - half) * size < 0 ||
        DM2_SCENE_CENTER_X + (x + half) * size > 320;
}

int M11_Dm2Modern_DrawSides(int scale, uint8_t *rgba, uint64_t *revision)
{
    static uint64_t last;
    static const uint8_t *owner;
    static DM2_ModernScene scene;
    uint64_t hash = 14695981039346656037ull;
    int bodies = 0;
    if (!s_sides || !s_render || !rgba || !revision || scale < 1) return 0;
    scene = s_scene;
    /* Nothing is drawn again for a creature that only the view shows. */
    for (int i = 0; i < scene.body_count; ++i)
        if (seen_beside(scene.bodies[i].x, scene.bodies[i].z, 0.6f))
            scene.bodies[bodies++] = scene.bodies[i];
    memset(scene.bodies + bodies, 0,
           (size_t)(DM2_SCENE_BODY_MAX - bodies) * sizeof(scene.bodies[0]));
    scene.body_count = bodies;
    scene.width = (int)(320.0f + 2.0f * DM2_SCENE_SIDE) * scale;
    scene.height = 200 * scale;
    scene.frame[0] = -DM2_SCENE_SIDE - (float)VIEW_X;
    scene.frame[1] = -(float)VIEW_Y;
    scene.frame[2] = 320.0f + 2.0f * DM2_SCENE_SIDE;
    scene.frame[3] = 200.0f;
    scene.gap[0] = -(float)VIEW_X;
    scene.gap[1] = 320.0f - (float)VIEW_X;
    {
        const float clock = scene.seconds;
        const uint32_t generation = scene.generation;
        int moving = 0;
        for (int i = 0; i < scene.quad_count; ++i) {
            const DM2_ModernQuad *q = &scene.quads[i];
            moving |= q->effect && (q->x < 0 || q->x + q->w > 320);
        }
        if (!moving) scene.seconds = 0;
        scene.generation = 0;
        hash = mix(hash, &scene, sizeof(scene));
        scene.seconds = clock;
        scene.generation = generation;
    }
    if (hash != last || owner != rgba) {
        if (!s_render(&scene, rgba, scene.width * 4)) return 0;
        last = hash;
        owner = rgba;
    }
    *revision = hash;
    return 1;
}
