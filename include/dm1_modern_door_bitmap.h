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
/* Exact original PC34 map0 (5,9) D1 source panel/palette admission.
 * This is an integrity gate for one visual study, not a media review receipt. */
int dm1_modern_door_bitmap_is_pc34_map0_d1(
    const Dm1ModernDoorBitmap *snapshot, const Dm1ModernSourceDoor *source);
/* Explicit fixture extension; ordinary captures do not require rare masks. */
int dm1_modern_door_bitmap_capture_special_masks(
    Dm1ModernDoorBitmap *snapshot, M11_AssetLoader *loader);
/* F0111 order: ordinary ornament, whole-bitmap flip, then special masks. */
int dm1_modern_door_bitmap_compose_indexed(const Dm1ModernDoorBitmap *snapshot,
    int depthIndex, int flipMask, int destroyed, int thievesEye,
    uint8_t *outIndexed, size_t capacity);

/* Explicit one-door GL binding. The caller owns `rgba` through synchronous
 * render. No source pixels or scene state change on failure. */
int dm1_modern_door_bitmap_bind_panel_preview(Dm1ModernScene *scene,
    int x, int z, int depthIndex, const Dm1ModernDoorBitmap *snapshot,
    uint8_t *rgba, size_t rgbaCapacity);
int dm1_modern_door_bitmap_bind_panel_preview_composed(Dm1ModernScene *scene,
    int x, int z, int depthIndex, int flipMask, int destroyed,
    int thievesEye, const Dm1ModernDoorBitmap *snapshot,
    uint8_t *rgba, size_t rgbaCapacity);
/* PC34 C696/F0635 panel state; live use is gated to one D1 original pose. */
int dm1_modern_door_bitmap_set_pc34_zone_preview_state(Dm1ModernScene *scene,
    int x, int z, int doorState);

typedef struct Dm1ModernDoorZoneBlit {
    int dstX, dstY, width, height; /* Native 224x136 viewport. */
    int srcX, srcY;                /* Native decoded panel bitmap. */
} Dm1ModernDoorZoneBlit;

/* Authenticated PC34 English C696/F0635 D1C/D2C/D3C fixture geometry.
 * Returns 0 for fully open, 1 for vertical/closed, 2 for split movement,
 * or -1 on unsupported dimensions/state. */
int dm1_modern_door_pc34_zone_blits(int depthIndex, int doorState,
    int vertical, int bitmapWidth, int bitmapHeight,
    Dm1ModernDoorZoneBlit out[2]);

#endif
