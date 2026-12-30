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
       VIEW_H = DM2_MODERN_VIEW_H, PICTURE_SLOTS = 224 };

typedef struct EnlargedPicture {
    uint64_t key;
    uint32_t used;
    int w, h;
    uint8_t *rgba;
} EnlargedPicture;

static DM2_ModernRender s_render;
static EnlargedPicture s_pictures[PICTURE_SLOTS];
static uint32_t s_clock;

void M11_Dm2Modern_SetRenderer(DM2_ModernRender render)
{
    s_render = render;
    dm2_modern_set_available(render != NULL);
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
static int add_niche(DM2_ModernScene *scene, const DM2_ModernPicture *p)
{
    /* WALL_GFX 1 is Skullkeep's cut alcove and 38 the hole in a cave wall.
     * Both frames are measured one square ahead, where a square is
     * FOCAL / (0.5 + EYE) = 160 pixels wide. */
    static const DM2_ModernNiche shapes[2] = {
        { 0, 0, 0, 0, 0.281f, -0.334f, 0.016f },
        { 0, 0, 0, 1, 0.200f, -0.265f, 0.000f } };
    const DM2_ModernNiche *shape = p->index == 1 ? &shapes[0]
                                 : p->index == 38 ? &shapes[1] : NULL;
    const float f = (float)p->forward, s = (float)p->side;
    const float middle = (float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X;
    const float front = DM2_SCENE_FOCAL * s / (f - 0.5f + DM2_SCENE_EYE);
    const float beside = p->side ? DM2_SCENE_FOCAL * (s - (s > 0 ? 0.5f : -0.5f)) /
        (f + DM2_SCENE_EYE) : 1000.0f;
    DM2_ModernNiche niche;
    if (!shape) return 0;
    niche = *shape;
    if (fabsf(middle - front) <= fabsf(middle - beside)) {
        niche.row = (int8_t)(p->forward - 1 + DM2_SCENE_BEHIND);
        niche.column = (int8_t)(p->side + DM2_SCENE_ASIDE);
        niche.side = 0;
    } else {
        niche.row = (int8_t)(p->forward + DM2_SCENE_BEHIND);
        niche.column = (int8_t)(p->side + (p->side > 0 ? -1 : 1) + DM2_SCENE_ASIDE);
        niche.side = p->side > 0 ? 1 : 3;
    }
    for (int i = 0; i < scene->niche_count; ++i)
        /* A second picture in the same alcove is a grille or a web. */
        if (!memcmp(&scene->niches[i], &niche, sizeof(niche))) return 0;
    if (scene->niche_count >= DM2_SCENE_NICHE_MAX) return 0;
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
    scene->party_x = x;
    scene->party_y = y;
    scene->direction = direction & 3;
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
    for (int i = 0; i < list->count; ++i) {
        const DM2_ModernPicture *p = &list->pictures[i];
        DM2_ModernQuad quad = {0};
        const EnlargedPicture *image;
        if (p->kind == DM2_MODERN_TELEPORTER) add_haze(scene, p, list->generation);
        if (!p->pixels) continue;
        if ((p->kind == DM2_MODERN_PIT || p->kind == DM2_MODERN_PIT_ROOF) &&
            square_solidity(scene, p) == 0)
            scene->cells[p->forward + DM2_SCENE_BEHIND][p->side + DM2_SCENE_ASIDE] |=
                p->kind == DM2_MODERN_PIT ? DM2_SCENE_PIT : DM2_SCENE_HOLE;
        if (p->kind == DM2_MODERN_WALL) add_average(&wall, p, palette);
        if (p->kind == DM2_MODERN_PLANE)
            add_average(p->y + p->h / 2 < VIEW_H / 2 ? &ceiling : &floor, p, palette);
        planes += p->kind == DM2_MODERN_PLANE;
        if (p->kind == DM2_MODERN_ALCOVE && add_niche(scene, p)) continue;
        if (!place_picture(scene, p, i, &quad) ||
            scene->quad_count >= DM2_SCENE_QUAD_MAX) continue;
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
        scene->quads[scene->quad_count++] = quad;
        if ((p->kind == DM2_MODERN_ITEM || p->kind == DM2_MODERN_CREATURE) &&
            scene->blob_count < DM2_SCENE_BLOB_MAX && quad.z > (float)p->forward - 0.5f) {
            const float depth = quad.z + DM2_SCENE_EYE;
            float *blob = scene->blobs[scene->blob_count++];
            blob[0] = ((float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X) *
                depth / DM2_SCENE_FOCAL;
            blob[1] = quad.z;
            blob[2] = 0.45f * (float)p->w * depth / DM2_SCENE_FOCAL + 0.02f;
            blob[3] = p->kind == DM2_MODERN_CREATURE ? 0.75f : 0.6f;
        }
    }
    if (!planes) return 0;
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
    static DM2_ModernScene scene;
    const int stride = 320 * scale * 4;
    const char *setting = getenv("FIRESTAFF_DM2_MODERN_3D");
    if (!view || !indexed || !palette || !rgba ||
        view->sourceKind != M11_GAME_SOURCE_DM2_BOOT) return 0;
    if (s_render && (!setting || strcmp(setting, "0") != 0) &&
        view->dm2LastRuntimeFrameAccepted &&
        M11_Dm2Modern_BuildScene(view, palette, scale, &scene) &&
        M11_CsbModernDrawHud(indexed, palette, VIEW_X, VIEW_Y, 1, scale, rgba) &&
        s_render(&scene, rgba + (size_t)(VIEW_Y * scale) * (size_t)stride +
                     (size_t)(VIEW_X * scale) * 4u, stride) &&
        draw_overlay(dm2_modern_tap_pictures(), indexed, palette, scale, rgba))
        return 2;
    return M11_CsbModernDrawHud(indexed, palette, VIEW_X, VIEW_Y, 0, scale, rgba);
}
