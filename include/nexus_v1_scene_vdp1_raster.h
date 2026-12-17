#ifndef NEXUS_V1_SCENE_VDP1_RASTER_H
#define NEXUS_V1_SCENE_VDP1_RASTER_H
#include "nexus_v1_scene_vdp1_packet.h"
#include "nexus_v1_vdp1_ymir_stepper_capture.h"

/* Storage for the VDP1 draw buffer and its last-writer indices. */
typedef Nexus_V1_Vdp1YmirCaptureSurface Nexus_V1_SceneVdp1Surface;

typedef struct {
    uint8_t *decoded_pixels;
    size_t decoded_capacity;
    uint8_t *packed_image;
    size_t packed_capacity;
} Nexus_V1_SceneVdp1RasterWorkspace;

typedef struct {
    int state_verified;
    int source_palette_active;
    int local_x, local_y;
    int sys_clip_h, sys_clip_v;
    int user_clip_verified;
    int user_clip_x0, user_clip_y0, user_clip_x1, user_clip_y1;
    int even_odd_verified, even_odd_coord_select;
    int single_density;
    uint16_t command_index;
    /* Word-oriented VRAM normalized to little endian, for Gouraud tables. */
    const uint8_t *vram_le;
    int vram_size, vram_verified;
} Nexus_V1_SceneVdp1RasterState;

typedef struct {
    int valid;
    int pixels_written;
    int transparent_texels;
    int clipped_pixels;
} Nexus_V1_SceneVdp1RasterReceipt;

/* Rasterize one source-bound distorted sprite using Ymir's integer stepper.
 * The caller binds the face, packet and state to the same scene instance,
 * attests the DGN hash and supplies active palette/clip state. Workspace
 * buffers must be distinct and may be changed on failure. The surface is
 * unchanged on failure. This operation grants no frame submission or
 * presentation permission. */
int nexus_v1_scene_vdp1_rasterize(
    Nexus_V1_SceneVdp1Surface *surface,
    const uint8_t *dgn, int dgn_size, int source_hash_verified,
    const Nexus_V1_DgnStructure3Face *source_face,
    const Nexus_V1_SceneTextureFace *command,
    const Nexus_V1_SceneVdp1PacketState *packet_state,
    const Nexus_V1_SceneVdp1RasterState *state,
    Nexus_V1_SceneVdp1RasterWorkspace *workspace,
    Nexus_V1_SceneVdp1RasterReceipt *receipt);
#endif
