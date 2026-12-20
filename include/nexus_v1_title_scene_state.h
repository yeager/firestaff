#ifndef NEXUS_V1_TITLE_SCENE_STATE_H
#define NEXUS_V1_TITLE_SCENE_STATE_H

#include "nexus_v1_scene_light.h"
#include "nexus_v1_scene_depth_bucket.h"

typedef struct {
    Nexus_V1_SceneCamera camera;
    Nexus_V1_SceneLight light;
    Nexus_V1_SceneShadeState shading;
    Nexus_V1_SceneClipBounds bounds;
    int32_t direction[3];
    int32_t depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y;
    int32_t projection_mode;
    int32_t near_depth, depth_shift;
    uint32_t bucket_count, palette_base, root_child;
    uint16_t palette_index_base, material_base, descriptor_count;
    const uint8_t *remap;
    size_t remap_size;
} Nexus_V1_TitleSceneState;

/* Decode a verified active Japanese title scene from Saturn bus-order high
 * work RAM and the authenticated DM.BIN. The remap borrows work RAM. The
 * caller owns scene admission and the display, command and texture state.
 * Failure leaves output unchanged. */
int nexus_v1_title_scene_state_decode(const uint8_t *work_ram_high,
    size_t ram_size, int scene_verified, const uint8_t *dm, size_t dm_size,
    Nexus_V1_TitleSceneState *output);

#endif
