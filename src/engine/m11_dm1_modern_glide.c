#include "m11_dm1_modern_glide.h"

#include "csb_v22_glide.h"
#include "dm1_modern_scene.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* The camera of the carved stone, see dm1_modern_stone_shade_gl.inc. */
#define BACK 1.3125f
#define FOCAL 290.0f
#define TOP_ROW 40.4f
#define FOOT_ROW 37.1f
#define ROOF 0.1965f
#define GROUND 0.518f
#define MIDDLE 112.0f
#define FINEST 0.5f /* the smallest square of the mesh, in source pixels */
enum { VIEW_W = 224, VIEW_H = 136, COARSE = 4, PART = 2,
       CANVAS_W = M11_DM1_GLIDE_RIGHT - M11_DM1_GLIDE_LEFT,
       CANVAS_H = M11_DM1_GLIDE_BOTTOM - M11_DM1_GLIDE_TOP };

typedef struct Eye { float x, z, fx, fz, party_x, party_z; } Eye;
typedef struct Grid { uint8_t at[M11_DM1_GLIDE_GRID + 2][M11_DM1_GLIDE_GRID + 2]; } Grid;
/* A place on the stone. The height runs from 0 at the top of a wall to 1 at
 * its foot. */
typedef struct Hit { int kind, axis; float plane, x, z, height; } Hit;
enum { WALL, FLOOR, CEILING };

static const int s_dx[4] = {0, 1, 0, -1}, s_dz[4] = {-1, 0, 1, 0};

static float ceiling_row(float depth) { return TOP_ROW - ROOF * FOCAL / depth; }
static float floor_row(float depth) { return FOOT_ROW + GROUND * FOCAL / depth; }

static void set_square(Grid *grid, int x, int z, int value)
{
    if (x >= -1 && z >= -1 && x <= M11_DM1_GLIDE_GRID && z <= M11_DM1_GLIDE_GRID)
        grid->at[z + 1][x + 1] = (uint8_t)value;
}

static int get_square(const Grid *grid, int x, int z)
{
    return x < -1 || z < -1 || x > M11_DM1_GLIDE_GRID || z > M11_DM1_GLIDE_GRID ?
        M11_DM1_GLIDE_SOLID : grid->at[z + 1][x + 1];
}

/* The eye stands behind the party. Each still view shows the square behind it
 * as a passage with the walls beside the party going on (lateral_stone_open). */
static void make_grid(const M11_Dm1GlideWay *way, const M11_Dm1GlidePlace *place, Grid *grid)
{
    const int d = place->direction & 3, bx = place->x - s_dx[d], bz = place->y - s_dz[d];
    memset(grid->at, M11_DM1_GLIDE_SOLID, sizeof(grid->at));
    for (int z = 0; z < M11_DM1_GLIDE_GRID; ++z)
        memcpy(&grid->at[z + 1][1], way->square[z], M11_DM1_GLIDE_GRID);
    set_square(grid, place->x, place->y, M11_DM1_GLIDE_OPEN);
    set_square(grid, bx, bz, M11_DM1_GLIDE_OPEN);
    for (int side = 1; side < 4; side += 2) {
        const int sx = s_dx[(d + side) & 3], sz = s_dz[(d + side) & 3];
        if (get_square(grid, place->x + sx, place->y + sz) == M11_DM1_GLIDE_SOLID)
            set_square(grid, bx + sx, bz + sz, M11_DM1_GLIDE_SOLID);
    }
}

static Eye still_eye(const M11_Dm1GlidePlace *place)
{
    const int d = place->direction & 3;
    Eye eye = {(float)place->x + 0.5f - BACK * (float)s_dx[d],
               (float)place->y + 0.5f - BACK * (float)s_dz[d], (float)s_dx[d], (float)s_dz[d],
               (float)place->x + 0.5f, (float)place->y + 0.5f};
    return eye;
}

/* How far the first wall is along a direction whose part ahead is 1. */
static float first_wall(const Grid *grid, const Eye *eye, float dx, float dz,
                        int *axis, float *plane)
{
    int x = (int)floorf(eye->x), z = (int)floorf(eye->z);
    const int wx = dx < 0.0f ? -1 : 1, wz = dz < 0.0f ? -1 : 1;
    const float ix = 1.0f / fmaxf(fabsf(dx), 1e-6f), iz = 1.0f / fmaxf(fabsf(dz), 1e-6f);
    float nx = (wx > 0 ? (float)(x + 1) - eye->x : eye->x - (float)x) * ix;
    float nz = (wz > 0 ? (float)(z + 1) - eye->z : eye->z - (float)z) * iz;
    float enter = 0.0f;
    for (int i = 0; i < 2 * M11_DM1_GLIDE_GRID; ++i) {
        const int square = get_square(grid, x, z);
        const float leave = fminf(nx, nz);
        if (i && square == M11_DM1_GLIDE_SOLID) return enter;
        if (square == M11_DM1_GLIDE_DOOR_X) {
            const float at = ((float)z + 0.5f - eye->z) / (fabsf(dz) > 1e-6f ? dz : 1e-6f);
            if (at > enter && at < leave) { *axis = 1; *plane = (float)z + 0.5f; return at; }
        } else if (square == M11_DM1_GLIDE_DOOR_Z) {
            const float at = ((float)x + 0.5f - eye->x) / (fabsf(dx) > 1e-6f ? dx : 1e-6f);
            if (at > enter && at < leave) { *axis = 0; *plane = (float)x + 0.5f; return at; }
        }
        enter = leave;
        if (nx < nz) {
            *axis = 0; *plane = (float)(wx > 0 ? x + 1 : x);
            x += wx; nx += ix;
        } else {
            *axis = 1; *plane = (float)(wz > 0 ? z + 1 : z);
            z += wz; nz += iz;
        }
    }
    return enter;
}

