#include "dm1_v1_side_door_render_pc34_compat.h"

#include "dm1_v1_center_door_render_pc34_compat.h"

#include <string.h>

enum {
    DM1_GFX_DOOR_FRAME_D3W_PC34 = 90,
    DM1_GFX_DOOR_FRAME_TOP_D2_PC34 = 92,
    DM1_GFX_DOOR_FRAME_TOP_D1_PC34 = 91,
    DM1_GFX_DOOR_SET0_D3_PC34 = 246,
    DM1_GFX_DOOR_SET0_D2_PC34 = 247,
    DM1_GFX_DOOR_SET0_D1_PC34 = 248
};

/* ReDMCSB: DUNVIEW.C F0111 lines ~4218-4337 owns door panel
 * composition. DEFS.H/G0179..G0187 bind D3/D2/D1 side-door frame
 * rectangles; D3L2/D3R2 use clipped door panel slices without side frames. */
static const DM1_SideDoorRenderPlanPc34 s_sideDoorPlans[] = {
    {3, -2, 2, {DM1_GFX_DOOR_SET0_D3_PC34, 35, 0, 0,   28, 9,  38}, {0}, {0}, 0},
    {3,  2, 2, {DM1_GFX_DOOR_SET0_D3_PC34, 0,  0, 210, 28, 14, 38}, {0}, {0}, 0},
    {3, -1, 2, {DM1_GFX_DOOR_SET0_D3_PC34, 1,  0, 30,  29, 43, 38},
               {DM1_GFX_DOOR_FRAME_D3W_PC34, 0, 0, 16, 27, 16, 43},
               {DM1_GFX_DOOR_FRAME_D3W_PC34, 0, 0, 73, 27, 16, 43}, 2},
    {3,  1, 2, {DM1_GFX_DOOR_SET0_D3_PC34, 0,  0, 151, 29, 43, 38},
               {DM1_GFX_DOOR_FRAME_D3W_PC34, 0, 0, 147, 27, 16, 43},
               {DM1_GFX_DOOR_FRAME_D3W_PC34, 0, 0, 192, 26, 16, 43}, 2},
    {2, -1, 1, {DM1_GFX_DOOR_SET0_D2_PC34, 4, 0, 0,   24, 60, 59},
               {DM1_GFX_DOOR_FRAME_TOP_D2_PC34, 0, 0, 6, 22, 70, 3}, {0}, 1},
    {2,  1, 1, {DM1_GFX_DOOR_SET0_D2_PC34, 0, 0, 164, 23, 60, 59},
               {DM1_GFX_DOOR_FRAME_TOP_D2_PC34, 0, 0, 160, 22, 64, 3}, {0}, 1},
    {1, -1, 0, {DM1_GFX_DOOR_SET0_D1_PC34, 64, 0, 0,   18, 32, 86},
               {DM1_GFX_DOOR_FRAME_TOP_D1_PC34, 0, 0, 0, 14, 102, 4}, {0}, 1},
    {1,  1, 0, {DM1_GFX_DOOR_SET0_D1_PC34, 0,  0, 192, 18, 32, 86},
               {DM1_GFX_DOOR_FRAME_TOP_D1_PC34, 0, 0, 122, 14, 102, 4}, {0}, 1}
};

int dm1_v1_side_door_render_plan_count_pc34(void)
{
    return (int)(sizeof(s_sideDoorPlans) / sizeof(s_sideDoorPlans[0]));
}

int dm1_v1_side_door_render_plan_at_pc34(
    int planIndex,
    DM1_SideDoorRenderPlanPc34* outPlan)
{
    if (planIndex < 0 ||
        planIndex >= dm1_v1_side_door_render_plan_count_pc34() ||
        !outPlan) {
        return 0;
    }
    *outPlan = s_sideDoorPlans[planIndex];
    return 1;
}

int dm1_v1_side_door_render_plan_for_rel_pc34(
    int relForward,
    int relSide,
    DM1_SideDoorRenderPlanPc34* outPlan)
{
    int i;
    if (!outPlan) {
        return 0;
    }
    for (i = 0; i < dm1_v1_side_door_render_plan_count_pc34(); ++i) {
        if (s_sideDoorPlans[i].relForward == relForward &&
            s_sideDoorPlans[i].relSide == relSide) {
            *outPlan = s_sideDoorPlans[i];
            return 1;
        }
    }
    return 0;
}

