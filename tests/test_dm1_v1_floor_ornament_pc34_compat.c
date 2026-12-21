#include "dm1_v1_floor_ornament_pc34_compat.h"

#include <stdio.h>

static int g_passed;
static int g_failed;

static void expect_int(const char *name, int got, int want)
{
    if (got != want) {
        printf("FAIL %s got=%d want=%d\n", name, got, want);
        ++g_failed;
        return;
    }
    printf("PASS %s == %d\n", name, want);
    ++g_passed;
}

static void expect_plan(const char *name,
                        int relForward,
                        int relSide,
                        int globalIndex,
                        int increment,
                        int flip,
                        int graphicIndex,
                        int dstX,
                        int dstY,
                        int width,
                        int height)
{
    DM1_FloorOrnamentRenderPlanPc34 plan;
    int ok = dm1_v1_floor_ornament_render_plan_pc34(
        relForward, relSide, globalIndex, &plan);
    expect_int(name, ok, 1);
    if (!ok) {
        return;
    }
    expect_int("plan.relForward", plan.relForward, relForward);
    expect_int("plan.relSide", plan.relSide, relSide);
    expect_int("plan.increment", plan.increment, increment);
    expect_int("plan.flipHorizontal", plan.flipHorizontal, flip);
    expect_int("plan.graphicIndex", plan.blit.graphicIndex, graphicIndex);
    expect_int("plan.srcX", plan.blit.srcX, 0);
    expect_int("plan.srcY", plan.blit.srcY, 0);
    expect_int("plan.dstX", plan.blit.dstX, dstX);
    expect_int("plan.dstY", plan.blit.dstY, dstY);
    expect_int("plan.width", plan.blit.width, width);
    expect_int("plan.height", plan.blit.height, height);
}

static void expect_source_zone(const char *name,
                               int relForward,
                               int relSide,
                               int dstX,
                               int dstY,
                               int width,
                               int height)
{
    DM1_FloorOrnamentRenderPlanPc34 plan;
    int ok = dm1_v1_floor_ornament_source_zone_pc34(
        relForward, relSide, &plan);
    expect_int(name, ok, 1);
    if (!ok) {
        return;
    }
    expect_int("source.dstX", plan.blit.dstX, dstX);
    expect_int("source.dstY", plan.blit.dstY, dstY);
    expect_int("source.width", plan.blit.width, width);
    expect_int("source.height", plan.blit.height, height);
}

