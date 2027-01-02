#include "m11_dm1_modern_glide.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static uint8_t map[M11_DM1_GLIDE_GRID][M11_DM1_GLIDE_GRID];
static M11_Dm1GlideMesh mesh;
static M11_Dm1GlideThings things;
static uint8_t covered[M11_DM1_GLIDE_BOTTOM - M11_DM1_GLIDE_TOP]
                      [M11_DM1_GLIDE_RIGHT - M11_DM1_GLIDE_LEFT];

/* A hall with side passages: open along row 10 and column 10. */
static void make_map(void)
{
    memset(map, M11_DM1_GLIDE_SOLID, sizeof(map));
    for (int i = 3; i < 20; ++i) map[10][i] = map[i][10] = M11_DM1_GLIDE_OPEN;
    map[10][14] = M11_DM1_GLIDE_DOOR_Z;
}

static M11_Dm1GlideWay way_at(M11_Dm1GlidePlace from, M11_Dm1GlidePlace to, float done, int bands)
{
    M11_Dm1GlideWay way;
    memset(&way, 0, sizeof(way));
    way.square = (const uint8_t (*)[M11_DM1_GLIDE_GRID])map;
    way.from = from;
    way.to = to;
    way.done = done;
    way.old_side = way.new_side = 1;
    way.bands = bands;
    return way;
}

/* Every pixel of the area gets a whole picture, and nothing leaves the pictures. */
static int whole(int bands)
{
    memset(covered, 0, sizeof(covered));
    for (int l = 0; l < M11_DM1_GLIDE_OLD_THINGS; ++l)
        for (int q = 0; q < mesh.list[l].quads; ++q) {
            const M11_Dm1GlideVertex *v = &mesh.list[l].vertex[4 * q];
            const int side = l == M11_DM1_GLIDE_OLD_SIDE || l == M11_DM1_GLIDE_NEW_SIDE;
            float alpha = 1.0f;
            for (int c = 0; c < 4; ++c) {
                CHECK(isfinite(v[c].u) && isfinite(v[c].v) && isfinite(v[c].light));
                CHECK(v[c].light >= 0.0f && v[c].light <= 1.8f);
                CHECK(v[c].u >= (side ? M11_DM1_GLIDE_LEFT : 0) &&
                      v[c].u <= (side ? M11_DM1_GLIDE_RIGHT : 224));
                CHECK(v[c].v >= (side ? M11_DM1_GLIDE_TOP : 0) &&
                      v[c].v <= (side ? M11_DM1_GLIDE_BOTTOM : 136));
                alpha = fminf(alpha, v[c].alpha);
            }
            /* The old picture lies under the new one. */
            if (alpha < 1.0f) continue;
            for (float y = ceilf(v[0].y - 0.5f) + 0.5f; y < v[3].y; y += 1.0f)
                for (float x = ceilf(v[0].x - 0.5f) + 0.5f; x < v[3].x; x += 1.0f)
                    if (x > M11_DM1_GLIDE_LEFT && x < M11_DM1_GLIDE_RIGHT &&
                        y > M11_DM1_GLIDE_TOP && y < M11_DM1_GLIDE_BOTTOM)
                        covered[(int)(y - M11_DM1_GLIDE_TOP)][(int)(x - M11_DM1_GLIDE_LEFT)] = 1;
        }
    const int left = bands ? -bands : 0, right = bands ? 320 + bands : 224;
    const int top = bands ? M11_DM1_GLIDE_TOP : 0, foot = bands ? M11_DM1_GLIDE_BOTTOM : 136;
    for (int y = top; y < foot; ++y)
        for (int x = left; x < right; ++x) {
            if (bands && x >= 0 && x < 320 && !(x < 224 && y >= 0 && y < 136)) continue;
            CHECK(covered[y - M11_DM1_GLIDE_TOP][x - M11_DM1_GLIDE_LEFT]);
        }
    return 0;
}

