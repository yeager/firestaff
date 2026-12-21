#include "dm1_v1_center_door_render_pc34_compat.h"

#include "memory_dungeon_dat_pc34_compat.h"

#include "firestaff/dm1/v1/G0180_pc34_compat.h"
#include "firestaff/dm1/v1/G0183_pc34_compat.h"
#include "firestaff/dm1/v1/G0186_pc34_compat.h"

#include <string.h>

enum {
    DM1_GFX_DOOR_SIDE_D1_PC34 = 87,
    DM1_GFX_DOOR_SIDE_D2_PC34 = 88,
    DM1_GFX_DOOR_SIDE_D3_PC34 = 89,
    DM1_GFX_DOOR_FRAME_TOP_D1_PC34 = 91,
    DM1_GFX_DOOR_FRAME_TOP_D2_PC34 = 92,
    DM1_GFX_DOOR_SET0_D3_PC34 = 246,
    DM1_GFX_DOOR_SET0_D2_PC34 = 247,
    DM1_GFX_DOOR_SET0_D1_PC34 = 248
};

/* ReDMCSB: DUNVIEW.C F0111 lines ~4218-4337 owns center-door
 * panel composition. G0186/G0183/G0180 are the PC34 DOOR_FRAMES rows
 * for D1C/D2C/D3C; M11 only consumes these render plans. */
static const DM1_CenterDoorRenderPlanPc34 s_centerDoorPlans[] = {
    {
        0, 1, 0,
        {DM1_GFX_DOOR_FRAME_TOP_D1_PC34, 0, 0, 61,  12, 102, 4},
        {DM1_GFX_DOOR_SIDE_D1_PC34,      0, 0, 44,  13, 25,  94},
        {DM1_GFX_DOOR_SIDE_D1_PC34,      0, 0, 155, 13, 25,  94},
        3,
        {DM1_GFX_DOOR_SET0_D1_PC34,      0, 0, 64,  16, 96,  86}
    },
    {
        1, 2, 0,
        {DM1_GFX_DOOR_FRAME_TOP_D2_PC34, 0, 0, 77,  21, 70, 3},
        {DM1_GFX_DOOR_SIDE_D2_PC34,      0, 0, 65,  21, 18, 65},
        {DM1_GFX_DOOR_SIDE_D2_PC34,      0, 0, 141, 21, 18, 65},
        3,
        {DM1_GFX_DOOR_SET0_D2_PC34,      0, 0, 80,  24, 64, 59}
    },
    {
        2, 3, 0,
        {DM1_GFX_DOOR_SIDE_D3_PC34,      0, 0, 82,  27, 10, 42},
        {DM1_GFX_DOOR_SIDE_D3_PC34,      0, 0, 132, 27, 10, 42},
        {0},
        2,
        {DM1_GFX_DOOR_SET0_D3_PC34,      0, 0, 90,  30, 44, 38}
    }
};

static int center_door_frame_get_pc34(int depthIndex,
                                      int frameIndex,
                                      int valueIndex)
{
    switch (depthIndex) {
        case 0:
            return dm1_v1_g0186_get_pc34(frameIndex, valueIndex);
        case 1:
            return dm1_v1_g0183_get_pc34(frameIndex, valueIndex);
        case 2:
            return dm1_v1_g0180_get_pc34(frameIndex, valueIndex);
        default:
            return -1;
    }
}

static int center_door_graphic_for_depth_pc34(int depthIndex)
{
    if (depthIndex == 0) {
        return DM1_GFX_DOOR_SET0_D1_PC34;
    }
    if (depthIndex == 1) {
        return DM1_GFX_DOOR_SET0_D2_PC34;
    }
    if (depthIndex == 2) {
        return DM1_GFX_DOOR_SET0_D3_PC34;
    }
    return -1;
}