static void ray(const Eye *eye, float column, float *dx, float *dz)
{
    const float slope = (column - MIDDLE) / FOCAL;
    *dx = eye->fx - eye->fz * slope;
    *dz = eye->fz + eye->fx * slope;
}

/* The place a pixel shows if it lies on the plane of `like`. */
static Hit on_plane(const Eye *eye, const Hit *like, float column, float row)
{
    Hit hit = *like;
    float dx, dz, depth;
    ray(eye, column, &dx, &dz);
    if (like->kind == FLOOR) depth = GROUND * FOCAL / fmaxf(row - FOOT_ROW, 0.5f);
    else if (like->kind == CEILING) depth = ROOF * FOCAL / fmaxf(TOP_ROW - row, 0.3f);
    else {
        const float along = like->axis ? dz : dx;
        depth = (like->plane - (like->axis ? eye->z : eye->x)) /
            (fabsf(along) > 1e-5f ? along : 1e-5f);
        if (depth < 0.02f) depth = 0.02f;
        if (depth > 40.0f) depth = 40.0f;
        hit.height = (row - ceiling_row(depth)) / (floor_row(depth) - ceiling_row(depth));
    }
    hit.x = eye->x + dx * depth;
    hit.z = eye->z + dz * depth;
    return hit;
}

static Hit look(const Grid *grid, const Eye *eye, float column, float row)
{
    Hit hit = {WALL, 0, 0.0f, 0.0f, 0.0f, 0.0f};
    float dx, dz, depth;
    ray(eye, column, &dx, &dz);
    depth = fmaxf(first_wall(grid, eye, dx, dz, &hit.axis, &hit.plane), 0.02f);
    if (row > floor_row(depth)) hit.kind = FLOOR;
    else if (row < ceiling_row(depth)) hit.kind = CEILING;
    return on_plane(eye, &hit, column, row);
}

/* Where a still picture shows the place. Returns 0 behind its eye. */
static int project(const Eye *eye, const Hit *hit, float *u, float *v)
{
    const float x = hit->x - eye->x, z = hit->z - eye->z;
    const float depth = x * eye->fx + z * eye->fz, side = z * eye->fx - x * eye->fz;
    if (depth < 0.05f) return 0;
    *u = MIDDLE + FOCAL * side / depth;
    *v = hit->kind == FLOOR ? floor_row(depth) : hit->kind == CEILING ? ceiling_row(depth) :
        ceiling_row(depth) + hit->height * (floor_row(depth) - ceiling_row(depth));
    return 1;
}

/* Whether the still picture shows that place: 1 in the view, 2 in its side
 * picture, 0 if a wall hides it or it is outside. */
static int shown(const Grid *grid, const Eye *eye, const Hit *hit, int side,
                 const M11_Dm1GlideThings *things)
{
    float u, v, plane, dx, dz;
    int axis;
    if (!project(eye, hit, &u, &v)) return 0;
    const int view = u >= 0.0f && u < VIEW_W && v >= 0.0f && v < VIEW_H;
    if (!view && (!side || u < M11_DM1_GLIDE_LEFT || u >= M11_DM1_GLIDE_RIGHT ||
                  v < M11_DM1_GLIDE_TOP || v >= M11_DM1_GLIDE_BOTTOM)) return 0;
    const float depth = (hit->x - eye->x) * eye->fx + (hit->z - eye->z) * eye->fz;
    if (things && u >= M11_DM1_GLIDE_LEFT && u < M11_DM1_GLIDE_RIGHT &&
        v >= M11_DM1_GLIDE_TOP && v < M11_DM1_GLIDE_BOTTOM) {
        const int near_by = things->depth[(int)(v - M11_DM1_GLIDE_TOP)][(int)(u - M11_DM1_GLIDE_LEFT)];
        /* Feet stand on the floor and some things hang on a wall. */
        if (near_by && (float)near_by / 16.0f < depth + 0.5f) return 0;
    }
    ray(eye, u, &dx, &dz);
    if (first_wall(grid, eye, dx, dz, &axis, &plane) < depth - 0.02f) return 0;
    /* Keep clear of the pixels at the edge of a nearer wall. The page draws
     * some corners a few pixels wider than they are (stoneCorner). */
    for (int i = 0; i < 4; ++i) {
        ray(eye, u + (i < 2 ? 2.0f : 5.0f) * (i & 1 ? 1.0f : -1.0f), &dx, &dz);
        if (first_wall(grid, eye, dx, dz, &axis, &plane) < depth - (i < 2 ? 0.3f : 1.2f)) return 0;
    }
    return view ? 1 : 2;
}

/* About how bright the stone is in a finished picture. The party carries the
 * light a little ahead and to the right (stoneLamp in dm1_modern_gl.c), so the
 * walls beside and behind it are much darker than those ahead. */
static float torch(const Eye *eye, const Hit *hit)
{
    const float x = hit->x - eye->party_x - 0.10f * eye->fx + 0.26f * eye->fz;
    const float z = hit->z - eye->party_z - 0.10f * eye->fz - 0.26f * eye->fx;
    const float y = (hit->kind == FLOOR ? -GROUND : hit->kind == CEILING ? ROOF :
        ROOF - hit->height * (ROOF + GROUND)) - 0.06f;
    const float reach = sqrtf(x * x + y * y + z * z) + 0.001f;
    const float facing = fabsf(hit->kind != WALL ? y : hit->axis ? z : x) / reach;
    return powf(0.65f / (reach * reach + 0.22f) * (0.85f * facing + 0.15f) + 0.07f, 1.0f / 2.2f);
}

