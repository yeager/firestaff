#include "dm1_modern_door_bitmap.h"
#include "dm1_v1_door_ornament_render_pc34_compat.h"
#include "dm1_v1_center_door_render_pc34_compat.h"
#include "vga_palette_pc34_compat.h"
#include <stdlib.h>
#include <string.h>

static int copy_graphic(Dm1ModernIndexedBitmap *dst, M11_AssetLoader *loader,
                        int graphic)
{
    const M11_AssetSlot *slot;
    size_t count;
    if (!dst || !loader || graphic < 0) return 0;
    slot = M11_AssetLoader_Load(loader, (unsigned int)graphic);
    if (!slot || !slot->loaded || !slot->pixels ||
        !slot->width || !slot->height) return 0;
    count = (size_t)slot->width * (size_t)slot->height;
    if (count > 262144u) return 0;
    dst->pixels = (uint8_t *)malloc(count);
    if (!dst->pixels) return 0;
    memcpy(dst->pixels, slot->pixels, count);
    dst->width = slot->width;
    dst->height = slot->height;
    dst->graphicIndex = graphic;
    return 1;
}

void dm1_modern_door_bitmap_clear(Dm1ModernDoorBitmap *snapshot)
{
    int i;
    if (!snapshot) return;
    for (i = 0; i < 3; ++i) free(snapshot->panel[i].pixels);
    free(snapshot->ornament.pixels);
    for (i = 0; i < 2; ++i) free(snapshot->specialMask[i].pixels);
    memset(snapshot, 0, sizeof(*snapshot));
}

int dm1_modern_door_bitmap_capture_special_masks(
    Dm1ModernDoorBitmap *snapshot, M11_AssetLoader *loader)
{
    Dm1ModernIndexedBitmap masks[2] = {{0}, {0}};
    int i;
    if (!snapshot || !loader || !snapshot->panel[0].pixels) return 0;
    if (!copy_graphic(&masks[0], loader, 439) ||
        !copy_graphic(&masks[1], loader, 440)) {
        for (i = 0; i < 2; ++i) free(masks[i].pixels);
        return 0;
    }
    for (i = 0; i < 2; ++i) {
        free(snapshot->specialMask[i].pixels);
        snapshot->specialMask[i] = masks[i];
    }
    return 1;
}

static int composite_ornament(const Dm1ModernIndexedBitmap *bitmap,
    int globalIndex, int depthIndex, uint8_t *dst, int width, int height)
{
    DM1_DoorOrnamentPanelPc34 panel = {0, 0, 0, width, height};
    DM1_DoorOrnamentRenderPlanPc34 plan;
    int x, y;
    if (!bitmap || !bitmap->pixels ||
        !dm1_v1_door_ornament_render_plan_pc34(globalIndex, depthIndex,
            &panel, bitmap->width, bitmap->height, &plan)) return 0;
    /* ReDMCSB DUNVIEW.C F0109/F0129: sample the full scaled ornament at
     * half a truncated six-bit fixed-point increment before clipping. */
    for (y = 0; y < plan.dstH; ++y) {
        int sy = ((plan.sampleStepY >> 1) +
            (plan.scaledOffsetY + y) * plan.sampleStepY) >> 6;
        if (sy < 0 || sy >= bitmap->height) continue;
        for (x = 0; x < plan.dstW; ++x) {
            int sx = ((plan.sampleStepX >> 1) +
                (plan.scaledOffsetX + x) * plan.sampleStepX) >> 6;
            uint8_t pixel;
            if (sx < 0 || sx >= bitmap->width ||
                plan.dstX + x < 0 || plan.dstX + x >= width ||
                plan.dstY + y < 0 || plan.dstY + y >= height) continue;
            pixel = bitmap->pixels[(size_t)sy * bitmap->width + (size_t)sx];
            if (plan.paletteMapValid) pixel = plan.paletteMap[pixel & 15u];
            if (pixel != plan.transparentColor)
                dst[(size_t)(plan.dstY + y) * width + (size_t)(plan.dstX + x)] = pixel;
        }
    }
    return 1;
}

int dm1_modern_door_bitmap_compose_indexed(const Dm1ModernDoorBitmap *snapshot,
    int depthIndex, int flipMask, int destroyed, int thievesEye,
    uint8_t *outIndexed, size_t capacity)
{
    const Dm1ModernIndexedBitmap *panel;
    size_t count;
    if (!snapshot || !outIndexed || depthIndex < 0 || depthIndex > 2 ||
        flipMask < 0 || flipMask > 3 || destroyed < 0 || destroyed > 1 ||
        thievesEye < 0 || thievesEye > 1) return 0;
    panel = &snapshot->panel[depthIndex];
    count = (size_t)panel->width * panel->height;
    if (!panel->pixels || !count || count > 262144u || capacity < count ||
        (snapshot->ornamentOrdinal && !snapshot->ornament.pixels) ||
        (destroyed && !snapshot->specialMask[0].pixels) ||
        (thievesEye && depthIndex == 0 && !snapshot->specialMask[1].pixels))
        return 0;
    memcpy(outIndexed, panel->pixels, count);
    if (snapshot->ornamentOrdinal &&
        !composite_ornament(&snapshot->ornament,
            snapshot->ornamentGlobalIndex, depthIndex, outIndexed,
            panel->width, panel->height)) return 0;
    if (!dm1_v1_f0111_flip_composite_pc34(outIndexed, capacity,
            panel->width, panel->height, flipMask)) return 0;
    if (thievesEye && depthIndex == 0 &&
        !composite_ornament(&snapshot->specialMask[1], 16, depthIndex,
            outIndexed, panel->width, panel->height)) return 0;
    if (destroyed &&
        !composite_ornament(&snapshot->specialMask[0], 15, depthIndex,
            outIndexed, panel->width, panel->height)) return 0;
    return 1;
}

