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
static DM2_ModernScene s_now;   /* where the party is */
static DM2_ModernScene s_last;  /* the same, from the frame before */

/* A step or a turn of the party shows as a short glide. The game itself has
 * moved at once: only the camera is late. */
enum { GLIDE_MS = 180, GLIDE_SLOW_MS = 70, GLIDE_PAUSE = 20,
       GLIDE_LATE_MS = 24, GLIDE_HURRIES = 12 };
static DM2_ModernScene s_from;  /* the last view from the square it left */
static int s_pose[4];           /* map, x, y and direction of s_last */
static int s_posed;
static const DM2_ModernScene *s_shown; /* what the view shows now */
static uint64_t s_glideStart, s_glideDrawn; /* 0 is no glide */
static int s_glideFrames, s_glidePause;
static int s_glideHurry; /* steps left that are drawn with fewer pixels */
static int s_glideSide, s_glideAhead, s_glideTurn;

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
    case 17: case 24: case 26: case 41: case 46: case 47: case 58: case 61: case 62: case 63: case 70:
    case 71: case 81: case 84: case 27: case 42: case 43: case 48: case 49: case 50: case 51:
    case 52: case 53: case 69: case 76: case 87:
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
    return s_moving || s_glideStart;
}

int M11_Dm2Modern_Gliding(void)
{
    return s_glideStart != 0;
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

/* The linear color that the shaders' tone() turns into `shown`. */
static float before_tone(float shown)
{
    const float a = 2.51f - 2.43f * shown, b = 0.03f - 0.59f * shown;
    return (sqrtf(b * b + 0.56f * a * shown) - b) / (2 * a);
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
    /* Each state of an ornament has four pictures: 0 and 2 from the sides and
     * 1 from the front. */
    if (p->category == 9 && p->kind == DM2_MODERN_ORNAMENT && p->field < 0xc8) return (p->field & 3) != 1;
    if (row > 0 && row < DM2_SCENE_ROWS && column >= 0 && column < DM2_SCENE_COLUMNS &&
        way >= 0 && way < DM2_SCENE_COLUMNS) {
        /* Often only one of the two walls faces an open square. */
        const int before = scene->cells[row - 1][column] != 0;
        const int along = scene->cells[row][way] != 0;
        if (before != along) return along;
    }
    return fabsf(middle - front) > fabsf(middle - beside);
}

static int add_wall_fixture(DM2_ModernScene *scene, const DM2_ModernPicture *p, int beside,
                            float out);

static int add_niche(DM2_ModernScene *scene, const DM2_ModernPicture *p, int aside)
{
    /* WALL_GFX 1 is Skullkeep's cut alcove and 38 the hole in a cave wall.
     * Both frames are measured one square ahead, where a square is
     * FOCAL / (0.5 + EYE) = 160 pixels wide. */
    static const DM2_ModernNiche shapes[2] = {
        { 0, 0, 0, 0, 0.281f, -0.334f, 0.016f, 0 },
        { 0, 0, 0, 2, 0.226f, -0.300f, -0.016f, 0.010f } };
    /* Ornaments that show a hole. The parts in it and the stones around it
     * are in dm2_modern_wall_things.inc. */
    static const struct { uint8_t type; DM2_ModernNiche niche; } holes[] = {
        { 28, { 0, 0, 0, 1, 0.106f, -0.202f, -0.033f, -0.025f } },
        { 39, { 0, 0, 0, 1, 0.310f, -0.500f, 0.100f, 0.010f } },
        { 46, { 0, 0, 0, 1, 0.056f, -0.136f, 0.001f, -0.056f } },
        { 48, { 0, 0, 0, 1, 0.075f, -0.065f, 0.030f, 0.000f } },
        { 54, { 0, 0, 0, 3, 0.310f, -0.515f, 0.060f, -0.003f } },
        { 92, { 0, 0, 0, 1, 0.220f, -0.518f, 0.170f, -0.004f } },
        { 96, { 0, 0, 0, 0, 0.078f, -0.435f, -0.370f, 0.206f } },
        { 104, { 0, 0, 0, 1, 0.040f, -0.445f, -0.320f, 0.206f } },
        { 105, { 0, 0, 0, 1, 0.180f, -0.455f, -0.215f, -0.075f } } };
    const DM2_ModernNiche *shape = p->index == 1 ? &shapes[0]
                                 : p->index == 38 ? &shapes[1] : NULL;
    DM2_ModernNiche niche;
    if (p->kind == DM2_MODERN_ORNAMENT || (p->category == 9 && (p->type == 92 || p->type == 105))) {
        shape = NULL;
        for (size_t i = 0; p->category == 9 && i < sizeof(holes) / sizeof(holes[0]); ++i)
            if (holes[i].type == p->type) shape = &holes[i].niche;
        /* An alcove beside the party comes as an ornament. */
        if (p->category == 9 && (p->type == 1 || p->type == 38))
            shape = &shapes[p->type == 38];
    }
    if (!shape) return 0;
    niche = *shape;
    if (!on_side_wall(scene, p, aside)) {
        niche.row = (int8_t)(p->forward - 1 + DM2_SCENE_BEHIND);
        niche.column = (int8_t)(p->side + aside + DM2_SCENE_ASIDE);
        niche.side = 0;
        if (p->flip & 1) niche.across = -niche.across;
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
    /* The hole in a cave wall gets a worn rim. */
    if (p->category == 9 && p->type == 38) add_wall_fixture(scene, p, niche.side != 0, 0.14f);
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
        quad->z = 0.1f - DM2_SCENE_EYE; quad->order = -20.0f - step; return 1;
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
    static uint8_t *frames[3][FRAMES];
    /* The sparks of 13/14 are yellow and green, and with sixteen colors the
     * others are cyan and do not grow faint in the dark. */
    const int warm = p->category == 13, tone = warm ? 1 : scene->sixteen ? 2 : 0;
    const uint32_t now = moment % FRAMES;
    const float s = (float)p->side;
    if (square_solidity(scene, p)) return;
    if (!frames[tone][now]) {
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
        for (int i = 0; warm && i < SIDE * TALL; ++i) {
            uint8_t *to = image + i * 4;
            to[1] = (uint8_t)(to[0] + 60); to[0] = (uint8_t)(to[0] + 50); to[2] = 50;
        }
        for (int i = 0; tone == 2 && i < SIDE * TALL; ++i) {
            uint8_t *to = image + i * 4;
            const int lit = to[1] + 90;
            to[0] = (uint8_t)(to[0] / 2); to[1] = (uint8_t)(lit < 255 ? lit : 255);
        }
        frames[tone][now] = image;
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
        quad->key = 0x7e1e907100000000ull + now + (uint32_t)(tone * FRAMES);
        quad->rgba = frames[tone][now];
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

static void add_shade(DM2_ModernScene *scene, float x, float z, float radius, float strength)
{
    float *shade;
    if (scene->shade_count >= DM2_SCENE_SHADE_MAX) return;
    shade = scene->shades[scene->shade_count++];
    shade[0] = x; shade[1] = z; shade[2] = radius; shade[3] = strength;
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

/* Still things that are sculpted like the creatures: figures on walls and the
 * wood of trees. On a wall the place is that of dm2_modern_wall_fixtures.inc,
 * in the view of a wall one square ahead. */
typedef struct Figure {
    uint8_t wall, type, file;
    float x, foot, out, wide; /* middle, lowest row, distance, and width, which
                                 is negative for the mirrored model */
    float tint[3];
} Figure;

static const Figure s_figures[] = {
    { 1, 94, 210, 112.0f, 90.0f, 11.0f, 51.0f, {1.0f, 1.0f, 1.0f} },   /* skeleton of a miner */
    { 1, 129, 211, 113.5f, 107.0f, 14.0f, 58.0f, {2.1f, 2.6f, 2.5f} }, /* gargoyle */
    { 1, 9, 212, 112.0f, 124.0f, 4.0f, 38.0f, {1.0f, 1.0f, 1.0f} },   /* knight on a slab */
    { 1, 113, 214, 112.0f, 70.5f, 4.0f, 20.5f, {1.05f, 1.35f, 1.65f} },  /* skull */
    { 1, 120, 216, 115.0f, 122.0f, 1.0f, 44.0f, {1.15f, 1.75f, 1.2f} }, /* globe plant */
    { 1, 119, 217, 124.0f, 123.0f, 4.0f, -56.0f, {2.5f, 2.1f, 0.50f} }, /* star flower */
    { 1, 69, 218, 115.0f, 124.0f, 1.0f, 31.0f, {1.0f, 1.0f, 1.0f} },  /* toadstools */
    { 1, 70, 218, 115.0f, 124.0f, 1.0f, 31.0f, {0.50f, 0.72f, 0.66f} },
    { 0, 4, 219, 0, 0, 0, 112.0f, {1.0f, 1.0f, 1.0f} },   /* entwined tree */
    { 0, 20, 213, 0, 0, 0, 135.0f, {1.45f, 1.15f, 0.85f} }, /* oak */
    { 0, 58, 134, 0, 0, 0, 0.85f, {-0.46f, -0.47f, -0.43f} } }; /* merchant in stone */

/* Color the trunks once the hour is known. */
static void tint_trees(DM2_ModernScene *scene)
{
    for (int b = 0; scene->sixteen && b < scene->body_count; ++b) {
        DM2_ModernBody *body = &scene->bodies[b];
        const int thin = body->model == 219;
        if (!thin && body->model != 213 && body->model != 314) continue;
        /* Trunks are red-brown in the Amiga and FM Towns editions. The wood of
         * the entwined tree is paler than the oak's. */
        for (int i = 0; i < 3; ++i) {
            static const float wood[2][3] = { {0.99f, 0.66f, 0.396f}, {0.48f, 0.252f, 0.135f} };
            /* A dark purple brown at night. */
            static const float dusk[3] = { 0.42f, 0.30f, 0.62f };
            /* The mesh shader makes what is far away brighter, so the trunk
             * close by gets more here. */
            const float away = fminf(1.0f, fmaxf(0.0f, (body->z + DM2_SCENE_EYE - 1.2f) / 1.6f));
            const float lit = fminf(1.0f, fmaxf(0.0f, (scene->day - 0.05f) / 0.06f));
            body->tint[i] = wood[thin][i] * (2.8f - 1.8f * away) * (dusk[i] + (1.0f - dusk[i]) * lit);
        }
    }
}

/* The body for a fixture, when its files are there. */
static void add_figure(DM2_ModernScene *scene, DM2_ModernFixture *f)
{
    const Figure *made = NULL;
    DM2_ModernBody body = {0};
    for (size_t i = 0; i < sizeof(s_figures) / sizeof(s_figures[0]) && !made; ++i)
        if (s_figures[i].type == f->type && !s_figures[i].wall == !f->wall) made = &s_figures[i];
    if (!made || !s_known || scene->body_count >= DM2_SCENE_BODY_MAX) return;
    /* Without their flower or fruit they are built by hand. */
    if (f->wall && !f->state && (f->type == 119 || f->type == 120)) return;
    body.model = made->file;
    memcpy(body.tint, made->tint, sizeof(body.tint));
    /* The globe plant is blue-green in the Amiga and FM Towns editions. */
    if (scene->sixteen && f->type == 120)
        for (int i = 0; i < 3; ++i) body.tint[i] = i == 0 ? 1.0f : i == 1 ? 2.5f : 2.3f;
    if (f->wall) {
        const float out = made->out / 160.0f + f->out;
        const float along = (f->heading ? -1.0f : 1.0f) * (made->x - DM2_SCENE_CENTER_X) / 160.0f;
        body.x = f->x + (f->wall == 1 ? along : f->wall == 2 ? -out : out);
        body.y = (DM2_SCENE_HORIZON - made->foot) / 160.0f;
        body.z = f->z + (f->wall == 1 ? -out : f->wall == 2 ? -along : along);
        body.turn = f->wall == 1 ? 3.1415927f : f->wall == 2 ? -1.5707963f : 1.5707963f;
        if (f->type == 119 && f->wall != 1) {
            /* This flower turns its face to the party, as Original shows. */
            body.turn += f->wall == 2 ? -0.85f : 0.85f;
            body.x += f->wall == 2 ? -0.05f : 0.05f;
        }
        body.width = f->heading ? -made->wide : made->wide;
        body.size = fabsf(made->wide) * 125.4f / 160.0f;
    } else {
        static const int ahead[4][2] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
        const int *way = ahead[scene->direction & 3];
        const int side = (int)lroundf(f->x), forward = (int)lroundf(f->z);
        const int mx = scene->party_x + forward * way[0] - side * way[1];
        const int my = scene->party_y + forward * way[1] + side * way[0];
        body.x = f->x;
        body.y = -DM2_SCENE_GROUND;
        body.z = f->z;
        body.size = made->wide;
        if (f->type == 58) {
            /* It stands on its plinth and looks over the tablets. */
            body.y += 0.25f;
            body.turn = 1.5707963f * (float)((f->heading - scene->direction) & 3);
            body.tint[0] = made->tint[0];
            if (!s_known(&body)) return;
            f->figure = 1;
            scene->bodies[scene->body_count++] = body;
            return;
        }
        /* Each tree has a way of its own, which the leaves in add_tree need. */
        f->out = 0.7f * (float)((7 * mx + 13 * my) & 15) -
            1.5707963f * (float)scene->direction;
        body.turn = f->out;
    }
    if (scene->sixteen && body.model == 213) body.model = 314; /* without hollows */
    if (!s_known(&body)) return;
    f->figure = 1;
    scene->bodies[scene->body_count++] = body;
}

static int spiked_ball(const DM2_ModernScene *scene, int type)
{
    /* Four more kinds are balls with sixteen colors. */
    if (scene->sixteen && (type == 48 || type == 50 || type == 51 || type == 53)) return 1;
    return type == 27 || type == 42 || type == 43 || type == 49 || type == 52 || type == 69 ||
        type == 76 || type == 87;
}

/* DM2 moves creatures and missiles by jumps, and turns them a quarter at once.
 * A track follows one of them on the map, so that it goes from place to place. */
typedef struct Track {
    uint64_t seen, start;
    uint32_t key;
    unsigned build;       /* the scene that it was last used in */
    int lasts;            /* how long it takes to get there, in milliseconds */
    float from[3], to[3]; /* x and y on the map, and the way it looks or its height */
} Track;

static int tracks_wanted(void)
{
    const char *setting = getenv("FIRESTAFF_DM2_MODERN_GLIDE");
    return s_milliseconds && !(setting && !strcmp(setting, "0"));
}

static void map_place(const DM2_ModernScene *scene, float side, float ahead, float out[2])
{
    static const int ways[4][2] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
    const int *way = ways[scene->direction & 3];
    out[0] = (float)scene->party_x + ahead * (float)way[0] - side * (float)way[1];
    out[1] = (float)scene->party_y + ahead * (float)way[1] + side * (float)way[0];
}

static void view_place(const DM2_ModernScene *scene, const float at[2], float *side, float *ahead)
{
    static const int ways[4][2] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
    const int *way = ways[scene->direction & 3];
    const float x = at[0] - (float)scene->party_x, y = at[1] - (float)scene->party_y;
    *side = y * (float)way[0] - x * (float)way[1];
    *ahead = x * (float)way[0] + y * (float)way[1];
}

static void track_now(const Track *track, float now[3])
{
    const float part = s_milliseconds < track->start ? 1.0f
        : fminf(1.0f, (float)(s_milliseconds - track->start) / (float)track->lasts);
    for (int k = 0; k < 3; ++k) now[k] = track->from[k] + part * (track->to[k] - track->from[k]);
}

static void track_restart(Track *track, uint32_t key, int lasts, const float to[3])
{
    track->lasts = lasts;
    track->key = key;
    track->start = track->seen = s_milliseconds;
    track->build = s_clock;
    memcpy(track->from, to, sizeof(track->from));
    memcpy(track->to, to, sizeof(track->to));
}

/* Let the body of a creature walk and turn to where DM2 has it. */
static void ease_place(const DM2_ModernScene *scene, uint16_t object, int turns,
                       DM2_ModernBody *body)
{
    /* Steps come every one or two ticks of 166 ms: let them run together. */
    enum { WALK_MS = 240 };
    static Track walks[32];
    const float round = 6.2831853f, facing = 1.5707963f * (float)scene->direction;
    float to[3], now[3], bend;
    int at = 0;
    Track *walk;
    if (!tracks_wanted()) return;
    map_place(scene, body->x, body->z, to);
    to[2] = body->turn + facing;
    for (int i = 0; i < 32; ++i) {
        if (walks[i].seen && walks[i].key == object) { at = i; break; }
        if (walks[i].seen < walks[at].seen) at = i;
    }
    walk = &walks[at];
    track_now(walk, now);
    if (walk->key != object || !walk->seen || s_milliseconds < walk->seen ||
        s_milliseconds - walk->seen > 1000u || hypotf(to[0] - now[0], to[1] - now[1]) > 1.3f) {
        /* New in view, or it went through a teleporter. */
        track_restart(walk, object, WALK_MS, to);
        return;
    }
    bend = remainderf(to[2] - walk->to[2], round);
    if (fabsf(to[0] - walk->to[0]) + fabsf(to[1] - walk->to[1]) + fabsf(bend) > 0.001f) {
        memcpy(walk->from, now, sizeof(now));
        walk->to[0] = to[0];
        walk->to[1] = to[1];
        /* The short way round from where it looks now. */
        walk->to[2] = now[2] + remainderf(to[2] - now[2], round);
        walk->start = s_milliseconds;
    }
    walk->seen = s_milliseconds;
    view_place(scene, now, &body->x, &body->z);
    if (turns) body->turn = now[2] - facing;
}

/* Pillars, tables and the like are built as geometry. */
static int add_fixture(DM2_ModernScene *scene, const DM2_ModernPicture *p)
{
    DM2_ModernFixture *f;
    if (p->category != 15 || !dm2_modern_fixture_known(p->type)) return 0;
    if (spiked_ball(scene, p->type)) {
        /* It floats from square to square, so it is no part of the stone. */
        DM2_ModernBody body = {0};
        if (!s_known || scene->body_count >= DM2_SCENE_BODY_MAX) return 0;
        body.kind = 2;
        body.item = 15;
        body.subtype = p->type;
        body.width = body.size = body.part = 1;
        body.turn = 1.5707963f * (float)p->heading;
        if (scene->sixteen) {
            /* Four pictures for a pose: 5 strikes, in 7 to 9 it gathers out of
             * specks and from 11 on it goes the same way. */
            static const float gone[8] = { 0.87f, 0.60f, 0.30f, 0, 0.30f, 0.60f, 0.87f, 0.95f };
            const int pose = p->field >> 2;
            /* The last two bits say which side is seen: 0 is the back and 2 the
             * front with the lamp, whatever way the ball has turned. In pose
             * 16 it looks away. */
            if (!(p->field & 1)) body.turn = (p->field & 2) && pose != 16 ? 3.1415927f : 0;
            if (pose == 5) body.subtype += 1000;
            if (pose >= 7 && pose <= 14) body.gone = gone[pose - 7];
        } else if (p->field < 5) {
            /* It gathers out of specks in its first five pictures. */
            static const float gone[5] = { 0.95f, 0.87f, 0.72f, 0.50f, 0.28f };
            body.gone = gone[p->field];
        }
        creature_place(p, &body.x, &body.z);
        ease_place(scene, p->object, 1, &body);
        if (!s_known(&body)) return 0;
        scene->bodies[scene->body_count++] = body;
        /* What floats has a fainter shadow. */
        add_shade(scene, body.x, body.z, 0.2f, 0.4f);
        return 1;
    }
    if (scene->fixture_count >= DM2_SCENE_FIXTURE_MAX) return 0;
    f = &scene->fixtures[scene->fixture_count++];
    f->type = p->type;
    f->heading = (p->heading + scene->direction) & 3;
    creature_place(p, &f->x, &f->z);
    if (p->type == 46 || p->type == 47 || p->type == 84) {
        /* The Original shows their front from everywhere, so they turn it to
         * the party's place. A turn of the party leaves them as they are. */
        const int ahead = fabsf(f->z) + 0.01f > fabsf(f->x);
        f->heading = (scene->direction + (ahead ? (f->z > 0 ? 2 : 0) : f->x > 0 ? 3 : 1)) & 3;
    }
    /* The gate machine has one picture for both sides. */
    if (p->type == 70 && !(p->heading & 1)) f->heading = (scene->direction + 2) & 3;
    /* What moves has a picture at rest (0x10) and three more (0x80, 0x84 and
     * 0x88), each with one for every side. */
    if ((p->type == 17 || p->type == 36 || p->type == 41 || p->type == 71) && p->field >= 0x80 && p->field < 0x8c)
        f->state = 1 + (p->field - 0x80) / 4;
    if (p->type == 24) {
        f->out = (float)p->field;
        return 1;
    }
    if (p->type == 70) {
        /* How far its shutter is up: the empty part of the picture's middle. */
        int empty = 0;
        for (int row = 0; row < p->source_h; ++row)
            empty += p->key >= 0 && p->pixels[row * p->source_w + p->source_w / 2] == (uint8_t)p->key;
        f->out = (float)(8 * empty / (p->source_h > 0 ? p->source_h : 1)) / 8.0f;
        return 1;
    }
    add_blob(scene, f->x, f->z, 0.36f, 0.7f);
    add_figure(scene, f);
    if (p->type == 41) {
        /* Lightning runs in the ring of the reactor (10/66), around its ball. */
        static const float glare[3] = { 0.25f, 0.55f, 1.0f };
        const DM2_ModernPictures *list = dm2_modern_tap_pictures();
        int runs = f->state;
        for (int i = 0; i < list->count && !runs; ++i)
            runs = list->pictures[i].category == 10 && list->pictures[i].type == 66;
        if (runs) {
            add_effect(scene, 22, f->x, f->z - 0.217f, 0.0236f, 0.3425f, 0.319f, 1.0f);
            add_lamp(scene, f->x, -0.33f, f->z - 0.40f, 0.10f, glare);
        }
    }
    if (p->type == 22) add_effect(scene, 1, f->x, f->z, 0.45f, 0.76f, 0.46f, 1.0f);
    if (p->type == 19) add_effect(scene, 2, f->x, f->z, 0.16f, 0.78f, 0.98f, 1.0f);
    if (p->type == 37) add_effect(scene, 3, f->x, f->z, 0.10f, 0.66f, 0.98f, 1.0f);
    return 1;
}

/* The FLOOR_GFX that stand up and are built: 1 stands alone, 2 stands before
 * the picture with field 202, which shows the land behind it, and 3 has roots
 * that are part of the tree creature. */
static int floor_thing(int type)
{
    switch (type) {
    case 2: case 6: case 14: case 15: case 23: case 26: case 27: case 28: case 29: case 31:
    case 32: case 50: case 54: case 55: return 2;
    case 1: case 5: case 7: case 8: case 58: case 62: return 1;
    case 61: return 3;
    default: return 0;
    }
}

/* Returns 1 when nothing is left of the picture. */
static int add_floor_thing(DM2_ModernScene *scene, const DM2_ModernPicture *p, DM2_ModernQuad *quad)
{
    const int known = p->category == 10 ? floor_thing(p->type) : 0;
    DM2_ModernFixture *f;
    if (p->category != 10) return 0;
    if (p->type == 40) {
        /* The clouds that carry the party through the void (map 38). */
        const int row = p->forward + DM2_SCENE_BEHIND, column = p->side + DM2_SCENE_ASIDE;
        if (row >= 0 && row < DM2_SCENE_ROWS && column >= 0 && column < DM2_SCENE_COLUMNS)
            scene->land[row] |= 1u << column;
        return 1;
    }
    /* On the square of the last gate only a speck is left of it. */
    if (p->type == 60 && p->forward <= 0 && !p->side) return 1;
    /* These belong to the reactor (15/41) and the cauldron (15/26). */
    if (p->type == 66 || p->type == 10 || known == 3) return 1;
    if (p->type == 34) {
        /* The great gate (15/70). What it opens to stays a picture. */
        quad->z = (float)p->forward + 0.05f;
        return p->field < 200;
    }
    if (p->type == 36) {
        /* The same gate from the void, with the glow around it behind it. */
        if (p->forward <= 0) return 1;
        quad->z = (float)p->forward + (p->field < 200 ? 0.10f : 0.11f);
        return 0;
    }
    if (p->field >= 200) {
        /* Small ones are only the place of a door that stays open. */
        if (known != 2) return 0;
        quad->z = (float)p->forward - 0.145f;
        return p->w < 12 && p->h < 12;
    }
    if (!known || scene->fixture_count >= DM2_SCENE_FIXTURE_MAX) return 0;
    f = &scene->fixtures[scene->fixture_count++];
    memset(f, 0, sizeof(*f));
    f->type = p->type;
    f->wall = 5;
    f->heading = p->field >> 4 & 3;
    f->x = (float)p->side;
    f->z = (float)p->forward - (known == 2 || p->type == 62 ? 0.225f : p->type == 5 || p->type == 58 ? 0.0f : 0.1f);
    /* Hedges and rock stand out from the walls, so the gate is narrower. */
    f->out = known != 2 || p->type == 23 ? 0.0f : scene->style == 2 ? 0.28f : scene->style ? 0.20f : 0.0f;
    if (p->type == 1) add_blob(scene, f->x, f->z + 0.12f, 0.2f, 0.7f);
    if (p->type == 8) {
        static const float ember[3] = { 1.0f, 0.25f, 0.08f };
        add_lamp(scene, f->x, 0.2f - DM2_SCENE_GROUND, f->z, 0.15f, ember);
    }
    if (p->type == 26 || p->type == 28 || p->type == 31 || p->type == 50) {
        /* The Original paints a dark way on behind these. The map soon has a
         * wall there, because the way leads to another map. */
        const int column = p->side + DM2_SCENE_ASIDE;
        for (int row = p->forward + DM2_SCENE_BEHIND + 1; row < DM2_SCENE_ROWS &&
             row <= p->forward + DM2_SCENE_BEHIND + 4 && column >= 0 && column < DM2_SCENE_COLUMNS; ++row)
            if (scene->cells[row][column] == DM2_SCENE_SOLID) scene->cells[row][column] = DM2_SCENE_OPEN;
    }
    return 1;
}

/* A part of a wall picture that stays, in the frame of a built machine. The
 * places are those of dm2_modern_wall_fixtures.inc. */
typedef struct WallScreen { uint8_t type; float x0, y0, x1, y1, out, relight; } WallScreen;

static const WallScreen *wall_screen(int type)
{
    static const WallScreen screens[] = {
        { 76, 94, 50, 127, 81, 24.6f, 1 },
        { 77, 94, 50, 127, 81, 24.6f, 1 },
        { 91, 86, 21, 134, 56, 6.8f, 0 },
        { 131, 94, 50, 127, 81, 24.6f, 1 },
        { 132, 94, 50, 127, 81, 24.6f, 1 },
    };
    for (size_t i = 0; i < sizeof(screens) / sizeof(screens[0]); ++i)
        if (screens[i].type == type) return &screens[i];
    return NULL;
}

/* Cuts the screen out of picture p and moves it to the front of its frame.
 * p has the place that the Original drew it at. side is its true square. */
static int cut_screen(const WallScreen *cut, const DM2_ModernPicture *p, int side,
                      float out, DM2_ModernQuad *quad)
{
    const float wall = (float)p->forward - 0.5f + DM2_SCENE_EYE;
    const float unit = wall * 160.0f / DM2_SCENE_FOCAL;
    const float left = DM2_SCENE_CENTER_X - 160.0f * (float)p->side +
        ((float)p->x - DM2_SCENE_CENTER_X) * unit;
    const float top = DM2_SCENE_HORIZON + ((float)p->y - DM2_SCENE_HORIZON) * unit;
    const float w = (float)p->w * unit, h = (float)p->h * unit;
    const float x0 = p->flip & 1 ? 2 * DM2_SCENE_CENTER_X - cut->x1 : cut->x0;
    const float a = fmaxf(0.0f, (x0 - left) / w), b = fmaxf(0.0f, (cut->y0 - top) / h);
    const float c = fminf(1.0f, (x0 + cut->x1 - cut->x0 - left) / w);
    const float d = fminf(1.0f, (cut->y1 - top) / h);
    const float depth = wall - out - cut->out / 160.0f, scale = DM2_SCENE_FOCAL / (160.0f * depth);
    if (c <= a || d <= b) return 0;
    quad->part[0] = a; quad->part[1] = b; quad->part[2] = c - a; quad->part[3] = d - b;
    quad->x = DM2_SCENE_CENTER_X + (x0 + 160.0f * (float)side - DM2_SCENE_CENTER_X) * scale;
    quad->y = DM2_SCENE_HORIZON + (cut->y0 - DM2_SCENE_HORIZON) * scale;
    quad->w = (cut->x1 - cut->x0) * scale;
    quad->h = (cut->y1 - cut->y0) * scale;
    quad->z = depth - DM2_SCENE_EYE - 0.002f;
    quad->lies = DM2_QUAD_FACING;
    quad->relight = cut->relight;
    return 1;
}

/* A whole picture, moved to the front of what is built around it. */
static int cut_whole(const DM2_ModernPicture *p, int side, float out, float front,
                     DM2_ModernQuad *quad)
{
    const float unit = ((float)p->forward - 0.5f + DM2_SCENE_EYE) * 160.0f / DM2_SCENE_FOCAL;
    WallScreen whole = { 0 };
    const float left = DM2_SCENE_CENTER_X - 160.0f * (float)p->side +
        ((float)p->x - DM2_SCENE_CENTER_X) * unit;
    whole.x0 = left;
    whole.x1 = left + (float)p->w * unit;
    if (p->flip & 1) {
        whole.x0 = 2 * DM2_SCENE_CENTER_X - whole.x1;
        whole.x1 = 2 * DM2_SCENE_CENTER_X - left;
    }
    whole.y0 = DM2_SCENE_HORIZON + ((float)p->y - DM2_SCENE_HORIZON) * unit;
    whole.y1 = whole.y0 + (float)p->h * unit;
    whole.out = front;
    whole.relight = p->category == 22 ? 0.0f : quad->relight;
    return cut_screen(&whole, p, side, out, quad);
}

/* Whether a wall picture is built (1), or gets built parts around it (2). */
int dm2_modern_wall_fixture_known(int type)
{
    static const uint8_t built[] = { 4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 23, 25, 26, 28, 29, 30, 31, 33, 35, 36, 37, 38,
        39, 41, 42, 43, 44, 45, 46, 48, 51, 54, 56, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 69, 70, 71, 73, 74, 75, 78, 81, 82, 84, 85, 86, 87, 89, 90, 92, 94, 95, 96, 97,
        99, 100, 104, 105,
        111, 112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125,
        126, 127, 128, 129 };
    for (size_t i = 0; i < sizeof(built); ++i) if (built[i] == type) return 1;
    if (wall_screen(type)) return 2;
    return type == 27 || type == 53 || type == 55 || type == 80 ? 2 : 0;
}

/* A wall text comes as its board, one of three pictures of the GRAPHICSSET,
 * and then its letters in the same place (dm2_v1_draw_wall_sign). */
static int text_board(const DM2_ModernPicture *p)
{
    return p->kind == DM2_MODERN_ORNAMENT && p->category == 8 && p->field >= 0xfc && p->field <= 0xfe;
}

/* The goods, prices and name in the window of a shop follow its picture. */
static int in_shop(const DM2_ModernPictures *list, int i)
{
    const DM2_ModernPicture *p = &list->pictures[i];
    if (p->kind != DM2_MODERN_ITEM) return 0;
    for (int k = i - 1; k >= 0; --k) {
        const DM2_ModernPicture *q = &list->pictures[k];
        if (q->kind == DM2_MODERN_ITEM && q->side == p->side && q->forward == p->forward) continue;
        return q->kind == DM2_MODERN_ORNAMENT && q->category == 9 && q->type == 114 && q->side == p->side &&
            q->forward == p->forward;
    }
    return 0;
}

static int add_text_board(DM2_ModernScene *scene, const DM2_ModernPicture *p, int set, int beside,
                          float out)
{
    DM2_ModernFixture *f;
    if (scene->fixture_count >= DM2_SCENE_FIXTURE_MAX) return 0;
    f = &scene->fixtures[scene->fixture_count++];
    memset(f, 0, sizeof(*f));
    f->type = DM2_MODERN_BOARD;
    f->wall = !beside ? 1 : p->side > 0 ? 2 : 3;
    f->x = (float)p->side - (!beside ? 0.0f : p->side > 0 ? 0.5f : -0.5f);
    f->z = (float)p->forward - (beside ? 0.0f : 0.5f);
    f->out = out;
    f->state = set;
    return 1;
}

/* Ladders, fences, pipes and the like stand out from their wall. */
static int add_wall_fixture(DM2_ModernScene *scene, const DM2_ModernPicture *p, int beside,
                            float out)
{
    const int known = p->category == 9 ? dm2_modern_wall_fixture_known(p->type) : 0;
    DM2_ModernFixture *f;
    if (!known || scene->fixture_count >= DM2_SCENE_FIXTURE_MAX) return 0;
    /* What is seen through a window is a picture with a high number. */
    if (p->field >= 0xc8) return 0;
    f = &scene->fixtures[scene->fixture_count++];
    memset(f, 0, sizeof(*f));
    f->type = p->type;
    f->heading = !beside && (p->flip & 1);
    f->wall = !beside ? 1 : p->side > 0 ? 2 : 3;
    f->x = (float)p->side - (!beside ? 0.0f : p->side > 0 ? 0.5f : -0.5f);
    f->z = (float)p->forward - (beside ? 0.0f : 0.5f);
    f->out = out;
    /* Pictures 0 to 3 are the first state in four places, the next ones the
     * second, and so on for what moves. */
    f->state = p->field >> 2;
    add_figure(scene, f);
    if ((p->type == 25 || p->type == 56) && f->state) {
        const float away = out + (p->type == 25 ? 0.075f : 0.06f);
        const int hearth = p->type == 56;
        if (hearth && f->wall != 1) {
            /* The flames face the eye, so along a side wall they come in
             * narrow pieces, or they would stand out into the room. */
            for (int i = 2; i >= 0; --i)
                add_effect(scene, 1, f->x + (f->wall == 2 ? -away : away), f->z + 0.13f * (float)(i - 1),
                           0.035f, i == 1 ? 0.36f : 0.27f, 0.13f, i == 1 ? 1.0f : 0.0f);
        } else
            add_effect(scene, 1, f->x + (f->wall == 2 ? -away : f->wall == 3 ? away : 0),
                       f->z - (f->wall == 1 ? away : 0), hearth ? 0.035f : 0.385f,
                       hearth ? 0.38f : 0.60f, hearth ? 0.46f : 0.17f, 1.0f);
    }
    if (p->type == 66) {
        /* The gate stands just before its wall. */
        /* It fades with the distance, as in the Original. */
        const float dim = fminf(1.0f, fmaxf(0.15f, 1.45f - 0.45f * hypotf(f->x, f->z)));
        const float blue[3] = { 0.15f * dim, 0.60f * dim, 1.0f * dim };
        const float away = out + 0.03f;
        const float x = f->x + (f->wall == 2 ? -away : f->wall == 3 ? away : 0);
        const float z = f->z - (f->wall == 1 ? away : 0);
        /* Seen along its wall it is narrow. */
        add_effect(scene, 8, x, z, 0.02f, 0.70f, beside ? 0.28f : 0.72f, dim);
        add_lamp(scene, x, 0.36f - DM2_SCENE_GROUND, z - 0.1f, 0.5f, blue);
    }
    if (p->type == 92) {
        static const float cyan[3] = { 0.11f, 0.09f, 0.34f };
        for (int i = -1; i < 2; i += 2) {
            const float along = 0.25f * (float)i, away = out + 0.13f;
            add_lamp(scene, f->x + (f->wall == 1 ? along : f->wall == 2 ? -away : away), 0.02f,
                     f->z + (f->wall == 1 ? -away : along), 0.30f, cyan);
        }
    }
    if (p->type == 129) {
        /* The torch of the gargoyle. The sculpted one holds it higher. */
        const int made = scene->fixtures[scene->fixture_count - 1].figure != 0;
        const float along = f->heading ? 0.15f : -0.15f, away = out + (made ? 0.175f : 0.12f);
        const float up = made ? 0.075f : 0.0f;
        add_effect(scene, 1, f->x + (f->wall == 1 ? along : f->wall == 2 ? -away : away),
                   f->z + (f->wall == 1 ? -away : f->wall == 2 ? -along : along),
                   0.455f + up, 0.625f + up, 0.11f, 1.0f);
    }
    if (f->state && (p->type == 39 || p->type == 75 || p->type == 78)) {
        /* The burner, the fire trap and the gas flame: low, high and width of
         * up to two fires for each state. */
        static const float gas[4][2][3] = { { {0.26f, 0.56f, 0.14f} }, { {0.26f, 0.60f, 0.18f} },
            { {0.26f, 0.37f, 0.10f}, {0.48f, 0.64f, 0.19f} }, { {0.26f, 0.45f, 0.11f} } };
        static const float trap[4][2][3] = { { {0.34f, 0.74f, 0.42f} }, { {0.50f, 0.66f, 0.12f} },
            { {0.50f, 0.57f, 0.06f} }, { {0.50f, 0.57f, 0.06f} } };
        static const float burner[4][2][3] = { { {0.0f, 0.34f, 0.42f} }, { {0.0f, 0.39f, 0.42f} },
            { {0.0f, 0.32f, 0.42f} }, { {0.0f, 0.36f, 0.42f} } };
        const float (*fire)[3] = (p->type == 78 ? gas : p->type == 75 ? trap : burner)[(f->state - 1) & 3];
        const float away = out + (p->type == 75 ? 0.06f : p->type == 78 ? 0.05f : 0.03f);
        for (int i = 0; i < 2; ++i)
            if (fire[i][2] > 0)
                add_effect(scene, 1, f->x + (f->wall == 2 ? -away : f->wall == 3 ? away : 0),
                           f->z - (f->wall == 1 ? away : 0), fire[i][0], fire[i][1],
                           fire[i][2] * (beside && p->type == 39 ? 0.5f : 1.0f), 1.0f);
    }
    /* The screen of a machine at the side is too narrow to read. */
    return known == 1 || p->type == 80 || (beside && wall_screen(p->type));
}

/* DM2 creatures that DM1 or CSB draws too. The file is the number in
 * assets-v2/creatures/skins and the tint leads to DM2's colors. */
typedef struct CreatureTwin {
    uint8_t type;
    uint16_t file;
    uint8_t flames;
    float size, lift, tint[3];
} CreatureTwin;

static const CreatureTwin *creature_twin(int type, int sixteen)
{
    /* The Amiga and FM Towns editions paint these otherwise. */
    static const CreatureTwin old[] = {
        { 0, 300, 0, 1.22f, 0.0f, {0.66f, 0.33f, 0.22f} },
        { 9, 309, 0, 1.0f, 0.0f, {1.6f, 1.6f, 1.6f} },
        { 12, 412, 0, 1.0f, 0.0f, {1.5f, 1.95f, 2.4f} },    /* one-eyed stone giant */
        { 29, 429, 0, 1.0f, 0.0f, {1.05f, 1.45f, 1.45f} },    /* snake warrior */
        { 14, 414, 0, 0.85f, 0.0f, {1.35f, 1.48f, 1.62f} },
        { 15, 415, 0, 0.88f, 0.0f, {1.35f, 1.22f, 0.80f} },
        { 34, 434, 0, 1.04f, 0.0f, {1.5f, 1.45f, 1.4f} },
        { 67, 467, 0, 1.04f, 0.0f, {1.45f, 1.25f, 1.2f} },
        { 68, 468, 0, 1.04f, 0.0f, {1.4f, 1.4f, 1.5f} },
        { 44, 444, 0, 1.05f, 0.0f, {1.7f, 1.75f, 1.8f} },
        { 18, 118, 0, 1.0f, 0.0f, {0.20f, 0.06f, 0.085f} }, /* Tree Gorgon */
        { 23, 423, 0, 0.98f, 0.0f, {1.0f, 1.05f, 1.15f} },
        { 56, 456, 0, 1.0f, 0.0f, {1.2f, 1.2f, 1.2f} },
        { 82, 482, 0, 1.0f, 0.0f, {1.15f, 1.32f, 1.36f} },
        { 28, 328, 0, 1.0f, 0.30f, {1.0f, 1.0f, 1.0f} },
        { 35, 328, 0, 1.0f, 0.30f, {1.0f, 1.0f, 1.0f} },
        { 65, 165, 0, 1.0f, 0.0f, {2.0f, 2.1f, 2.15f} },
        { 16, 316, 0, 1.05f, -0.09f, {1.9f, 1.9f, 1.9f} },
        { 74, 345, 0, 1.0f, 0.0f, {0.95f, 1.05f, 1.15f} },
        { 31, 331, 0, 1.0f, 0.0f, {3.0f, 1.9f, 1.75f} },
        { 66, 366, 0, 0.94f, 0.0f, {1.5f, 1.5f, 1.5f} },
        { 72, 366, 0, 0.94f, 0.0f, {1.5f, 1.5f, 1.5f} } };
    static const CreatureTwin twins[] = {
        { 0, 100, 0, 1.3f, 0.0f, {0.50f, 0.44f, 0.25f} },   /* Thorn Demon */
        { 9, 310, 0, 1.0f, 0.0f, {1.9f, 1.4f, 2.0f} },   /* slime */
        { 14, 114, 0, 1.0f, 0.0f, {1.6f, 1.45f, 1.4f} },  /* barbarian */
        { 15, 115, 0, 1.0f, 0.0f, {1.02f, 1.12f, 0.36f} },  /* cave crawler */
        { 18, 118, 0, 1.0f, 0.0f, {0.42f, 0.38f, 0.36f} },  /* Tree Gorgon */
        { 34, 134, 0, 1.0f, 0.0f, {2.0f, 2.0f, 2.0f} },  /* merchants */
        { 67, 167, 0, 1.0f, 0.0f, {2.0f, 2.0f, 2.0f} },
        { 68, 168, 0, 1.0f, 0.0f, {2.4f, 2.2f, 2.5f} },
        { 44, 144, 0, 1.0f, 0.0f, {1.8f, 1.7f, 1.8f} },  /* horse-headed fighter */
        { 13, 313, 0, 1.0f, 0.0f, {1.4f, 1.4f, 1.4f} },  /* beaked plant */
        { 23, 123, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* horned warrior */
        { 28, 128, 0, 1.0f, 0.30f, {1.0f, 1.0f, 1.0f} }, /* bats */
        { 35, 128, 0, 1.0f, 0.30f, {1.0f, 1.0f, 1.0f} },
        { 29, 329, 0, 1.25f, 0.0f, {1.2f, 1.2f, 1.2f} },  /* archer larva */
        { 31, 330, 0, 1.0f, 0.0f, {1.6f, 1.6f, 1.5f} },  /* mage with tridents */
        { 66, 166, 0, 0.94f, 0.0f, {1.4f, 1.4f, 1.35f} },  /* axe warriors */
        { 72, 166, 0, 0.94f, 0.0f, {1.4f, 1.4f, 1.35f} },
        { 82, 182, 0, 1.0f, 0.0f, {0.85f, 1.15f, 0.80f} },  /* lion man */
        { 73, 173, 0, 1.0f, 0.0f, {1.0f, 1.0f, 1.0f} },  /* hovering skeleton */
        { 56, 156, 0, 1.0f, 0.0f, {2.1f, 2.03f, 2.1f} },  /* tusk plant */
        { 12, 9, 0, 1.0f, 0.0f, {2.8f, 2.9f, 3.0f} },    /* stone giant, Golem */
        { 16, 8, 0, 1.05f, -0.09f, {0.28f, 0.70f, 0.42f} }, /* green spectre, Ghost */
        { 32, 332, 2, 1.05f, 0.04f, {1.8f, 1.8f, 1.8f} }, /* hooded mage, Vexirk */
        { 38, 10, 1, 1.0f, 0.0f, {0.66f, 0.72f, 0.78f} },   /* Mummy */
        { 65, 165, 0, 1.0f, 0.0f, {1.8f, 1.75f, 1.6f} },   /* Skeleton */
        { 74, 344, 0, 1.0f, 0.0f, {0.92f, 1.05f, 1.30f} } }; /* wolf, Hellhound */
    for (size_t i = 0; sixteen && i < sizeof(old) / sizeof(old[0]); ++i)
        if (old[i].type == type) return &old[i];
    for (size_t i = 0; i < sizeof(twins) / sizeof(twins[0]); ++i)
        if (twins[i].type == type) return &twins[i];
    return NULL;
}

#include "dm2_modern_acts.inc"

/* Ease from one picture of a blow or a fall to the next. A picture lasts one
 * or two game ticks of 166 ms. */
static void ease_act(uint16_t object, CreatureAct *act)
{
    static struct { uint64_t seen; CreatureAct now; uint16_t object; } acts[32];
    float share;
    int at = 0;
    if (!s_milliseconds) return;
    for (int i = 0; i < 32; ++i) {
        if (acts[i].seen && acts[i].object == object) { at = i; break; }
        if (acts[i].seen < acts[at].seen) at = i;
    }
    if (acts[at].object != object || s_milliseconds < acts[at].seen ||
        s_milliseconds - acts[at].seen > 1000u) {
        acts[at].object = object;
        acts[at].now = *act;
    }
    share = 1.0f - expf((float)(s_milliseconds - acts[at].seen) / -70.0f);
    acts[at].now.strike += share * (act->strike - acts[at].now.strike);
    acts[at].now.fall += share * (act->fall - acts[at].now.fall);
    acts[at].now.tall += share * (act->tall - acts[at].now.tall);
    acts[at].now.gone += share * (act->gone - acts[at].now.gone);
    acts[at].now.sparks = act->sparks;
    acts[at].seen = s_milliseconds;
    *act = acts[at].now;
}

/* The same for what flies. DM2's pictures do not tell which missile they
 * show, so it is the nearest of its kind in the scene before. */
static void ease_flight(const DM2_ModernScene *scene, int kind, float *x, float *y, float *z)
{
    enum { TICK_MS = 166, FLIGHTS = 24 };
    static Track flights[FLIGHTS];
    const uint32_t key = (uint32_t)kind + 1u;
    float to[3], now[3], best = 1.3f;
    int at = -1, oldest = 0;
    if (!tracks_wanted()) return;
    map_place(scene, *x, *z, to);
    to[2] = *y;
    for (int i = 0; i < FLIGHTS; ++i) {
        const Track *flight = &flights[i];
        const float away = hypotf(to[0] - flight->to[0], to[1] - flight->to[1]);
        if (flight->seen < flights[oldest].seen) oldest = i;
        if (flight->key != key || flight->build == s_clock || s_milliseconds < flight->seen ||
            s_milliseconds - flight->seen > 400u || away >= best) continue;
        best = away;
        at = i;
    }
    if (at < 0) {
        track_restart(&flights[oldest], key, 2 * TICK_MS, to);
        return;
    }
    track_now(&flights[at], now);
    if (hypotf(to[0] - flights[at].to[0], to[1] - flights[at].to[1]) > 0.3f) {
        /* DM2 tells only the square, and some take two ticks for one. So each
         * square takes as long as the one before. */
        const int since = (int)(s_milliseconds - flights[at].start);
        flights[at].lasts = since < TICK_MS ? TICK_MS
            : since > 2 * TICK_MS + 20 ? 2 * TICK_MS : since;
        memcpy(flights[at].from, now, sizeof(now));
        flights[at].start = s_milliseconds;
    }
    memcpy(flights[at].to, to, sizeof(to));
    flights[at].seen = s_milliseconds;
    flights[at].build = s_clock;
    view_place(scene, now, x, z);
    *y = now[2];
}

/* A spell in the air is a picture that faces the party. */
static void fly_picture(const DM2_ModernScene *scene, const DM2_ModernPicture *p,
                        DM2_ModernQuad *quad)
{
    const float from = (quad->z + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
    float x = (quad->x + 0.5f * quad->w - DM2_SCENE_CENTER_X) * from;
    float y = (DM2_SCENE_HORIZON - quad->y - 0.5f * quad->h) * from;
    float z = quad->z, to;
    ease_flight(scene, p->category << 8 | p->type, &x, &y, &z);
    z = fmaxf(z, -0.8f);
    to = (z + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
    quad->w *= from / to;
    quad->h *= from / to;
    quad->x = DM2_SCENE_CENTER_X + x / to - 0.5f * quad->w;
    quad->y = DM2_SCENE_HORIZON - y / to - 0.5f * quad->h;
    quad->order += z - quad->z;
    quad->z = z;
}

/* Lightning crackles between the hands of those who cast: the lion man, the
 * green spectre and the hooded mage. */
static void add_sparks(DM2_ModernScene *scene, int type, const DM2_ModernBody *body)
{
    static const struct { int type; float low, high, wide, tone[3]; } sparks[] = {
        { 82, 0.58f, 0.84f, 0.42f, {0.20f, 0.85f, 0.45f} },
        { 16, 0.34f, 0.74f, 0.80f, {0.60f, 0.95f, 0.35f} },
        { 32, 0.42f, 0.78f, 0.50f, {0.45f, 0.65f, 1.00f} },
        { 68, 0.30f, 0.52f, 0.36f, {0.55f, 0.75f, 1.00f} } };
    for (size_t i = 0; i < sizeof(sparks) / sizeof(sparks[0]); ++i) {
        const int before = scene->quad_count;
        DM2_ModernQuad *quad;
        if (sparks[i].type != type) continue;
        add_lamp(scene, body->x, sparks[i].high - DM2_SCENE_GROUND, body->z - 0.15f, 0.22f,
                 sparks[i].tone);
        /* The merchant holds his hands before his beard. */
        add_effect(scene, 16, body->x, body->z - (type == 68 ? 0.30f : 0.06f), sparks[i].low, sparks[i].high,
                   sparks[i].wide, 1.0f);
        if (scene->quad_count == before) return;
        quad = &scene->quads[before];
        memcpy(quad->tone, sparks[i].tone, sizeof(sparks[i].tone));
        quad->tone[3] = 1.0f;
    }
}

/* Return which of its three heaps of earth a digging tusk plant shows, or -1.
 * On the PC they are pictures 0x33 to 0x3E, in the older way poses 0 to 3. */
static int digging(const DM2_ModernScene *scene, const DM2_ModernPicture *p)
{
    if (p->type != 56) return -1;
    if (old_poses(scene, 56)) return p->field < 16 ? (p->field >> 2) % 3 : -1;
    return p->field >= 0x33 && p->field < 0x3f ? (p->field - 0x33) / 4 : -1;
}

/* Some standing pictures (0xFA to 0xFD) hold nothing but their key color. */
static int unseen(const DM2_ModernPicture *p)
{
    const int count = p->source_w * p->source_h;
    if (p->key < 0 || !p->pixels) return 0;
    for (int i = 0; i < count; ++i)
        if (p->pixels[i] != (uint8_t)p->key) return 0;
    return 1;
}

static int add_creature(DM2_ModernScene *scene, const DM2_ModernPicture *p)
{
    DM2_ModernBody body = {0};
    CreatureAct act;
    const CreatureTwin *twin = p->category == 15 ? creature_twin(p->type, scene->sixteen) : NULL;
    const double seconds = s_milliseconds ? (double)(s_milliseconds % 4833000u) * 0.001
                                          : (double)scene->generation * 0.166;
    /* SKWIN CCM 08h and 26h are blows, 0Eh and 0Fh throw, 27h and 28h cast. */
    const int old = old_poses(scene, p->type);
    const int hits = p->command == 0x08 || p->command == 0x26 || p->command == 0x0e ||
        p->command == 0x0f || p->command == 0x27 || p->command == 0x28;
    if (!twin || !s_known ||
        square_solidity(scene, p) || scene->body_count >= DM2_SCENE_BODY_MAX) return 0;
    /* The tusk plant waits with its mouths just out of the ground (picture
     * 0x23) and then comes up (0x24 to 0x26). Its heaps of earth have
     * no model. */
    if (digging(scene, p) >= 0) return 0;
    if (unseen(p)) return 1;
    if (p->type == 73 && old) {
        /* Unseen, then faint, whole and with its arms up. */
        if (p->field < 16) return 1;
        if (p->field < 20) body.gone = 0.5f;
    } else if (p->type == 73) {
        /* The skeleton waits unseen (picture 0x0C). It fades in with 0x06 to
         * 0x0B, or 0x16 to 0x1B from the side. */
        const int part = p->field & 15;
        if (p->field == 0x0c) return 1;
        if (part >= 6 && part <= 11) body.gone = 1.0f - (float)(part - 5) / 7.0f;
    }
    creature_place(p, &body.x, &body.z);
    body.model = twin->file;
    body.y = twin->lift - DM2_SCENE_GROUND;
    if (p->type == 56 && old) {
        /* Its pictures are all as high as the whole plant. This is how much of
         * it is above the ground in poses 4 to 9. */
        static const float up[6] = { 0.60f, 1.0f, 1.0f, 0.37f, 0.60f, 0.79f };
        const int pose = p->field >> 2;
        if (pose >= 4 && pose <= 9) body.y -= 0.68f * (1.0f - up[pose - 4]);
        /* It sways with its roots still under the grass. */
        if (pose >= 32 && pose <= 34) body.y -= pose == 33 ? 0.10f : 0.20f;
    } else if (p->type == 56 && p->field >= 0x23 && p->field <= 0x26)
        body.y -= 0.68f * (1.0f - fminf(1.0f, ((float)p->source_h + (p->field == 0x23 ? -7.0f : p->field == 0x24 ? -14.0f : -6.0f)) / 97.0f));
    body.turn = 1.5707963f * (float)p->heading;
    /* The slime lies with an eye towards the party when it looks aside. */
    if (p->type == 9 && (p->heading & 1)) body.turn += p->heading == 1 ? 0.6f : -0.6f;
    /* The tusk plant has one set of pictures for all sides: its mouths follow
     * the party. */
    if (p->type == 56 || (p->type == 73 && old)) body.turn = atan2f(-body.x, -body.z);
    ease_place(scene, p->object, p->type != 56, &body);
    body.size = twin->size;
    /* The slime stands up before the party, and from the side it lies as a
     * puddle: pictures 0x0D to 0x10 against 0x2C and 0x2D. */
    if (p->type == 9) {
        body.size *= p->heading & 1 ? 1.12f : 1.0f;
        body.tall = p->heading & 1 ? 0.55f : 0.85f;
        if (old && p->field >> 2 != 6) {
            /* With sixteen colors it rises only for its second blow. */
            body.size *= p->heading & 1 ? 1.0f : 1.15f;
            body.tall = 0.52f;
        }
    }
    /* The stone giant is stockier than the Golem. */
    if (p->type == 12 && !scene->sixteen) {
        body.size *= 1.22f;
        body.tall = 0.84f;
    }
    /* The Thorn Demon is as wide as its corridor, and the PC edition's archer
     * crouches. */
    if (p->type == 0) body.tall = old ? 0.85f : 0.74f;
    if (p->type == 29 && !old) body.tall = 0.66f;
    /* The wolf slinks lower than the Hellhound. */
    if (p->type == 74) body.tall = 0.80f;
    memcpy(body.tint, twin->tint, sizeof(body.tint));
    /* The walk repeats after 4.8 seconds. */
    body.phase = (float)(6.283185307 * fmod(seconds / 4.833 + 0.23 * (double)(p->object & 63u), 1.0));
    if (!creature_act(scene, p, &act)) act.strike = hits ? 1.0f : 0.0f;
    ease_act(p->object, &act);
    body.attack = act.strike;
    body.tall = act.tall * (body.tall > 0 ? body.tall : 1.0f);
    /* Slime and the robes of the mages spread as they sink. */
    if (p->type == 9 || p->type == 31 || p->type == 32) body.size *= 1.0f + (p->type == 9 ? 0.25f : 0.7f) * (1.0f - act.tall);
    if (act.gone > 0.01f) body.gone = act.gone;
    /* The face of a Tree Gorgon that stands still is only carved wood. */
    if (p->type == 18 && (p->field >= 0xfa || p->field >> 2 == 4)) body.asleep = 1;
    if (act.fall > 0.01f) {
        /* It pivots on its heels and lies where it stood, on its back. */
        const float down = sinf(act.fall);
        body.lean = act.fall;
        body.x += 0.30f * down * sinf(body.turn);
        body.z += 0.30f * down * cosf(body.turn);
        body.y += 0.07f * down;
    }
    if (p->type == 73) {
        /* Its order is a blow all the time, so its picture leads the blow. */
        static const float blow[6] = { 0.0f, 0.15f, 0.40f, 0.62f, 0.85f, 1.0f };
        const int part = p->field & 15;
        body.attack = old ? (p->field >> 2 == 6 ? 1.0f : 0.0f) : part < 6 ? blow[part] : 0.0f;
    }
    if (!s_known(&body)) return 0;
    scene->bodies[scene->body_count++] = body;
    add_shade(scene, body.x, body.z, 0.22f, 0.75f);
    /* The mage rides on a flame, and a Mummy that dies burns up from its feet
     * (pictures 0x13 to 0x17 in the PC edition). */
    if (twin->flames && act.tall > 0.5f &&
        (twin->flames == 2 || act.gone > 0.01f || (!old && p->field >= 0x13 && p->field <= 0x17)))
        add_effect(scene, 1, body.x, body.z + (twin->flames == 1 ? -0.09f : 0.05f), -0.01f,
                   twin->flames == 1 ? 0.17f + 0.60f * act.gone : 0.22f, 0.36f, 1.0f);
    if (act.sparks) add_sparks(scene, p->type, &body);
    if (old && p->field >> 2 >= 11 && p->field >> 2 <= 14 &&
        (p->type == 13 || p->type == 15 || p->type == 31 || p->type == 32))
        add_effect(scene, 32 + (p->field >> 2) - 11, body.x, body.z - 0.1f, 0.10f, 0.90f, 0.80f, 1.0f);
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
    { 16, 25, 25, 5, 25, 1, 513, {1.9f, 2.1f, 2.6f}, 0 },  /* bow */
    { 16, 44, 44, 5, 26, 1, 544, PLAIN, 0 },  /* crossbow */
    { 16, 30, 30, 10, 25, 1, 575, {1.5f, 1.6f, 1.8f}, 12 }, /* rock */
    { 16, 31, 31, 5, 31, -1, 547, {1.6f, 0.35f, 0.3f}, 0 }, /* dart */
    { 16, 32, 32, 5, 32, 1, 548, PLAIN, 0 },  /* throwing star */
    { 16, 34, 34, 5, 33, 1, 549, {2.2f, 1.6f, 1.1f}, 0 },  /* sticks */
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
    { 17, 24, 24, 0, 0, 1, 202, {1.45f, 1.45f, 1.35f}, 20 }, /* closed helmets */
    { 17, 26, 27, 0, 0, 1, 202, {1.25f, 1.38f, 1.62f}, 18 },
    { 17, 36, 36, 0, 0, 1, 202, {1.25f, 1.38f, 1.62f}, 20 },
    { 17, 25, 25, 0, 0, 1, 203, PLAIN, 27 },  /* horned helmet */
    { 17, 38, 38, 6, 38, 1, 551, {1.15f, 1.25f, 1.45f}, 0 },  /* plate armor */
    { 17, 39, 39, 6, 39, 1, 519, {1.0f, 1.1f, 1.3f}, 0 },
    { 17, 49, 49, 6, 39, 1, 519, PLAIN, 0 },
    { 17, 40, 40, 6, 40, 1, 521, {2.5f, 2.9f, 3.6f}, 0 },
    { 17, 50, 50, 6, 40, 1, 521, {2.0f, 2.3f, 3.0f}, 0 },
    { 17, 41, 41, 6, 41, 1, 555, {1.3f, 1.5f, 1.8f}, 0 },
    { 17, 43, 43, 6, 38, 1, 551, {0.40f, 0.42f, 0.47f}, 0 }, /* dark polished plate */
    { 17, 48, 48, 6, 38, 1, 551, {0.80f, 0.87f, 1.0f}, 0 },
    { 17, 44, 44, 6, 39, 1, 519, {0.40f, 0.42f, 0.47f}, 0 },
    { 17, 45, 45, 6, 40, 1, 521, {0.90f, 1.0f, 1.2f}, 0 },
    { 17, 46, 46, 6, 41, 1, 555, {0.45f, 0.50f, 0.58f}, 0 },
    { 17, 53, 53, 6, 38, 1, 551, {1.1f, 0.07f, 0.05f}, 0 }, /* red plate */
    { 17, 54, 54, 6, 39, 1, 519, {1.1f, 0.07f, 0.05f}, 0 },
    { 17, 55, 55, 6, 40, 1, 521, {1.1f, 0.07f, 0.05f}, 0 },
    { 17, 56, 56, 6, 41, 1, 555, {1.1f, 0.07f, 0.05f}, 0 },
    { 18, 0, 0, 7, 0, 1, 500, PLAIN, 0 },     /* scroll */
    { 19, 3, 3, 8, 0, 1, 566, {0.02f, 0.45f, 0.03f}, 11 },   /* flasks */
    { 19, 6, 6, 8, 6, 1, 501, {0.02f, 0.45f, 0.03f}, 11 },
    { 19, 7, 7, 8, 6, 1, 501, {0.34f, 0.01f, 0.01f}, 11 },
    { 19, 8, 8, 8, 6, 1, 501, {0.03f, 0.45f, 0.50f}, 11 },
    { 19, 9, 9, 8, 20, 1, 579, PLAIN, 11 },
    { 19, 10, 10, 8, 6, 1, 501, {0.02f, 0.26f, 0.11f}, 11 },
    { 19, 11, 11, 8, 6, 1, 501, {0.24f, 0.10f, 0.03f}, 11 },
    { 19, 12, 12, 8, 6, 1, 501, {0.75f, 0.42f, 0.02f}, 11 },
    { 19, 13, 13, 8, 6, 1, 501, {0.38f, 0.42f, 0.03f}, 11 },
    { 19, 14, 14, 8, 6, 1, 501, {0.02f, 0.05f, 0.60f}, 11 },
    { 19, 15, 15, 8, 6, 1, 501, {0.03f, 0.45f, 0.50f}, 11 },
    { 19, 19, 19, 8, 16, 1, 567, {0.55f, 0.02f, 0.02f}, 11 },
    { 19, 20, 20, 8, 20, 1, 579, PLAIN, 11 },
    { 20, 0, 0, 9, 0, 1, 498, PLAIN, 41 },     /* chest */
    { 21, 0, 0, 10, 5, 1, 540, PLAIN, 0 },    /* bones */
    { 21, 52, 52, 10, 5, 1, 540, PLAIN, 0 },
    { 21, 1, 1, 10, 1, 1, 505, PLAIN, 0 },    /* waterskin */
    { 21, 5, 5, 10, 0, 1, 533, PLAIN, 0 },    /* compass */
    { 21, 12, 13, 10, 9, 1, 517, {1.5f, 1.15f, 0.25f}, 0 }, /* yellow keys */
    { 21, 9, 16, 10, 9, 1, 517, PLAIN, 0 },   /* keys */
    { 21, 17, 24, 10, 17, 1, 561, {1.5f, 1.15f, 0.40f}, 0 },
    { 21, 25, 25, 10, 25, 1, 575, {1.15f, 1.3f, 1.55f}, 0 }, /* boulder */
    { 21, 29, 29, 10, 29, 1, 526, PLAIN, 17 }, /* food */
    { 21, 31, 31, 10, 31, 1, 524, PLAIN, 0 },
    { 21, 32, 32, 10, 32, 1, 525, PLAIN, 25 },
    { 21, 35, 35, 10, 35, -1, 504, PLAIN, 0 },
    { 21, 42, 42, 5, 5, -1, 511, PLAIN, 0 },
    { 21, 43, 43, 10, 43, 1, 562, PLAIN, 0 }, /* green box */
    { 21, 45, 45, 10, 45, 1, 571, PLAIN, 0 }  /* rope */
};
#undef PLAIN

/* The Amiga and FM Towns paint some of these otherwise. Three numbers place a
 * yellow strap across a thing: where along it, half its width and its slant. */
static const struct { uint8_t category, type; float tint[3], band[3]; } s_old_items[] = {
    { 16, 3, {2.6f, 2.8f, 3.0f}, {0, 0, 0} },
    { 17, 53, {1.1f, 0.07f, 0.05f}, {0.72f, 0.07f, 0.3f} },
    { 17, 54, {1.1f, 0.07f, 0.05f}, {0.60f, 0.05f, 0.3f} },
    { 17, 55, {1.1f, 0.07f, 0.05f}, {0.50f, 0.05f, 0.3f} },
    { 17, 56, {1.1f, 0.07f, 0.05f}, {0.20f, 0.035f, 0.2f} },
    { 19, 8, {0.02f, 0.05f, 0.60f}, {0, 0, 0} },
    { 19, 12, {0.55f, 0.05f, 0.01f}, {0, 0, 0} },
    { 19, 15, {0.02f, 0.05f, 0.60f}, {0, 0, 0} },
    { 21, 32, {1.2f, 0.17f, 0.13f}, {0, 0, 0} },
    { 21, 35, {0.55f, 1.55f, 4.4f}, {0, 0, 0} }
};

/* Weapons have pictures of their own for the air: 0x0c crosses the view with its
 * head to the left, 8 comes with it and 9 or 10 go. Here is how wide each
 * lies on the floor, below zero with its head to the left. */
static void aim_flyer(const DM2_ModernPicture *p, DM2_ModernBody *body)
{
    static const int8_t lying[] = { 0, 0, 0, 0, 0, 82, 82, 0, 26, 82, 82, 82, 82, 77, 82, 77,
        80, 0, -66, -64, 64, 64, 74, 64, -63, 0, 0, 46, -47, 0, 0, -27, 15 };
    const int wide = p->type == 45 ? 82 : p->type < (int)sizeof(lying) ? lying[p->type] : 0;
    const float side = p->flip & 1 ? 1.0f : -1.0f, head = wide < 0 ? -1.0f : 1.0f;
    float x = side, z = 0;
    if (!wide) return;
    if (p->field == 8) { x = -0.45f * side; z = -0.90f; }
    if (p->field == 9 || p->field == 10) { x = 0.45f * side; z = 0.90f; }
    /* It turns around instead of being mirrored. */
    body->width = copysignf((float)abs(wide), p->flip & 1 ? -body->width : body->width);
    if (!body->kind) {
        /* Our own models lie with their length along x too. */
        body->size = (float)abs(wide);
        body->turn = 3.1415927f;
    }
    body->turn += atan2f(-head * z, head * x);
    body->lean = copysignf(0.9f, cosf(body->turn));
}

/* Keeps what lies close to a wall out of its stones and leaves, at the same
 * place in the view. Hedges and rock stand out from the edge of the square. */
static void clear_of_walls(const DM2_ModernScene *scene, DM2_ModernBody *body, float half)
{
    const float bulge = scene->style == 2 ? 0.13f : scene->style ? 0.10f : 0.02f;
    const float room = 0.5f - bulge - fminf(half, 0.14f);
    const int side = (int)lroundf(body->x), ahead = (int)lroundf(body->z);
    const int row = ahead + DM2_SCENE_BEHIND, column = side + DM2_SCENE_ASIDE;
    if (row < 1 || row + 1 >= DM2_SCENE_ROWS || column < 1 || column + 1 >= DM2_SCENE_COLUMNS) return;
    if (scene->cells[row + 1][column] == DM2_SCENE_SOLID && body->z > (float)ahead + room) {
        const float back = (float)ahead + room;
        body->x *= (back + DM2_SCENE_EYE) / (body->z + DM2_SCENE_EYE);
        body->z = back;
    }
    if (scene->cells[row][column + 1] == DM2_SCENE_SOLID) body->x = fminf(body->x, (float)side + room);
    if (scene->cells[row][column - 1] == DM2_SCENE_SOLID) body->x = fmaxf(body->x, (float)side - room);
}

/* A loose item on the floor, in the alcove ahead, on a piece of furniture or
 * in the air.
 * Depth and height follow the row where DM2 put its foot. */
static int add_item(DM2_ModernScene *scene, const DM2_ModernPicture *p,
                    const DM2_ModernQuad *place, int aside, int shown)
{
    static const ItemTwin crafted = { 0, 0, 0, 0, 0, 1, 0, {1.0f, 1.0f, 1.0f}, 0 };
    DM2_ModernBody body = {0};
    const ItemTwin *twin = NULL;
    const float middle = (float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X;
    const float foot = (float)(p->y + p->h) - DM2_SCENE_HORIZON;
    const int flies = p->kind == DM2_MODERN_MISSILE;
    /* DM2 draws what lies about smaller than its picture, by this much at any
     * distance: 0.81 of it in the near row of the next square. */
    const float part = flies ? 1.0f : shown ? 0.76f : 0.74f;
    int laid = 0, wide;
    if (p->category < 16 || p->category > 21 || (p->field > 1 && !flies) || !s_known ||
        scene->body_count >= DM2_SCENE_BODY_MAX) return 0;
    for (size_t i = 0; i < sizeof(s_items) / sizeof(s_items[0]) && !twin; ++i)
        if (s_items[i].category == p->category && p->type >= s_items[i].first &&
            p->type <= s_items[i].last) twin = &s_items[i];
    if (!twin) twin = &crafted;
    body.kind = 1;
    body.item = twin->item;
    body.subtype = twin->subtype;
    body.graphic = twin->graphic;
    body.size = 1;
    wide = twin->width ? twin->width : p->source_w;
    body.width = part * (float)((p->flip & 1 ? -twin->mirror : twin->mirror) * wide);
    memcpy(body.tint, twin->tint, sizeof(body.tint));
    for (size_t i = 0; scene->sixteen && i < sizeof(s_old_items) / sizeof(s_old_items[0]); ++i)
        if (s_old_items[i].category == p->category && s_old_items[i].type == p->type) {
            memcpy(body.tint, s_old_items[i].tint, sizeof(body.tint));
            memcpy(body.band, s_old_items[i].band, sizeof(body.band));
        }
    if (!twin->item) {
        body.kind = 0;
        body.model = twin->graphic;
        body.size = part * (float)wide;
        body.turn = twin->subtype && (p->flip & 1) ? 0.0f : 3.1415927f;
    }
    if (twin == &crafted) {
        body.kind = 2;
        body.item = p->category;
        body.subtype = p->type;
        body.size = (float)p->source_h;
        body.width /= part;
        body.part = part;
        body.turn = 0;
        body.model = 0;
        if (!s_known(&body)) return 0;
    }
    body.z = place->z;
    body.y = -DM2_SCENE_GROUND;
    if (flies) {
        const float depth = body.z + DM2_SCENE_EYE;
        const int turned = p->field > 1;
        if (turned) aim_flyer(p, &body);
        /* Flat things show their top, as in their picture. */
        else if (body.kind == 1 && p->category != 19) body.lean = 0.5f;
        body.y = -(foot - (turned ? 0.5f * (float)p->h : 0)) * depth / DM2_SCENE_FOCAL;
        laid = 1;
    } else if (shown) {
        /* Before the bulging glass of a shop, leaning back to show its top. */
        if (body.kind == 1 && p->category != 19) body.lean = 0.5f;
        body.z = (float)p->forward - 0.5f - (body.kind == 2 ? 0.16f : 0.125f);
        body.y = -foot * (body.z + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
        laid = 1;
    } else if (square_solidity(scene, p)) {
        for (int i = 0; i < scene->niche_count && !laid; ++i) {
            const DM2_ModernNiche *n = &scene->niches[i];
            if (n->side || n->row != p->forward - 1 + DM2_SCENE_BEHIND ||
                n->column != p->side + DM2_SCENE_ASIDE) continue;
            /* The crafted ones lean back into the alcove from its sill. */
            body.z = (float)p->forward - (body.kind == 2 ? 0.47f : 0.40f);
            body.y = n->low;
            /* Flat things lean on the back, as in their picture. */
            if (body.kind == 1 && p->category != 19)
                body.lean = p->category == 17 && p->source_w > 50 ? 0.15f : 0.45f;
            if (scene->style) {
                /* On the rough lip of the hole, where it can be seen. */
                body.z -= 0.10f;
                body.y += 0.025f;
            }
            laid = 1;
        }
        if (!laid) return 0;
    } else if (p->kind == DM2_MODERN_CREATURE) {
        for (int i = 0; i < scene->fixture_count && !laid; ++i) {
            const DM2_ModernFixture *f = &scene->fixtures[i];
            if (fabsf(f->x - (float)p->side) > 0.5f ||
                fabsf(f->z - (float)p->forward) > 0.5f) continue;
            if (f->type == 25 || f->type == 59 || f->type == 60 || f->type == 77) {
                /* On the top of the table or the well, as near as its picture stands low. */
                body.y = (f->type == 77 ? 0.302f : 0.360f) - DM2_SCENE_GROUND;
                body.z = -body.y * DM2_SCENE_FOCAL / fmaxf(foot, 1.0f) - DM2_SCENE_EYE;
                body.z = fminf(f->z + 0.25f, fmaxf(f->z - 0.22f, body.z));
                /* A thin thing on the far rim is seen edge on. */
                if (f->type == 77 && body.kind == 1 && p->category != 19) {
                    body.lean = 0.6f;
                    body.y += 0.02f;
                }
            } else {
                body.z = f->z - 0.05f;
                body.y = -foot * (body.z + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
            }
            laid = 1;
        }
        if (!laid) return 0;
    }
    if (body.z < -0.95f) return 0;
    body.x = middle * (body.z + DM2_SCENE_EYE) / DM2_SCENE_FOCAL + (float)aside;
    if (flies) {
        ease_flight(scene, p->category << 8 | p->type, &body.x, &body.y, &body.z);
        body.z = fmaxf(body.z, -0.9f);
    }
    if (!s_known(&body)) return 0;
    if (!laid) clear_of_walls(scene, &body, 0.42f * part * (float)wide / 125.4f);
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
    /* What lies in brush lies on its twigs. */
    for (int i = 0; i < scene->fixture_count && !laid; ++i) {
        const DM2_ModernFixture *f = &scene->fixtures[i];
        if (f->wall == 5 && (f->type == 5 || f->type == 58) && fabsf(f->x - body.x) < 0.5f &&
            fabsf(f->z - body.z) < 0.5f) {
            body.y += 0.085f;
            break;
        }
    }
    if (p->category == 20 && !p->type && !flies && scene->fixture_count < DM2_SCENE_FIXTURE_MAX) {
        /* The chest is built like the one that floats (15/84). */
        DM2_ModernFixture *f = &scene->fixtures[scene->fixture_count++];
        memset(f, 0, sizeof(*f));
        f->type = 84;
        f->heading = (scene->direction + 2) & 3;
        f->x = body.x;
        f->z = body.z;
        f->out = body.y + DM2_SCENE_GROUND;
        f->state = 1;
    } else scene->bodies[scene->body_count++] = body;
    if (!laid) add_blob(scene, body.x, body.z,
                        0.42f * part * (float)wide / 125.4f + 0.02f, 0.6f);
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
            if (over) copy->sky = 2;
        }
}

/* The mean color of a cloud's picture, and the share of it that is covered. */
static void cloud_tone(const DM2_ModernPicture *p, const uint8_t palette[256][3], float tone[4])
{
    const int size = p->source_w * p->source_h;
    int sum[3] = {0}, count = 0;
    for (int i = 0; i < size; ++i) {
        const uint8_t *color;
        if (p->key >= 0 && p->pixels[i] == (uint8_t)p->key) continue;
        color = palette[p->map[p->pixels[i]]];
        for (int k = 0; k < 3; ++k) sum[k] += color[k];
        ++count;
    }
    for (int k = 0; k < 3; ++k) tone[k] = count ? (float)sum[k] / (63.0f * (float)count) : 0.0f;
    tone[3] = size > 0 ? (float)count / (float)size : 0.0f;
}

/* The ends of the colors of a picture: the means of its darkest and brightest
 * parts, 30 and 8 of a hundred, and of all of it. */
static int picture_tones(const DM2_ModernPicture *p, const uint8_t palette[256][3],
                         float mean[3], float dark[3], float bright[3])
{
    enum { LEVELS = 191 };
    static uint32_t count[LEVELS], sum[LEVELS][3];
    const int size = p->source_w * p->source_h;
    uint32_t all = 0;
    float *const ends[2] = { dark, bright };
    memset(count, 0, sizeof(count));
    memset(sum, 0, sizeof(sum));
    for (int i = 0; i < size; ++i) {
        const uint8_t *c;
        int level;
        if (p->key >= 0 && p->pixels[i] == (uint8_t)p->key) continue;
        c = palette[p->map[p->pixels[i]]];
        level = c[0] + c[1] + c[2];
        if (level >= LEVELS) level = LEVELS - 1;
        ++count[level];
        ++all;
        for (int k = 0; k < 3; ++k) sum[level][k] += c[k];
    }
    if (!all) return 0;
    for (int k = 0; k < 3; ++k) {
        uint32_t total = 0;
        for (int i = 0; i < LEVELS; ++i) total += sum[i][k];
        mean[k] = (float)total / (63.0f * (float)all);
    }
    for (int end = 0; end < 2; ++end) {
        const float wanted = (float)all * (end ? 0.08f : 0.30f);
        float got = 0.0f, color[3] = { 0 };
        for (int n = 0; n < LEVELS && got < wanted; ++n) {
            const int i = end ? LEVELS - 1 - n : n;
            float take;
            if (!count[i]) continue;
            take = fminf((float)count[i], wanted - got);
            for (int k = 0; k < 3; ++k)
                color[k] += (float)sum[i][k] * take / (float)count[i];
            got += take;
        }
        for (int k = 0; k < 3; ++k) ends[end][k] = color[k] / (63.0f * got);
    }
    return 1;
}

/* The clouds of DM2_UPDATE_WEATHER come from one tick to the next. Here they
 * gather: how far they have come, and how they change the colors of the sky. */
static struct { int map; uint64_t seen; float here, cover, change[3][3]; } s_weather;

static void gather_clouds(DM2_ModernQuad *sky, const DM2_ModernPicture *clouds,
                          const uint8_t palette[256][3], int map)
{
    float tones[3][3], share = 1.0f;
    float *const of[3] = { sky->tone, sky->dark, sky->bright };
    if (s_milliseconds && s_weather.seen && map == s_weather.map &&
        s_milliseconds >= s_weather.seen && s_milliseconds - s_weather.seen < 1000u)
        share = 1.0f - expf((float)(s_milliseconds - s_weather.seen) / -900.0f);
    s_weather.map = map;
    s_weather.seen = s_milliseconds;
    if (clouds && picture_tones(clouds, palette, tones[0], tones[1], tones[2])) {
        const float cover = (float)(clouds->field - 0x66);
        const float old = s_weather.here > 0.02f ? share : 1.0f;
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 3; ++k)
                s_weather.change[i][k] +=
                    (fminf(tones[i][k] / fmaxf(of[i][k], 0.01f), 4.0f) -
                     s_weather.change[i][k]) * old;
        s_weather.cover += (cover - s_weather.cover) * old;
        s_weather.here += (1.0f - s_weather.here) * share;
    } else
        s_weather.here -= s_weather.here * share;
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 3; ++k)
            of[i][k] *= 1.0f + s_weather.here * (s_weather.change[i][k] - 1.0f);
    sky->cover = s_weather.here * s_weather.cover;
}

/* What is far away is drawn anew by dm2_modern_sky_gl.inc. The picture gives
 * the place and the colors. 0 keeps the picture. */
static int add_distance(DM2_ModernScene *scene, const DM2_ModernPicture *p,
                        const uint8_t palette[256][3], DM2_ModernQuad *quad)
{
    const int clouds = p->kind == DM2_MODERN_ENVIRONMENT && p->field >= 0x67 && p->field <= 0x69;
    const int set = dm2_modern_tap_pictures()->graphicsset;
    const float place = set == 4 ? 1.0f : set == 5 ? 2.0f : 0.0f;
    if (!scene->sky || (set != 1 && set != 4 && set != 5) || p->w < 1 || p->h < 2) return 0;
    if (clouds) return 1; /* they are in the sky already */
    if (!picture_tones(p, palette, quad->tone, quad->dark, quad->bright)) return 0;
    quad->x = p->x; quad->y = p->y; quad->w = p->w; quad->h = p->h;
    quad->flip = p->flip;
    quad->sky = 1;
    quad->relight = 1.0f;
    quad->tone[3] = place;
    if (p->kind == DM2_MODERN_PLANE) {
        const DM2_ModernPictures *list = dm2_modern_tap_pictures();
        const DM2_ModernPicture *over = NULL;
        for (int i = 0; i < list->count; ++i)
            if (list->pictures[i].kind == DM2_MODERN_ENVIRONMENT && list->pictures[i].pixels &&
                list->pictures[i].field >= 0x67 && list->pictures[i].field <= 0x69)
                over = &list->pictures[i];
        gather_clouds(quad, over, palette, list->map);
        quad->effect = 17;
        quad->y = DM2_SCENE_HORIZON - 200.0f; quad->h = 232.0f;
    } else if (p->kind != DM2_MODERN_ENVIRONMENT) return 0;
    else if (p->field == 0x63) quad->effect = 18;
    else if (set == 4 && p->field <= 5) quad->effect = 19;
    else if (set != 4 && p->field <= 1) quad->effect = 20;
    else if (p->field >= 0x64 && p->field <= 0x66) {
        quad->effect = 21;
        quad->tone[3] = (float)(p->field - 0x64);
    } else return 0;
    if (quad->effect == 20 && scene->sixteen)
        /* A black shape against the sky in the editions with sixteen colors. */
        for (int k = 0; k < 3; ++k) {
            quad->dark[k] = 0.0f;
            quad->tone[k] = 0.010f;
            quad->bright[k] = 0.045f;
        }
    if (quad->effect == 17 || quad->effect == 18) {
        /* All the way round. */
        quad->x = DM2_SCENE_CENTER_X - 1600.0f; quad->w = 3200.0f;
        quad->flip = 0;
    }
    if (quad->effect == 18) quad->h += 16.0f;
    if (quad->effect == 19) {
        /* The picture is only an outline. The sky gives it light. */
        for (int i = 0; i < scene->quad_count; ++i)
            if (scene->quads[i].effect == 17) {
                memcpy(quad->tone, scene->quads[i].tone, 3 * sizeof(float));
                memcpy(quad->dark, scene->quads[i].dark, sizeof(quad->dark));
            }
    }
    return 2;
}

/* A cloud on the party's own square is all around it. The Original strews
 * the pixels of a picture with field 0x42 to 0x44 over the whole view. */
static void add_veil(DM2_ModernScene *scene, const DM2_ModernPicture *p,
                     const uint8_t palette[256][3])
{
    DM2_ModernQuad *quad;
    if (scene->quad_count >= DM2_SCENE_QUAD_MAX) return;
    quad = &scene->quads[scene->quad_count++];
    memset(quad, 0, sizeof(*quad));
    cloud_tone(p, palette, quad->tone);
    quad->effect = p->type == 0 ? 14 : p->type == 6 || p->type == 7 || p->type == 40 ? 13 : 15;
    if (p->type == 48) {
        /* The sky's own bolt is a picture. Around it is only its glare. */
        quad->effect = 13;
        quad->tone[3] = 0.30f;
        add_lamp(scene, 0, 0.1f, -0.1f, 0.8f, quad->tone);
    }
    if (quad->effect == 15)
        /* Seen from outside they are blue. */
        for (int k = 0; k < 3; ++k)
            quad->tone[k] = 0.35f * quad->tone[k] + 0.65f * (const float[3]){ 0.22f, 0.50f, 1.0f }[k];
    /* Wider than any window. */
    quad->x = DM2_SCENE_CENTER_X - 800.0f; quad->w = 1600.0f;
    quad->y = DM2_SCENE_HORIZON - 200.0f; quad->h = 400.0f;
    quad->z = 0.1f - DM2_SCENE_EYE; /* just before the eye */
    quad->order = -19.0f;
    quad->relight = 1.0f;
    if (quad->effect != 13) add_lamp(scene, 0, 0.1f, -0.1f, 0.8f, quad->tone);
}

/* Spells in flight shine and light their way. The numbers are those of the
 * GDAT category SPELL_MISSILES: 0 fire, 2 and 4 lightning, 3 cold, 6 poison. */
static void add_spell(DM2_ModernScene *scene, const DM2_ModernPicture *p, DM2_ModernQuad *quad)
{
    static const float tones[4][3] = { { 1.0f, 0.45f, 0.12f }, { 0.30f, 0.65f, 1.0f },
        { 0.16f, 0.50f, 0.13f }, { 0.55f, 0.85f, 1.0f } };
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
    /* In flight spell 3, which harms spirits, is a ball. Where it strikes it bursts. */
    quad->effect = effect == 5 && p->field >= 0x40 ? 36 : effect;
    quad->relight = 1.0f;
}

/* Adds what one recorded view shows. Views beside the party's own give only
 * the squares that choose_views left to them. */
/* Creatures of wind and fire have no body. They are as large as their picture.
 * The whirlwind is type 2 and the living fire 55: it flares up in pictures 0
 * to 4 and 8, goes out in 9 and shows its face in those named below. */
static void add_spirit(DM2_ModernScene *scene, const DM2_ModernPicture *p, DM2_ModernQuad *quad)
{
    static const float glow[3] = { 1.0f, 0.52f, 0.20f };
    const float depth = quad->z + DM2_SCENE_EYE;
    if (p->type == 2) quad->effect = 9;
    /* The tusk plant digs and shows only earth. */
    if (digging(scene, p) >= 0) quad->effect = 26 + digging(scene, p);
    if (p->type == 55) {
        quad->effect = p->field < 4 || p->field == 7 || p->field == 8 || p->field == 9 ? 1 :
            p->field == 4 || p->field == 5 || p->field == 6 || (p->field >= 0x10 && p->field <= 0x15) ||
            p->field == 0x1c ? 10 : 11;
        if (scene->sixteen) {
            /* Four pictures for a pose: it flares up in 7 to 9 and goes out in
             * 11 to 14. The third picture shows its face, in a blow (5) all. */
            const int pose = p->field >> 2;
            quad->effect = pose >= 11 && pose <= 14 ? 32 + pose - 11 : pose >= 7 && pose <= 9 ? 1 :
                pose == 5 ? 31 : (p->field & 3) == 2 ? 30 : 29;
        }
        add_lamp(scene, (quad->x + 0.5f * quad->w - DM2_SCENE_CENTER_X) * depth / DM2_SCENE_FOCAL,
                 (DM2_SCENE_HORIZON - quad->y - 0.5f * quad->h) * depth / DM2_SCENE_FOCAL, quad->z,
                 0.65f, glow);
    }
    if (quad->effect) {
        quad->thick = 0;
        quad->relight = 1.0f;
        memset(quad->part, 0, sizeof(quad->part));
    }
}

/* Hedges and rock stand out so far that they would cover the button beside a
 * door. Then it hangs on their surface instead, at the same place in the view. */
static float before_the_hedge(const DM2_ModernScene *scene, const DM2_ModernPicture *p, float out)
{
    const float aim = ((float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X) / DM2_SCENE_FOCAL;
    const int column = DM2_SCENE_ASIDE + (aim > 0 ? 1 : -1);
    const float reach = (0.44f - out) / fmaxf(fabsf(aim), 0.001f);
    for (int ahead = 0; ahead <= p->forward; ++ahead) {
        const float from = (float)ahead - 0.5f + DM2_SCENE_EYE;
        if (scene->cells[ahead + DM2_SCENE_BEHIND][column] == DM2_SCENE_SOLID && reach < from + 1.0f)
            return fmaxf(reach, from - out) - DM2_SCENE_EYE - 0.03f;
    }
    return (float)p->forward;
}

/* The Original draws what hangs on the walls beside the one ahead closer to
 * the middle, the more the further off. Here it goes where its wall is, as the
 * built parts do. The steps are measured, in 1/160 of a square. */
static void center_on_wall(DM2_ModernPicture *p)
{
    static const float inward[] = { 0.0f, 7.5f, -5.5f, 16.0f, 42.0f };
    if (p->forward < 1 || p->forward >= (int)(sizeof(inward) / sizeof(inward[0]))) return;
    p->x = (int16_t)(p->x + lroundf(inward[p->forward] * (float)p->side * DM2_SCENE_FOCAL /
        (160.0f * ((float)p->forward - 0.5f + DM2_SCENE_EYE))));
}

/* What lies in an alcove or behind the glass of a wall picture. */
static int shown_in(const DM2_ModernPicture *p, const DM2_ModernPicture *holder)
{
    return holder && p->kind == DM2_MODERN_ITEM && p->spot == 255 && p->side == holder->side &&
        p->forward == holder->forward && p->x >= holder->x - 2 && p->y >= holder->y &&
        p->x + p->w <= holder->x + holder->w + 2 && p->y + p->h <= holder->y + holder->h + 2;
}

/* A door opens in four steps, one for each tick. */
typedef struct DoorTrack {
    int place[4];           /* map, x, y and view */
    uint64_t seen, start;
    float from, to;         /* how far it is open, from 0 to 1 */
} DoorTrack;

static int s_doorsMove;

/* How far a door is open now, on its way to `to`. */
static float door_glide(const DM2_ModernScene *scene, const DM2_ModernPicture *p, int map,
                        int aside, float to)
{
    enum { DOORS = 24, STEP_MS = 166 };
    static DoorTrack doors[DOORS];
    DoorTrack *door = NULL;
    float at[2], part, now;
    int place[4];
    if (!tracks_wanted()) return to;
    map_place(scene, (float)p->side, (float)p->forward, at);
    place[0] = map; place[1] = (int)lrintf(at[0]);
    place[2] = (int)lrintf(at[1]); place[3] = aside;
    for (int i = 0; i < DOORS && !door; ++i)
        if (doors[i].seen && !memcmp(doors[i].place, place, sizeof(place))) door = &doors[i];
    if (!door || s_milliseconds < door->seen || s_milliseconds - door->seen > 1000u) {
        if (!door) {
            door = &doors[0];
            for (int i = 1; i < DOORS; ++i) if (doors[i].seen < door->seen) door = &doors[i];
        }
        memcpy(door->place, place, sizeof(place));
        door->from = door->to = to;
        door->start = s_milliseconds;
    }
    part = s_milliseconds < door->start ? 1.0f
        : fminf(1.0f, (float)(s_milliseconds - door->start) / (float)STEP_MS);
    now = door->from + part * (door->to - door->from);
    if (to != door->to) {
        door->from = now;
        door->to = to;
        door->start = s_milliseconds;
    }
    door->seen = s_milliseconds;
    if (now != to) s_doorsMove = 1;
    return now;
}

/* One square at the middle of a doorway, in pixels one square ahead. */
#define DOOR_UNIT 125.4f

/* A small picture beside a door is its button. */
static int door_button(const DM2_ModernPicture *p)
{
    return p->kind == DM2_MODERN_DOOR && p->pixels && (p->category == 9 ||
        (float)(p->w > p->h ? p->w : p->h) * ((float)p->forward + DM2_SCENE_EYE) <= 60.0f);
}

/* Builds the door that the recorder marks (GDAT category 14) and its posts.
 * The mark holds the type, the fitting, the way it opens and its state: 0 is
 * open, 4 shut and 5 broken. */
static void add_door(DM2_ModernScene *scene, const DM2_ModernPictures *list, int at,
                     const DM2_ModernPicture *p, int aside)
{
    const DM2_ModernPicture *mark = &list->pictures[at];
    const int broken = p->command == 5, leaves = !p->heading;
    const float shut = broken ? 0.0f : 0.25f * (float)(4 - p->command);
    float open;
    int shown = !broken;
    if (p->spot && scene->fixture_count < DM2_SCENE_FIXTURE_MAX) {
        DM2_ModernFixture *f = &scene->fixtures[scene->fixture_count++];
        memset(f, 0, sizeof(*f));
        f->type = scene->style == 2 ? 2 : scene->style ? 1 : 0;
        f->wall = 7;
        f->heading = (scene->direction + 2) & 3;
        f->x = (float)p->side;
        f->z = (float)p->forward;
    }
    if (!dm2_modern_door_known(p->type)) return;
    /* A broken door without a hole of its own is gone. */
    for (int i = 0; i < list->count && !shown; ++i) {
        const DM2_ModernPicture *q = &list->pictures[i];
        shown = q->kind == DM2_MODERN_DOOR && q->pixels && q->side == mark->side &&
            q->forward == mark->forward && !door_button(q);
    }
    if (!shown) return;
    open = door_glide(scene, p, list->map, aside, shut);
    if (open > 0.999f) return;
    for (int side = 0; side < (leaves ? 2 : 1) && scene->body_count < DM2_SCENE_BODY_MAX; ++side) {
        DM2_ModernBody *body = &scene->bodies[scene->body_count++];
        memset(body, 0, sizeof(*body));
        body->kind = 2;
        body->item = 14;
        body->subtype = dm2_modern_door_shape(p->type, p->field, broken, leaves ? 1 + side : 0);
        body->size = 88;
        body->width = 96;
        body->part = 1;
        body->x = (float)p->side + (leaves ? (side ? 1.0f : -1.0f) * open * 48.0f / DOOR_UNIT : 0.0f);
        body->y = (DM2_SCENE_HORIZON - 103.0f + (leaves ? 0.0f : 88.0f * open)) / DOOR_UNIT;
        body->z = (float)p->forward;
        body->tint[0] = 1.0f;
        body->tint[1] = scene->sky ? 1.0f : 0.0f;
    }
}

/* The button on the post. Where rock and leaves would cover it, it hangs
 * before them. */
static void add_door_button(DM2_ModernScene *scene, const DM2_ModernPicture *p, int aside, float out)
{
    DM2_ModernBody *body;
    const float depth = (float)p->forward + DM2_SCENE_EYE;
    if (scene->body_count >= DM2_SCENE_BODY_MAX) return;
    body = &scene->bodies[scene->body_count++];
    memset(body, 0, sizeof(*body));
    body->kind = 2;
    body->item = 14;
    body->subtype = DM2_MODERN_DOOR_BUTTON + (p->category == 9);
    body->size = 13;
    body->width = 14;
    body->part = 1;
    body->x = (float)p->side + 0.447f;
    body->y = (DM2_SCENE_HORIZON - ((float)p->y + 0.5f * (float)p->h)) * depth / DM2_SCENE_FOCAL -
        6.5f / DOOR_UNIT;
    body->z = (float)p->forward - 0.10f;
    body->tint[0] = (const float[3]){ 1.0f, 0.55f, 2.2f }[scene->style];
    body->tint[1] = scene->sky ? 1.0f : 0.0f;
    if (scene->style && !p->side && !aside) {
        const float from = body->z, before = before_the_hedge(scene, p, out);
        if (before < from) {
            body->z = before;
            body->part = (before + DM2_SCENE_EYE) / depth;
            /* The light of the party only grazes it so near. */
            if (p->forward < 2) body->tint[0] *= 1.7f;
            body->x = ((float)p->x + 0.5f * (float)p->w - DM2_SCENE_CENTER_X) * (before + DM2_SCENE_EYE) / DM2_SCENE_FOCAL;
            body->y = (DM2_SCENE_HORIZON - ((float)p->y + 0.5f * (float)p->h)) * (before + DM2_SCENE_EYE) / DM2_SCENE_FOCAL -
                6.5f * body->part / DOOR_UNIT;
        }
    }
}

static int add_view(DM2_ModernScene *scene, int aside, const uint8_t palette[256][3],
                    uint64_t palette_key, int scale)
{
    const DM2_ModernPictures *list = view_beside(aside), *own = dm2_modern_tap_pictures();
    /* As place_picture: how far rock and leaves stand out. */
    const float out = scene->style == 2 ? 0.20f : scene->style ? 0.14f : 0.02f;
    float land = 0.0f;
    const DM2_ModernPicture *holder = NULL;
    if (!list || list->map != own->map || list->direction != own->direction) return 1;
    for (int i = 0; i < list->count; ++i) {
        DM2_ModernPicture moved = list->pictures[i];
        const DM2_ModernPicture *p = &moved;
        const int8_t *owner = owner_of(scene, p, aside);
        const int beside = on_side_wall(scene, p, aside);
        DM2_ModernPicture hung = *p;
        DM2_ModernQuad quad = {0};
        const EnlargedPicture *image;
        const int distant = p->kind == DM2_MODERN_PLANE || p->kind == DM2_MODERN_OTHER ||
            p->kind == DM2_MODERN_ENVIRONMENT;
        /* DM2 counts the sleeping chamber and the hollow in a hedge as alcoves. */
        const int chamber = p->kind == DM2_MODERN_ALCOVE && p->category == 9 && (p->type == 92 || p->type == 105);
        if (distant && aside) continue;
        if (!beside && p->side && p->pixels &&
            (p->kind == DM2_MODERN_ALCOVE || (p->kind == DM2_MODERN_ORNAMENT &&
                                              (p->category == 9 || p->category == 22 || text_board(p)))))
            holder = &list->pictures[i];
        if (p->kind == DM2_MODERN_ALCOVE && !chamber && p->pixels && add_niche(scene, p, aside)) continue;
        if (!beside && p->side && (holder == &list->pictures[i] || shown_in(p, holder))) {
            center_on_wall(&hung);
            moved.x = hung.x;
        }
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
        if (p->kind == DM2_MODERN_DOOR && !p->pixels && p->category == 14) add_door(scene, list, i, p, aside);
        if (!p->pixels || p->kind == DM2_MODERN_DOOR_FRAME) continue;
        if (p->kind == DM2_MODERN_DOOR) {
            if (door_button(p)) add_door_button(scene, p, aside, out);
            continue;
        }
        if (p->kind == DM2_MODERN_CREATURE &&
            (add_creature(scene, p) || add_fixture(scene, p))) continue;
        if ((chamber || p->kind == DM2_MODERN_ORNAMENT) && add_niche(scene, p, aside) &&
            p->category == 9 && (p->type == 1 || p->type == 38)) continue;
        if ((chamber || p->kind == DM2_MODERN_ORNAMENT) && p->type != 38 &&
            add_wall_fixture(scene, p, beside, scene->style ? out : 0.0f)) continue;
        if (p->kind == DM2_MODERN_MISSILE && p->category == 13 && p->field >= 0x42 &&
            p->field <= 0x44) {
            if (!aside) add_veil(scene, p, palette);
            continue;
        }
        const int shop = in_shop(list, i);
        const int letters = i && !p->category && text_board(p - 1) && p->kind == DM2_MODERN_ORNAMENT;
        if (text_board(p) && add_text_board(scene, p, p->type, beside,
                                        scene->style ? out : 0.0f)) continue;
        if (!place_picture(scene, p, i, &quad) ||
            scene->quad_count >= DM2_SCENE_QUAD_MAX) continue;
        if ((p->kind == DM2_MODERN_ITEM || p->kind == DM2_MODERN_CREATURE ||
             p->kind == DM2_MODERN_MISSILE) && add_item(scene, p, &quad, aside, shop)) continue;
        /* The glass of the window is built. */
        if (shop && p->category == 9) continue;
        if (p->kind == DM2_MODERN_FLOOR && add_floor_thing(scene, p, &quad)) continue;
        if (distant) {
            const int done = add_distance(scene, p, palette, &quad);
            if (done == 2) scene->quads[scene->quad_count++] = quad;
            if (done) continue;
        }
        image = picture_image(p, palette, palette_key, scale);
        if (!image) return 0;
        quad.x = p->x; quad.y = p->y; quad.w = p->w; quad.h = p->h;
        /* Creatures and items behind a gateway follow the picture of its land
         * and stand just in front of it (dm2_runtime_floor_gate_things). */
        const int beyond = p->kind == DM2_MODERN_FLOOR && p->category != 10;
        if (beyond) quad.z = land -= 0.002f;
        else if (p->kind == DM2_MODERN_FLOOR) land = quad.z;
        if (p->kind == DM2_MODERN_FLOOR && !beyond && p->field >= 200) {
            /* The edges of the land behind a gateway stay behind its frame. */
            quad.x -= 0.03f * quad.w;
            quad.y -= 0.02f * quad.h;
            quad.w *= 1.06f;
            quad.h *= 1.03f;
        }
        /* It rains out there. */
        const int wet = !scene->sky && list->rain && p->kind == DM2_MODERN_FLOOR && !beyond &&
            p->category == 10 && p->field == 202;
        quad.flip = p->flip;
        quad.sky = distant;
        quad.key = image->key;
        quad.rgba = image->rgba;
        quad.texture_w = image->w;
        quad.texture_h = image->h;
        quad.relight = p->kind == DM2_MODERN_ENVIRONMENT || scene->sky ||
            p->kind == DM2_MODERN_OTHER ? 0.0f : 1.0f;
        if (wet) {
            quad.effect = 25;
            quad.tone[0] = list->rain_turn == 3 ? 1.0f : list->rain_turn == 1 ? -1.0f : 0.0f;
            quad.tone[1] = (0.10f + 0.11f * (float)list->rain) * fminf(1.0f, 0.3f + quad.w / 140.0f);
        }
        if (p->category == 10 && p->type == 65) {
            /* The gate that the reactor opens: four pictures of one whirl. */
            quad.effect = 8;
            quad.relight = 1.0f;
        }
        if (p->kind == DM2_MODERN_ORNAMENT && p->category == 9 && p->type == 80 &&
            picture_tones(p, palette, quad.tone, quad.dark, quad.bright)) {
            quad.effect = 24;
            quad.relight = 1.0f;
        }
        if (p->category == 10 && p->type == 60) {
            /* The last gate. The function draws its glow wider than the picture. */
            quad.effect = 23;
            quad.relight = 1.0f;
            /* The side views stand on the square beside the party, where DM2
             * draws only a speck of it. This is its size from the party. */
            if (aside && !p->forward) { quad.x = -20; quad.y = -79; quad.w = 264; quad.h = 218; }
            quad.x -= 0.125f * quad.w;
            quad.y -= 0.125f * quad.h;
            quad.w *= 1.25f;
            quad.h *= 1.25f;
        }
        if (p->kind == DM2_MODERN_FLOOR && quad.effect != 23 && !beyond && p->y > DM2_SCENE_HORIZON + 8) {
            quad.aside = (float)aside;
            quad.lies = DM2_QUAD_FLOOR;
            quad.z = 0.985f;
        } else if (aside) {
            quad.aside = (float)aside;
            if (beside && (p->kind == DM2_MODERN_ORNAMENT ||
                                  p->kind == DM2_MODERN_ALCOVE)) {
                quad.lies = DM2_QUAD_WALL;
                quad.plane = (float)p->side - (p->side > 0 ? 0.5f : -0.5f);
                quad.z = 1.0f - out / fmaxf(fabsf(quad.plane), 0.5f);
            } else
                quad.x += (float)aside * DM2_SCENE_FOCAL / (quad.z + DM2_SCENE_EYE);
        }
        if (p->kind == DM2_MODERN_ORNAMENT && p->category == 9 && wall_screen(p->type) &&
            !cut_screen(wall_screen(p->type), &hung, p->side,
                        scene->style ? out : 0.0f, &quad)) continue;
        if (shop && !cut_whole(&hung, p->side, scene->style ? out : 0.0f, p->category ? 6.0f : 3.7f, &quad)) continue;
        if (letters && (beside ||
                          !cut_whole(&hung, p->side, scene->style ? out : 0.0f, 3.3f, &quad))) continue;
        /* What has built parts around it goes as far out as they do. */
        if (p->kind == DM2_MODERN_ORNAMENT && p->category == 9 && !beside &&
            !wall_screen(p->type) && dm2_modern_wall_fixture_known(p->type) == 2 &&
            !cut_whole(&hung, p->side, scene->style ? out : 0.0f, 3.0f, &quad)) continue;
        /* The champion in a mirror (9/91) comes as an ornament of its own, the
         * first one of the two. It goes on the glass of the built machine. */
        if (p->kind == DM2_MODERN_ORNAMENT && p->category == 22 &&
            (beside || !cut_whole(&hung, p->side, scene->style ? out : 0.0f, 7.2f, &quad)))
            continue;
        if (p->kind == DM2_MODERN_MISSILE) fly_picture(scene, p, &quad);
        if (p->kind == DM2_MODERN_MISSILE && p->category == 13) add_spell(scene, p, &quad);
        if (p->kind == DM2_MODERN_MISSILE && p->category == 13 && (p->type == 7 || p->type == 40 ||
                (p->type == 6 && p->field >= 0x40))) {
            const float half = (p->type == 6 ? 0.72f / 1.7f : 0.72f) * fmaxf(quad.w, quad.h);
            cloud_tone(p, palette, quad.tone);
            /* Threads of a few pixels look brighter than an even cloud. */
            for (int k = 0; k < 3; ++k) quad.tone[k] = fminf(1.0f, 1.3f * quad.tone[k]);
            quad.tone[3] = 0.9f;
            quad.x += 0.5f * quad.w - half; quad.y += 0.5f * quad.h - half;
            quad.w = quad.h = 2.0f * half;
            quad.effect = 12;
            quad.relight = 1.0f;
        }
        if (p->kind == DM2_MODERN_CREATURE && p->category == 15) add_spirit(scene, p, &quad);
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

/* The models of the creatures within five squares, nearest first. Files that
 * the card has are in the list too, so that the order does not depend on it. */
static void expect_creatures(DM2_ModernScene *scene, int map)
{
    int count = 0;
    for (int ring = 0; ring <= 5; ++ring)
        for (int dy = -ring; dy <= ring; ++dy)
            for (int dx = -ring; dx <= ring; ++dx) {
                DM2_V1_RuntimeCreatureRecordReceipt creature;
                const CreatureTwin *twin;
                int16_t record;
                int known = 0;
                if (abs(dx) != ring && abs(dy) != ring) continue;
                if (!dm2_v1_runtime_query_creature_at(map, scene->party_x + dx,
                        scene->party_y + dy, &record) || record == DM2_V1_RECORD_HANDLE_NULL ||
                    !dm2_v1_runtime_creature_record_receipt(record, &creature) ||
                    !(twin = creature_twin(creature.creature_type, scene->sixteen))) continue;
                for (int i = 0; i < count; ++i) known |= scene->expected[i] == twin->file;
                if (known) continue;
                scene->expected[count++] = twin->file;
                if (count == DM2_SCENE_EXPECTED_MAX) return;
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
        { {1.35f, 1.12f, 0.22f}, {0.42f, 1.10f, 0.20f} } };
    const DM2_ModernPictures *list = dm2_modern_tap_pictures();
    const DM2_V1_BootProfile *profile;
    const DM2_V1_DungeonData *dungeon;
    Average wall = {{0}, 0}, floor = {{0}, 0}, ceiling = {{0}, 0};
    uint64_t palette_key;
    int map, x, y, direction, planes = 0, hollow = 0;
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
    scene->sixteen = profile->platform == DM2_PLATFORM_AMIGA_EN ||
        profile->platform == DM2_PLATFORM_FMTOWNS_JA;
    scene->towns = profile->platform == DM2_PLATFORM_FMTOWNS_JA;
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
    s_doorsMove = 0;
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
        /* Graphics set of map 38: its ceiling and floor are one row of black. */
        hollow |= p->kind == DM2_MODERN_PLANE && p->h <= 1;
    }
    if (!planes) return 0;
    scene->rain = scene->sky ? list->rain : 0;
    scene->slant = list->rain_turn == 3 ? 1.0f : list->rain_turn == 1 ? -1.0f : 0.0f;
    /* Wet stone and a low sky. */
    scene->day *= 1.0f - 0.07f * (float)scene->rain;
    s_moving = s_milliseconds != 0 && (scene->body_count > 0 || scene->rain || hollow || s_doorsMove);
    for (int i = 0; s_milliseconds && i < scene->quad_count; ++i)
        s_moving |= scene->quads[i].effect;
    qsort(scene->quads, (size_t)scene->quad_count, sizeof(scene->quads[0]), compare_quads);
    usual = pigments[list->graphicsset < 6 ? list->graphicsset : 3];
    brightness = stone_tint(&floor, usual[1], scene->floor);
    stone_tint(&ceiling, usual[1], scene->ceiling);
    stone_tint(&wall, usual[0], scene->wall);
    if (scene->style == 1)
        /* Orange rock as light as gray stone goes yellow in the torchlight. */
        for (int i = 0; i < 3; ++i) {
            const float dark = i == 1 ? 0.69f : 0.59f;
            scene->wall[i] *= dark;
            scene->floor[i] *= dark;
            scene->ceiling[i] *= dark;
        }
    if (scene->style == 2)
        /* The palettes have few greens, so the pictures only lean the hue. */
        for (int i = 0; i < 3; ++i) {
            scene->wall[i] = 0.4f * scene->wall[i] + 0.6f * usual[0][i];
            scene->floor[i] = 0.4f * scene->floor[i] + 0.6f * usual[1][i];
        }
    scene->wait = !s_milliseconds;
    scene->seconds = s_milliseconds
        ? (float)(s_milliseconds % 3600000u) * 0.001f
        : (float)(scene->generation % 36000u) * 0.1f;
    scene->light = brightness * 17.0f;
    if (scene->light > 0.75f) scene->light = 0.75f;
    if (scene->light < 0.05f) scene->light = 0.05f;
    for (int i = 0; i < 3; ++i) scene->fog[i] = 0.009f * scene->light;
    for (int i = 0; i < scene->quad_count; ++i)
        /* The sparks of a teleporter are faint in the dark. */
        if (!scene->sixteen && scene->quads[i].key >> 32 == 0x7e1e9071u)
            scene->quads[i].dim = 1.0f - fminf(1.0f, 0.20f + 1.8f * scene->light);
    if (hollow) {
        /* The last level has only its glowing floor. Around it is nothing. */
        memset(scene->wall, 0, sizeof(scene->wall));
        memset(scene->floor, 0, sizeof(scene->floor));
        memset(scene->ceiling, 0, sizeof(scene->ceiling));
        memset(scene->fog, 0, sizeof(scene->fog));
        memset(scene->cells, DM2_SCENE_OPEN, sizeof(scene->cells));
        scene->light = 0.55f;
        scene->hollow = 1;
        for (int i = 0; i < scene->fixture_count; ++i) {
            /* The great gate (15/70) shows its front on both sides here, and
             * clouds run on to its foot. */
            DM2_ModernFixture *f = &scene->fixtures[i];
            const int row = (int)lroundf(f->z) + DM2_SCENE_BEHIND;
            const int column = (int)lroundf(f->x) + DM2_SCENE_ASIDE;
            if (f->type != 70 || f->wall) continue;
            if (!((f->heading ^ scene->direction) & 1)) f->heading = (scene->direction + 2) & 3;
            if (row < 0 || row >= DM2_SCENE_ROWS || column < 0 || column >= DM2_SCENE_COLUMNS) continue;
            if (row == DM2_SCENE_BEHIND && column == DM2_SCENE_ASIDE) scene->land[row] &= ~(1u << column);
            else scene->land[row] |= 1u << column;
        }
    }
    if (scene->sky) {
        /* The ground picture carries the hour. The torch adds to it. */
        scene->day = 0.035f + brightness * 6.0f;
        scene->light = 0.04f + 0.21f * fminf(1.0f, scene->day);
        for (int i = 0; i < 3; ++i)
            scene->fog[i] = ceiling.count > 0 ?
                0.5f * (float)(ceiling.sum[i] / ceiling.count) : 0.0f;
        /* The ground of this set fades into the gray of its sky. */
        scene->mist = list->graphicsset == 5 && ceiling.count > 0;
        for (int i = 0; scene->mist > 0 && i < 3; ++i)
            scene->fog[i] = before_tone((float)(ceiling.sum[i] / ceiling.count));
        for (int i = 0; scene->mist > 0 && i < 3; ++i)
            scene->mist_shown[i] = powf((float)(ceiling.sum[i] / ceiling.count), 1 / 2.2f);
        /* The wind has no light of its own. */
        for (int i = 0; i < scene->quad_count; ++i)
            if (scene->quads[i].effect == 9)
                scene->quads[i].relight = fminf(1.0f, 0.78f + 0.4f * scene->day);
    }
    if (hollow) {
        /* No ceiling cuts off the tall creature there. */
        scene->sky = 1;
        /* Creatures are as bright far away as near. The stone is black. */
        scene->day = 0.20f;
    }
    tint_trees(scene);
    expect_creatures(scene, map);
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

/* A button that hangs before the hedge covers its true place only for an eye
 * that stands still. It follows the eye, or it would slide off its post. */
static const DM2_ModernScene *keep_buttons(DM2_ModernScene *scene)
{
    for (int i = 0; i < scene->body_count; ++i) {
        DM2_ModernBody *body = &scene->bodies[i];
        if (body->kind != 2 || body->item != 14 || body->subtype < DM2_MODERN_DOOR_BUTTON || body->part >= 1) continue;
        body->x += (1 - body->part) * scene->camera[0];
        body->z += (1 - body->part) * scene->camera[1];
    }
    return scene;
}

/* What the party passes. A recorded view has nothing beside or behind the
 * party, yet the first half of a step ahead still shows it. A step to the side
 * shows what is at the edge of only one of its two views. */
typedef struct Passed {
    DM2_ModernFixture fixtures[16];
    DM2_ModernBody bodies[16];
    DM2_ModernQuad quads[16];
    float lamps[4][4], lamp_tones[4][3];
    int fixture_count, body_count, quad_count, lamp_count;
} Passed;
static Passed s_passed;

static int same_fixture(const DM2_ModernFixture *a, const DM2_ModernFixture *b)
{
    return a->type == b->type && a->wall == b->wall &&
        fabsf(a->x - b->x) < 0.1f && fabsf(a->z - b->z) < 0.1f;
}

static int same_body(const DM2_ModernBody *a, const DM2_ModernBody *b)
{
    return a->kind == b->kind && a->model == b->model && a->item == b->item &&
        a->subtype == b->subtype && fabsf(a->x - b->x) < 0.5f && fabsf(a->z - b->z) < 0.5f;
}

/* Takes what `from` shows to the view from `side` squares to the right of it
 * and `ahead` squares in front. */
static void find_passed(Passed *passed, const DM2_ModernScene *from, int side, int ahead)
{
    const float end = side ? 9.0f : 0.2f;
    memset(passed, 0, sizeof(*passed));
    for (int i = 0; i < from->fixture_count && passed->fixture_count < 16; ++i) {
        DM2_ModernFixture f = from->fixtures[i];
        f.x -= (float)side;
        f.z -= (float)ahead;
        if (f.z > -1.2f && f.z < end) passed->fixtures[passed->fixture_count++] = f;
    }
    for (int i = 0; i < from->body_count && passed->body_count < 16; ++i) {
        DM2_ModernBody b = from->bodies[i];
        /* A button before a hedge hangs there for one eye only. */
        if (b.item == 14 && b.kind == 2 && b.part < 1) continue;
        b.x -= (float)side;
        b.z -= (float)ahead;
        if (b.z > -1.2f && b.z < end) passed->bodies[passed->body_count++] = b;
    }
    /* Flames and the like have their place in the view, which the step moves. */
    for (int i = 0; !side && i < from->quad_count && passed->quad_count < 16; ++i) {
        DM2_ModernQuad q = from->quads[i];
        float grow;
        if (q.sky || q.lies != DM2_QUAD_FACING || (q.effect >= 13 && q.effect <= 21)) continue;
        if (q.z <= -0.2f || q.z >= 1.2f) continue;
        grow = (q.z + DM2_SCENE_EYE) / (q.z - 1 + DM2_SCENE_EYE);
        q.x = DM2_SCENE_CENTER_X + (q.x - DM2_SCENE_CENTER_X) * grow;
        q.y = DM2_SCENE_HORIZON + (q.y - DM2_SCENE_HORIZON) * grow;
        q.w *= grow;
        q.h *= grow;
        q.z -= 1;
        passed->quads[passed->quad_count++] = q;
    }
    for (int i = 0; i < from->lamp_count && passed->lamp_count < 4; ++i) {
        float *lamp = passed->lamps[passed->lamp_count];
        if (from->lamps[i][2] - (float)ahead >= end) continue;
        memcpy(lamp, from->lamps[i], sizeof(passed->lamps[0]));
        lamp[0] -= (float)side;
        lamp[2] -= (float)ahead;
        memcpy(passed->lamp_tones[passed->lamp_count++], from->lamp_tones[i], sizeof(passed->lamp_tones[0]));
    }
}

/* Fixtures stay until the next step, unseen. To take them away would build
 * the whole geometry again. */
static void add_passed(const Passed *passed, DM2_ModernScene *scene, int on_its_way)
{
    const int fixtures = scene->fixture_count, bodies = scene->body_count;
    const int quads = scene->quad_count, lamps = scene->lamp_count;
    for (int i = 0; i < passed->fixture_count && scene->fixture_count < DM2_SCENE_FIXTURE_MAX; ++i) {
        int k = 0;
        while (k < fixtures && !same_fixture(&scene->fixtures[k], &passed->fixtures[i])) ++k;
        if (k == fixtures) scene->fixtures[scene->fixture_count++] = passed->fixtures[i];
    }
    for (int i = 0; on_its_way && i < passed->body_count && scene->body_count < DM2_SCENE_BODY_MAX; ++i) {
        int k = 0;
        while (k < bodies && !same_body(&scene->bodies[k], &passed->bodies[i])) ++k;
        if (k == bodies) scene->bodies[scene->body_count++] = passed->bodies[i];
    }
    for (int i = 0; on_its_way && i < passed->quad_count && scene->quad_count < DM2_SCENE_QUAD_MAX; ++i) {
        const DM2_ModernQuad *q = &passed->quads[i];
        int k = 0;
        while (k < quads && (scene->quads[k].key != q->key || scene->quads[k].effect != q->effect ||
                             fabsf(scene->quads[k].z - q->z) > 0.3f || scene->quads[k].x * q->x < 0)) ++k;
        if (k == quads) scene->quads[scene->quad_count++] = *q;
    }
    for (int i = 0; on_its_way && i < passed->lamp_count && scene->lamp_count < DM2_SCENE_LAMP_MAX; ++i) {
        const float *lamp = passed->lamps[i];
        int k = 0;
        while (k < lamps && (fabsf(scene->lamps[k][0] - lamp[0]) > 0.4f ||
                             fabsf(scene->lamps[k][2] - lamp[2]) > 0.4f)) ++k;
        if (k < lamps) continue;
        memcpy(scene->lamps[scene->lamp_count], lamp, sizeof(scene->lamps[0]));
        memcpy(scene->lamp_tones[scene->lamp_count++], passed->lamp_tones[i], sizeof(scene->lamp_tones[0]));
    }
}

/* The view to draw now: `now` itself, or one on the way to it. */
static const DM2_ModernScene *glide(DM2_ModernScene *now)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    static DM2_ModernScene way;
    const char *setting = getenv("FIRESTAFF_DM2_MODERN_GLIDE");
    const int map = dm2_modern_tap_pictures()->map, d = now->direction;
    float part, done;
    if (!s_posed || map != s_pose[0] || now->party_x != s_pose[1] ||
        now->party_y != s_pose[2] || d != s_pose[3]) {
        const int mx = now->party_x - s_pose[1], my = now->party_y - s_pose[2];
        const int turn = (d - s_pose[3]) & 3;
        const int step = abs(mx) + abs(my);
        s_glideStart = 0;
        memset(&s_passed, 0, sizeof(s_passed));
        if (s_posed && s_milliseconds && map == s_pose[0] &&
            (!setting || strcmp(setting, "0") != 0) &&
            ((step == 1 && !turn) || (!step && (turn & 1)))) {
            if (s_glidePause > 0) --s_glidePause;
            else {
                s_from = s_last;
                /* The enlarged pictures may go. The renderer has them. */
                for (int i = 0; i < s_from.quad_count; ++i) s_from.quads[i].rgba = NULL;
                s_glideSide = mx * dx[(d + 1) & 3] + my * dy[(d + 1) & 3];
                s_glideAhead = mx * dx[d] + my * dy[d];
                s_glideTurn = turn == 3 ? -1 : turn;
                if (s_glideAhead == 1 || s_glideSide) find_passed(&s_passed, &s_from, s_glideSide, s_glideAhead);
                if (s_glideSide) {
                    static Passed coming;
                    find_passed(&coming, now, -s_glideSide, 0);
                    add_passed(&coming, &s_from, 1);
                }
                s_glideStart = s_milliseconds > 16 ? s_milliseconds - 16 : 1;
                s_glideDrawn = s_milliseconds;
                s_glideFrames = 0;
                if (s_glideHurry > 0) --s_glideHurry;
            }
        }
        s_pose[0] = map;
        s_pose[1] = now->party_x;
        s_pose[2] = now->party_y;
        s_pose[3] = d;
        s_posed = 1;
    }
    s_last = *now;
    add_passed(&s_passed, now, s_glideStart && s_milliseconds - s_glideStart < GLIDE_MS);
    if (!s_glideStart) return now;
    /* A computer that cannot keep up gets still pictures for a while. */
    if (s_glideFrames > 1 && s_milliseconds - s_glideDrawn > GLIDE_SLOW_MS)
        s_glidePause = GLIDE_PAUSE;
    /* A picture that moves needs fewer pixels than one that stands still. */
    if (s_glideFrames > 1 && s_milliseconds - s_glideDrawn > GLIDE_LATE_MS)
        s_glideHurry = GLIDE_HURRIES;
    if (!s_milliseconds || s_milliseconds < s_glideStart || s_glidePause ||
        s_milliseconds - s_glideStart >= GLIDE_MS) {
        s_glideStart = 0;
        return now;
    }
    ++s_glideFrames;
    s_glideDrawn = s_milliseconds;
    part = (float)(s_milliseconds - s_glideStart) / (float)GLIDE_MS;
    done = part * part * (3.0f - 2.0f * part);
    way = *now;
    way.hurry = s_from.hurry = s_glideHurry > 0;
    dm2_modern_glide_pose(s_glideSide, s_glideAhead, s_glideTurn, done, &s_from, &way);
    if (done >= 0.5f || !(s_glideSide || s_glideTurn)) return keep_buttons(&way);
    s_from.seconds = now->seconds;
    s_from.width = now->width;
    s_from.height = now->height;
    s_from.reach = now->reach;
    way = s_from;
    return keep_buttons(&way);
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
        M11_Dm2Modern_BuildScene(view, palette, scale, &s_now) &&
        M11_CsbModernDrawHud(indexed, palette, VIEW_X, VIEW_Y, 1, scale, rgba) &&
        (s_shown = glide(&s_now)) != NULL &&
        s_render(s_shown, rgba + (size_t)(VIEW_Y * scale) * (size_t)stride +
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
    if (!s_sides || !s_render || !s_shown || !rgba || !revision || scale < 1) return 0;
    scene = *s_shown;
    scene.hurry = 0;
    /* These views show the walls right beside the eye. It may not swing into
     * the rock there, or they would be empty for most of a turn. */
    scene.camera[0] = fminf(0.38f, fmaxf(-0.38f, scene.camera[0]));
    scene.camera[2] = fminf(0.14f, fmaxf(-0.14f, scene.camera[2]));
    memset(scene.expected, 0, sizeof(scene.expected));
    /* Nothing is drawn again for a creature that only the view shows. */
    for (int i = 0; i < scene.body_count; ++i)
        if (s_glideStart || seen_beside(scene.bodies[i].x, scene.bodies[i].z, 0.6f))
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
        int moving = scene.rain;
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