/* A place that no picture shows lies round a corner that the camera passes.
 * Borrow the stone of a place some squares on in the same plane. */
static int borrow(const Grid grid[2], const Eye eye[2], const int side[2],
                  const M11_Dm1GlideThings *const things[2], int first,
                  const Hit *hit, int seen[2], float *ox, float *oz)
{
    for (int n = 1; n <= 4; ++n)
        for (int way = 0; way < 4; ++way) {
            Hit other = *hit;
            const float x = (float)(s_dx[way] * n), z = (float)(s_dz[way] * n);
            if (hit->kind == WALL && (hit->axis ? z != 0.0f : x != 0.0f) && n > 2) continue;
            other.x += x;
            other.z += z;
            for (int k = 0; k < 2; ++k) {
                const int s = k ^ first;
                const int found = shown(&grid[s], &eye[s], &other, side[s], things[s]);
                if (!found) continue;
                seen[s] = found;
                *ox = x;
                *oz = z;
                return 1;
            }
        }
    return 0;
}

static int same_surface(const Hit *a, const Hit *b)
{
    return a->kind == b->kind && (a->kind != WALL ||
        (a->axis == b->axis && fabsf(a->plane - b->plane) < 0.01f));
}

static M11_Dm1GlideVertex *add_quad(M11_Dm1GlideList *list)
{
    if (list->quads == list->capacity) {
        const int capacity = list->capacity ? 2 * list->capacity : 4096;
        void *grown = realloc(list->vertex, (size_t)capacity * 4u * sizeof(*list->vertex));
        if (!grown) return NULL;
        list->vertex = (M11_Dm1GlideVertex *)grown;
        list->capacity = capacity;
    }
    return &list->vertex[4 * list->quads++];
}

typedef struct Work {
    Grid grid[2];
    Eye eye[2], now;
    const Grid *here; /* The grid of the nearer still view. */
    int side[2];
    const M11_Dm1GlideThings *things[2];
    float soft[2];    /* How wide the border of each still picture fades. */
    float blend;      /* How much of the new picture shows where both do. */
    M11_Dm1GlideMesh *mesh;
} Work;

/* 0 at the border of a still picture to 1 well inside it. */
static float inside(const Eye *eye, const Hit *hit, int side, float soft)
{
    float u, v, edge;
    if (!project(eye, hit, &u, &v)) return 0.0f;
    if (side) edge = fminf(fminf(u - M11_DM1_GLIDE_LEFT, M11_DM1_GLIDE_RIGHT - u),
                           fminf(v - M11_DM1_GLIDE_TOP, M11_DM1_GLIDE_BOTTOM - v));
    else edge = fminf(fminf(u, VIEW_W - u), fminf(v, VIEW_H - v));
    return fminf(fmaxf(edge / soft, 0.0f), 1.0f);
}

/* One quad of a single surface. `seen` is what the still pictures show. */
static int put(const Work *w, const Hit *surface, float x, float y, float size, const int seen[2])
{
    int from[2] = {seen[0], seen[1]};
    float ox = 0.0f, oz = 0.0f, share[4], least = 1.0f, most = 0.0f;
    if (!from[0] && !from[1]) {
        const Hit middle = on_plane(&w->now, surface, x + 0.5f * size, y + 0.5f * size);
        (void)borrow(w->grid, w->eye, w->side, w->things, w->blend > 0.5f, &middle, from, &ox, &oz);
    }
    /* A place no picture shows gets the nearest pixels of one. */
    if (!from[0] && !from[1]) from[w->blend > 0.5f] = 3;
    /* How much of the new picture each corner shows. The pictures run into
     * each other where one of them ends. */
    for (int c = 0; c < 4; ++c) {
        const Hit hit = on_plane(&w->now, surface, x + ((c & 1) ? size : 0.0f),
                                 y + ((c & 2) ? size : 0.0f));
        share[c] = !from[0] ? 1.0f : !from[1] ? 0.0f :
            fmaxf(w->blend * inside(&w->eye[1], &hit, w->side[1], w->soft[1]),
                  1.0f - inside(&w->eye[0], &hit, w->side[0], w->soft[0]));
        least = fminf(least, share[c]);
        most = fmaxf(most, share[c]);
    }
    for (int s = 0; s < 2; ++s) {
        if (!from[s] || (s ? most <= 0.0f : least >= 1.0f)) continue;
        const int view = from[s] != 2;
        M11_Dm1GlideVertex *q = add_quad(&w->mesh->list[2 * s + !view]);
        if (!q) return 0;
        for (int c = 0; c < 4; ++c) {
            const float cx = x + ((c & 1) ? size : 0.0f), cy = y + ((c & 2) ? size : 0.0f);
            Hit hit = on_plane(&w->now, surface, cx, cy);
            float u = MIDDLE, v = 0.5f * VIEW_H, light = torch(&w->now, &hit);
            hit.x += ox;
            hit.z += oz;
            if (ox != 0.0f || oz != 0.0f) light *= 0.8f;
            /* The nearest pixels are those of the corner in front. */
            if (from[s] == 3) {
                const float away = hypotf(hit.x - w->now.x, hit.z - w->now.z);
                light = 0.5f * light * fminf(fmaxf((7.0f - away) / 3.0f, 0.0f), 1.0f);
            } else light = fminf(fmaxf(light / torch(&w->eye[s], &hit), 0.3f), 1.8f);
            (void)project(&w->eye[s], &hit, &u, &v);
            /* Keep clear of the neighbouring pixels of the page. */
            u = view ? fminf(fmaxf(u, 0.15f), VIEW_W - 0.15f) :
                fminf(fmaxf(u, M11_DM1_GLIDE_LEFT + 0.3f), M11_DM1_GLIDE_RIGHT - 0.3f);
            v = view ? fminf(fmaxf(v, 0.15f), VIEW_H - 0.15f) :
                fminf(fmaxf(v, M11_DM1_GLIDE_TOP + 0.3f), M11_DM1_GLIDE_BOTTOM - 0.3f);
            q[c] = (M11_Dm1GlideVertex){cx, cy, u, v, s ? share[c] : 1.0f, light};
        }
    }
    return 1;
}

