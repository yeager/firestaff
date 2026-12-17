#ifndef NEXUS_V1_SCENE_FACE_TEXTURE_H
#define NEXUS_V1_SCENE_FACE_TEXTURE_H
#include <stddef.h>
#include "nexus_v1_dgn_texture_decode.h"

typedef struct {
    int source_hash_verified;
    Nexus_V1_DgnTextureDecodeReceipt texture;
} Nexus_V1_SceneFaceTextureReceipt;

/* Decode a static Structure3 face selector against its owning DGN.
 * The caller must attest the DGN's canonical hash and bind the face to
 * that DGN. Animated selectors and untextured faces are unsupported.
 * The source palette is returned as source data. Its use by the live
 * renderer requires separate palette-state evidence. */
int nexus_v1_scene_face_texture(const uint8_t *dgn, int dgn_size,
                                 int source_hash_verified,
                                 const Nexus_V1_DgnStructure3Face *face,
                                 uint8_t *pixels, int pixel_capacity,
                                 uint16_t *palette, int palette_capacity,
                                 Nexus_V1_SceneFaceTextureReceipt *receipt);
/* Pack an authenticated decoded texture for VDP1 in Saturn bus byte order.
 * Indexed texels are packed high nibble first and the 16-word CLUT is emitted
 * big-endian. Direct RGB555 data is already in bus order. Buffers must not
 * overlap. The caller supplies the number of decoded bytes and output
 * capacities. This prepares bytes only and does not establish live CLUT
 * placement, command order, or renderer permission. */
typedef struct {
    size_t image_bytes;
    size_t palette_bytes;
    int valid;
} Nexus_V1_SceneFaceTexturePackReceipt;

int nexus_v1_scene_face_texture_pack(
    const Nexus_V1_SceneFaceTextureReceipt *source,
    const uint8_t *pixels, size_t pixel_bytes,
    const uint16_t *palette, size_t palette_entries,
    uint8_t *image_out, size_t image_capacity,
    uint8_t *palette_out, size_t palette_capacity,
    Nexus_V1_SceneFaceTexturePackReceipt *receipt);
#endif
