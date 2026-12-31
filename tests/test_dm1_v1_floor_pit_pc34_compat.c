#include "dm1_v1_floor_pit_pc34_compat.h"

#include <stdio.h>

static int g_passed;
static int g_failed;
static void expect_int(const char *name, int got, int want);

static void check_pit_material_visibility(void)
{
    static unsigned char pixels[224 * 136];
    DM1_V1_FloorFeatureSourceMaterialPc34 material = {
        1, 0, 224, 136, pixels, (int)sizeof(pixels), 0
    };
    DM1_V1_FloorFeatureMaterialReceiptPc34 receipt;
    int i;

    material.pixelsFNV1a = DM1_V1_FloorFeatureFNV1aPc34(
        pixels, (int)sizeof(pixels));
    for (i = 0; i < dm1_v1_floor_pit_plan_count_pc34(); ++i) {
        DM1_FloorPitRenderPlanPc34 plan;
        if (!dm1_v1_floor_pit_render_plan_at_pc34(i, &plan)) {
            ++g_failed;
            continue;
        }
        material.graphicIndex = plan.visibleBlit.graphicIndex;
        expect_int("pit.material.visible",
            dm1_v1_floor_pit_original_material_receipt_pc34(
                plan.relForward, plan.relSide, 0x08, &material, 1, &receipt), 1);
        material.graphicIndex = plan.hasInvisibleBlit ?
            plan.invisibleBlit.graphicIndex : plan.visibleBlit.graphicIndex;
        expect_int("pit.material.invisible",
            dm1_v1_floor_pit_original_material_receipt_pc34(
                plan.relForward, plan.relSide, 0x0c, &material, 1, &receipt),
            plan.hasInvisibleBlit);
        if (plan.hasInvisibleBlit) {
            expect_int("pit.material.invisible.graphic",
                receipt.graphicIndex, plan.invisibleBlit.graphicIndex);
        } else {
            expect_int("pit.material.invisible.empty", receipt.valid, 0);
        }
    }
}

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
                        int visibleGraphic,
                        int visibleDstX,
                        int visibleDstY,
                        int visibleWidth,
                        int visibleHeight,
                        int hasInvisible,
                        int invisibleGraphic)
{
    DM1_FloorPitRenderPlanPc34 plan;
    int ok = dm1_v1_floor_pit_render_plan_pc34(relForward, relSide, &plan);
    expect_int(name, ok, 1);
    if (!ok) {
        return;
    }
    expect_int("plan.relForward", plan.relForward, relForward);
    expect_int("plan.relSide", plan.relSide, relSide);
    expect_int("plan.visible.graphic", plan.visibleBlit.graphicIndex, visibleGraphic);
    expect_int("plan.visible.dstX", plan.visibleBlit.dstX, visibleDstX);
    expect_int("plan.visible.dstY", plan.visibleBlit.dstY, visibleDstY);
    expect_int("plan.visible.width", plan.visibleBlit.width, visibleWidth);
    expect_int("plan.visible.height", plan.visibleBlit.height, visibleHeight);
    expect_int("plan.hasInvisible", plan.hasInvisibleBlit, hasInvisible);
    expect_int("plan.invisible.graphic",
               hasInvisible ? plan.invisibleBlit.graphicIndex : 0,
               invisibleGraphic);
}

int main(void)
{
    DM1_FloorPitRenderPlanPc34 plan;

    check_pit_material_visibility();

    expect_int("plan.count", dm1_v1_floor_pit_plan_count_pc34(), 14);

    expect_plan("plan.d3l2", 3, -2, 49, 0,   66, 22, 10, 0, 0);
    expect_plan("plan.d3c",  3,  0, 51, 79,  65, 64, 8,  0, 0);
    expect_plan("plan.d2c",  2,  0, 53, 66,  77, 92, 12, 1, 59);
    expect_plan("plan.d1r",  1,  1, 54, 169, 94, 55, 24, 1, 60);
    expect_plan("plan.d0c",  0,  0, 57, 27,  127, 170, 9, 1, 63);

    /* Right lanes mirror only the columns the clipped zone shows: D1R shows
     * 55 of graphic 54's 57 columns, 54 first. */
    expect_int("source.d1r.first", dm1_v1_floor_pit_source_x_pc34(1, 55, 0), 54);
    expect_int("source.right.first", dm1_v1_floor_pit_source_x_pc34(1, 24, 0), 23);
    expect_int("source.right.clipped", dm1_v1_floor_pit_source_x_pc34(2, 24, 7), 16);
    expect_int("source.left", dm1_v1_floor_pit_source_x_pc34(-1, 24, 7), 7);
    expect_int("source.center", dm1_v1_floor_pit_source_x_pc34(0, 24, 7), 7);
    expect_int("source.outside", dm1_v1_floor_pit_source_x_pc34(1, 24, 24), -1);
    expect_int("closed.draws", dm1_v1_floor_pit_square_draws_pc34(0x40), 0);
    expect_int("open.draws",
               dm1_v1_floor_pit_square_draws_pc34(0x40 | 0x08), 1);
    expect_int("open.visible",
               dm1_v1_floor_pit_square_uses_invisible_pc34(0x40 | 0x08), 0);
    expect_int("open.invisible",
               dm1_v1_floor_pit_square_uses_invisible_pc34(0x40 | 0x08 | 0x04), 1);

    expect_int("bad.rel",
               dm1_v1_floor_pit_render_plan_pc34(4, 0, &plan), 0);
    expect_int("bad.null",
               dm1_v1_floor_pit_render_plan_pc34(0, 0, 0), 0);
    expect_int("at.valid",
               dm1_v1_floor_pit_render_plan_at_pc34(13, &plan), 1);
    expect_int("at.bad",
               dm1_v1_floor_pit_render_plan_at_pc34(14, &plan), 0);
    expect_int("at.null",
               dm1_v1_floor_pit_render_plan_at_pc34(0, 0), 0);

    {
        static const int visible[4][3] = {
            {55,56,55}, {53,54,53}, {51,52,51}, {49,50,49}
        };
        static const int hidden[3][3] = {
            {61,62,61}, {59,60,59}, {57,58,57}
        };
        for (int forward = 0; forward <= 3; ++forward) {
            for (int side = -1; side <= 1; ++side) {
                int graphic = -1;
                const int* frame = 0;
                expect_int("media009.visible",
                    dm1_v1_floor_pit_media009_plan_pc34(
                        forward, side, 0x48, &graphic, &frame), 1);
                expect_int("media009.visible.graphic", graphic, visible[forward][side+1]);
                expect_int("media009.frame.top", frame ? frame[2] : -1,
                           (int[]){124,93,77,66}[forward]);
                expect_int("media009.hidden",
                    dm1_v1_floor_pit_media009_plan_pc34(
                        forward, side, 0x4c, &graphic, &frame), forward < 3);
                if (forward < 3)
                    expect_int("media009.hidden.graphic", graphic, hidden[forward][side+1]);
            }
        }
        {
            int graphic;
            const int* frame;
            expect_int("media009.outer", dm1_v1_floor_pit_media009_plan_pc34(
                3, 2, 0x48, &graphic, &frame), 0);
            expect_int("media009.closed", dm1_v1_floor_pit_media009_plan_pc34(
                1, 0, 0x40, &graphic, &frame), 0);
        }
    }

    printf("# passed=%d failed=%d\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