/* At either end the picture is the still one, pixel on pixel. */
static int still(int late)
{
    int seen = 0;
    const int list = late ? M11_DM1_GLIDE_NEW_VIEW : M11_DM1_GLIDE_OLD_VIEW;
    for (int q = 0; q < mesh.list[list].quads; ++q)
        for (int c = 0; c < 4; ++c) {
            const M11_Dm1GlideVertex *v = &mesh.list[list].vertex[4 * q + c];
            if (v->x < 1 || v->x > 223 || v->y < 1 || v->y > 135) continue;
            if (late && v->alpha < 1.0f) continue;
            /* Stone borrowed from the next squares is darker. */
            if (fabsf(v->light - 1.0f) > 0.001f) continue;
            CHECK(fabsf(v->u - v->x) < 0.05f && fabsf(v->v - v->y) < 0.05f);
            ++seen;
        }
    CHECK(seen > 4000);
    /* Nothing of the new picture is mixed with the other one on arrival. */
    if (late) for (int l = M11_DM1_GLIDE_NEW_VIEW; l <= M11_DM1_GLIDE_NEW_SIDE; ++l)
        for (int q = 0; q < mesh.list[l].quads * 4; ++q) {
            const M11_Dm1GlideVertex *v = &mesh.list[l].vertex[q];
            if (v->u > M11_DM1_GLIDE_LEFT + 1 && v->u < M11_DM1_GLIDE_RIGHT - 1 &&
                v->v > M11_DM1_GLIDE_TOP + 1 && v->v < M11_DM1_GLIDE_BOTTOM - 1 &&
                (l == M11_DM1_GLIDE_NEW_SIDE || (v->u > 1 && v->u < 223 && v->v > 1 && v->v < 135)))
                CHECK(v->alpha > 0.99f);
        }
    return 0;
}

/* One creature, 12 by 20 pixels, two squares ahead. It must keep its shape. */
static int creature(void)
{
    const int w = M11_DM1_GLIDE_RIGHT - M11_DM1_GLIDE_LEFT;
    const int h = M11_DM1_GLIDE_BOTTOM - M11_DM1_GLIDE_TOP;
    uint8_t *depth = (uint8_t *)calloc((size_t)w * h, 1);
    CHECK(depth);
    for (int y = 70; y < 90; ++y)
        for (int x = 106; x < 118; ++x)
            depth[(size_t)(y - M11_DM1_GLIDE_TOP) * w + (x - M11_DM1_GLIDE_LEFT)] = 53;
    CHECK(M11_Dm1ModernGlide_ReadThings(&things, depth, 1) > 0);
    free(depth);
    M11_Dm1GlideWay way = way_at((M11_Dm1GlidePlace){8, 10, 1}, (M11_Dm1GlidePlace){9, 10, 1},
                                 0.3f, 0);
    way.old_things = &things;
    CHECK(M11_Dm1ModernGlide_Build(&way, &mesh));
    const M11_Dm1GlideList *cards = &mesh.list[M11_DM1_GLIDE_OLD_THINGS];
    CHECK(cards->quads > 0);
    float left = 1e9f, right = -1e9f, top = 1e9f, foot = -1e9f;
    for (int i = 0; i < 4 * cards->quads; ++i) {
        left = fminf(left, cards->vertex[i].x);
        right = fmaxf(right, cards->vertex[i].x);
        top = fminf(top, cards->vertex[i].y);
        foot = fmaxf(foot, cards->vertex[i].y);
    }
    /* 53 sixteenths ahead, 0.3 of a square nearer. */
    const float larger = 53.0f / (53.0f - 0.3f * 16.0f);
    CHECK(fabsf((right - left) / 12.0f - larger) < 0.25f);
    CHECK(fabsf((foot - top) / 20.0f - larger) < 0.25f);
    CHECK(whole(0) == 0);
    return 0;
}

static int read_box(M11_Dm1GlideThings *out, int left, int right, int code)
{
    const int w = M11_DM1_GLIDE_RIGHT - M11_DM1_GLIDE_LEFT;
    const int h = M11_DM1_GLIDE_BOTTOM - M11_DM1_GLIDE_TOP;
    uint8_t *depth = (uint8_t *)calloc((size_t)w * h, 1);
    if (!depth) return 0;
    for (int y = 60; y < 90; ++y)
        for (int x = left; x < right; ++x)
            depth[(size_t)(y - M11_DM1_GLIDE_TOP) * w + (x - M11_DM1_GLIDE_LEFT)] = (uint8_t)code;
    const int parts = M11_Dm1ModernGlide_ReadThings(out, depth, 1);
    free(depth);
    return parts;
}

/* A step to the left moves a creature out over the right edge. The old
 * picture has all of it, so it shows it to the end. */
static int whole_at_the_edge(void)
{
    static M11_Dm1GlideThings left;
    CHECK(read_box(&things, 400, 440, 53) && read_box(&left, 488, 516, 53));
    memset(map, M11_DM1_GLIDE_OPEN, sizeof(map));
    M11_Dm1GlideWay way = way_at((M11_Dm1GlidePlace){9, 10, 1}, (M11_Dm1GlidePlace){9, 9, 1},
                                 0.8f, 196);
    way.old_things = &things;
    way.new_things = &left;
    CHECK(M11_Dm1ModernGlide_Build(&way, &mesh));
    CHECK(mesh.list[M11_DM1_GLIDE_OLD_THINGS].quads > 0);
    CHECK(!mesh.list[M11_DM1_GLIDE_NEW_THINGS].quads);
    /* Both whole: the new picture takes over. */
    CHECK(read_box(&things, 200, 240, 53) && read_box(&left, 288, 328, 53));
    CHECK(M11_Dm1ModernGlide_Build(&way, &mesh));
    CHECK(!mesh.list[M11_DM1_GLIDE_OLD_THINGS].quads);
    CHECK(mesh.list[M11_DM1_GLIDE_NEW_THINGS].quads > 0);
    /* Two of a group at different depths move as one. */
    CHECK(read_box(&left, 100, 120, 49) && left.part[0].depth == 53);
    free(left.part);
    return 0;
}

