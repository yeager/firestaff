#include "dm1_v1_floor_ornament_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"

#include "firestaff/dm1/v1/G0195_pc34_compat.h"
#include "firestaff/dm1/v1/G0206_pc34_compat.h"

enum {
    DM1_FLOOR_ORNAMENT_FOOTPRINTS_BASE_PC34 = 379,
    DM1_FLOOR_ORNAMENT_FOOTPRINTS_INDEX_PC34 = 15,
    DM1_FLOOR_ORNAMENT_BASE_PC34 = 385,
    DM1_FLOOR_ORNAMENT_VARIANTS_PC34 = 6
};

typedef struct DM1_FloorOrnamentSlotPc34 {
    int relForward;
    int relSide;
    int frameIndex;
    int increment;
} DM1_FloorOrnamentSlotPc34;

/* ReDMCSB DUNVIEW.C F0108 uses G0195 to select a G0206 coordinate set and
 * G0191 to select a native bitmap increment.  PC34 G0195 is all zero, so
 * every floor ornament visible slot uses G0206 set 0. */
static const DM1_FloorOrnamentSlotPc34 s_floorSlots[] = {
    {3, -1, 0, 0}, {3, 0, 1, 1}, {3, 1, 2, 0},
    {2, -1, 3, 2}, {2, 0, 4, 3}, {2, 1, 5, 2},
    {1, -1, 6, 4}, {1, 0, 7, 5}, {1, 1, 8, 4}
};

static const DM1_FloorOrnamentSlotPc34*
dm1_v1_floor_ornament_slot_pc34(int relForward, int relSide)
{
    int i;
    for (i = 0; i < (int)(sizeof(s_floorSlots) / sizeof(s_floorSlots[0])); ++i) {
        if (s_floorSlots[i].relForward == relForward &&
            s_floorSlots[i].relSide == relSide) {
            return &s_floorSlots[i];
        }
    }
    return 0;
}

static int
dm1_v1_floor_ornament_fill_source_plan_pc34(
    const DM1_FloorOrnamentSlotPc34* slot,
    DM1_FloorOrnamentRenderPlanPc34* outPlan)
{
    int coordSet;
    int x1;
    int x2;
    int y1;
    int y2;
    if (!slot || !outPlan) {
        return 0;
    }
    coordSet = dm1_v1_g0195_get_pc34(slot->frameIndex);
    x1 = dm1_v1_g0206_get_pc34(coordSet, slot->frameIndex, 0);
    x2 = dm1_v1_g0206_get_pc34(coordSet, slot->frameIndex, 1);
    y1 = dm1_v1_g0206_get_pc34(coordSet, slot->frameIndex, 2);
    y2 = dm1_v1_g0206_get_pc34(coordSet, slot->frameIndex, 3);
    if (coordSet < 0 || x1 < 0 || x2 < 0 || y1 < 0 || y2 < 0) {
        return 0;
    }
    outPlan->relForward = slot->relForward;
    outPlan->relSide = slot->relSide;
    outPlan->increment = slot->increment;
    outPlan->flipHorizontal = slot->relSide > 0;
    outPlan->blit.graphicIndex = 0;
    outPlan->blit.srcX = 0;
    outPlan->blit.srcY = 0;
    outPlan->blit.dstX = x1;
    outPlan->blit.dstY = y1;
    outPlan->blit.width = x2 - x1 + 1;
    outPlan->blit.height = y2 - y1 + 1;
    return outPlan->blit.width > 0 && outPlan->blit.height > 0;
}

int dm1_v1_floor_ornament_flip_pc34(int relForward, int relSide,
                                    int globalOrnamentIndex, int flippedWalls)
{
    /* DUNVIEW.C F0108:3977-3985 flips D1R/D2R/D3R unconditionally.
     * Only C15 footprints also follow G0076 on D1C/D2C/D3C. */
    if (relForward < 1 || relForward > 3 || relSide < -1 || relSide > 1)
        return 0;
    return relSide > 0 ||
        (relSide == 0 &&
         globalOrnamentIndex == DM1_FLOOR_ORNAMENT_FOOTPRINTS_INDEX_PC34 &&
         flippedWalls != 0);
}

int dm1_v1_floor_ornament_source_x_pc34(int nativeWidth, int offset,
                                        int flipHorizontal)
{
    if (nativeWidth <= 0 || offset < 0 || offset >= nativeWidth) return -1;
    return flipHorizontal ? nativeWidth - 1 - offset : offset;
}

