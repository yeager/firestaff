#include "dm1_v1_door_ornament_render_pc34_compat.h"
#include "dm1_v1_ornament_cache_owner_pc34_compat.h"
#include <limits.h>

enum {
    DM1_GFX_DOOR_ORNAMENT_BASE_PC34 = 441,
    DM1_GFX_DOOR_MASK_DESTROYED_PC34 = 439,
    DM1_DOOR_ORNAMENT_COUNT_PC34 = 12,
    DM1_DOOR_MASK_DESTROYED_PC34 = 15,
    DM1_DOOR_MASK_THIEVES_EYE_PC34 = 16,
    DM1_DOOR_ORNAMENT_TRANSPARENT_COLOR_PC34 = 9
};

static const unsigned char s_doorOrnamentCoordSetByGlobal[12] = {
    0, 1, 1, 1, 0, 1, 2, 1, 1, 1, 1, 1
};

/* I34E C696 C2000..C2008 are native door-bitmap anchors.
 * F0109 uses C2000 + CoordinateSet*3 + depth (D3, D2, D1).
 * G0207 belongs to the older MEDIA009 path and cannot place I34E bitmaps. */
static const int s_doorOrnamentTop[3] = {13, 17, 22};
static const int s_doorOrnamentCenterY[3] = {0, -2, 0};
static const int s_doorOrnamentRightX[3] = {6, 8, 12};
static const int s_doorOrnamentBottom[3] = {-1, -8, -8};

static const unsigned char s_doorOrnamentPaletteD3[16] = {
    0, 12, 1, 3, 4, 3, 0, 6, 3, 9, 10, 11, 0, 2, 0, 13
};

static const unsigned char s_doorOrnamentPaletteD2[16] = {
    0, 1, 2, 3, 4, 3, 6, 7, 5, 9, 10, 11, 12, 13, 14, 15
};

static void copy_palette(unsigned char dst[16], const unsigned char src[16])
{
    int i;
    for (i = 0; i < 16; ++i) {
        dst[i] = src[i];
    }
}

int dm1_v1_door_ornament_info_for_global_pc34(
    int globalIndex,
    DM1_DoorOrnamentInfoPc34* outInfo)
{
    /* STARTUP2.C:691-701 assigns the two special masks separately from
     * the 12 ordinary G0196 entries in DUNVIEW.C:1018-1030. Both DM1
     * and CSB use this G0103 table. Indices 12..14 have no entry. */
    if (!outInfo || globalIndex < 0 ||
        (globalIndex >= DM1_DOOR_ORNAMENT_COUNT_PC34 &&
         globalIndex < DM1_DOOR_MASK_DESTROYED_PC34) ||
        globalIndex > DM1_DOOR_MASK_THIEVES_EYE_PC34) {
        return 0;
    }
    outInfo->globalIndex = globalIndex;
    outInfo->graphicIndex = globalIndex >= DM1_DOOR_MASK_DESTROYED_PC34 ?
        DM1_GFX_DOOR_MASK_DESTROYED_PC34 + globalIndex - DM1_DOOR_MASK_DESTROYED_PC34 :
        DM1_GFX_DOOR_ORNAMENT_BASE_PC34 + globalIndex;
    outInfo->coordSet = globalIndex < DM1_DOOR_ORNAMENT_COUNT_PC34 ?
        s_doorOrnamentCoordSetByGlobal[globalIndex] : 1;
    return 1;
}

int dm1_v1_door_ornament_info_for_ordinal_pc34(
    int ornamentOrdinal,
    int cacheLoaded,
    const int localToGlobal[16],
    DM1_DoorOrnamentInfoPc34* outInfo)
{
    int localIndex;
    int globalIndex;
    if (ornamentOrdinal <= 0 || !outInfo) {
        return 0;
    }
    localIndex = ornamentOrdinal - 1;
    if (localIndex < 0 || localIndex >= 16) {
        return 0;
    }
    /* F0173 owns map-local ordinal translation. A missing DUNGEON.DAT table
     * cannot name a graphic reliably, so callers must leave it unrendered. */
    if (!dm1_v1_ornament_cache_global_index_pc34(
            cacheLoaded, localToGlobal, 16, ornamentOrdinal, &globalIndex)) {
        return 0;
    }
    /* Map-local ordinals refer only to ordinary ornaments, never the
     * separately initialized destroyed/thieves-eye mask slots. */
    if (globalIndex >= DM1_DOOR_ORNAMENT_COUNT_PC34) return 0;
    return dm1_v1_door_ornament_info_for_global_pc34(globalIndex, outInfo);
}

