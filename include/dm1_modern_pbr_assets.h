#ifndef DM1_MODERN_PBR_ASSETS_H
#define DM1_MODERN_PBR_ASSETS_H

#include "dm1_modern_scene.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DM1_MODERN_PBR_TILE_SIZE 64
#define DM1_MODERN_PBR_MATERIAL_COUNT 3
#define DM1_MODERN_PBR_CHANNEL_COUNT 3

typedef enum Dm1ModernPbrChannel {
    DM1_MODERN_PBR_ALBEDO = 0,
    DM1_MODERN_PBR_NORMAL = 1,
    DM1_MODERN_PBR_ROUGHNESS = 2
} Dm1ModernPbrChannel;

typedef enum Dm1ModernPbrProvenance {
    DM1_MODERN_PBR_PROVENANCE_UNSPECIFIED = 0,
    DM1_MODERN_PBR_PROVENANCE_AUTHORED_SYNTHETIC = 1
} Dm1ModernPbrProvenance;

typedef struct Dm1ModernPbrMapSpec {
    const char *path;           /* Existing PNG; caller owns this string. */
    uint64_t expectedFnv1a64;  /* Exact file-byte binding, not review proof. */
    int width,height;           /* Must match PNG IHDR and decoder. */
} Dm1ModernPbrMapSpec;

typedef struct Dm1ModernPbrAdmission {
    int explicitOptIn; /* Caller action; never inferred from FAMG or receipt. */
    Dm1ModernPbrProvenance provenance;
    Dm1ModernPbrMapSpec maps[DM1_MODERN_PBR_MATERIAL_COUNT]
                                 [DM1_MODERN_PBR_CHANNEL_COUNT];
    /* Optional linear metallic maps, one per material. An all-zero spec
     * retains the material's scalar metallic value. */
    Dm1ModernPbrMapSpec metallic[DM1_MODERN_PBR_MATERIAL_COUNT];
} Dm1ModernPbrAdmission;

typedef struct Dm1ModernPbrAssets {
    uint8_t rgba[DM1_MODERN_PBR_MATERIAL_COUNT][DM1_MODERN_PBR_CHANNEL_COUNT]
                [DM1_MODERN_PBR_TILE_SIZE*DM1_MODERN_PBR_TILE_SIZE*4];
    uint8_t metallic[DM1_MODERN_PBR_MATERIAL_COUNT]
                    [DM1_MODERN_PBR_TILE_SIZE*DM1_MODERN_PBR_TILE_SIZE*4];
    unsigned metallicMask;
    int admitted;
} Dm1ModernPbrAssets;

/* Bounded preview-only admission for material IDs 0=wall,1=floor,2=door.
 * Returns 1 only when all nine authored-synthetic PNGs pass. No receipt is
 * created or promoted, and the V2.2 finished-art gate is untouched. */
int dm1_modern_pbr_assets_load(Dm1ModernPbrAssets *assets,
                                const Dm1ModernPbrAdmission *admission);
/* Apply only a fully loaded pack. Assets must outlive the bound scene. */
int dm1_modern_pbr_assets_bind(Dm1ModernScene *scene,
                                const Dm1ModernPbrAssets *assets);

#ifdef __cplusplus
}
#endif
#endif