typedef struct Corner { Hit hit; int seen[2]; } Corner;

static Corner look_at(const Work *w, float x, float y)
{
    Corner corner;
    corner.hit = look(w->here, &w->now, x, y);
    for (int s = 0; s < 2; ++s)
        corner.seen[s] = shown(&w->grid[s], &w->eye[s], &corner.hit, w->side[s], w->things[s]);
    return corner;
}

/* A square of pixels with its corners. Where an edge crosses it, try its
 * quarters. */
static int square_at(const Work *w, float x, float y, float size, const Corner *const c[4])
{
    int plain = 1;
    for (int k = 1; k < 4 && plain; ++k)
        plain = same_surface(&c[0]->hit, &c[k]->hit) &&
            c[0]->seen[0] == c[k]->seen[0] && c[0]->seen[1] == c[k]->seen[1];
    if (plain) return put(w, &c[0]->hit, x, y, size, c[0]->seen);
    const float half = 0.5f * size;
    const Corner middle = look_at(w, x + half, y + half);
    if (size <= FINEST) return put(w, &middle.hit, x, y, size, middle.seen);
    const Corner top = look_at(w, x + half, y), left = look_at(w, x, y + half);
    const Corner right = look_at(w, x + size, y + half), foot = look_at(w, x + half, y + size);
    const Corner *const part[4][4] = {
        {c[0], &top, &left, &middle}, {&top, c[1], &middle, &right},
        {&left, &middle, c[2], &foot}, {&middle, &right, &foot, c[3]}};
    for (int k = 0; k < 4; ++k)
        if (!square_at(w, x + ((k & 1) ? half : 0.0f), y + ((k & 2) ? half : 0.0f), half, part[k]))
            return 0;
    return 1;
}

static int region(const Work *w, int left, int top, int right, int bottom)
{
    Corner row[2][CANVAS_W / COARSE + 2];
    const int across = (right - left + COARSE - 1) / COARSE;
    for (int y = top; y <= bottom; y += COARSE) {
        Corner *const above = row[((y - top) / COARSE) & 1];
        Corner *const line = row[1 ^ (((y - top) / COARSE) & 1)];
        for (int i = 0; i <= across; ++i)
            line[i] = look_at(w, (float)(left + i * COARSE), (float)y);
        if (y == top) continue;
        for (int i = 0; i < across; ++i) {
            const Corner *const c[4] = {&above[i], &above[i + 1], &line[i], &line[i + 1]};
            if (!square_at(w, (float)(left + i * COARSE), (float)(y - COARSE), COARSE, c)) return 0;
        }
    }
    return 1;
}

static int by_depth(const void *a, const void *b)
{
    return (int)((const M11_Dm1GlidePart *)b)->depth - (int)((const M11_Dm1GlidePart *)a)->depth;
}

/* All that stands in a square goes with the middle of it. The creatures of a
 * group cover each other, so a pixel may have the distance of its neighbor,
 * and a creature in two distances would fall apart. Things at the edge of a
 * square lie in a wall. */
static uint8_t with_square(int code)
{
    const float ahead = (float)code / 16.0f - BACK, square = roundf(ahead);
    return fabsf(ahead - square) > 0.38f ? (uint8_t)code :
        (uint8_t)fmaxf((square + BACK) * 16.0f, 1.0f);
}

/* Number the things. Past 255 the rest stay 0. */
static void tell_apart(const uint8_t plain[CANVAS_H][CANVAS_W], M11_Dm1GlideThings *things)
{
    static int queue[CANVAS_H * CANVAS_W];
    int count = 0;
    memset(things->one, 0, sizeof(things->one));
    memset(things->cut, 0, sizeof(things->cut));
    for (int start = 0; start < CANVAS_H * CANVAS_W && count < 255; ++start) {
        int tail = 0;
        if (!plain[start / CANVAS_W][start % CANVAS_W] || things->one[start / CANVAS_W][start % CANVAS_W]) continue;
        things->one[start / CANVAS_W][start % CANVAS_W] = (uint8_t)++count;
        queue[tail++] = start;
        for (int head = 0; head < tail; ++head) {
            const int x = queue[head] % CANVAS_W, y = queue[head] / CANVAS_W;
            if (x < 6 || x >= CANVAS_W - 6) things->cut[count] = 1;
            /* A cut can part a limb from the body, so reach over a gap. */
            for (int j = y > 5 ? y - 5 : 0; j <= y + 5 && j < CANVAS_H; ++j)
                for (int i = x > 5 ? x - 5 : 0; i <= x + 5 && i < CANVAS_W; ++i) {
                    if (plain[j][i] != plain[y][x] || things->one[j][i]) continue;
                    things->one[j][i] = (uint8_t)count;
                    queue[tail++] = j * CANVAS_W + i;
                }
        }
    }
}

