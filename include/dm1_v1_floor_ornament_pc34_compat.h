#ifndef FIRESTAFF_DM1_V1_FLOOR_ORNAMENT_PC34_COMPAT_H
#define FIRESTAFF_DM1_V1_FLOOR_ORNAMENT_PC34_COMPAT_H

#include "dm1_v1_champion_needs_pc34_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DM1_FloorOrnamentBlitPc34 {
    int graphicIndex;
    int srcX;
    int srcY;
    int dstX;
    int dstY;
    int width;
    int height;
} DM1_FloorOrnamentBlitPc34;

typedef struct DM1_FloorOrnamentRenderPlanPc34 {
    int relForward;
    int relSide;
    int increment;
    int flipHorizontal;
    DM1_FloorOrnamentBlitPc34 blit;
} DM1_FloorOrnamentRenderPlanPc34;

/* F0108 flips center footprints when the wall/footprint parity is set. */
int dm1_v1_floor_ornament_flip_pc34(int relForward, int relSide,
                                    int globalOrnamentIndex, int flippedWalls);

/* F0791 clips a horizontally flipped native bitmap from its right edge. */
int dm1_v1_floor_ornament_source_x_pc34(int nativeWidth, int offset,
                                        int flipHorizontal);

/* F0635/F0791 resolve C1500/C1501 from the native bitmap dimensions. */
int dm1_v1_floor_ornament_outer_plan_pc34(
    int relSide, int globalOrnamentIndex, int nativeWidth, int nativeHeight,
    DM1_FloorOrnamentRenderPlanPc34* outPlan);

/* PC34 C696/F0635 places the native bitmap at C1502..C1510. */
int dm1_v1_floor_ornament_native_plan_pc34(
    int relForward, int relSide, int globalOrnamentIndex,
    int nativeWidth, int nativeHeight, int flippedWalls,
    DM1_FloorOrnamentRenderPlanPc34* outPlan);

/* F0172/F0315: source scent window and square determine the C15 overlay. */
int dm1_v1_floor_footprints_visible_pc34(
    const DM1_V1_NeedsScentListPc34Compat *scents, int mapIndex,
    int mapX, int mapY, unsigned char square, int firstScent, int lastScent);

int dm1_v1_floor_ornament_source_zone_pc34(
    int relForward,
    int relSide,
    DM1_FloorOrnamentRenderPlanPc34* outPlan);

int dm1_v1_floor_ornament_render_plan_pc34(
    int relForward,
    int relSide,
    int globalOrnamentIndex,
    DM1_FloorOrnamentRenderPlanPc34* outPlan);

int dm1_v1_floor_ornament_render_plan_at_pc34(
    int planIndex,
    int globalOrnamentIndex,
    DM1_FloorOrnamentRenderPlanPc34* outPlan);

int dm1_v1_floor_ornament_graphic_index_pc34(
    int globalOrnamentIndex,
    int increment);

int dm1_v1_floor_ornament_plan_count_pc34(void);

#ifdef __cplusplus
}
#endif



#endif /* FIRESTAFF_DM1_V1_FLOOR_ORNAMENT_PC34_COMPAT_H */
