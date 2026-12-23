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

static uint64_t door_bitmap_digest(const Dm1ModernDoorBitmap *snapshot)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    int depth;
    size_t i;
    for (depth = 0; depth < 3; ++depth) {
        const Dm1ModernIndexedBitmap *panel = &snapshot->panel[depth];
        size_t count = (size_t)panel->width * panel->height;
        for (i = 0; i < count; ++i)
            hash = (hash ^ panel->pixels[i]) * UINT64_C(1099511628211);
    }
    for (i = 0; i < sizeof(snapshot->paletteRgb); ++i)
        hash = (hash ^ ((const uint8_t *)snapshot->paletteRgb)[i]) *
            UINT64_C(1099511628211);
    return hash;
}

int dm1_modern_door_bitmap_is_pc34_map0_d1(
    const Dm1ModernDoorBitmap *snapshot, const Dm1ModernSourceDoor *source)
{
    if (!snapshot || !source || !source->present || !source->thingPresent ||
        source->artType != 0 || !source->vertical || source->button ||
        source->ornamentOrdinal ||
        source->frontGraphic[0] != 248 || source->frontGraphic[1] != 247 ||
        source->frontGraphic[2] != 246 ||
        source->rawSquare != 0x93 || snapshot->rawSquare != 0x93 ||
        snapshot->ornament.pixels || snapshot->ornamentOrdinal ||
        snapshot->panel[0].graphicIndex != 248 ||
        snapshot->panel[1].graphicIndex != 247 ||
        snapshot->panel[2].graphicIndex != 246 ||
        snapshot->panel[0].width != 96 || snapshot->panel[0].height != 88 ||
        snapshot->panel[1].width != 64 || snapshot->panel[1].height != 61 ||
        snapshot->panel[2].width != 44 || snapshot->panel[2].height != 38 ||
        !snapshot->panel[0].pixels || !snapshot->panel[1].pixels ||
        !snapshot->panel[2].pixels) return 0;
    /* Decoded G248/G247/G246 plus LIGHT0 palette from the pinned English
     * PC34 GRAPHICS.DAT. This accepts the copied source pixels, not a path. */
    return door_bitmap_digest(snapshot) == UINT64_C(0x6410821d1c927f54);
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
    /* Slot 15 is reserved for one explicitly gated source panel. */
    material = &scene->materials[15];
    /* The indexed source panel has no authored relief or microsurface map.
     * Bind neutral physical inputs without changing its RGB or alpha mask. */
    static const uint8_t flatNormal[4] = {128, 128, 255, 255};
    static const uint8_t matteRoughness[4] = {217, 217, 217, 255};
    material->baseColor[0] = material->baseColor[1] = material->baseColor[2] = 1.0f;
    material->roughness = 0.85f;
    material->metallic = 0.0f;
    material->albedo = (Dm1ModernTexture){rgba, panel->width, panel->height,
                                         panel->width * 4};
    material->normal = (Dm1ModernTexture){flatNormal, 1, 1, 4};
    material->roughnessMap = (Dm1ModernTexture){matteRoughness, 1, 1, 4};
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