int M11_Dm1ModernGlide_ReadThings(M11_Dm1GlideThings *things, const uint8_t *depth, int scale)
{
    static uint8_t plain[CANVAS_H][CANVAS_W];
    const int width = CANVAS_W * scale;
    things->parts = 0;
    memset(things->depth, 0, sizeof(things->depth));
    if (!depth || scale < 1) return 0;
    for (int y = 0; y < CANVAS_H; ++y)
        for (int x = 0; x < CANVAS_W; ++x) {
            int nearest = 0;
            for (int j = 0; j < scale; ++j) {
                const uint8_t *at = depth + (size_t)(y * scale + j) * width + x * scale;
                for (int i = 0; i < scale; ++i)
                    if (at[i] && (!nearest || at[i] < nearest)) nearest = at[i];
            }
            plain[y][x] = nearest ? with_square(nearest) : 0;
        }
    tell_apart((const uint8_t (*)[CANVAS_W])plain, things);
    /* The page draws the same things with edges of its own, so leave room. */
    for (int y = 0; y < CANVAS_H; ++y)
        for (int x = 0; x < CANVAS_W; ++x) {
            if (!plain[y][x]) continue;
            for (int j = y > 2 ? y - 2 : 0; j <= y + 2 && j < CANVAS_H; ++j)
                for (int i = x > 2 ? x - 2 : 0; i <= x + 2 && i < CANVAS_W; ++i)
                    if (!things->depth[j][i] || things->depth[j][i] > plain[y][x])
                        things->depth[j][i] = plain[y][x];
        }
    for (int y = 0; y < CANVAS_H; y += PART)
        for (int x = 0; x < CANVAS_W; x += PART) {
            int nearest = 0;
            for (int i = 0; i < PART * PART; ++i) {
                const int code = plain[y + i / PART][x + i % PART];
                if (code && (!nearest || code < nearest)) nearest = code;
            }
            if (!nearest) continue;
            if (things->parts == things->capacity) {
                const int capacity = things->capacity ? 2 * things->capacity : 2048;
                void *grown = realloc(things->part, (size_t)capacity * sizeof(*things->part));
                if (!grown) return things->parts;
                things->part = (M11_Dm1GlidePart *)grown;
                things->capacity = capacity;
            }
            things->part[things->parts++] = (M11_Dm1GlidePart){(uint8_t)nearest,
                (int16_t)(x + M11_DM1_GLIDE_LEFT), (int16_t)(y + M11_DM1_GLIDE_TOP)};
        }
    qsort(things->part, (size_t)things->parts, sizeof(*things->part), by_depth);
    return things->parts;
}

static Hit place_of_part(const Eye *eye, const M11_Dm1GlidePart *part, float x, float y)
{
    const float depth = (float)part->depth / 16.0f;
    Hit hit = {WALL, 0, 0.0f, 0.0f, 0.0f, 0.0f};
    float dx, dz;
    ray(eye, x, &dx, &dz);
    hit.x = eye->x + dx * depth;
    hit.z = eye->z + dz * depth;
    hit.height = (y - ceiling_row(depth)) / (floor_row(depth) - ceiling_row(depth));
    return hit;
}

static int number_of_part(const M11_Dm1GlideThings *things, const M11_Dm1GlidePart *part)
{
    for (int i = 0; i < PART * PART; ++i) {
        const int number = things->one[part->y - M11_DM1_GLIDE_TOP + i / PART]
                                      [part->x - M11_DM1_GLIDE_LEFT + i % PART];
        if (number) return number;
    }
    return 0;
}

static int number_of(const M11_Dm1GlideThings *things, float u, float v)
{
    const int x = (int)floorf(u) - M11_DM1_GLIDE_LEFT, y = (int)floorf(v) - M11_DM1_GLIDE_TOP;
    return x < 0 || x >= CANVAS_W || y < 0 || y >= CANVAS_H ? 0 : things->one[y][x];
}

/* A step ends with a thing that the edge of the picture cuts off, or begins
 * so. The picture that has all of it shows it all the way. Sets 1 for a thing
 * of picture s to show and -1 for one to leave out. */
static void choose_whole(const Work *w, int s, int8_t choice[256])
{
    const M11_Dm1GlideThings *mine = w->things[s], *other = w->things[!s];
    static int all[256], met[256];
    memset(choice, 0, 256);
    if (!mine || !other || w->eye[0].fx != w->eye[1].fx) return;
    memset(all, 0, sizeof(all));
    memset(met, 0, sizeof(met));
    for (int i = 0; i < mine->parts; ++i) {
        const M11_Dm1GlidePart *part = &mine->part[i];
        const Hit hit = place_of_part(&w->eye[s], part, part->x + 1.0f, part->y + 1.0f);
        const int number = number_of_part(mine, part);
        float u, v;
        if (!project(&w->eye[!s], &hit, &u, &v) || u < M11_DM1_GLIDE_LEFT || u >= M11_DM1_GLIDE_RIGHT) continue;
        int found = 0;
        /* The same creature looks a little different from there. */
        for (int k = 0; k < 9 && !found; ++k) {
            const int there = number_of(other, u + 8.0f * (float)(k % 3 - 1), v + 8.0f * (float)(k / 3 - 1));
            found = there && other->cut[there] != mine->cut[number];
        }
        ++all[number];
        met[number] += found;
    }
    for (int n = 1; n < 256; ++n)
        if (all[n] && 3 * met[n] > all[n]) choice[n] = mine->cut[n] ? -1 : 1;
}