int dm1_v1_door_ornament_render_plan_pc34(
    int globalIndex,
    int depthIndex,
    const DM1_DoorOrnamentPanelPc34* panel,
    int sourceWidth,
    int sourceHeight,
    DM1_DoorOrnamentRenderPlanPc34* outPlan)
{
    DM1_DoorOrnamentInfoPc34 info;
    static const int panelWidth[3] = {96, 64, 44};
    static const int panelHeight[3] = {88, 61, 38};
    static const int scale[3] = {32, 21, 14};
    int view, w, h, x, y, left, right, top, bottom;

    if (!panel || !outPlan || sourceWidth <= 0 || sourceHeight <= 0 ||
        sourceWidth > 65535 || sourceHeight > 65535 ||
        depthIndex < 0 || depthIndex > 2 || panel->srcY < 0 ||
        panel->srcY > panelHeight[depthIndex] ||
        panel->width <= 0 || panel->height <= 0 ||
        panel->height > 65535 ||
        !dm1_v1_door_ornament_info_for_global_pc34(globalIndex, &info)) {
        return 0;
    }
    view = 2 - depthIndex;
    w = (sourceWidth * scale[depthIndex] + (scale[depthIndex] >> 1)) >> 5;
    h = (sourceHeight * scale[depthIndex] + (scale[depthIndex] >> 1)) >> 5;
    if (w <= 0 || h <= 0) return 0;
    x = (panelWidth[depthIndex] + 1) >> 1;
    if (info.coordSet == 2) x += s_doorOrnamentRightX[view];
    x -= (w + 1) >> 1;
    if (info.coordSet == 0) {
        y = s_doorOrnamentTop[view];
    } else if (info.coordSet == 1) {
        y = ((panelHeight[depthIndex] + 1) >> 1) +
            s_doorOrnamentCenterY[view] - ((h + 1) >> 1);
    } else {
        y = panelHeight[depthIndex] + s_doorOrnamentBottom[view] - h;
    }
    /* Clip to the complete temporary door and the visible panel slice.
     * The caller supplies the slice's source Y in the native door. */
    left = x < 0 ? 0 : x;
    right = x + w < panelWidth[depthIndex] ? x + w : panelWidth[depthIndex];
    top = y > panel->srcY ? y : panel->srcY;
    bottom = y + h < panel->srcY + panel->height ?
        y + h : panel->srcY + panel->height;
    if (bottom > panelHeight[depthIndex]) bottom = panelHeight[depthIndex];
    if (right <= left || bottom <= top) return 0;
    outPlan->graphicIndex = info.graphicIndex;
    outPlan->srcX = (int)((long long)(left - x) * sourceWidth / w);
    outPlan->srcY = (int)((long long)(top - y) * sourceHeight / h);
    outPlan->srcW = (int)((long long)(right - x) * sourceWidth / w) - outPlan->srcX;
    outPlan->srcH = (int)((long long)(bottom - y) * sourceHeight / h) - outPlan->srcY;
    if (outPlan->srcW <= 0 || outPlan->srcH <= 0) return 0;
    if ((long long)panel->dstX + left > INT_MAX ||
        (long long)panel->dstY + top - panel->srcY > INT_MAX) return 0;
    outPlan->dstX = panel->dstX + left;
    outPlan->dstY = panel->dstY + (top - panel->srcY);
    outPlan->dstW = right - left;
    outPlan->dstH = bottom - top;
    /* BLTSHRNK.C F0129/F0721 uses truncated 6-bit fixed-point
     * increments, starting at half an increment on each axis. */
    outPlan->scaledWidth = w;
    outPlan->scaledHeight = h;
    outPlan->scaledOffsetX = left - x;
    outPlan->scaledOffsetY = top - y;
    outPlan->sampleStepX = (sourceWidth << 6) / w;
    outPlan->sampleStepY = (sourceHeight << 6) / h;
    outPlan->transparentColor = DM1_DOOR_ORNAMENT_TRANSPARENT_COLOR_PC34;
    outPlan->paletteMapValid = 0;
    if (depthIndex == 2) {
        copy_palette(outPlan->paletteMap, s_doorOrnamentPaletteD3);
        outPlan->paletteMapValid = 1;
    } else if (depthIndex == 1) {
        copy_palette(outPlan->paletteMap, s_doorOrnamentPaletteD2);
        outPlan->paletteMapValid = 1;
    }
    return 1;
}
