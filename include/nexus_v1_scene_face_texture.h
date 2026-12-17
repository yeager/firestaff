#ifndef NEXUS_V1_SCENE_FACE_TEXTURE_H
#define NEXUS_V1_SCENE_FACE_TEXTURE_H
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
#endif