/* Things keep their place in the square and face the eye that saw them. */
static int put_things(const Work *w, int s, int late)
{
    const M11_Dm1GlideThings *things = w->things[s];
    const Eye *eye = &w->eye[s], *other = &w->eye[!s];
    int8_t choice[256];
    choose_whole(w, s, choice);
    for (int i = 0; things && i < things->parts; ++i) {
        const M11_Dm1GlidePart *part = &things->part[i];
        const int chosen = choice[number_of_part(things, part)];
        M11_Dm1GlideVertex q[4];
        float dx, dz, u, v, plane, light = 1.0f, alpha = 1.0f;
        int axis, c;
        for (c = 0; c < 4; ++c) {
            const float x = (float)part->x + ((c & 1) ? PART : 0), y = (float)part->y + ((c & 2) ? PART : 0);
            const Hit hit = place_of_part(eye, part, x, y);
            if (!c) {
                /* Half way the other picture takes over, if it has the thing. */
                const int both = w->side[!s] && project(other, &hit, &u, &v) &&
                    u >= M11_DM1_GLIDE_LEFT && u < M11_DM1_GLIDE_RIGHT;
                if (chosen < 0 || (!chosen && both && late != s)) break;
                /* On a step it has left the other picture by the edge. On a turn
                 * its card stands edgewise there. */
                if (!both && eye->fx != other->fx) alpha = s ? w->blend : 1.0f - w->blend;
                if (alpha <= 0.0f) break;
                light = fminf(fmaxf(torch(&w->now, &hit) / torch(eye, &hit), 0.4f), 1.6f);
                if (!project(&w->now, &hit, &u, &v)) break;
                ray(&w->now, u, &dx, &dz);
                /* The card of a large creature reaches into the walls beside it. */
                if (first_wall(w->here, &w->now, dx, dz, &axis, &plane) + 0.6f <
                    (hit.x - w->now.x) * w->now.fx + (hit.z - w->now.z) * w->now.fz) break;
            }
            if (!project(&w->now, &hit, &u, &v)) break;
            q[c] = (M11_Dm1GlideVertex){u, v, x, y, alpha, light};
        }
        if (c < 4) continue;
        if (q[1].x < M11_DM1_GLIDE_LEFT || q[0].x > M11_DM1_GLIDE_RIGHT) continue;
        M11_Dm1GlideVertex *out = add_quad(&w->mesh->list[M11_DM1_GLIDE_OLD_THINGS + s]);
        if (!out) return 0;
        memcpy(out, q, sizeof(q));
    }
    return 1;
}

int M11_Dm1ModernGlide_Build(const M11_Dm1GlideWay *way, M11_Dm1GlideMesh *mesh)
{
    Work w;
    const float done = fminf(fmaxf(way->done, 0.0f), 1.0f);
    int turn = ((way->to.direction - way->from.direction) & 3);
    if (turn == 3) turn = -1;
    for (int i = 0; i < M11_DM1_GLIDE_LISTS; ++i) mesh->list[i].quads = 0;
    make_grid(way, &way->from, &w.grid[0]);
    make_grid(way, &way->to, &w.grid[1]);
    w.eye[0] = still_eye(&way->from);
    w.eye[1] = still_eye(&way->to);
    w.side[0] = way->old_side;
    w.side[1] = way->new_side;
    w.things[0] = way->old_side ? way->old_things : NULL;
    w.things[1] = way->new_side ? way->new_things : NULL;
    w.mesh = mesh;
    w.now = w.eye[0];
    if (turn) {
        /* A turn is about the middle of the square and draws the eye into it,
         * or it would swing through the rock beside the party. */
        const float angle = done * (float)turn * 1.57079633f, c = cosf(angle), s = sinf(angle);
        const float fx = w.eye[0].fx * c - w.eye[0].fz * s, fz = w.eye[0].fz * c + w.eye[0].fx * s;
        const float reach = BACK - csb_v22_glide_nearer(s, c);
        w.now = (Eye){(float)way->from.x + 0.5f - reach * fx,
                      (float)way->from.y + 0.5f - reach * fz, fx, fz, w.now.party_x, w.now.party_z};
    } else {
        w.now.party_x += done * (w.eye[1].party_x - w.eye[0].party_x);
        w.now.party_z += done * (w.eye[1].party_z - w.eye[0].party_z);
        w.now.x += done * (w.eye[1].x - w.eye[0].x);
        w.now.z += done * (w.eye[1].z - w.eye[0].z);
    }
    {
        /* The eye is always behind the party, so the passage behind the
         * square in the rear holds the whole way ahead or back. */
        const int d = way->from.direction & 3;
        const int ahead = (way->to.x - way->from.x) * s_dx[d] + (way->to.y - way->from.y) * s_dz[d];
        w.here = &w.grid[turn || !ahead ? done >= 0.5f : ahead < 0];
    }
    w.blend = fminf(fmaxf((done - 0.38f) / 0.24f, 0.0f), 1.0f);
    /* Where the party stands still, its picture fills the screen sharply. */
    w.soft[0] = 36.0f * fminf(fmaxf(done * 20.0f, 0.01f), 1.0f);
    w.soft[1] = 36.0f * fminf(fmaxf((1.0f - done) * 20.0f, 0.01f), 1.0f);
    w.blend = w.blend * w.blend * (3.0f - 2.0f * w.blend);
    if (!region(&w, 0, 0, VIEW_W, VIEW_H)) return 0;
    if (way->bands > 0) {
        const int bands = way->bands < 196 ? way->bands : 196;
        if (!region(&w, -((bands + COARSE - 1) / COARSE * COARSE), M11_DM1_GLIDE_TOP, 0,
                    M11_DM1_GLIDE_BOTTOM) ||
            !region(&w, 320, M11_DM1_GLIDE_TOP, 320 + (bands + COARSE - 1) / COARSE * COARSE,
                    M11_DM1_GLIDE_BOTTOM)) return 0;
    }
    return put_things(&w, 0, done >= 0.5f) && put_things(&w, 1, done >= 0.5f);
}