int main(void)
{
    DM1_FloorOrnamentRenderPlanPc34 plan;

    /* ReDMCSB DUNVIEW.C F0108 uses G0195 to choose the G0206 coordinate
     * set and G0191-like bitmap increments for visible floor slots. */
    expect_int("plan.count", dm1_v1_floor_ornament_plan_count_pc34(), 9);

    expect_source_zone("source.d3l", 3, -1,  32, 66, 48,  6);
    expect_source_zone("source.d3c", 3,  0,  96, 66, 32,  6);
    expect_source_zone("source.d2c", 2,  0,  80, 77, 64, 11);
    expect_source_zone("source.d1c", 1,  0,  80, 92, 64, 25);

    expect_plan("plan.d3l.global0", 3, -1, 0, 0, 0, 385, 32, 66, 48, 6);
    expect_plan("plan.d3c.global0", 3,  0, 0, 1, 0, 386, 96, 66, 32, 6);
    expect_plan("plan.d2r.global0", 2,  1, 0, 2, 1, 387, 160, 77, 64, 11);
    expect_plan("plan.d1c.global0", 1,  0, 0, 5, 0, 390, 80, 92, 64, 25);
    expect_plan("plan.footprints.d1l", 1, -1, 15, 4, 0, 383, 0, 92, 32, 25);

    expect_int("graphic.global0.inc0",
               dm1_v1_floor_ornament_graphic_index_pc34(0, 0), 385);
    expect_int("graphic.global2.inc5",
               dm1_v1_floor_ornament_graphic_index_pc34(2, 5), 402);
    expect_int("graphic.footprints.inc0",
               dm1_v1_floor_ornament_graphic_index_pc34(15, 0), 379);
    expect_int("graphic.footprints.inc5",
               dm1_v1_floor_ornament_graphic_index_pc34(15, 5), 384);
    expect_int("graphic.bad.global",
               dm1_v1_floor_ornament_graphic_index_pc34(-1, 0), -1);
    expect_int("graphic.bad.increment",
               dm1_v1_floor_ornament_graphic_index_pc34(0, 6), -1);

    expect_int("plan.bad.rel",
               dm1_v1_floor_ornament_render_plan_pc34(4, 0, 0, &plan), 0);
    expect_int("plan.bad.global",
               dm1_v1_floor_ornament_render_plan_pc34(1, 0, -1, &plan), 0);
    expect_int("plan.null",
               dm1_v1_floor_ornament_render_plan_pc34(1, 0, 0, 0), 0);
    expect_int("plan_at.bad",
               dm1_v1_floor_ornament_render_plan_at_pc34(9, 0, &plan), 0);
    expect_int("source.null",
               dm1_v1_floor_ornament_source_zone_pc34(1, 0, 0), 0);

    /* A 48-pixel native image clipped to a 32-pixel zone must
     * retain columns 47..16 when F0108 requests a horizontal flip. */
    expect_int("clip.flipped.first",
               dm1_v1_floor_ornament_source_x_pc34(48, 0, 1), 47);
    expect_int("clip.flipped.last",
               dm1_v1_floor_ornament_source_x_pc34(48, 31, 1), 16);
    expect_int("clip.normal.last",
               dm1_v1_floor_ornament_source_x_pc34(48, 31, 0), 31);
    expect_int("clip.invalid",
               dm1_v1_floor_ornament_source_x_pc34(48, 48, 1), -1);

    for (int depth = 1; depth <= 3; ++depth) {
        expect_int("footprints.center.flipped",
                   dm1_v1_floor_ornament_flip_pc34(depth, 0, 15, 1), 1);
        expect_int("footprints.center.normal",
                   dm1_v1_floor_ornament_flip_pc34(depth, 0, 15, 0), 0);
        expect_int("ordinary.center",
                   dm1_v1_floor_ornament_flip_pc34(depth, 0, 0, 1), 0);
        expect_int("footprints.left",
                   dm1_v1_floor_ornament_flip_pc34(depth, -1, 15, 1), 0);
        expect_int("footprints.right",
                   dm1_v1_floor_ornament_flip_pc34(depth, 1, 15, 0), 1);
    }
    expect_int("footprints.invalid.depth",
               dm1_v1_floor_ornament_flip_pc34(0, 0, 15, 1), 0);

    {
        DM1_FloorOrnamentRenderPlanPc34 plan;
        for (int side = -2; side <= 2; side += 4) {
            for (int ornament = 0; ornament <= 15; ornament += 15) {
                int ok = dm1_v1_floor_ornament_outer_plan_pc34(
                    side, ornament, 48, 23, &plan);
                expect_int("outer.plan", ok, 1);
                if (!ok) continue;
                expect_int("outer.i34e.flip", plan.flipHorizontal, side > 0);
                expect_int("outer.source_left",
                    dm1_v1_floor_ornament_source_x_pc34(
                        48, 0, plan.flipHorizontal), side > 0 ? 47 : 0);
                expect_int("outer.source_right",
                    dm1_v1_floor_ornament_source_x_pc34(
                        48, 47, plan.flipHorizontal), side > 0 ? 0 : 47);
            }
        }
        expect_int("ordinary.right.still_flips",
            dm1_v1_floor_ornament_flip_pc34(3, 1, 0, 0), 1);
    }

    {
        DM1_V1_NeedsScentListPc34Compat scents = {0};
        scents.count = 3;
        scents.entries[0] = (DM1_V1_NeedsScentPc34Compat){5, 6, 2, 1};
        scents.entries[1] = (DM1_V1_NeedsScentPc34Compat){7, 6, 2, 1};
        scents.entries[2] = (DM1_V1_NeedsScentPc34Compat){5, 6, 2, 1};
        expect_int("footprints.newest", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 32, 1, 3), 1);
        expect_int("footprints.excluded.newest", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 32, 0, 2), 0);
        expect_int("footprints.first.inclusive", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 7, 6, 32, 1, 2), 1);
        expect_int("footprints.other.map", dm1_v1_floor_footprints_visible_pc34(
            &scents, 1, 5, 6, 32, 0, 3), 0);
        expect_int("footprints.closed.pit", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 64, 0, 3), 1);
        expect_int("footprints.open.pit", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 72, 0, 3), 0);
        expect_int("footprints.imaginary.pit", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 73, 0, 3), 1);
        expect_int("footprints.closed.fakewall", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 192, 0, 3), 0);
        expect_int("footprints.open.fakewall", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 196, 0, 3), 1);
        expect_int("footprints.invalid.window", dm1_v1_floor_footprints_visible_pc34(
            &scents, 2, 5, 6, 32, 0, 4), 0);
    }

    printf("# passed=%d failed=%d\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