int dm1_v1_side_door_panel_blits_for_cell_pc34(
    const DM1_SideDoorRenderPlanPc34* plan,
    int doorState,
    int doorVertical,
    DM1_SideDoorBlitPc34 outBlits[2])
{
    /* GRAPHICS.DAT item 696: zone parents 129..137 and the offset of the
     * closed zone (C3700, 3710, 3720, 3740, 3750, 3770, 3780, 3800). */
    static const struct {
        int relForward, relSide, parentX, parentY, closedX, closedY;
    } zones[] = {
        {3, -2, -35, 28, 0, 0}, {3, 2, 210, 28, 0, 0},
        {3, -1, 30, 29, -1, 0}, {3, 1, 150, 29, 1, 0},
        {2, -1, -4, 24, 0, 0},  {2, 1, 164, 23, 0, 0},
        {1, -1, -64, 17, 0, 1}, {1, 1, 192, 17, 0, 1}
    };
    DM1_DoorZoneBlitPc34 blits[2];
    size_t zone;
    int count = 0, i;
    if (!plan || !outBlits || doorState == 0) return 0;
    for (zone = 0; zone < sizeof(zones) / sizeof(zones[0]); ++zone)
        if (zones[zone].relForward == plan->relForward &&
            zones[zone].relSide == plan->relSide)
            count = dm1_v1_door_zone_blits_pc34(plan->depthIndex,
                zones[zone].parentX, zones[zone].parentY,
                zones[zone].closedX, zones[zone].closedY,
                doorState, doorVertical, blits);
    for (i = 0; i < count; ++i) {
        outBlits[i].graphicIndex = plan->panel.graphicIndex;
        outBlits[i].srcX = blits[i].srcX;
        outBlits[i].srcY = blits[i].srcY;
        outBlits[i].dstX = blits[i].dstX;
        outBlits[i].dstY = blits[i].dstY;
        outBlits[i].width = blits[i].width;
        outBlits[i].height = blits[i].height;
    }
    return count;
}

int dm1_v1_side_door_panel_blits_for_draw_pc34(
    const DM1_SideDoorRenderPlanPc34* plan,
    int doorState,
    int doorVertical,
    DM1_SideDoorBlitPc34 outBlits[2])
{
    return dm1_v1_side_door_panel_blits_for_cell_pc34(plan, doorState,
                                                      doorVertical, outBlits);
}

/* Layout zones C3700..C3809 (M622..M632) of the PC34 GRAPHICS.DAT. Each door
 * has a type 9 parent of the size below. Closed doors are type 1 children,
 * rising ones type 4, and the halves of a sideways door types 2 and 1.
 * ReDMCSB DUNVIEW.C F0111:4307-4332, COORD.C F0635:2052-2412. The tables
 * G0179..G0187 describe the larger D3 bitmap of the older versions. */
int dm1_v1_side_door_zone_blits_pc34(
    const DM1_SideDoorRenderPlanPc34* plan,
    int doorState,
    int doorVertical,
    int bitmapWidth,
    int bitmapHeight,
    DM1_SideDoorBlitPc34 outBlits[2])
{
    static const struct {
        int width, height, parentHeight, rise[3], first[3], second[3];
    } kDepth[3] = {
        {96, 88, 87, {22, 44, 66}, {12, 24, 36}, {84, 72, 60}},
        {64, 61, 59, {16, 31, 46}, { 8, 16, 24}, {56, 48, 40}},
        {44, 38, 40, {10, 20, 30}, { 6, 12, 18}, {42, 36, 30}}
    };
    static const struct {
        int forward, side, x, y, closedX, closedY;
    } kDoor[] = {
        {3, -2, -35, 28,  0, 0}, {3, 2, 210, 28, 0, 0},
        {3, -1,  30, 29, -1, 0}, {3, 1, 150, 29, 1, 0},
        {2, -1,  -4, 24,  0, 0}, {2, 1, 164, 23, 0, 0},
        {1, -1, -64, 17,  0, 1}, {1, 1, 192, 17, 0, 1}
    };
    int door, count, parts, i;
    if (!plan || !outBlits || plan->depthIndex < 0 || plan->depthIndex > 2 ||
        doorState < 1 || doorState > 5 ||
        bitmapWidth != kDepth[plan->depthIndex].width ||
        bitmapHeight != kDepth[plan->depthIndex].height) return -1;
    for (door = 0; door < (int)(sizeof(kDoor) / sizeof(kDoor[0])); ++door)
        if (kDoor[door].forward == plan->relForward &&
            kDoor[door].side == plan->relSide) break;
    if (door == (int)(sizeof(kDoor) / sizeof(kDoor[0]))) return -1;
    parts = doorState < 4 && !doorVertical ? 2 : 1;
    for (i = count = 0; i < parts; ++i) {
        const int parent = kDoor[door].x;
        const int half = bitmapWidth / 2;
        int x = parent, y = kDoor[door].y;
        int srcX = 0, srcY = 0, width = bitmapWidth, height = bitmapHeight;
        if (doorState >= 4) {
            x += kDoor[door].closedX;
            y += kDoor[door].closedY;
        } else if (doorVertical) {
            height = kDepth[plan->depthIndex].rise[doorState - 1] + 1;
            srcY = bitmapHeight - height;
        } else if (i == 0) {
            width = kDepth[plan->depthIndex].first[doorState - 1] + 1;
            srcX = half - width;
        } else {
            x += kDepth[plan->depthIndex].second[doorState - 1];
            srcX = half;
            width = half;
        }
        /* The parent, as wide as the bitmap, and the viewport clip it. */
        if (y + height > kDoor[door].y + kDepth[plan->depthIndex].parentHeight)
            height = kDoor[door].y + kDepth[plan->depthIndex].parentHeight - y;
        if (x < parent) { srcX += parent - x; width -= parent - x; x = parent; }
        if (x + width > parent + bitmapWidth) width = parent + bitmapWidth - x;
        if (x < 0) { srcX -= x; width += x; x = 0; }
        if (x + width > 224) width = 224 - x;
        if (width <= 0) continue;
        outBlits[count] = plan->panel;
        outBlits[count].srcX = srcX;
        outBlits[count].srcY = srcY;
        outBlits[count].dstX = x;
        outBlits[count].dstY = y;
        outBlits[count].width = width;
        outBlits[count].height = height;
        ++count;
    }
    return count;
}

