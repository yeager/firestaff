#include "dm1_v1_door_ornament_render_pc34_compat.h"

#include <stdio.h>
#include <limits.h>

static int g_passed;
static int g_failed;

static void expect_int(const char* name, int got, int want)
{
    if (got != want) {
        printf("FAIL %s got=%d want=%d\n", name, got, want);
        ++g_failed;
        return;
    }
    printf("PASS %s == %d\n", name, want);
    ++g_passed;
}

static void expect_palette(const char* name,
                           const DM1_DoorOrnamentRenderPlanPc34* plan,
                           int valid,
                           int p1,
                           int p6,
                           int p14)
{
    expect_int(name, plan ? plan->paletteMapValid : -1, valid);
    if (!plan || !valid) {
        return;
    }
    expect_int("palette.1", plan->paletteMap[1], p1);
    expect_int("palette.6", plan->paletteMap[6], p6);
    expect_int("palette.14", plan->paletteMap[14], p14);
}

int main(void)
{
    DM1_DoorOrnamentInfoPc34 info;
    DM1_DoorOrnamentPanelPc34 panel;
    DM1_DoorOrnamentRenderPlanPc34 plan;

    expect_int("info.global0", dm1_v1_door_ornament_info_for_global_pc34(0, &info), 1);
    expect_int("info.global0.graphic", info.graphicIndex, 441);
    expect_int("info.global0.coord", info.coordSet, 0);
    expect_int("info.global6", dm1_v1_door_ornament_info_for_global_pc34(6, &info), 1);
    expect_int("info.global6.graphic", info.graphicIndex, 447);
    expect_int("info.global6.coord", info.coordSet, 2);
    {
        static const int coordSets[12] = {0, 1, 1, 1, 0, 1, 2, 1, 1, 1, 1, 1};
        int localToGlobal[16] = {0};
        int i;
        /* G0196 owns the twelve ordinary door ornaments. STARTUP2.C
         * initializes the two masks separately in slots 15 and 16. */
        for (i = 0; i < 12; ++i) {
            expect_int("info.ordinary", dm1_v1_door_ornament_info_for_global_pc34(i, &info), 1);
            expect_int("info.ordinary.graphic", info.graphicIndex, 441 + i);
            expect_int("info.ordinary.coord", info.coordSet, coordSets[i]);
        }
        for (i = 12; i <= 14; ++i)
            expect_int("info.gap", dm1_v1_door_ornament_info_for_global_pc34(i, &info), 0);
        for (i = 15; i <= 16; ++i) {
            expect_int("info.mask", dm1_v1_door_ornament_info_for_global_pc34(i, &info), 1);
            expect_int("info.mask.graphic", info.graphicIndex, 439 + i - 15);
            expect_int("info.mask.coord", info.coordSet, 1);
            localToGlobal[0] = i;
            expect_int("info.map.mask", dm1_v1_door_ornament_info_for_ordinal_pc34(
                1, 1, localToGlobal, &info), 0);
        }
        expect_int("info.above", dm1_v1_door_ornament_info_for_global_pc34(17, &info), 0);
    }
    expect_int("info.bad", dm1_v1_door_ornament_info_for_global_pc34(-1, &info), 0);
    expect_int("info.null", dm1_v1_door_ornament_info_for_global_pc34(0, 0), 0);

    {
        /* Original PC34 C696 reports 439=96x88 and 440=80x74.
         * STARTUP2.C assigns both masks coordinate set 1. F0111 draws the
         * eye at D1C only and the destroyed mask at the current depth. */
        static const int destroyed[3][4] = {
            {0, 0, 96, 88}, {0, 0, 63, 58}, {1, 0, 42, 38}
        };
        panel.srcY = panel.dstX = panel.dstY = 0;
        for (int d = 0; d < 3; ++d) {
            panel.width = (int[]){96,64,44}[d];
            panel.height = (int[]){88,61,38}[d];
            expect_int("mask.destroyed.plan", dm1_v1_door_ornament_render_plan_pc34(
                15, d, &panel, 96, 88, &plan), 1);
            expect_int("mask.destroyed.x", plan.dstX, destroyed[d][0]);
            expect_int("mask.destroyed.y", plan.dstY, destroyed[d][1]);
            expect_int("mask.destroyed.w", plan.dstW, destroyed[d][2]);
            expect_int("mask.destroyed.h", plan.dstH, destroyed[d][3]);
            expect_int("mask.destroyed.palette", plan.paletteMapValid, d != 0);
        }
        panel.width = 96;
        panel.height = 88;
        expect_int("mask.eye.plan", dm1_v1_door_ornament_render_plan_pc34(
            16, 0, &panel, 80, 74, &plan), 1);
        expect_int("mask.eye.x", plan.dstX, 8);
        expect_int("mask.eye.y", plan.dstY, 7);
        expect_int("mask.eye.w", plan.dstW, 80);
        expect_int("mask.eye.h", plan.dstH, 74);
        expect_int("mask.eye.transparent", plan.transparentColor, 9);
    }

    {
        /* Native I34E graphics 441, 442 and 447 are 30x19, 86x68 and
         * 30x18. C696 C2000..C2008 and F0635 anchor these scaled bitmaps
         * within the 96x88, 64x61 and 44x38 temporary doors. */
        static const int sizes[3][2] = {{30,19},{86,68},{30,18}};
        static const int globals[3] = {0,1,6};
        static const int expected[3][3][4] = {
            {{33,22,30,19},{22,17,20,12},{15,13,13,8}},
            {{5,10,86,68},{4,7,56,44},{3,4,37,29}},
            {{45,62,30,18},{30,41,20,12},{21,29,13,8}}
        };
        panel.srcY = 0;
        panel.dstX = 0;
        panel.dstY = 0;
        for (int c = 0; c < 3; ++c) {
            for (int d = 0; d < 3; ++d) {
                panel.width = (int[]){96,64,44}[d];
                panel.height = (int[]){88,61,38}[d];
                expect_int("native.plan", dm1_v1_door_ornament_render_plan_pc34(
                    globals[c], d, &panel, sizes[c][0], sizes[c][1], &plan), 1);
                expect_int("native.x", plan.dstX, expected[c][d][0]);
                expect_int("native.y", plan.dstY, expected[c][d][1]);
                expect_int("native.w", plan.dstW, expected[c][d][2]);
                expect_int("native.h", plan.dstH, expected[c][d][3]);
                expect_palette("native.palette", &plan, d != 0,
                    d == 2 ? 12 : 1, d == 2 ? 0 : 6, d == 2 ? 0 : 14);
                expect_int("native.transparent", plan.transparentColor, 9);
            }
        }
        panel.srcY = 30;
        panel.height = 58;
        expect_int("crop.d1", dm1_v1_door_ornament_render_plan_pc34(
            0, 0, &panel, 30, 19, &plan), 1);
        expect_int("crop.d1.srcY", plan.srcY, 8);
        expect_int("crop.d1.srcH", plan.srcH, 11);
        expect_int("crop.d1.dstY", plan.dstY, 0);
        panel.srcY = 20;
        panel.height = 41;
        expect_int("crop.d2", dm1_v1_door_ornament_render_plan_pc34(
            1, 1, &panel, 86, 68, &plan), 1);
        expect_int("crop.d2.srcY", plan.srcY, 20);
        expect_int("crop.d2.srcH", plan.srcH, 48);
        panel.srcY = 32;
        panel.height = 6;
        expect_int("crop.d3", dm1_v1_door_ornament_render_plan_pc34(
            6, 2, &panel, 30, 18, &plan), 1);
        expect_int("crop.d3.srcY", plan.srcY, 6);
        expect_int("crop.d3.srcH", plan.srcH, 12);
        /* F0129 scales the complete bitmap before F0791 clips it. The
         * fixed-point phase must not restart at the exposed slice. */
        expect_int("crop.d3.scaledH", plan.scaledHeight, 8);
        expect_int("crop.d3.offsetY", plan.scaledOffsetY, 3);
        expect_int("crop.d3.stepY", plan.sampleStepY, 144);
        expect_int("crop.d3.firstSampleY", ((plan.sampleStepY >> 1) +
            plan.scaledOffsetY * plan.sampleStepY) >> 6, 7);
        panel.srcY = 0;
        panel.height = 38;
        expect_int("d3.large", dm1_v1_door_ornament_render_plan_pc34(
            1, 2, &panel, 86, 68, &plan), 1);
        expect_int("d3.stepX", plan.sampleStepX, 148);
        expect_int("d3.stepY", plan.sampleStepY, 150);
        expect_int("d3.firstSampleX", (plan.sampleStepX >> 1) >> 6, 1);
        expect_int("d3.lastSampleX", ((plan.sampleStepX >> 1) +
            (plan.scaledWidth - 1) * plan.sampleStepX) >> 6, 84);
        panel.dstX = INT_MAX;
        expect_int("overflow.dstX", dm1_v1_door_ornament_render_plan_pc34(
            1, 2, &panel, 86, 68, &plan), 0);
        panel.dstX = 0;
        panel.dstY = INT_MAX;
        panel.srcY = 32;
        panel.height = 6;
        expect_int("overflow.dstY", dm1_v1_door_ornament_render_plan_pc34(
            6, 2, &panel, 30, 18, &plan), 1);
        panel.srcY = 0;
        expect_int("overflow.dstY.visible", dm1_v1_door_ornament_render_plan_pc34(
            0, 0, &panel, 30, 19, &plan), 0);
    }

    expect_int("bad.depth", dm1_v1_door_ornament_render_plan_pc34(0, 3, &panel, 8, 10, &plan), 0);
    expect_int("bad.source", dm1_v1_door_ornament_render_plan_pc34(0, 0, &panel, 0, 10, &plan), 0);
    expect_int("bad.panel", dm1_v1_door_ornament_render_plan_pc34(0, 0, 0, 8, 10, &plan), 0);
    expect_int("bad.out", dm1_v1_door_ornament_render_plan_pc34(0, 0, &panel, 8, 10, 0), 0);

    printf("# passed=%d failed=%d\n", g_passed, g_failed);
    return g_failed == 0 ? 0 : 1;
}
