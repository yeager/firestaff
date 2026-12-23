#ifndef DM1_MODERN_DOOR_BITMAP_H
#define DM1_MODERN_DOOR_BITMAP_H

#include "asset_loader_m11.h"
#include "dm1_modern_scene.h"
#include <stddef.h>
#include <stdint.h>

/* Read-only source-art snapshot. No pixels are installed in the renderer. */
typedef struct Dm1ModernIndexedBitmap {
    uint8_t *pixels;
    uint16_t width, height;
    int graphicIndex;
} Dm1ModernIndexedBitmap;

typedef struct Dm1ModernDoorBitmap {
    Dm1ModernIndexedBitmap panel[3]; /* D1, D2, D3. */
    Dm1ModernIndexedBitmap ornament;
    uint8_t paletteRgb[16][3];
    int ornamentGlobalIndex;
    uint8_t rawSquare, ornamentOrdinal;
} Dm1ModernDoorBitmap;

/* `localToGlobal` is the current map's F0173 door ornament table. A missing
 * table is accepted only when the square has no ornament. Caller owns `out`.
 * Initialize `out` to zero before first use. Success replaces the entire
 * previous snapshot; failure preserves it. */
int dm1_modern_door_bitmap_capture(Dm1ModernDoorBitmap *out,
    M11_AssetLoader *loader, const Dm1ModernSourceDoor *source,
    const int localToGlobal[16], int ornamentCacheLoaded,
    unsigned int dungeonPaletteLevel);
void dm1_modern_door_bitmap_clear(Dm1ModernDoorBitmap *snapshot);

/* Explicit one-door GL study only. The caller owns `rgba` through material
 * upload/render. No source pixels or scene state change on failure. */
int dm1_modern_door_bitmap_bind_panel_preview(Dm1ModernScene *scene,
    int x, int z, int depthIndex, const Dm1ModernDoorBitmap *snapshot,
    uint8_t *rgba, size_t rgbaCapacity);

#endif
