/* Jointed bodies in the FM Towns Modern scene, without original media. */
#include "csb_v22_gl_sculpt.h"
#include "dm1_modern_creature_skin.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "line %d, creature %d: %s\n", __LINE__, type, #x); return 1; } } while (0)

static float corners[2][DM1_MODERN_SCULPT_MAX_INDICES * 8u];

int main(void)
{
    int type = -1, bodies = 0;
    static const int replaced[] = {1, 3, 4, 14, 15, 16, 17, 22}, shapeless[] = {8, 11, 19};
    CHECK(csb_v22_sculpt_file(-1) < 0 && csb_v22_sculpt_file(27) < 0);
    /* DM1's version of a replaced creature must never appear. */
    for (int i = 0; i < 8; ++i)
        CHECK(csb_v22_sculpt_file(replaced[i]) == 40 + replaced[i]);
    for (int i = 0; i < 3; ++i) CHECK(csb_v22_sculpt_file(shapeless[i]) < 0);

    for (type = 0; type < 27; ++type) {
        CSB_V22_Sculpt sculpt = {0};
        const int file = csb_v22_sculpt_file(type);
        if (!csb_v22_sculpt_load(&sculpt, type)) {
            /* A shared body ships with DM1. The others keep the older mesh. */
            CHECK(file < 0 || file >= 40);
            CHECK(!csb_v22_sculpt_load(&sculpt, type) && !sculpt.color);
            continue;
        }
        ++bodies;
        const size_t count = sculpt.body.indexCount, floats = count * 8u;
        int cut = 0;
        for (size_t i = 3; i < DM1_MODERN_SKIN_BYTES; i += 4)
            if (sculpt.color[i] && sculpt.color[i] < 128) cut = 1;
        CHECK(!cut);
        for (int delta = 0; delta < 4; ++delta)
            for (int packed = 0; packed < 2; ++packed) {
                CSB_V22_SculptPlace place = {0};
                float low[3] = {9, 9, 9}, high[3] = {-9, -9, -9};
                place.square_x = -1.0f;
                place.square_z = -2.0f;
                place.x = place.square_x + (packed ? 0.25f : 0.0f);
                place.z = place.square_z + (packed ? -0.25f : 0.0f);
                place.delta = delta;
                place.packed = packed;
                CHECK(csb_v22_sculpt_build(&sculpt, &place, 0.0f, 0.0f, corners[0], floats));
                CHECK(!csb_v22_sculpt_build(&sculpt, &place, 0.0f, 0.0f, corners[1], floats - 1));
                for (size_t i = 0; i < count; ++i) {
                    const float *v = corners[0] + i * 8u;
                    const float n = v[5] * v[5] + v[6] * v[6] + v[7] * v[7];
                    CHECK(isfinite(n) && fabsf(n - 1.0f) < 0.01f);
                    for (int c = 0; c < 3; ++c) {
                        low[c] = fminf(low[c], v[c]);
                        high[c] = fmaxf(high[c], v[c]);
                    }
                }
                CHECK(low[1] > -0.03f && high[1] < 0.98f);
                /* The head stays on this side of the wall it faces. */
                if (delta == 2) CHECK(high[2] < place.square_z + 0.5f);
                if (delta == 0) CHECK(low[2] > place.square_z - 0.5f);
                if (delta == 3) CHECK(high[0] < place.square_x + 0.5f);
                if (delta == 1) CHECK(low[0] > place.square_x - 0.5f);
            }
        /* A raised weapon stays below the ceiling through the whole blow. */
        for (int step = 0; step <= 12; ++step) {
            CSB_V22_SculptPlace place = {0};
            float high = -9.0f;
            place.delta = 2;
            CHECK(csb_v22_sculpt_build(&sculpt, &place, 0.0f, (float)step / 12.0f,
                                       corners[0], floats));
            for (size_t i = 0; i < count; ++i)
                high = fmaxf(high, corners[0][i * 8u + 1u]);
            CHECK(high < 0.98f);
        }
        /* A quarter turn moves +z to +x, seen from the party. */
        {
            CSB_V22_SculptPlace front = {0}, right = {0};
            front.delta = 2;
            right.delta = 3;
            CHECK(csb_v22_sculpt_build(&sculpt, &front, 1.0f, 0.0f, corners[0], floats));
            CHECK(csb_v22_sculpt_build(&sculpt, &right, 1.0f, 0.0f, corners[1], floats));
            CHECK(fabsf(corners[0][7] - corners[1][5]) < 0.5f);
            CHECK(csb_v22_sculpt_build(&sculpt, &front, 1.0f, 1.0f, corners[1], floats));
            CHECK(memcmp(corners[0], corners[1], floats * sizeof(float)) != 0);
        }
        csb_v22_sculpt_free(&sculpt);
        CHECK(!sculpt.color && !sculpt.tried);
    }
    type = -1;
    CHECK(bodies == 24);

    /* Without a clock the tick alone decides the pose. */
    CHECK(csb_v22_sculpt_phase(3, 7) == csb_v22_sculpt_phase(32, 7));
    CHECK(csb_v22_sculpt_phase(3, 7) != csb_v22_sculpt_phase(4, 7));
    CHECK(!csb_v22_sculpt_moving());
    CHECK(csb_v22_sculpt_strike(5, 1) == 1.0f && csb_v22_sculpt_strike(5, 0) == 0.0f);
    csb_v22_sculpt_set_clock(1000);
    CHECK(csb_v22_sculpt_strike(5, 1) == 0.0f);
    csb_v22_sculpt_set_clock(1125);
    CHECK(fabsf(csb_v22_sculpt_strike(5, 1) - 0.5f) < 0.01f);
    csb_v22_sculpt_set_clock(1500);
    CHECK(csb_v22_sculpt_strike(5, 1) == 1.0f);
    csb_v22_sculpt_set_clock(1675);
    CHECK(fabsf(csb_v22_sculpt_strike(5, 0) - 0.5f) < 0.01f);
    CHECK(csb_v22_sculpt_phase(3, 7) == csb_v22_sculpt_phase(9, 7));
    CHECK(csb_v22_sculpt_moving());
    csb_v22_sculpt_begin_scene();
    CHECK(!csb_v22_sculpt_moving());
    /* A fountain in the view asks for new frames. Its clock turns at 20 pi. */
    CHECK(fabsf(csb_v22_sculpt_water() - 1.675f) < 0.001f && csb_v22_sculpt_moving());
    csb_v22_sculpt_set_clock(63000);
    CHECK(fabsf(csb_v22_sculpt_water() - 0.168f) < 0.001f);
    csb_v22_sculpt_set_clock(0);
    CHECK(csb_v22_sculpt_water() == 0.0f && !csb_v22_sculpt_moving());
    printf("CSB jointed bodies: %d checked\n", bodies);
    return 0;
}
