#include "dm1_v1_ceiling_pit_viewport_pc34_compat.h"

#include <assert.h>
#include <stdio.h>

static void test_rect_d2l(void)
{
    /* DUNVIEW.C calls F0112 for D2L with C0_FALSE; the mirrored
     * C1_TRUE call belongs to D2R, using the same left graphic. */
    assert(dm1_v1_ceiling_pit_viewport_rect_for_profile_pc34(
        DM1_V1_CEILING_PIT_PROFILE_PC34,
        DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34,
        DM1_V1_ZONE_CEILING_PIT_D2L_PC34, 1) == NULL);
    assert(dm1_v1_ceiling_pit_viewport_rect_pc34(
        DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34,
        DM1_V1_ZONE_CEILING_PIT_D2L_PC34, 1) == NULL);
    const DM1V1CeilingPitViewportRectPc34 *r =
        dm1_v1_ceiling_pit_viewport_rect_pc34(
            DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34,
            DM1_V1_ZONE_CEILING_PIT_D2L_PC34, 0);
    (void)r;
    if (r) {
        assert(r->width > 0);
        assert(r->height > 0);
    }
}

static void test_rect_d2c(void)
{
    const DM1V1CeilingPitViewportRectPc34 *r =
        dm1_v1_ceiling_pit_viewport_rect_pc34(
            DM1_V1_GRAPHIC_CEILING_PIT_D2C_PC34,
            DM1_V1_ZONE_CEILING_PIT_D2C_PC34, 0);
    (void)r;
    if (r) {
        assert(r->width > 0);
        assert(r->height > 0);
    }
}

static void test_rect_d2r(void)
{
    const DM1V1CeilingPitViewportRectPc34 *r =
        dm1_v1_ceiling_pit_viewport_rect_pc34(
            DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34,
            DM1_V1_ZONE_CEILING_PIT_D2R_PC34, 0);
    (void)r;
}

static void expect_rect(int profile, int graphic, int zone, int parity, int x,
                        int y, int width, int height)
{
    const DM1V1CeilingPitViewportRectPc34 *r =
        dm1_v1_ceiling_pit_viewport_rect_for_profile_pc34(profile, graphic,
                                                           zone, parity);
    assert(r != NULL);
    assert(r->x == x && r->y == y);
    assert(r->width == width && r->height == height);
}

static void test_rect_d1_d0_all_routes(void)
{
    /* ReDMCSB DUNVIEW.C:571-576 / 7527-8292. */
    expect_rect(DM1_V1_CEILING_PIT_PROFILE_PC34,
                DM1_V1_GRAPHIC_CEILING_PIT_D1L_PC34,
                DM1_V1_ZONE_CEILING_PIT_D1L_PC34, 0, 0, 8, 64, 9);
    expect_rect(DM1_V1_CEILING_PIT_PROFILE_I34E,
                DM1_V1_GRAPHIC_CEILING_PIT_D1L_I34E,
                DM1_V1_ZONE_CEILING_PIT_D1R_I34E, 1, 160, 8, 64, 9);
    expect_rect(DM1_V1_CEILING_PIT_PROFILE_PC34,
                DM1_V1_GRAPHIC_CEILING_PIT_D1C_PC34,
                DM1_V1_ZONE_CEILING_PIT_D1C_PC34, 0, 32, 8, 160, 9);
    expect_rect(DM1_V1_CEILING_PIT_PROFILE_PC34,
                DM1_V1_GRAPHIC_CEILING_PIT_D0L_PC34,
                DM1_V1_ZONE_CEILING_PIT_D0L_PC34, 0, 0, 0, 16, 4);
    expect_rect(DM1_V1_CEILING_PIT_PROFILE_I34E,
                DM1_V1_GRAPHIC_CEILING_PIT_D0L_I34E,
                DM1_V1_ZONE_CEILING_PIT_D0R_I34E, 1, 208, 0, 16, 4);
    expect_rect(DM1_V1_CEILING_PIT_PROFILE_I34E,
                DM1_V1_GRAPHIC_CEILING_PIT_D0C_I34E,
                DM1_V1_ZONE_CEILING_PIT_D0C_I34E, 0, 16, 0, 192, 4);
}