static int center_door_frame_blit_pc34(int depthIndex,
                                       int frameIndex,
                                       DM1_CenterDoorBlitPc34* outBlit)
{
    int x1;
    int x2;
    int y1;
    int y2;
    int srcX;
    int srcY;
    int graphic;
    if (!outBlit) {
        return 0;
    }
    graphic = center_door_graphic_for_depth_pc34(depthIndex);
    x1 = center_door_frame_get_pc34(depthIndex, frameIndex, 0);
    x2 = center_door_frame_get_pc34(depthIndex, frameIndex, 1);
    y1 = center_door_frame_get_pc34(depthIndex, frameIndex, 2);
    y2 = center_door_frame_get_pc34(depthIndex, frameIndex, 3);
    srcX = center_door_frame_get_pc34(depthIndex, frameIndex, 6);
    srcY = center_door_frame_get_pc34(depthIndex, frameIndex, 7);
    if (graphic < 0 || x1 < 0 || x2 < x1 || y1 < 0 || y2 < y1 ||
        srcX < 0 || srcY < 0) {
        return 0;
    }
    outBlit->graphicIndex = graphic;
    outBlit->srcX = srcX;
    outBlit->srcY = srcY;
    outBlit->dstX = x1;
    outBlit->dstY = y1;
    outBlit->width = x2 - x1 + 1;
    outBlit->height = y2 - y1 + 1;
    return 1;
}

int dm1_v1_center_door_render_plan_count_pc34(void)
{
    return (int)(sizeof(s_centerDoorPlans) / sizeof(s_centerDoorPlans[0]));
}

int dm1_v1_center_door_render_plan_at_pc34(
    int planIndex,
    DM1_CenterDoorRenderPlanPc34* outPlan)
{
    if (!outPlan ||
        planIndex < 0 ||
        planIndex >= dm1_v1_center_door_render_plan_count_pc34()) {
        return 0;
    }
    *outPlan = s_centerDoorPlans[planIndex];
    return 1;
}

int dm1_v1_center_door_render_plan_for_depth_pc34(
    int depthIndex,
    DM1_CenterDoorRenderPlanPc34* outPlan)
{
    if (!outPlan || depthIndex < 0 ||
        depthIndex >= dm1_v1_center_door_render_plan_count_pc34()) {
        return 0;
    }
    *outPlan = s_centerDoorPlans[depthIndex];
    return 1;
}

int dm1_v1_center_door_panel_blits_for_cell_pc34(
    int depthIndex,
    int doorState,
    int doorVertical,
    DM1_CenterDoorBlitPc34 outBlits[2])
{
    DM1_CenterDoorRenderPlanPc34 plan;
    if (!outBlits || doorState == 0 ||
        !dm1_v1_center_door_render_plan_for_depth_pc34(depthIndex, &plan)) {
        return 0;
    }
    if (!doorVertical && doorState >= 1 && doorState <= 3) {
        int stateIndex = doorState - 1;
        int leftFrame = 4 + stateIndex;
        int rightFrame = 7 + stateIndex;
        if (!center_door_frame_blit_pc34(depthIndex, leftFrame, &outBlits[0])) {
            return 0;
        }
        if (!center_door_frame_blit_pc34(depthIndex, rightFrame, &outBlits[1])) {
            return 0;
        }
        return 2;
    }
    if (doorState >= 1 && doorState <= 3) {
        static const int kDoorOpenSrcY[3][4] = {
            {0, 65, 43, 21},
            {0, 44, 29, 14},
            {0, 27, 17, 7}
        };
        static const int kDoorOpenHeight[3][4] = {
            {0, 23, 45, 67},
            {0, 17, 32, 47},
            {0, 11, 21, 31}
        };
        outBlits[0] = plan.closedPanel;
        outBlits[0].srcY = kDoorOpenSrcY[depthIndex][doorState];
        if (depthIndex == 0) {
            /* ReDMCSB: DUNVIEW.C F0111 lines 4289-4334 applies the D1C
             * thieves-eye mask to the temporary D1C door bitmap before the
             * partly-open F0102/F0791 clip.  The resulting D1C vertical panel
             * blit is one pixel above the closed-panel anchor. */
            outBlits[0].dstY -= 1;
        }
        outBlits[0].height = kDoorOpenHeight[depthIndex][doorState];
        return 1;
    }
    outBlits[0] = plan.closedPanel;
    return 1;
}

