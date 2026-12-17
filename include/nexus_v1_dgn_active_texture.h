#ifndef NEXUS_V1_DGN_ACTIVE_TEXTURE_H
#define NEXUS_V1_DGN_ACTIVE_TEXTURE_H

#include "nexus_v1_engine.h"
#include "nexus_v1_dgn_texture_decode.h"

typedef struct {
    int level_index;
    uint64_t source_fnv1a64;
    Nexus_V1_DgnTextureDecodeReceipt texture;
} Nexus_V1_DgnActiveTextureReceipt;

/* Decode one texture from the engine's currently bound canonical LEV.
 * The caller owns the output buffers. Indexed output requires 16 palette
 * words and one byte per pixel. Direct output uses two big-endian bytes per
 * pixel. Failure clears the receipt and leaves the output buffers unchanged.
 * A successful decode establishes source identity and format only. It grants
 * no VDP1 placement, animation timing or draw permission. */
int nexus_v1_current_level_decode_structure2_texture(
    const Nexus_V1_Engine *engine, int image_id, uint8_t *pixels,
    int pixel_capacity, uint16_t *palette, int palette_capacity,
    Nexus_V1_DgnActiveTextureReceipt *receipt);

#endif
