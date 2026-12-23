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
