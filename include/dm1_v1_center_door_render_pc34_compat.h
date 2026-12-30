#ifndef FIRESTAFF_DM1_V1_CENTER_DOOR_RENDER_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_CENTER_DOOR_RENDER_PC34_COMPAT_H

#include "dm1_v1_door_source_material_pc34_compat.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DM1_CenterDoorBlitPc34 {
    int graphicIndex;
    int srcX;
    int srcY;
    int dstX;
    int dstY;
    int width;
    int height;
} DM1_CenterDoorBlitPc34;

typedef struct DM1_CenterDoorRenderPlanPc34 {
    int depthIndex;
    int relForward;
    int relSide;
    DM1_CenterDoorBlitPc34 frameA;
    DM1_CenterDoorBlitPc34 frameB;
    DM1_CenterDoorBlitPc34 frameC;
    int frameCount;
    DM1_CenterDoorBlitPc34 closedPanel;
} DM1_CenterDoorRenderPlanPc34;

enum {
    DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS = 5
};

typedef struct DM1_CenterDoorHostMaterialReceiptPc34 {
    int valid;
    int depthIndex;
    int doorState;
    int panelVisible;
    int frameCount;
    int blitCount;
    int panelFlipMask;
    DM1_CenterDoorBlitPc34 blits[DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS];
} DM1_CenterDoorHostMaterialReceiptPc34;

int dm1_v1_f0111_animated_door_flip_mask_pc34(
    int currentMapDoorSet, int doorState, int random4,
    int* outRandomDrawConsumed);
/* Apply F1006/F1030 to the temporary door before F0109 adds special masks. */
int dm1_v1_f0111_flip_composite_pc34(
    unsigned char* pixels, size_t capacity, int width, int height, int flipMask);

/* Map a door-state clipped source coordinate through F0111's final
 * whole-temporary-bitmap flip.  The flip is intentionally relative to the
 * complete native panel, never to the visible opening segment. */
int dm1_v1_f0111_composed_source_xy_pc34(
    int bitmapWidth, int bitmapHeight,
    int clippedSourceX, int clippedSourceY, int flipMask,
    int* outSourceX, int* outSourceY);

typedef struct DM1_CenterDoorOriginalMaterialReceiptPc34 {
    DM1_CenterDoorHostMaterialReceiptPc34 plan;
    int sourceMaterialCount;
    uint32_t sourcePixelsFNV1a[DM1_CENTER_DOOR_HOST_MATERIAL_MAX_BLITS];
} DM1_CenterDoorOriginalMaterialReceiptPc34;

typedef DM1_CenterDoorBlitPc34 DM1_DoorZoneBlitPc34;

/* The one or two F0111 panel blits of a door with its zone parent at
 * parentX, parentY and its closed bitmap at closedX, closedY inside it. */
int dm1_v1_door_zone_blits_pc34(
    int depthIndex,
    int parentX,
    int parentY,
    int closedX,
    int closedY,
    int doorState,
    int doorVertical,
    DM1_DoorZoneBlitPc34 outBlits[2]);

int dm1_v1_center_door_render_plan_count_pc34(void);

int dm1_v1_center_door_render_plan_at_pc34(
    int planIndex,
    DM1_CenterDoorRenderPlanPc34* outPlan);

int dm1_v1_center_door_render_plan_for_depth_pc34(
    int depthIndex,
    DM1_CenterDoorRenderPlanPc34* outPlan);

int dm1_v1_center_door_panel_blits_for_cell_pc34(
    int depthIndex,
    int doorState,
    int doorVertical,
    DM1_CenterDoorBlitPc34 outBlits[2]);

int dm1_v1_door_panel_graphic_for_set_depth_pc34(
    int doorSet,
    int depthIndex);
int dm1_v1_door_panel_graphic_for_current_map_depth_pc34(
    const void* dungeon,
    int mapIndex,
    int doorType,
    int depthIndex);
int dm1_v1_center_door_host_material_receipt_pc34(
    int depthIndex,
    int doorState,
    int doorVertical,
    int panelGraphic,
    DM1_CenterDoorHostMaterialReceiptPc34* outReceipt);
int dm1_v1_center_door_original_material_receipt_pc34(
    int depthIndex,
    int doorState,
    int doorVertical,
    int panelGraphic,
    const DM1_V1_DoorSourceMaterialPc34* materials,
    int materialCount,
    DM1_CenterDoorOriginalMaterialReceiptPc34* outReceipt);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_DM1_V1_CENTER_DOOR_RENDER_PC34_COMPAT_H */
