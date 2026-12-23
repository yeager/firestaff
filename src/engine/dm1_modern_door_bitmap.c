#include "dm1_modern_door_bitmap.h"
#include "dm1_v1_door_ornament_render_pc34_compat.h"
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
    memset(snapshot, 0, sizeof(*snapshot));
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
    const Dm1ModernIndexedBitmap *panel;
    Dm1ModernSourceDoor *source;
    Dm1ModernMaterial *material;
    size_t count, i;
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
    for (i = 0; i < count; ++i) {
        uint8_t index = panel->pixels[i];
        if (index >= 16) return 0;
    }
    for (i = 0; i < count; ++i) {
        uint8_t index = panel->pixels[i];
        memcpy(&rgba[i * 4u], snapshot->paletteRgb[index], 3);
        rgba[i * 4u + 3u] = 255;
    }
    /* Slot 15 is reserved for one study panel. No host path sets this flag. */
    material = &scene->materials[15];
    material->baseColor[0] = material->baseColor[1] = material->baseColor[2] = 1.0f;
    material->roughness = 0.85f;
    material->metallic = 0.0f;
    material->albedo = (Dm1ModernTexture){rgba, panel->width, panel->height,
                                         panel->width * 4};
    source->panelPreviewMaterialId = 15;
    return 1;
}