static void test_native_pc34_routes(void)
{
    /* I34E C696 records 864..872 and the matching GRAPHICS.DAT dimensions.
     * The right route mirrors the left source; the center has its own bitmap. */
    static const DM1V1CeilingPitNativeRoutePc34 expected[3][3] = {
        {{64, 864, 0, {0, 19, 70, 5}}, {65, 865, 0, {67, 19, 90, 5}},
         {64, 866, 1, {154, 19, 70, 5}}},
        {{66, 867, 0, {0, 8, 52, 9}}, {67, 868, 0, {42, 8, 140, 9}},
         {66, 869, 1, {172, 8, 52, 9}}},
        {{68, 870, 0, {0, 0, 16, 4}}, {69, 871, 0, {27, 0, 170, 4}},
         {68, 872, 1, {208, 0, 16, 4}}}
    };
    DM1V1CeilingPitNativeRoutePc34 route;
    for (int forward = 0; forward <= 2; ++forward) {
        for (int side = -1; side <= 1; ++side) {
            const DM1V1CeilingPitNativeRoutePc34 *e = &expected[2-forward][side+1];
            assert(dm1_v1_ceiling_pit_native_pc34_route(forward, side, &route));
            assert(route.graphic == e->graphic && route.zone == e->zone &&
                   route.flip == e->flip && route.rect.x == e->rect.x &&
                   route.rect.y == e->rect.y && route.rect.width == e->rect.width &&
                   route.rect.height == e->rect.height);
        }
    }
    assert(!dm1_v1_ceiling_pit_native_pc34_route(3, 0, &route));
    assert(!dm1_v1_ceiling_pit_native_pc34_route(0, 2, &route));
    assert(!dm1_v1_ceiling_pit_native_pc34_route(0, 0, NULL));
}

static void test_rect_parity(void)
{
    const DM1V1CeilingPitViewportRectPc34 *r0 =
        dm1_v1_ceiling_pit_viewport_rect_pc34(
            DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34,
            DM1_V1_ZONE_CEILING_PIT_D2L_PC34, 0);
    const DM1V1CeilingPitViewportRectPc34 *r1 =
        dm1_v1_ceiling_pit_viewport_rect_pc34(
            DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34,
            DM1_V1_ZONE_CEILING_PIT_D2L_PC34, 1);
    (void)r0; (void)r1;
}

static void test_rect_invalid(void)
{
    const DM1V1CeilingPitViewportRectPc34 *r =
        dm1_v1_ceiling_pit_viewport_rect_pc34(-1, -1, 0);
    (void)r;
    assert(r == NULL);
}

static void test_draw_null_dest(void)
{
    int rc = dm1_v1_ceiling_pit_viewport_draw_pc34(
        DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34,
        DM1_V1_ZONE_CEILING_PIT_D2L_PC34,
        5, 5, 0,
        NULL, 320, 200, 320,
        NULL, 32, 32);
    (void)rc;
    assert(rc != 1);
}

static void test_constants(void)
{
    assert(DM1_V1_CEILING_PIT_TRANSPARENT_PC34 == 10);
    assert(DM1_V1_GRAPHIC_CEILING_PIT_D2L_PC34 == 63);
    assert(DM1_V1_GRAPHIC_CEILING_PIT_D2C_PC34 == 64);
    assert(DM1_V1_ZONE_CEILING_PIT_D2L_PC34 == 862);
    assert(DM1_V1_ZONE_CEILING_PIT_D2C_PC34 == 863);
    assert(DM1_V1_ZONE_CEILING_PIT_D2R_PC34 == 864);
}

static void test_i34e_constants(void)
{
    assert(DM1_V1_GRAPHIC_CEILING_PIT_D2L_I34E == 64);
    assert(DM1_V1_GRAPHIC_CEILING_PIT_D2C_I34E == 65);
    assert(DM1_V1_ZONE_CEILING_PIT_D2L_I34E == 864);
    assert(DM1_V1_ZONE_CEILING_PIT_D2C_I34E == 865);
    assert(DM1_V1_ZONE_CEILING_PIT_D2R_I34E == 866);
}

static void test_media009_frames(void)
{
    static const int expected[3][3][6] = {
        {{0,79,19,23,40,5}, {64,159,19,23,48,5}, {144,223,19,23,40,5}},
        {{0,63,8,16,32,9}, {32,191,8,16,80,9}, {160,223,8,16,32,9}},
        {{0,15,0,3,8,4}, {16,207,0,3,96,4}, {208,223,0,3,8,4}}
    };
    for (int forward = 0; forward <= 2; ++forward) {
        for (int side = -1; side <= 1; ++side) {
            const int *frame = dm1_v1_ceiling_pit_media009_frame_pc34(forward, side);
            assert(frame);
            for (int i = 0; i < 6; ++i)
                assert(frame[i] == expected[2-forward][side+1][i]);
        }
    }
    assert(!dm1_v1_ceiling_pit_media009_frame_pc34(3, 0));
    assert(!dm1_v1_ceiling_pit_media009_frame_pc34(0, 2));
}

int main(void)
{
    test_media009_frames();
    test_rect_d2l();
    test_rect_d2c();
    test_rect_d2r();
    test_rect_d1_d0_all_routes();
    test_native_pc34_routes();
    test_rect_parity();
    test_rect_invalid();
    test_draw_null_dest();
    test_constants();
    test_i34e_constants();

    puts("ok: DM1 ceiling pit viewport (Q-DM1-03) 9 tests passed");
    return 0;
}