int dm1_modern_door_bitmap_capture(Dm1ModernDoorBitmap *out,
    M11_AssetLoader *loader, const Dm1ModernSourceDoor *source,
    const int localToGlobal[16], int ornamentCacheLoaded,
    unsigned int dungeonPaletteLevel)
{
    Dm1ModernDoorBitmap next = {0};
    DM1_DoorOrnamentInfoPc34 ornamentInfo;
    int i;
    if (!out || !loader || !source || !source->present ||
        dungeonPaletteLevel >= VGA_PALETTE_PC34_BRIGHTNESS_LEVELS) return 0;
    for (i = 0; i < 3; ++i) {
        if (!copy_graphic(&next.panel[i], loader, source->frontGraphic[i]))
            goto fail;
    }
    if (source->ornamentOrdinal) {
        if (!localToGlobal ||
            !dm1_v1_door_ornament_info_for_ordinal_pc34(
                source->ornamentOrdinal, ornamentCacheLoaded,
                localToGlobal, &ornamentInfo) ||
            !copy_graphic(&next.ornament, loader, ornamentInfo.graphicIndex))
            goto fail;
        next.ornamentGlobalIndex = ornamentInfo.globalIndex;
    } else {
        next.ornamentGlobalIndex = -1;
    }
    memcpy(next.paletteRgb, G9010_auc_VgaPaletteAll_Compat[dungeonPaletteLevel],
           sizeof(next.paletteRgb));
    next.rawSquare = source->rawSquare;
    next.ornamentOrdinal = source->ornamentOrdinal;
    dm1_modern_door_bitmap_clear(out);
    *out = next;
    return 1;
fail:
    dm1_modern_door_bitmap_clear(&next);
    return 0;
}

int dm1_modern_door_bitmap_bind_panel_preview(Dm1ModernScene *scene,
    int x, int z, int depthIndex, const Dm1ModernDoorBitmap *snapshot,
    uint8_t *rgba, size_t rgbaCapacity)
{
    return dm1_modern_door_bitmap_bind_panel_preview_composed(scene, x, z,
        depthIndex, 0, 0, 0, snapshot, rgba, rgbaCapacity);
}

int dm1_modern_door_bitmap_bind_panel_preview_composed(Dm1ModernScene *scene,
    int x, int z, int depthIndex, int flipMask, int destroyed,
    int thievesEye, const Dm1ModernDoorBitmap *snapshot,
    uint8_t *rgba, size_t rgbaCapacity)
{
    const Dm1ModernIndexedBitmap *panel;
    Dm1ModernSourceDoor *source;
    Dm1ModernMaterial *material;
    size_t count, i;
    uint8_t *indexed;
    if (!scene || !snapshot || !rgba || x < 0 || z < 0 ||
        x >= DM1_MODERN_GRID_SIZE || z >= DM1_MODERN_GRID_SIZE ||
        depthIndex < 0 || depthIndex > 2) return 0;
    source = &scene->sourceDoor[z][x];
    panel = &snapshot->panel[depthIndex];
    if (!source->present || !source->thingPresent ||
        scene->sourceClass[z][x] != 4 ||
        source->frontGraphic[depthIndex] != panel->graphicIndex ||
        source->rawSquare != snapshot->rawSquare || !panel->pixels ||
        !panel->width || !panel->height) return 0;
    count = (size_t)panel->width * panel->height;
    if (count > 262144u || rgbaCapacity < count * 4u) return 0;
    indexed = (uint8_t *)malloc(count);
    if (!indexed) return 0;
    if (!dm1_modern_door_bitmap_compose_indexed(snapshot, depthIndex,
            flipMask, destroyed, thievesEye, indexed, count)) {
        free(indexed);
        return 0;
    }
    for (i = 0; i < count; ++i) {
        if (indexed[i] >= 16) { free(indexed); return 0; }
    }
    for (i = 0; i < count; ++i) {
        uint8_t index = indexed[i];
        memcpy(&rgba[i * 4u], snapshot->paletteRgb[index], 3);
        rgba[i * 4u + 3u] = index == 10 ? 0 : 255;
    }
    free(indexed);
    /* Slot 15 is reserved for one study panel. No host path sets this flag. */
    material = &scene->materials[15];
    material->baseColor[0] = material->baseColor[1] = material->baseColor[2] = 1.0f;
    material->roughness = 0.85f;
    material->metallic = 0.0f;
    material->albedo = (Dm1ModernTexture){rgba, panel->width, panel->height,
                                         panel->width * 4};
    source->panelPreviewMaterialId = 15;
    source->panelPreviewDepthIndex = (uint8_t)depthIndex;
    source->panelPreviewDoorState = 4;
    return 1;
}