int dm1_v1_floor_ornament_outer_plan_pc34(
    int relSide, int globalOrnamentIndex, int nativeWidth, int nativeHeight,
    DM1_FloorOrnamentRenderPlanPc34* outPlan)
{
    int x, y, left, top, right, bottom, graphic;
    if (!outPlan || globalOrnamentIndex < 0 || globalOrnamentIndex > 15 ||
        (relSide != -2 && relSide != 2) ||
        nativeWidth <= 0 || nativeWidth > 65535 ||
        nativeHeight <= 0 || nativeHeight > 65535) return 0;
    graphic = dm1_v1_floor_ornament_graphic_index_pc34(globalOrnamentIndex, 0);
    if (graphic < 0) return 0;
    /* PC34 C1500/C1501 are centered on (-19,69)/(243,69).
     * COORD.C F0635 centers the native bitmap using (size+1)/2;
     * its parent is the 224x136 viewport. F0791 clips after flipping. */
    x = (relSide < 0 ? -19 : 243) - ((nativeWidth + 1) >> 1);
    y = 69 - ((nativeHeight + 1) >> 1);
    left = x < 0 ? 0 : x;
    top = y < 0 ? 0 : y;
    right = x + nativeWidth < 224 ? x + nativeWidth : 224;
    bottom = y + nativeHeight < 136 ? y + nativeHeight : 136;
    if (right <= left || bottom <= top) return 0;
    outPlan->relForward = 3;
    outPlan->relSide = relSide;
    outPlan->increment = 0;
    /* F0108:3989-3998 does not include C00/C01 D3L2/D3R2 in
     * the F20E horizontal-flip conditions, even for footprints. */
    outPlan->flipHorizontal = 0;
    outPlan->blit.graphicIndex = graphic;
    outPlan->blit.srcX = left - x;
    outPlan->blit.srcY = top - y;
    outPlan->blit.dstX = left;
    outPlan->blit.dstY = top;
    outPlan->blit.width = right - left;
    outPlan->blit.height = bottom - top;
    return 1;
}

int dm1_v1_floor_ornament_native_plan_pc34(
    int relForward, int relSide, int globalOrnamentIndex,
    int nativeWidth, int nativeHeight, int flippedWalls,
    DM1_FloorOrnamentRenderPlanPc34* outPlan)
{
    /* I34E C696 C1502..C1510, relative to viewport zone C4.
     * COORD.C F0635 centers type 0; D1L/D1R use types 8/6.
     * DUNVIEW.C F0108:3989-3998 uses these zones on PC34,
     * while G0206 describes the older MEDIA009 rendering path. */
    static const int anchors[9][3] = {
        {0, 52, 70}, {0, 112, 70}, {0, 173, 70},
        {0, 31, 83}, {0, 112, 83}, {0, 197, 83},
        {8, 0, 107}, {0, 112, 106}, {6, 223, 107}
    };
    const DM1_FloorOrnamentSlotPc34* slot =
        dm1_v1_floor_ornament_slot_pc34(relForward, relSide);
    int type, x, y, left, top, right, bottom, graphic;
    if (!slot || !outPlan || globalOrnamentIndex < 0 ||
        globalOrnamentIndex > 15 || nativeWidth <= 0 ||
        nativeWidth > 65535 || nativeHeight <= 0 || nativeHeight > 65535)
        return 0;
    graphic = dm1_v1_floor_ornament_graphic_index_pc34(
        globalOrnamentIndex, slot->increment);
    if (graphic < 0) return 0;
    type = anchors[slot->frameIndex][0];
    x = anchors[slot->frameIndex][1];
    y = anchors[slot->frameIndex][2];
    if (type == 0) {
        x -= (nativeWidth + 1) >> 1;
        y -= (nativeHeight + 1) >> 1;
    } else {
        if (type == 6) x -= nativeWidth - 1;
        y -= (nativeHeight + 1) >> 1;
    }
    left = x < 0 ? 0 : x;
    top = y < 0 ? 0 : y;
    right = x + nativeWidth < 224 ? x + nativeWidth : 224;
    bottom = y + nativeHeight < 136 ? y + nativeHeight : 136;
    if (right <= left || bottom <= top) return 0;
    outPlan->relForward = relForward;
    outPlan->relSide = relSide;
    outPlan->increment = slot->increment;
    outPlan->flipHorizontal = dm1_v1_floor_ornament_flip_pc34(
        relForward, relSide, globalOrnamentIndex, flippedWalls);
    outPlan->blit.graphicIndex = graphic;
    outPlan->blit.srcX = left - x;
    outPlan->blit.srcY = top - y;
    outPlan->blit.dstX = left;
    outPlan->blit.dstY = top;
    outPlan->blit.width = right - left;
    outPlan->blit.height = bottom - top;
    return 1;
}