static int state(void)
{
    static M11_GameViewState view;
    M11_Dm1ModernGlide_Stop();
    M11_Dm1ModernGlide_SetClock(0);
    view.world.party.mapX = 8;
    view.world.party.mapY = 10;
    /* Without a clock, as in scripts, nothing glides or asks for a picture. */
    M11_Dm1ModernGlide_Begin(&view);
    view.world.party.mapX = 9;
    M11_Dm1ModernGlide_Begin(&view);
    CHECK(!M11_Dm1ModernGlide_Gliding() && !M11_Dm1ModernGlide_WantsSide());
    CHECK(!M11_Dm1ModernGlide_Again());
    /* With one, the side picture is wanted from the second frame. No map is
     * loaded here, so the step itself stays a jump. */
    M11_Dm1ModernGlide_SetClock(1000);
    M11_Dm1ModernGlide_Begin(&view);
    CHECK(M11_Dm1ModernGlide_WantsSide() && !M11_Dm1ModernGlide_Gliding());
    view.world.party.mapX = 8;
    M11_Dm1ModernGlide_Begin(&view);
    CHECK(!M11_Dm1ModernGlide_Gliding());
    /* A game tick's frame only waits for a glide that is under way. */
    CHECK(!M11_Dm1ModernGlide_KeepsFrame(&view));
    M11_Dm1ModernGlide_Stop();
    CHECK(!M11_Dm1ModernGlide_WantsSide());
    return 0;
}

static int pace(void)
{
    M11_Dm1GlidePace p = {0};
    /* Even pictures take nothing from the way. */
    for (int i = 0; i < 9; ++i) CHECK(!M11_Dm1GlidePace_Picture(&p, 16));
    CHECK(!M11_Dm1GlidePace_End(&p));
    /* One late picture in each of many glides: the way waits, and goes on. */
    for (int glide = 0; glide < 30; ++glide) {
        CHECK(M11_Dm1GlidePace_Picture(&p, 100) == 67);
        for (int i = 0; i < 4; ++i) CHECK(!M11_Dm1GlidePace_Picture(&p, 20));
        CHECK(!M11_Dm1GlidePace_End(&p));
    }
    /* It waits 120 ms at most, and two slow glides in a row are enough. */
    CHECK(M11_Dm1GlidePace_Picture(&p, 100) == 67 && M11_Dm1GlidePace_Picture(&p, 500) == 53);
    CHECK(!M11_Dm1GlidePace_Picture(&p, 500) && !M11_Dm1GlidePace_End(&p));
    CHECK(!M11_Dm1GlidePace_End(&p)); /* A jump in between says nothing. */
    CHECK(M11_Dm1GlidePace_Picture(&p, 90) && M11_Dm1GlidePace_End(&p));
    CHECK(M11_Dm1GlidePace_Picture(&p, 90) && !M11_Dm1GlidePace_End(&p));
    return 0;
}

int main(void)
{
    /* Ahead, back, to each side, and a turn to each side. */
    static const M11_Dm1GlidePlace from = {9, 10, 1}, to[6] = {
        {10, 10, 1}, {8, 10, 1}, {9, 11, 1}, {9, 9, 1}, {9, 10, 2}, {9, 10, 0}};
    for (int i = 0; i < 6; ++i)
        for (int bands = 0; bands <= 196; bands += 196) {
            make_map();
            map[to[i].y][to[i].x] = M11_DM1_GLIDE_OPEN;
            for (int step = 0; step <= 10; ++step) {
                const M11_Dm1GlideWay way = way_at(from, to[i], (float)step / 10.0f, bands);
                CHECK(M11_Dm1ModernGlide_Build(&way, &mesh));
                if (whole(bands) || (!(step % 10) && still(step == 10))) {
                    fprintf(stderr, "way %d step %d bands %d\n", i, step, bands);
                    return 1;
                }
            }
        }
    make_map();
    if (creature() || whole_at_the_edge() || state() || pace()) return 1;
    M11_Dm1ModernGlide_FreeMesh(&mesh);
    free(things.part);
    puts("dm1 modern glide: ok");
    return 0;
}