int dm1_v1_door_panel_graphic_for_set_depth_pc34(
    int doorSet,
    int depthIndex)
{
    int depthOffset;
    if (doorSet < 0 || depthIndex < 0 || depthIndex > 2) {
        return -1;
    }
    /* ReDMCSB F0095_DUNGEONVIEW_LoadDoorSet:
     * D3 = M633 + doorSet * 3 + 0
     * D2 = M633 + doorSet * 3 + 1
     * D1 = M633 + doorSet * 3 + 2. */
    depthOffset = 2 - depthIndex;
    return DM1_GFX_DOOR_SET0_D3_PC34 + doorSet * 3 + depthOffset;
}

int dm1_v1_door_panel_graphic_for_current_map_depth_pc34(
    const void* dungeon,
    int mapIndex,
    int doorType,
    int depthIndex)
{
    const struct DungeonDatState_Compat* source =
        (const struct DungeonDatState_Compat*)dungeon;
    const struct DungeonMapDesc_Compat* map;
    int doorSet;

    if (!source || !source->maps ||
        mapIndex < 0 || mapIndex >= (int)source->header.mapCount ||
        (doorType != 0 && doorType != 1)) {
        return -1;
    }
    map = &source->maps[mapIndex];

    /* ReDMCSB DUNGEON.C F0174 copies Map.DoorSet0 and Map.DoorSet1 into
     * G0275_as_CurrentMapDoorInfo.  A DOOR Thing's one-bit Type selects
     * between those two map-owned sets; it is not itself the set number.
     * F0095/F0111 then select M633 + DoorSet * 3 + depth.  Treating Type as
     * DoorSet happened to work on DoorSet0/1 maps but replaced real iron
     * and Ra panels (sets 2/3) with portcullis/wood graphics. */
    doorSet = doorType ? (int)map->doorSet1 : (int)map->doorSet0;
    if (doorSet < 0 || doorSet > 3) {
        return -1;
    }
    return dm1_v1_door_panel_graphic_for_set_depth_pc34(
        doorSet, depthIndex);
}

int dm1_v1_center_door_host_material_receipt_pc34(
    int depthIndex,
    int doorState,
    int doorVertical,
    int panelGraphic,
    DM1_CenterDoorHostMaterialReceiptPc34* outReceipt) {
    DM1_CenterDoorRenderPlanPc34 plan;
    int panelCount = 0;
    int i;
    if (!outReceipt) {
        return 0;
    }
    memset(outReceipt, 0, sizeof(*outReceipt));
    if (!dm1_v1_center_door_render_plan_for_depth_pc34(depthIndex, &plan)) {
        return 0;
    }
    outReceipt->valid = 1;
    outReceipt->depthIndex = depthIndex;
    outReceipt->doorState = doorState;
    outReceipt->frameCount = plan.frameCount;
    outReceipt->panelVisible = doorState != 0;
    if (plan.frameA.width > 0) outReceipt->blits[outReceipt->blitCount++] = plan.frameA;
    if (plan.frameB.width > 0) outReceipt->blits[outReceipt->blitCount++] = plan.frameB;
    if (plan.frameC.width > 0) outReceipt->blits[outReceipt->blitCount++] = plan.frameC;
    if (outReceipt->panelVisible &&
        outReceipt->blitCount < DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS) {
        DM1_CenterDoorBlitPc34 panels[2];
        panelCount = dm1_v1_center_door_panel_blits_for_cell_pc34(
            depthIndex, doorState, doorVertical, panels);
        for (i = 0; i < panelCount &&
             outReceipt->blitCount < DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS; ++i) {
            if (panelGraphic >= 0) {
                panels[i].graphicIndex = panelGraphic;
            }
            outReceipt->blits[outReceipt->blitCount++] = panels[i];
        }
    }
    return outReceipt->blitCount >= outReceipt->frameCount;
}