int dm1_modern_door_bitmap_set_pc34_zone_preview_state(Dm1ModernScene *scene,
    int x, int z, int doorState)
{
    Dm1ModernSourceDoor *source;
    if (!scene || x < 0 || z < 0 || x >= DM1_MODERN_GRID_SIZE ||
        z >= DM1_MODERN_GRID_SIZE || doorState < 0 || doorState > 5) return 0;
    source = &scene->sourceDoor[z][x];
    if (!source->present || !source->panelPreviewMaterialId) return 0;
    source->panelPreviewDoorState = (uint8_t)doorState;
    return 1;
}

/* Authenticated PC34 English GRAPHICS.DAT SHA256
 * 2c3aa836925c64c09402bafb03c645932bd03c4f003ad9a86542383b078ecf8e,
 * C696 zones 3730..3739, 3760..3769, 3790..3799. ReDMCSB DUNVIEW.C
 * F0111:4307-4332 supplies split half width; COORD.C F0635:2052-2412
 * clips the type-1/2/4 child to its type-9 parent and C003 viewport. */
typedef struct DoorZoneFacts {
    int parentX, parentY, parentW, parentH;
    int closedY, verticalY[3], firstX[3], secondX[3];
    int bitmapW;
} DoorZoneFacts;

static const DoorZoneFacts s_doorZoneFacts[3] = {
    {64,15,96,87,1,{22,44,66},{12,24,36},{84,72,60},96},
    {80,24,64,59,0,{16,31,46},{8,16,24},{56,48,40},64},
    {90,29,44,40,1,{10,20,30},{6,12,18},{42,36,30},44}
};

static int door_zone_clip(const DoorZoneFacts *facts, int type,
    int childX, int childY, int sourceShiftX,
    int sourceWidth, int bitmapWidth, int bitmapHeight,
    Dm1ModernDoorZoneBlit *out)
{
    int left = facts->parentX + childX;
    int top = facts->parentY + childY;
    int right, bottom;
    if (type == 2) left -= sourceWidth - 1;
    if (type == 4) top -= bitmapHeight - 1;
    right = left + sourceWidth;
    bottom = top + bitmapHeight;
    if (left < facts->parentX) left = facts->parentX;
    if (top < facts->parentY) top = facts->parentY;
    if (right > facts->parentX + facts->parentW)
        right = facts->parentX + facts->parentW;
    if (bottom > facts->parentY + facts->parentH)
        bottom = facts->parentY + facts->parentH;
    if (right > 224) right = 224;
    if (bottom > 136) bottom = 136;
    if (right <= left || bottom <= top) return 0;
    out->dstX = left; out->dstY = top;
    out->width = right - left; out->height = bottom - top;
    out->srcX = left - (facts->parentX + childX -
        (type == 2 ? sourceWidth - 1 : 0)) + sourceShiftX;
    out->srcY = top - (facts->parentY + childY -
        (type == 4 ? bitmapHeight - 1 : 0));
    return out->srcX >= 0 && out->srcY >= 0 &&
        out->srcX + out->width <= bitmapWidth &&
        out->srcY + out->height <= bitmapHeight;
}

int dm1_modern_door_pc34_zone_blits(int depthIndex, int doorState,
    int vertical, int bitmapWidth, int bitmapHeight,
    Dm1ModernDoorZoneBlit out[2])
{
    const DoorZoneFacts *facts;
    int half;
    if (!out || depthIndex < 0 || depthIndex > 2 || doorState < 0 ||
        doorState > 5 || bitmapHeight <= 0) return -1;
    facts = &s_doorZoneFacts[depthIndex];
    if (bitmapWidth != facts->bitmapW) return -1;
    if (doorState == 0) return 0;
    if (doorState >= 4)
        return door_zone_clip(facts, 1, 0, facts->closedY, 0,
            bitmapWidth, bitmapWidth, bitmapHeight, &out[0]) ? 1 : -1;
    if (vertical)
        return door_zone_clip(facts, 4, 0, facts->verticalY[doorState-1], 0,
            bitmapWidth, bitmapWidth, bitmapHeight, &out[0]) ? 1 : -1;
    half = bitmapWidth / 2;
    if ((bitmapWidth & 1) ||
        !door_zone_clip(facts, 2, facts->firstX[doorState-1], 0, half,
            half, bitmapWidth, bitmapHeight, &out[0]) ||
        !door_zone_clip(facts, 1, facts->secondX[doorState-1], 0, 0,
            half, bitmapWidth, bitmapHeight, &out[1])) return -1;
    return 2;
}
