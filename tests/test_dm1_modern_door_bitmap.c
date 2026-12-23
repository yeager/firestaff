#include "dm1_modern_door_bitmap.h"
#include "firestaff_zip_extract.h"
#include "vga_palette_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int check(int condition, const char *why)
{
    if (!condition) fprintf(stderr, "%s\n", why);
    return condition;
}

int main(void)
{
    const char *archive = getenv("FIRESTAFF_DM1_PC34_ARCHIVE");
    uint8_t *graphics = NULL;
    size_t graphicsSize = 0;
    M11_AssetLoader *loader;
    Dm1ModernDoorBitmap snapshot = {0};
    Dm1ModernSourceDoor source = {0};
    int localToGlobal[16] = {0};
    const M11_AssetSlot *panel, *ornament;
    size_t panelSize;
    int good = 1;

    if (!archive || !archive[0]) {
        puts("SKIP: FIRESTAFF_DM1_PC34_ARCHIVE is not set");
        return 0;
    }
    loader = (M11_AssetLoader *)calloc(1, sizeof(*loader));
    if (!loader) return 1;
    if (firestaff_zip_extract_by_suffix(archive, "DATA/GRAPHICS.DAT",
                                        &graphics, &graphicsSize) != 0 ||
        graphicsSize > 0x7fffffffu ||
        !M11_AssetLoader_InitFromBuffer(loader, graphics, (long)graphicsSize)) {
        free(graphics);
        free(loader);
        return 1;
    }
    free(graphics);
    source.present = 1;
    source.rawSquare = 0x9c; /* Original map0 (1,2), source door 0. */
    source.ornamentOrdinal = 1;
    source.frontGraphic[0] = 248;
    source.frontGraphic[1] = 247;
    source.frontGraphic[2] = 246;
    /* Original PC34 map0 F0173 ordinal 1 -> global 7, confirmed by the
     * live game-view cache at door square (1,2). */
    localToGlobal[0] = 7;
    good &= check(dm1_modern_door_bitmap_capture(&snapshot, loader, &source,
                   localToGlobal, 1, 2), "original panel/ornament capture failed");
    {
        Dm1ModernDoorBitmap vertical = {0};
        Dm1ModernSourceDoor original = {0};
        original.present = original.thingPresent = original.vertical = 1;
        original.rawSquare = 0x93;
        original.frontGraphic[0] = 248;
        original.frontGraphic[1] = 247;
        original.frontGraphic[2] = 246;
        good &= check(dm1_modern_door_bitmap_capture(&vertical, loader,
                        &original, NULL, 0, 0), "vertical capture failed");
        good &= check(dm1_modern_door_bitmap_is_pc34_map0_d1(
                          &vertical, &original),
                      "original PC34 D1 panel admission failed");
        vertical.panel[0].pixels[0] ^= 1u;
        good &= check(!dm1_modern_door_bitmap_is_pc34_map0_d1(
                          &vertical, &original),
                      "modified source panel was admitted");
        vertical.panel[0].pixels[0] ^= 1u;
        original.rawSquare = 0x94;
        good &= check(!dm1_modern_door_bitmap_is_pc34_map0_d1(
                          &vertical, &original),
                      "nonpartial door state was admitted");
        dm1_modern_door_bitmap_clear(&vertical);
    }
    panel = M11_AssetLoader_Load(loader, 248);
    ornament = M11_AssetLoader_Load(loader, 448);
    if (good && panel && ornament) {
        panelSize = (size_t)panel->width * panel->height;
        good &= check(snapshot.panel[0].graphicIndex == 248 &&
                      snapshot.panel[0].width == panel->width &&
                      snapshot.panel[0].height == panel->height &&
                      memcmp(snapshot.panel[0].pixels, panel->pixels,
                             panelSize) == 0, "panel differs from original decoded bitmap");
        good &= check(snapshot.ornament.graphicIndex == 448 &&
                      snapshot.ornamentGlobalIndex == 7 &&
                      memcmp(snapshot.ornament.pixels, ornament->pixels,
                             (size_t)ornament->width * ornament->height) == 0,
                      "ornament differs from original decoded bitmap");
        good &= check(memcmp(snapshot.paletteRgb,
                             G9010_auc_VgaPaletteAll_Compat[2], 48) == 0,
                      "dungeon palette differs");
        for (int depth = 1; depth < 3; ++depth) {
            const int graphic = source.frontGraphic[depth];
            const M11_AssetSlot *other = M11_AssetLoader_Load(loader,
                                                               (unsigned int)graphic);
            good &= check(other && snapshot.panel[depth].graphicIndex == graphic &&
                          snapshot.panel[depth].width == other->width &&
                          snapshot.panel[depth].height == other->height &&
                          memcmp(snapshot.panel[depth].pixels, other->pixels,
                                 (size_t)other->width * other->height) == 0,
                          "D2/D3 panel differs from original decoded bitmap");
        }
    } else good = 0;
    good &= check(!dm1_modern_door_bitmap_capture(&snapshot, loader, &source,
                   localToGlobal, 0, 2) && snapshot.panel[0].pixels != NULL,
                  "missing map table did not fail atomically");
    M11_AssetLoader_Shutdown(loader);
    free(loader);
    good &= check(snapshot.panel[0].pixels != NULL &&
                  snapshot.panel[0].graphicIndex == 248,
                  "owned bitmap lost after source loader shutdown");
    dm1_modern_door_bitmap_clear(&snapshot);
    return good ? 0 : 1;
}
