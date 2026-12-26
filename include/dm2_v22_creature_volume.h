#ifndef FIRESTAFF_DM2_V22_CREATURE_VOLUME_H
#define FIRESTAFF_DM2_V22_CREATURE_VOLUME_H

#include "csb_v22_mummy_mesh.h"
#include "dm2_v1_boot.h"

typedef struct DM2_V22_CreatureVolumeReceipt {
    DM2_V1_BootViewportAssetEvidence image;
    int frame_x, frame_y, frame_w, frame_h, mirrored;
    uint8_t transparent_color;
    uint32_t alpha_hash;
    int valid;
} DM2_V22_CreatureVolumeReceipt;

/* Build a Modern volume from the exact GDAT frame selected by the source
 * viewport. The frame rectangle and key must come from its creature blit.
 * The mesh uses frame-local UVs. No runtime game state is changed. */
int dm2_v22_creature_volume_build(
    DM2_V1_BootProfile *profile, int gdat_index,
    int frame_x, int frame_y, int frame_w, int frame_h,
    int mirrored, uint8_t transparent_color,
    CSB_V22_MummyMesh *mesh, DM2_V22_CreatureVolumeReceipt *receipt);

#endif