int dm1_v1_f0111_animated_door_flip_mask_pc34(
    int currentMapDoorSet, int doorState, int random4,
    int* outRandomDrawConsumed)
{
    if (outRandomDrawConsumed) *outRandomDrawConsumed = 0;
    if (currentMapDoorSet < 0 || currentMapDoorSet > 3 ||
        doorState < 0 || doorState > 5 || random4 < 0 || random4 > 3) return -1;
    /* G0254 makes set 3 alone animated; F0111:4272-4273 consumes exactly
     * one M004_RANDOM(4), whose bits are horizontal and vertical flip. */
    if (currentMapDoorSet != 3 || doorState == 0) return 0;
    if (outRandomDrawConsumed) *outRandomDrawConsumed = 1;
    return random4;
}

/* F0111: F1006/F1030 flip G0074 after the ordinary ornament and
 * before F0109 adds the Thieves Eye and destroyed masks. */
int dm1_v1_f0111_flip_composite_pc34(
    unsigned char* pixels, size_t capacity, int width, int height, int flipMask)
{
    if (!pixels || width <= 0 || height <= 0 || flipMask < 0 || flipMask > 3 ||
        (size_t)width > capacity / (size_t)height) return 0;
    if (!flipMask) return 1;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int sx, sy;
            size_t a, b;
            unsigned char tmp;
            if (!dm1_v1_f0111_composed_source_xy_pc34(
                    width, height, x, y, flipMask, &sx, &sy)) return 0;
            a = (size_t)y * (size_t)width + (size_t)x;
            b = (size_t)sy * (size_t)width + (size_t)sx;
            if (a >= b) continue;
            tmp = pixels[a];
            pixels[a] = pixels[b];
            pixels[b] = tmp;
        }
    }
    return 1;
}

int dm1_v1_f0111_composed_source_xy_pc34(
    int bitmapWidth, int bitmapHeight,
    int clippedSourceX, int clippedSourceY, int flipMask,
    int* outSourceX, int* outSourceY)
{
    if (!outSourceX || !outSourceY || bitmapWidth <= 0 || bitmapHeight <= 0 ||
        clippedSourceX < 0 || clippedSourceX >= bitmapWidth ||
        clippedSourceY < 0 || clippedSourceY >= bitmapHeight ||
        flipMask < 0 || flipMask > 3) return 0;
    *outSourceX = (flipMask & 1)
        ? bitmapWidth - 1 - clippedSourceX : clippedSourceX;
    *outSourceY = (flipMask & 2)
        ? bitmapHeight - 1 - clippedSourceY : clippedSourceY;
    return 1;
}

int dm1_v1_center_door_original_material_receipt_pc34(
    int depthIndex,
    int doorState,
    int doorVertical,
    int panelGraphic,
    const DM1_V1_DoorSourceMaterialPc34* materials,
    int materialCount,
    DM1_CenterDoorOriginalMaterialReceiptPc34* outReceipt)
{
    DM1_CenterDoorOriginalMaterialReceiptPc34 receipt;
    int i;

    if (!outReceipt) {
        return 0;
    }
    memset(outReceipt, 0, sizeof(*outReceipt));
    memset(&receipt, 0, sizeof(receipt));
    if (!dm1_v1_center_door_host_material_receipt_pc34(
            depthIndex, doorState, doorVertical, panelGraphic, &receipt.plan) ||
        receipt.plan.blitCount <= 0) {
        return 0;
    }
    for (i = 0; i < receipt.plan.blitCount; ++i) {
        const DM1_CenterDoorBlitPc34* source = &receipt.plan.blits[i];
        DM1_V1_DoorSourceBlitPc34 blit;
        uint32_t hash;
        blit.graphicIndex = source->graphicIndex;
        blit.srcX = source->srcX;
        blit.srcY = source->srcY;
        blit.width = source->width;
        blit.height = source->height;
        if (!DM1_V1_DoorSourceMaterialForBlitPc34(
                materials, materialCount, &blit, &hash)) {
            return 0;
        }
        receipt.sourcePixelsFNV1a[i] = hash;
        ++receipt.sourceMaterialCount;
    }
    if (receipt.sourceMaterialCount != receipt.plan.blitCount) {
        return 0;
    }
    *outReceipt = receipt;
    return 1;
}