int dm1_v1_side_door_f0111_composition_pc34(
    const DM1_SideDoorRenderPlanPc34* plan,
    int doorState,
    int doorVertical,
    int ornamentOrdinal,
    int doorSet,
    int random4,
    DM1_SideDoorF0111CompositionPc34* outComposition,
    DM1_SideDoorBlitPc34 outPanelBlits[2])
{
    DM1_SideDoorF0111CompositionPc34 composition;
    int consumed = 0;
    int panelCount;
    if (!outComposition) return 0;
    memset(outComposition, 0, sizeof(*outComposition));
    if (!plan || !outPanelBlits || doorState == 0 || ornamentOrdinal < 0)
        return 0;
    panelCount = dm1_v1_side_door_panel_blits_for_draw_pc34(
        plan, doorState, doorVertical, outPanelBlits);
    if (panelCount <= 0) return 0;
    memset(&composition, 0, sizeof(composition));
    composition.flipMask = dm1_v1_f0111_animated_door_flip_mask_pc34(
        doorSet, doorState, random4, &consumed);
    if (composition.flipMask < 0) return 0;
    composition.valid = 1;
    composition.bitmapOriginX = plan->panel.dstX - plan->panel.srcX;
    composition.bitmapOriginY = plan->panel.dstY - plan->panel.srcY;
    composition.panelCount = panelCount;
    composition.ordinaryOrnamentBeforeClip = ornamentOrdinal > 0;
    composition.destroyedMaskBeforeClip = doorState == 5;
    /* Side F0111 zones are never M631_ZONE_DOOR_D1C. */
    composition.thievesEyeMaskBeforeClip = 0;
    composition.wholeBitmapFlipBeforeClip = 1;
    composition.random4Consumed = consumed;
    *outComposition = composition;
    return 1;
}

int dm1_v1_side_door_original_material_receipt_pc34(
    int relForward,
    int relSide,
    int doorState,
    int doorVertical,
    int panelGraphic,
    const DM1_V1_DoorSourceMaterialPc34* materials,
    int materialCount,
    DM1_SideDoorOriginalMaterialReceiptPc34* outReceipt)
{
    DM1_SideDoorRenderPlanPc34 plan;
    DM1_SideDoorOriginalMaterialReceiptPc34 receipt;
    DM1_SideDoorBlitPc34 panelBlits[2];
    int panelCount;
    int i;

    if (!outReceipt) {
        return 0;
    }
    memset(outReceipt, 0, sizeof(*outReceipt));
    memset(&receipt, 0, sizeof(receipt));
    if (doorState == 0 ||
        !dm1_v1_side_door_render_plan_for_rel_pc34(
            relForward, relSide, &plan)) {
        return 0;
    }
    receipt.valid = 1;
    receipt.relForward = relForward;
    receipt.relSide = relSide;
    receipt.depthIndex = plan.depthIndex;
    receipt.doorState = doorState;
    receipt.panelVisible = 1;
    receipt.frameCount = plan.frameCount;

    for (i = 0; i < plan.frameCount; ++i) {
        const DM1_SideDoorBlitPc34* frame =
            i == 0 ? &plan.frameA : &plan.frameB;
        if (frame->width <= 0 || receipt.blitCount >=
                DM1_SIDE_DOOR_HOST_MATERIAL_MAX_BLITS) {
            return 0;
        }
        receipt.blits[receipt.blitCount++] = *frame;
    }
    panelCount = dm1_v1_side_door_panel_blits_for_draw_pc34(
        &plan, doorState, doorVertical, panelBlits);
    if (panelCount <= 0 || receipt.blitCount + panelCount >
            DM1_SIDE_DOOR_HOST_MATERIAL_MAX_BLITS) {
        return 0;
    }
    for (i = 0; i < panelCount; ++i) {
        if (panelGraphic >= 0) {
            panelBlits[i].graphicIndex = panelGraphic;
        }
        receipt.blits[receipt.blitCount++] = panelBlits[i];
    }
    for (i = 0; i < receipt.blitCount; ++i) {
        DM1_V1_DoorSourceBlitPc34 blit;
        uint32_t hash;
        blit.graphicIndex = receipt.blits[i].graphicIndex;
        blit.srcX = receipt.blits[i].srcX;
        blit.srcY = receipt.blits[i].srcY;
        blit.width = receipt.blits[i].width;
        blit.height = receipt.blits[i].height;
        if (!DM1_V1_DoorSourceMaterialForBlitPc34(
                materials, materialCount, &blit, &hash)) {
            return 0;
        }
        receipt.sourcePixelsFNV1a[i] = hash;
    }
    *outReceipt = receipt;
    return 1;
}
