#ifndef DM1_MODERN_REVIEWED_ASSETS_H
#define DM1_MODERN_REVIEWED_ASSETS_H

#include "dm1_modern_scene.h"
#include "dm1_v22_real_art_runtime_gate_pc34.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DM1_MODERN_REVIEWED_TILE_SIZE 64

typedef struct Dm1ModernReviewedAssets {
    uint8_t rgba[3][DM1_MODERN_REVIEWED_TILE_SIZE *
                    DM1_MODERN_REVIEWED_TILE_SIZE * 4];
    Dm1ModernTexture texture[3];
    int sourceId[3];
    int loaded[3];
} Dm1ModernReviewedAssets;

/* Loads only wall/floor/door slots admitted by the existing V2.2 runtime
 * gate. Returns the number of decoded slots. A zero result keeps procedural
 * scene maps. Call once after the runtime gate refresh, before scene binding.
 * The owner must outlive scenes bound with dm1_modern_reviewed_texture(). */
int dm1_modern_reviewed_assets_load(Dm1ModernReviewedAssets *assets,
                                    const DM1_V22_RealArtRuntimeGate_PC34 *gate);
int dm1_modern_reviewed_texture(void *context,int sourceId,
                                 Dm1ModernTexture *output);

#ifdef __cplusplus
}
#endif

#endif