void M11_Dm1ModernGlide_FreeMesh(M11_Dm1GlideMesh *mesh)
{
    for (int i = 0; i < M11_DM1_GLIDE_LISTS; ++i) free(mesh->list[i].vertex);
    memset(mesh, 0, sizeof(*mesh));
}

int M11_Dm1GlidePace_Picture(M11_Dm1GlidePace *pace, int milliseconds)
{
    enum { USUAL = 33, MOST = 120 }; /* for one glide together */
    int wait = milliseconds - USUAL;
    ++pace->pictures;
    if (milliseconds <= CSB_V22_GLIDE_SLOW_MS) return 0;
    ++pace->late;
    if (wait > MOST - pace->waited) wait = MOST - pace->waited;
    pace->waited += wait;
    return wait;
}

int M11_Dm1GlidePace_End(M11_Dm1GlidePace *pace)
{
    if (pace->pictures) pace->poor = 2 * pace->late > pace->pictures ? pace->poor + 1 : 0;
    pace->pictures = pace->late = pace->waited = 0;
    if (pace->poor < 2) return 0;
    pace->poor = 0;
    return 1;
}

static struct {
    M11_Dm1GlidePace pace;
    uint64_t clock, set;     /* The host time, and SDL's when it was given. */
    CSB_V22_Glide state;
    int landing;             /* The party is shown where the glide ends. */
    int fresh;               /* The glide has not been shown yet. */
    uint8_t square[M11_DM1_GLIDE_GRID][M11_DM1_GLIDE_GRID];
    M11_Dm1GlideMesh mesh;
    M11_Dm1GlideThings things[2]; /* of the square left and the new one */
    int has_things[2], ready;
    uint64_t revision;
} s_glide;

enum { FIRST_MS = 33 }; /* the longest step from the first picture of a glide */

static uint64_t now_ms(void)
{
    return s_glide.clock ? s_glide.clock + (SDL_GetTicks() - s_glide.set) : 0;
}

void M11_Dm1ModernGlide_SetClock(uint64_t milliseconds)
{
    s_glide.clock = milliseconds;
    s_glide.set = SDL_GetTicks();
}

int M11_Dm1ModernGlide_Gliding(void) { return s_glide.state.start != 0 || s_glide.landing; }

void M11_Dm1ModernGlide_Stop(void)
{
    s_glide.state.start = 0;
    s_glide.state.known = 0;
    s_glide.landing = 0;
    s_glide.fresh = 0;
    s_glide.ready = s_glide.has_things[0] = s_glide.has_things[1] = 0;
    M11_Render_Dm1GlideForget();
}

/* Returns 0 when the party stands in a false wall. One that lets the party
 * through looks like a wall from the next square (DUNGEON.C F0172). */
static int read_map(const M11_GameViewState *view, const CSB_V22_GlidePose *from)
{
    const struct DungeonDatState_Compat *d = view->world.dungeon;
    const int level = view->world.party.mapIndex;
    memset(s_glide.square, M11_DM1_GLIDE_SOLID, sizeof(s_glide.square));
    if (!d || !d->loaded || !d->maps || !d->tiles || level < 0 || level >= d->header.mapCount ||
        !d->tiles[level].squareData) return 0;
    const int width = d->maps[level].width, height = d->maps[level].height;
    const unsigned char *tile = d->tiles[level].squareData;
    for (int x = 0; x < width && x < M11_DM1_GLIDE_GRID; ++x)
        for (int z = 0; z < height && z < M11_DM1_GLIDE_GRID; ++z) {
            const unsigned square = tile[x * height + z], type = square >> 5;
            int value = M11_DM1_GLIDE_OPEN;
            if (type == DUNGEON_ELEMENT_WALL || type == DUNGEON_ELEMENT_STAIRS ||
                (type == DUNGEON_ELEMENT_FAKEWALL && !(square & 4u))) value = M11_DM1_GLIDE_SOLID;
            else if (type == DUNGEON_ELEMENT_DOOR && (square & 7u) == 4u)
                value = (square & 8u) ? M11_DM1_GLIDE_DOOR_X : M11_DM1_GLIDE_DOOR_Z;
            if (type == DUNGEON_ELEMENT_FAKEWALL && !(square & 4u) &&
                ((x == view->world.party.mapX && z == view->world.party.mapY) ||
                 (x == from->x && z == from->y))) return 0;
            s_glide.square[z][x] = (uint8_t)value;
        }
    return 1;
}

static CSB_V22_GlidePose pose_of(const M11_GameViewState *view)
{
    const CSB_V22_GlidePose pose = {view->world.party.mapIndex, view->world.party.mapX,
        view->world.party.mapY, view->world.party.direction & 3};
    return pose;
}

