/* The DM2 Modern renderer on a small made-up corridor. No original media. */
#include "dm2_modern_bodies.h"
#include "dm2_modern_scene.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 896, H = 544 };
static uint8_t image[W * H * 4], other[W * H * 4];
static int failures;

static void check(int ok, const char *what)
{
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

static double mean(const uint8_t *rgba, int x, int y, int w, int h, int channel)
{
    double sum = 0;
    for (int row = y; row < y + h; ++row)
        for (int column = x; column < x + w; ++column)
            sum += rgba[(row * W + column) * 4 + channel];
    return sum / (w * h);
}

static void open_square(DM2_ModernScene *scene, int ahead, int side)
{
    scene->cells[ahead + DM2_SCENE_BEHIND][side + DM2_SCENE_ASIDE] = DM2_SCENE_OPEN;
}

/* A room with a pillar and two ways out, seen from one of its squares. */
static void look_at_room(DM2_ModernScene *scene, int x, int y, int direction)
{
    static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
    static const char *const room[8] = {
        "########", "#......#", "#.#..#.#", "#......#", "#...##.#", "#.#....#", "###.####", "########" };
    scene->party_x = x;
    scene->party_y = y;
    scene->direction = direction;
    for (int row = 0; row < DM2_SCENE_ROWS; ++row)
        for (int column = 0; column < DM2_SCENE_COLUMNS; ++column) {
            const int ahead = row - DM2_SCENE_BEHIND, side = column - DM2_SCENE_ASIDE;
            const int right = (direction + 1) & 3;
            const int mx = x + dx[direction] * ahead + dx[right] * side;
            const int my = y + dy[direction] * ahead + dy[right] * side;
            scene->cells[row][column] = mx >= 0 && mx < 8 && my >= 0 && my < 8 &&
                room[my][mx] == '.' ? DM2_SCENE_OPEN : DM2_SCENE_SOLID;
        }
    for (int row = 0; row <= DM2_SCENE_BEHIND; ++row)
        scene->cells[row][DM2_SCENE_ASIDE] = DM2_SCENE_OPEN;
}

/* How far apart two pictures are, on average. */
static double apart(const uint8_t *a, const uint8_t *b)
{
    double sum = 0;
    for (int i = 0; i < W * H * 4; ++i) sum += abs(a[i] - b[i]);
    return sum / (W * H * 3);
}

/* Halfway through a step or a turn the old view gives way to the new one. */
static void check_glide(DM2_ModernScene *scene, int side, int ahead, int turn, const char *what)
{
    static DM2_ModernScene from;
    const int x = 3, y = 3, direction = 1;
    double still;
    look_at_room(scene, x, y, direction);
    from = *scene;
    check(dm2_modern_gl_render(&from, other, W * 4), what);
    /* Direction 1 is east: ahead is +x and right is +y. */
    look_at_room(scene, x + ahead, y + side, (direction + turn) & 3);
    check(dm2_modern_gl_render(scene, image, W * 4), what);
    still = apart(image, other);
    dm2_modern_glide_pose(side, ahead, turn, 0.5f, &from, scene);
    check(dm2_modern_gl_render(&from, other, W * 4), what);
    check(dm2_modern_gl_render(scene, image, W * 4), what);
    if (still < 4 || apart(image, other) > 0.2 * still) {
        fprintf(stderr, "%s: %.2f apart, still %.2f\n", what, apart(image, other), still);
        check(0, what);
    }
    dm2_modern_glide_pose(side, ahead, turn, 1.0f, &from, scene);
    check(!scene->camera[0] && !scene->camera[1] && !scene->camera[2], "the party arrives");
    memset(scene->camera, 0, sizeof(scene->camera));
    memset(scene->start, 0, sizeof(scene->start));
}

int main(int argc, char **argv)
{
    static DM2_ModernScene scene;
    static uint8_t red[16 * 16 * 4];
    DM2_ModernQuad *quad = &scene.quads[0];
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    scene.width = W;
    scene.height = H;
    scene.party_x = 7;
    scene.party_y = 12;
    /* A corridor of three squares that ends in a wall, with a side way. */
    for (int ahead = -DM2_SCENE_BEHIND; ahead <= 2; ++ahead) open_square(&scene, ahead, 0);
    open_square(&scene, 1, 1);
    open_square(&scene, 1, 2);
    for (int i = 0; i < 3; ++i) scene.wall[i] = scene.floor[i] = scene.ceiling[i] = 1.0f;
    scene.light = 1.0f;
    if (argc > 2) scene.style = atoi(argv[2]);
    if (argc > 3) { /* the colors of Skullkeep and of the caves */
        const float a[3] = {1.06f, 1.0f, 0.77f}, b[3] = {1.8f, 0.77f, 0.33f};
        for (int i = 0; i < 3; ++i)
            scene.wall[i] = scene.floor[i] = scene.ceiling[i] = scene.style == 1 ? b[i] : a[i];
        if (scene.style == 2) {
            const float leaf[3] = { 0.75f, 1.15f, 0.55f };
            for (int i = 0; i < 3; ++i) scene.wall[i] = scene.floor[i] = leaf[i];
            scene.sky = 1;
            scene.day = 0.5f;
            scene.top = DM2_SCENE_ROOF;
        }
        scene.light = 0.6f;
        scene.cells[1 + DM2_SCENE_BEHIND][2 + DM2_SCENE_ASIDE] = 0;
        scene.cells[1 + DM2_SCENE_BEHIND][1 + DM2_SCENE_ASIDE] = DM2_SCENE_OPEN | DM2_SCENE_STAIRS | DM2_SCENE_STAIRS_UP | 3 << DM2_SCENE_ENTRANCE_SHIFT;
        scene.cells[1 + DM2_SCENE_BEHIND][DM2_SCENE_ASIDE] |= DM2_SCENE_PIT | DM2_SCENE_HOLE;
    }
    if (!dm2_modern_gl_render(&scene, image, W * 4)) {
        fprintf(stderr, "SKIP: no OpenGL 3.3\n");
        SDL_Quit();
        return 77;
    }
    if (argc > 1) {
        SDL_Surface *s = SDL_CreateSurfaceFrom(W, H, SDL_PIXELFORMAT_RGBA32, image, W * 4);
        SDL_SavePNG(s, argv[1]);
        SDL_DestroySurface(s);
    }
    check(mean(image, 0, 0, W, H, 0) > 20, "the corridor is lit");
    check(mean(image, 0, 0, W, H, 0) > mean(image, 0, 0, W, H, 2), "the light is warm");
    check(mean(image, 0, 200, 60, 200, 0) > mean(image, 420, 130, 60, 60, 0),
          "near walls are brighter than far ones");
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          !memcmp(image, other, sizeof(image)), "a still view is repeated exactly");
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          !memcmp(image, other, sizeof(image)), "a kept view is the same");
    /* A quick picture for a view on its way is a little softer. */
    scene.hurry = 1;
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          memcmp(image, other, sizeof(image)) != 0 && apart(image, other) < 6,
          "a quick picture is nearly the same");
    scene.hurry = 0;
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          !memcmp(image, other, sizeof(image)), "and it leaves nothing behind");
    /* A picture in front of the end wall shows, one behind it does not. */
    for (size_t i = 0; i < sizeof(red); i += 4) { red[i] = 255; red[i + 3] = 255; }
    scene.quad_count = 1;
    *quad = (DM2_ModernQuad){ .x = 100, .y = 30, .w = 24, .h = 24, .z = 1.5f,
        .key = 1, .rgba = red, .texture_w = 16, .texture_h = 16 };
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          mean(other, 420, 140, 60, 50, 0) > 250 &&
          mean(other, 420, 140, 60, 50, 1) < 2, "a near picture is visible");
    quad->z = 3.5f;
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          !memcmp(image, other, sizeof(image)), "a wall hides what is behind it");
    /* A solid door is wider than its picture on the side that faces the eye. */
    quad->x = 150; quad->y = 45; quad->z = 0.8f;
    check(dm2_modern_gl_render(&scene, other, W * 4), "a flat picture");
    memcpy(image, other, sizeof(image));
    quad->thick = 0.2f;
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          mean(other, 590, 184, 8, 80, 1) < mean(image, 590, 184, 8, 80, 1),
          "the edge of a door shows");
    /* An alcove changes the end wall, and only there. */
    scene.quad_count = 0;
    check(dm2_modern_gl_render(&scene, image, W * 4), "a plain end wall");
    scene.niche_count = 1;
    scene.niches[0] = (DM2_ModernNiche){ 2 + DM2_SCENE_BEHIND, DM2_SCENE_ASIDE, 0, 0,
                                         0.28f, -0.33f, 0.016f };
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          memcmp(image, other, sizeof(image)) != 0, "an alcove is carved");
    check(!memcmp(image, other, 80 * W * 4), "the roof is as before");
    /* Furniture, flames, a creature and an item, each alone. */
    scene.niche_count = 0;
    scene.fixture_count = 1;
    scene.fixtures[0] = (DM2_ModernFixture){ 25, 0, 0, 1.0f };
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          memcmp(image, other, sizeof(image)) != 0, "a table stands");
    check(!memcmp(image, other, 80 * W * 4), "the table is below the roof");
    /* Everything built on a wall, on each of the three walls in view. */
    for (int i = 0; i < 83; ++i) {
        /* The numbers of dm2_modern_wall_fixture_known, without the hatches
         * and what stands inside a hole. */
        static const int types[83] = {
            4, 5, 6, 7, 8, 9, 10, 11, 12, 15, 25, 26, 27, 28, 30, 31, 33, 35, 36,
            37, 41, 42, 44, 45, 46, 48, 51, 53, 54, 55, 56, 58, 59, 60, 61, 62,
            63, 64, 65, 67, 69, 70, 71, 73, 74, 75, 76, 77, 78, 80, 81, 82, 84, 85,
            86, 87, 89, 90, 91, 94, 95, 97, 99, 100, 104, 111, 112, 113, 115,
            116, 117, 118, 119, 120, 122, 123, 124, 126, 127, 128, 129, 131, 132 };
        const int type = types[i];
        for (int wall = 1; wall <= 3; ++wall) {
            scene.fixtures[0] = (DM2_ModernFixture){ type, 0,
                wall == 1 ? 0.0f : wall == 2 ? 0.5f : -0.5f, wall == 1 ? 2.5f : 2.0f, wall, 0 };
            /* These are gone in their first state, when somebody took them. */
            scene.fixtures[0].state = type == 69 || type == 70 || type == 126;
            if (!dm2_modern_gl_render(&scene, other, W * 4) ||
                !memcmp(image, other, sizeof(image))) {
                fprintf(stderr, "wall fixture %d on wall %d\n", type, wall);
                check(0, "a wall fixture is visible");
            }
        }
    }
    /* Their states look different. */
    for (int i = 0; i < 29; ++i) {
        static const int types[29] = { 5, 9, 11, 25, 26, 29, 30, 31, 41, 43, 45, 46, 48, 54, 65, 69, 70,
            81, 82, 85, 94, 112, 113, 118, 119, 120, 121, 122, 126 };
        static uint8_t first[W * H * 4];
        scene.fixtures[0] = (DM2_ModernFixture){ types[i], 0, 0.0f, 2.5f, 1, 0 };
        if (!dm2_modern_gl_render(&scene, first, W * 4)) check(0, "a state is drawn");
        scene.fixtures[0].state = 1;
        if (!dm2_modern_gl_render(&scene, other, W * 4) || !memcmp(first, other, sizeof(first))) {
            fprintf(stderr, "wall fixture %d\n", types[i]);
            check(0, "the states of a wall fixture differ");
        }
    }
    /* What stands free in a square, and the pictures on its floor that do. */
    for (int i = 0; i < 26 + 20; ++i) {
        static const int types[26 + 20] = {
            17, 26, 27, 41, 42, 43, 46, 47, 48, 49, 50, 51, 52, 53, 58, 61, 62, 63, 69, 70, 71,
            76, 81, 84, 87, 25,
            1, 2, 5, 6, 7, 8, 14, 15, 23, 26, 27, 28, 29, 31, 32, 50, 54, 55, 58, 62 };
        scene.fixtures[0] = (DM2_ModernFixture){ types[i], 0, 0, 1.0f, i < 26 ? 0 : 5, 0 };
        if (!dm2_modern_gl_render(&scene, other, W * 4) || !memcmp(image, other, sizeof(image))) {
            fprintf(stderr, "%s %d\n", i < 26 ? "standing thing" : "floor thing", types[i]);
            check(0, "a thing in the middle of a square is visible");
        }
    }
    /* Hatches open the roof or the floor beside their wall. */
    scene.fixtures[0] = (DM2_ModernFixture){ 121, 0, 0, 2.5f, 1, 0 };
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          memcmp(image, other, 250 * W * 4) != 0, "a hatch opens the roof");
    check(!memcmp(image + 400 * W * 4, other + 400 * W * 4, 100 * W * 4), "and not the floor");
    /* A torch stands out from its wall into the way. */
    scene.fixtures[0] = (DM2_ModernFixture){ 25, 0, 0.5f, 2.0f, 2, 0 };
    check(dm2_modern_gl_render(&scene, other, W * 4), "a torch on the right");
    {
        const int edge = (int)(4 * (DM2_SCENE_CENTER_X +
                                    0.5f * DM2_SCENE_FOCAL / (2.0f + DM2_SCENE_EYE)));
        int inside = 0;
        for (int row = 0; row < H; ++row)
            for (int x = 0; x < edge - 6; ++x)
                inside += memcmp(image + (row * W + x) * 4, other + (row * W + x) * 4, 4) != 0;
        check(inside > 20, "the torch stands out from the wall");
    }
    scene.fixture_count = 0;
    scene.quad_count = 1;
    *quad = (DM2_ModernQuad){ .x = 100, .y = 40, .w = 24, .h = 40, .z = 1.0f,
                              .effect = 1, .relight = 1 };
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          mean(other, 400, 160, 96, 160, 0) > mean(image, 400, 160, 96, 160, 0) + 5,
          "flames shine");
    for (int effect = 4; effect <= 7; ++effect) {
        quad->effect = effect;
        check(dm2_modern_gl_render(&scene, other, W * 4) &&
              mean(other, 400, 160, 96, 160, effect == 4 ? 0 : effect == 6 ? 1 : 2) >
              mean(image, 400, 160, 96, 160, effect == 4 ? 0 : effect == 6 ? 1 : 2) + 5,
              "a spell shines in its color");
    }
    scene.quad_count = 0;
    /* A green lamp in the way lights the wall, but not from behind it. */
    scene.lamp_count = 1;
    scene.lamps[0][1] = 0.0f; scene.lamps[0][2] = 1.8f; scene.lamps[0][3] = 1.0f;
    scene.lamp_tones[0][1] = 1.0f;
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          mean(other, 360, 100, 160, 100, 1) > mean(image, 360, 100, 160, 100, 1) + 5,
          "a lamp lights the wall");
    scene.lamps[0][2] = 3.6f;
    check(dm2_modern_gl_render(&scene, other, W * 4) &&
          fabs(mean(other, 360, 100, 160, 100, 1) - mean(image, 360, 100, 160, 100, 1)) < 0.5,
          "no light comes through the wall");
    scene.lamp_count = 0;
    {
        static DM2_ModernBody creature = { .model = 10, .z = 1, .y = -DM2_SCENE_GROUND,
            .turn = 3.14159f, .size = 1, .tint = { 1, 1, 1 } };
        static DM2_ModernBody sword = { .kind = 1, .item = 5, .subtype = 5, .graphic = 511,
            .z = 0.5f, .y = -DM2_SCENE_GROUND, .size = 1, .width = 82, .tint = { 1, 1, 1 } };
        static DM2_ModernMeshVertex mesh[200000];
        const DM2_ModernBody nobody = { .model = 63, .size = 1 };
        const DM2_ModernBody nothing = { .kind = 1, .item = 5, .subtype = 5, .graphic = 9999 };
        float low = 9, high = -9, mirrored;
        int count;
        check(!dm2_modern_body_known(&nobody) && !dm2_modern_body_known(&nothing),
              "bodies without a model are refused");
        check(dm2_modern_body_known(&sword), "the sword has a model");
        count = dm2_modern_body_build(&sword, mesh, 200000);
        for (int i = 0; i < count; ++i) {
            if (mesh[i].at[0] < low) low = mesh[i].at[0];
            if (mesh[i].at[0] > high) high = mesh[i].at[0];
        }
        check(count > 0 && high - low > 0.64f && high - low < 0.67f,
              "an item is as wide as its picture");
        mirrored = mesh[0].at[0];
        sword.width = -82;
        check(dm2_modern_body_build(&sword, mesh, 200000) == count &&
              mesh[0].at[0] + mirrored < 0.001f && mesh[0].at[0] + mirrored > -0.001f,
              "an item can be mirrored");
        check(!dm2_modern_body_build(&sword, mesh, 3), "a short buffer is refused");
        scene.body_count = 1;
        scene.bodies[0] = sword;
        check(dm2_modern_gl_render(&scene, other, W * 4) &&
              memcmp(image, other, sizeof(image)) != 0, "an item is drawn");
        if (dm2_modern_item_maps(&sword)) {
            /* Its fine surface is read on another thread, or at once. */
            const int graphic = dm2_modern_item_maps(&sword);
            const uint8_t *pages = NULL;
            static uint8_t fine[W * H * 4];
            check(graphic == 511, "the maps belong to the sword");
            for (int i = 0; i < 1000 && !pages; ++i) {
                pages = dm2_modern_item_skin(graphic, 0);
                if (!pages) SDL_Delay(5);
            }
            check(pages != NULL, "another thread reads the maps");
            dm2_modern_item_drop_skin(graphic);
            check(dm2_modern_item_skin(graphic, 1) != NULL, "they can be read at once");
            dm2_modern_item_drop_skin(graphic);
            scene.wait = 1;
            check(dm2_modern_gl_render(&scene, fine, W * 4) &&
                  memcmp(fine, other, sizeof(fine)) != 0, "the maps are drawn");
            scene.wait = 0;
        }
        check(dm2_modern_body_known(&creature), "the Mummy has a model");
        scene.bodies[0] = creature;
        check(dm2_modern_gl_render(&scene, other, W * 4) &&
              memcmp(image, other, sizeof(image)) != 0, "a creature is drawn");
        scene.bodies[0].phase = 1.5f;
        check(dm2_modern_gl_render(&scene, image, W * 4) &&
              memcmp(image, other, sizeof(image)) != 0, "it moves");
        scene.bodies[0].z = 4.0f;
        scene.body_count = 1;
        check(dm2_modern_gl_render(&scene, other, W * 4), "a hidden creature");
        scene.body_count = 0;
        check(dm2_modern_gl_render(&scene, image, W * 4) &&
              !memcmp(image, other, sizeof(image)), "a wall hides a creature");
        {
            /* DM2's own creatures and items. */
            static const uint8_t own[] = { 100, 109, 113, 114, 115, 118, 123, 128, 129,
                131, 134, 144, 156, 166, 167, 168, 182, 201, 202, 203, 204, 206 };
            int drawn = 0;
            /* More of them than there is room for on the graphics card. */
            for (size_t i = 0; i <= sizeof(own); ++i) {
                creature.model = own[i % sizeof(own)];
                creature.size = creature.model > 200 ? 70.0f : 1.0f;
                if (!dm2_modern_body_known(&creature)) {
                    fprintf(stderr, "no model %d\n", creature.model);
                    continue;
                }
                scene.body_count = 1;
                scene.bodies[0] = creature;
                drawn += dm2_modern_gl_render(&scene, other, W * 4) &&
                    memcmp(image, other, sizeof(image)) != 0;
            }
            scene.body_count = 0;
            check(drawn == (int)sizeof(own) + 1, "DM2's own bodies are drawn");
            /* The items that are built, more than the cache holds. */
            int crafts = 0;
            drawn = 0;
            for (int item = 16; item <= 21; ++item)
                for (int type = 0; type < 256; ++type) {
                    scene.bodies[0] = (DM2_ModernBody){ .kind = 2, .item = item,
                        .subtype = type, .y = -0.5f, .size = 20, .width = type & 1 ? -50 : 50,
                        .z = 0.2f, .tint = { 1, 1, 1 } };
                    if (!dm2_modern_body_known(&scene.bodies[0])) continue;
                    ++crafts;
                    scene.body_count = 1;
                    if (dm2_modern_gl_render(&scene, other, W * 4) &&
                        memcmp(image, other, sizeof(image)) != 0) ++drawn;
                    else fprintf(stderr, "nothing for item %d/%d\n", item, type);
                    scene.body_count = 0;
                }
            check(crafts == 85 && drawn == crafts, "the crafted items are drawn");
            check(dm2_modern_gl_render(&scene, other, W * 4) &&
                  !memcmp(image, other, sizeof(image)), "and are gone again");
        }
    }
    {
        static DM2_ModernScene room;
        for (int i = 0; i < 3; ++i) room.wall[i] = room.floor[i] = room.ceiling[i] = 1.0f;
        room.width = W;
        room.height = H;
        room.light = 1.0f;
        room.top = DM2_SCENE_ROOF;
        check_glide(&room, 0, 1, 0, "a step ahead");
        check_glide(&room, 1, 0, 0, "a step to the right");
        check_glide(&room, 0, 0, 1, "a turn to the right");
        check_glide(&room, 0, 0, -1, "a turn to the left");
        check_glide(&room, 0, -1, 0, "a step back");
        /* A fall of rock looks different while it falls, stands and breaks. */
        look_at_room(&room, 3, 3, 1);
        room.fixture_count = 1;
        room.fixtures[0] = (DM2_ModernFixture){ .type = 24, .z = 1.0f };
        for (int i = 0; i < 4; ++i) {
            static const float states[4] = { 0x2a, 0x12, 0x8a, 0x32 };
            room.fixtures[0].out = states[i];
            check(dm2_modern_gl_render(&room, image, W * 4), "a fall of rock");
            check(i == 0 || apart(image, other) > 0.05, "the rock has moved");
            memcpy(other, image, sizeof(image));
        }
        room.fixture_count = 0;
        /* A whirlwind and living fire. */
        room.quad_count = 1;
        for (int effect = 9; effect <= 11; ++effect) {
            room.quads[0] = (DM2_ModernQuad){ .x = 67, .y = 25, .w = 89, .h = 80,
                .z = 0.8f, .relight = 1.0f, .effect = effect };
            check(dm2_modern_gl_render(&room, image, W * 4) && apart(image, other) > 0.05,
                  "wind and fire");
            memcpy(other, image, sizeof(image));
        }
        room.quad_count = 0;
    }
    /* Rain, and the parapet of the battlements. */
    {
        const float roof = scene.top;
        const int covered = scene.sky;
        scene.sky = 1;
        scene.day = 1;
        check(dm2_modern_gl_render(&scene, image, W * 4), "an open sky");
        scene.rain = 4;
        check(dm2_modern_gl_render(&scene, other, W * 4) &&
              memcmp(image, other, sizeof(image)) != 0, "rain falls");
        scene.seconds += 0.1f;
        check(dm2_modern_gl_render(&scene, image, W * 4) &&
              memcmp(image, other, sizeof(image)) != 0, "rain moves");
        scene.rain = 0;
        scene.top = -0.012f;
        check(dm2_modern_gl_render(&scene, image, W * 4), "battlements");
        scene.top = roof;
        scene.sky = covered;
        scene.seconds -= 0.1f;
    }
    /* The sides of a wide window continue the view without a step. */
    {
        enum { SW = 712 * 4, SH = 200 * 4 };
        uint8_t *sides = malloc((size_t)SW * SH * 4u);
        double step = 0, grain = 0;
        if (!sides) return 1;
        scene.reach = 404;
        open_square(&scene, 0, -1);
        open_square(&scene, 1, -1);
        open_square(&scene, 1, -2);
        scene.quad_count = 1;
        *quad = (DM2_ModernQuad){ .x = -30, .y = 40, .w = 24, .h = 24, .z = 1.0f,
            .key = 1, .rgba = red, .texture_w = 16, .texture_h = 16 };
        check(dm2_modern_gl_render(&scene, image, W * 4), "the view of a wide scene");
        scene.width = SW;
        scene.height = SH;
        scene.frame[0] = -196; scene.frame[1] = -40;
        scene.frame[2] = 712; scene.frame[3] = 200;
        scene.gap[1] = 320;
        check(dm2_modern_gl_render(&scene, sides, SW * 4), "the sides");
        for (int row = 0; row < H; ++row)
            for (int c = 0; c < 3; ++c) {
                const int out = sides[((row + 160) * SW + 196 * 4 - 1) * 4 + c];
                step += abs(out - image[row * W * 4 + c]);
                grain += abs(image[row * W * 4 + 4 + c] - image[row * W * 4 + c]);
            }
        /* No larger than between two columns of the view itself. */
        check(step < grain * 1.5 + H, "the left side meets the view");
        check(sides[((160 + 200) * SW + (196 - 18) * 4) * 4] > 250,
              "a picture beside the view is visible");
        check(!sides[(400 * SW + 1000) * 4], "the page is left out");
        check(sides[(700 * SW + 2400) * 4] > 5, "the right side is drawn");
        /* The same picture, painted for an eye one square to the left. */
        quad->x += 290.0f / 1.8125f;
        quad->lies = DM2_QUAD_FLOOR;
        quad->aside = -1;
        quad->y = 80;
        quad->z = 0.985f;
        check(dm2_modern_gl_render(&scene, sides, SW * 4), "a picture on the floor");
        quad->lies = DM2_QUAD_WALL;
        quad->plane = -1.5f;
        check(dm2_modern_gl_render(&scene, sides, SW * 4), "a picture on a side wall");
        free(sides);
    }
    dm2_modern_gl_close();
    SDL_Quit();
    if (!failures) puts("DM2 Modern renderer: ok");
    return failures != 0;
}
