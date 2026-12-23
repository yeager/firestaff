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
    Dm1ModernIndexedBitmap specialMask[2]; /* destroyed 439, Thieves Eye 440 */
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
/* Explicit fixture extension; ordinary captures do not require rare masks. */
int dm1_modern_door_bitmap_capture_special_masks(
    Dm1ModernDoorBitmap *snapshot, M11_AssetLoader *loader);
/* F0111 order: ordinary ornament, whole-bitmap flip, then special masks. */
int dm1_modern_door_bitmap_compose_indexed(const Dm1ModernDoorBitmap *snapshot,
    int depthIndex, int flipMask, int destroyed, int thievesEye,
    uint8_t *outIndexed, size_t capacity);

/* Explicit one-door GL study only. The caller owns `rgba` through material
 * upload/render. No source pixels or scene state change on failure. */
int dm1_modern_door_bitmap_bind_panel_preview(Dm1ModernScene *scene,
    int x, int z, int depthIndex, const Dm1ModernDoorBitmap *snapshot,
    uint8_t *rgba, size_t rgbaCapacity);
int dm1_modern_door_bitmap_bind_panel_preview_composed(Dm1ModernScene *scene,
    int x, int z, int depthIndex, int flipMask, int destroyed,
    int thievesEye, const Dm1ModernDoorBitmap *snapshot,
    uint8_t *rgba, size_t rgbaCapacity);
/* Older G0180/G0183/G0186 frame study only. PC34 I34E uses C696 zones. */
int dm1_modern_door_bitmap_set_legacy_frame_study_state(Dm1ModernScene *scene,
    int x, int z, int doorState);

#endif