void M11_Dm1ModernGlide_Begin(const M11_GameViewState *view)
{
    const char *setting = getenv("FIRESTAFF_DM1_MODERN_GLIDE");
    const CSB_V22_GlidePose now = pose_of(view);
    const int enabled = (!setting || strcmp(setting, "0") != 0) && !M11_Render_Dm1HDRAvailable();
    const int moved = s_glide.state.known && !csb_v22_glide_same_pose(&s_glide.state.last, &now);
    const CSB_V22_GlidePose from = s_glide.state.last;
    if (!enabled || !s_glide.clock) { M11_Dm1ModernGlide_Stop(); return; }
    if (moved && M11_Dm1GlidePace_End(&s_glide.pace)) s_glide.state.pause = CSB_V22_GLIDE_PAUSE;
    (void)csb_v22_glide_frame(&s_glide.state, &now, now_ms(), 1);
    if (!moved) return;
    s_glide.fresh = s_glide.state.start != 0;
    if (s_glide.state.start && (!read_map(view, &from) || !M11_Render_Dm1GlideKeep()))
        s_glide.state.start = 0;
    {
        const M11_Dm1GlideThings left = s_glide.things[0];
        s_glide.things[0] = s_glide.things[1];
        s_glide.things[1] = left;
        s_glide.has_things[0] = s_glide.ready && s_glide.has_things[1];
        s_glide.has_things[1] = s_glide.ready = 0;
    }
}

void M11_Dm1ModernGlide_SideReady(const uint8_t *rgba, const uint8_t *depth, int scale,
                                  uint64_t revision)
{
    if (s_glide.ready && revision == s_glide.revision) return;
    s_glide.ready = 1;
    s_glide.revision = revision;
    s_glide.has_things[1] = depth && M11_Dm1ModernGlide_ReadThings(&s_glide.things[1], depth, scale) &&
        M11_Render_Dm1GlideThings(rgba, depth, CANVAS_W * scale, CANVAS_H * scale);
}

int M11_Dm1ModernGlide_WantsSide(void)
{
    const char *setting = getenv("FIRESTAFF_DM1_MODERN_GLIDE");
    return (!setting || strcmp(setting, "0") != 0) && s_glide.clock && s_glide.state.known;
}

/* Put the picture of this moment on the screen's mesh. */
static int place_camera(int land)
{
    const CSB_V22_Glide *g = &s_glide.state;
    const CSB_V22_GlidePose to = g->last;
    const CSB_V22_GlideView view = csb_v22_glide_frame(&s_glide.state, &to, now_ms(), 1);
    M11_Dm1GlideWay way;
    if (!view.gliding && !land) { M11_Render_Dm1GlideShow(NULL); return 0; }
    const int whole = g->turn ? g->turn : g->ahead ? g->ahead : g->side;
    const float at = g->turn ? view.turn / 1.57079633f : g->ahead ? view.ahead : view.side;
    memset(&way, 0, sizeof(way));
    way.square = (const uint8_t (*)[M11_DM1_GLIDE_GRID])s_glide.square;
    way.from = (M11_Dm1GlidePlace){g->from.x, g->from.y, g->from.direction};
    way.to = (M11_Dm1GlidePlace){to.x, to.y, to.direction};
    way.done = at / (float)whole + (csb_v22_glide_same_pose(&view.pose, &to) ? 1.0f : 0.0f);
    if (!view.gliding) way.done = 1.0f;
    way.old_side = M11_Render_Dm1GlideSides(&way.new_side, &way.bands);
    way.old_things = s_glide.has_things[0] ? &s_glide.things[0] : NULL;
    way.new_things = s_glide.has_things[1] ? &s_glide.things[1] : NULL;
    if (!M11_Dm1ModernGlide_Build(&way, &s_glide.mesh)) return 0;
    M11_Render_Dm1GlideShow(&s_glide.mesh);
    return 1;
}

void M11_Dm1ModernGlide_End(const M11_GameViewState *view)
{
    (void)view;
    s_glide.landing = 0;
    if (!s_glide.state.start) { M11_Render_Dm1GlideShow(NULL); return; }
    if (s_glide.fresh) {
        /* The new picture took its own time. Count from now. */
        const uint64_t now = now_ms();
        s_glide.state.start = now > 16 ? now - 16 : 1;
        s_glide.state.drawn = now;
        s_glide.state.frames = 0;
        s_glide.fresh = 0;
    }
    (void)place_camera(0);
}

int M11_Dm1ModernGlide_KeepsFrame(const M11_GameViewState *view)
{
    const CSB_V22_GlidePose now = pose_of(view);
    return M11_Dm1ModernGlide_Gliding() && !view->inventoryPanelActive && !view->dialogOverlayActive &&
        csb_v22_glide_same_pose(&s_glide.state.last, &now);
}

int M11_Dm1ModernGlide_Again(void)
{
    CSB_V22_Glide *g = &s_glide.state;
    if (g->start && g->frames == 1) {
        /* The first picture of the glide also sends the new view to the
         * graphics card. That time must not be cut from the way. */
        const uint64_t now = now_ms();
        if (now > g->drawn + FIRST_MS) g->start += now - g->drawn - FIRST_MS;
    } else if (g->start && g->frames > 1) {
        const uint64_t gap = now_ms() - g->drawn;
        g->start += (uint64_t)M11_Dm1GlidePace_Picture(&s_glide.pace, gap > 10000 ? 10000 : (int)gap);
        /* CSB's own rule is for pictures that cost a whole view each. */
        g->late = g->slow = 0;
    }
    if (s_glide.landing) {
        /* The whole frame comes now, however long it takes. */
        s_glide.landing = 0;
        M11_Render_Dm1GlideShow(NULL);
        return 0;
    }
    if (!g->start || !place_camera(1)) return 0;
    s_glide.landing = !g->start;
    return M11_Render_Dm1GlidePresent();
}

int M11_Dm1ModernGlide_TestAt(int milliseconds)
{
    if (!s_glide.state.start) return 0;
    M11_Dm1ModernGlide_SetClock(s_glide.state.start + (uint64_t)milliseconds);
    s_glide.state.frames = 2;
    s_glide.state.drawn = now_ms();
    return M11_Dm1ModernGlide_Again();
}
