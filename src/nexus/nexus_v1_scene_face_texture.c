#include "nexus_v1_scene_face_texture.h"
#include <string.h>

int nexus_v1_scene_face_texture(const uint8_t *dgn, int dgn_size,
                                 int source_hash_verified,
                                 const Nexus_V1_DgnStructure3Face *face,
                                 uint8_t *pixels, int pixel_capacity,
                                 uint16_t *palette, int palette_capacity,
                                 Nexus_V1_SceneFaceTextureReceipt *receipt)
{
    Nexus_V1_SceneFaceTextureReceipt result = {0};
    if (!receipt) return 0;
    memset(receipt, 0, sizeof(*receipt));
    if (!source_hash_verified || !face || !(face->flags & 0x40u) ||
        (face->fill_selector & 0xff00u)) return 0;
    if (nexus_v1_dgn_texture_decode(dgn, dgn_size, face->fill_selector,
            pixels, pixel_capacity, palette, palette_capacity, &result.texture)
            != NEXUS_V1_DGN_TEXTURE_DECODE_OK) return 0;
    result.source_hash_verified = 1;
    result.texture.source_verified = 1;
    *receipt = result;
    return 1;
}