int dm1_v1_floor_footprints_visible_pc34(
    const DM1_V1_NeedsScentListPc34Compat *scents, int mapIndex,
    int mapX, int mapY, unsigned char square, int firstScent, int lastScent)
{
    int allowed, ordinal;
    if (!scents || scents->count > DM1_V1_NEEDS_SCENT_CAPACITY ||
        mapIndex < 0 || mapIndex > 65535 || mapX < 0 || mapX > 65535 ||
        mapY < 0 || mapY > 65535 || firstScent < 0 || lastScent < 0 ||
        firstScent > scents->count || lastScent > scents->count) return 0;
    /* DUNGEON.C F0172:2625-2719. F0315 searches newest first. */
    switch ((square >> 5) & 7) {
    case DUNGEON_ELEMENT_CORRIDOR:
    case DUNGEON_ELEMENT_TELEPORTER:
    case DUNGEON_ELEMENT_DOOR: allowed = 1; break;
    case DUNGEON_ELEMENT_PIT: allowed = !(square & 8) || (square & 1); break;
    /* Open fake walls fall through to the corridor case in F0172. */
    case DUNGEON_ELEMENT_FAKEWALL: allowed = (square & 4) != 0; break;
    default: allowed = 0; break;
    }
    if (!allowed) return 0;
    ordinal = DM1_V1_Needs_GetScentOrdinalPc34Compat(
        scents, (uint16_t)mapIndex, (uint16_t)mapX, (uint16_t)mapY);
    return ordinal > 0 && ordinal - 1 >= firstScent && ordinal - 1 < lastScent;
}

int dm1_v1_floor_ornament_source_zone_pc34(
    int relForward,
    int relSide,
    DM1_FloorOrnamentRenderPlanPc34* outPlan)
{
    return dm1_v1_floor_ornament_fill_source_plan_pc34(
        dm1_v1_floor_ornament_slot_pc34(relForward, relSide), outPlan);
}

int dm1_v1_floor_ornament_graphic_index_pc34(
    int globalOrnamentIndex,
    int increment)
{
    if (globalOrnamentIndex < 0 || increment < 0 ||
        increment >= DM1_FLOOR_ORNAMENT_VARIANTS_PC34) {
        return -1;
    }
    if (globalOrnamentIndex == DM1_FLOOR_ORNAMENT_FOOTPRINTS_INDEX_PC34) {
        return DM1_FLOOR_ORNAMENT_FOOTPRINTS_BASE_PC34 + increment;
    }
    return DM1_FLOOR_ORNAMENT_BASE_PC34 +
        globalOrnamentIndex * DM1_FLOOR_ORNAMENT_VARIANTS_PC34 + increment;
}

int dm1_v1_floor_ornament_render_plan_pc34(
    int relForward,
    int relSide,
    int globalOrnamentIndex,
    DM1_FloorOrnamentRenderPlanPc34* outPlan)
{
    const DM1_FloorOrnamentSlotPc34* slot =
        dm1_v1_floor_ornament_slot_pc34(relForward, relSide);
    int graphicIndex;
    if (!slot || !outPlan) {
        return 0;
    }
    if (!dm1_v1_floor_ornament_fill_source_plan_pc34(slot, outPlan)) {
        return 0;
    }
    /* G0206 owns both the source crop and its destination zone.  Do not
     * replace it with hand-tuned host rectangles: that moved pressure plates
     * and footprints into the wrong perspective cell at D1/D2. */
    graphicIndex = dm1_v1_floor_ornament_graphic_index_pc34(
        globalOrnamentIndex, outPlan->increment);
    if (graphicIndex < 0) {
        return 0;
    }
    outPlan->blit.graphicIndex = graphicIndex;
    return 1;
}

int dm1_v1_floor_ornament_render_plan_at_pc34(
    int planIndex,
    int globalOrnamentIndex,
    DM1_FloorOrnamentRenderPlanPc34* outPlan)
{
    const DM1_FloorOrnamentSlotPc34* slot;
    int graphicIndex;
    if (planIndex < 0 ||
        planIndex >= (int)(sizeof(s_floorSlots) / sizeof(s_floorSlots[0])) ||
        !outPlan) {
        return 0;
    }
    slot = &s_floorSlots[planIndex];
    if (!dm1_v1_floor_ornament_fill_source_plan_pc34(slot, outPlan)) {
        return 0;
    }
    graphicIndex = dm1_v1_floor_ornament_graphic_index_pc34(
        globalOrnamentIndex, outPlan->increment);
    if (graphicIndex < 0) {
        return 0;
    }
    outPlan->blit.graphicIndex = graphicIndex;
    return 1;
}

int dm1_v1_floor_ornament_plan_count_pc34(void)
{
    return (int)(sizeof(s_floorSlots) / sizeof(s_floorSlots[0]));
}
