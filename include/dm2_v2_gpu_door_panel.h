#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_PANEL_H
#define FIRESTAFF_DM2_V2_GPU_DOOR_PANEL_H

#include "dm2_v2_door_material_rgba.h"
#include "dm2_v2_scene_doors.h"
#include <SDL3/SDL_gpu.h>
#include <stddef.h>

/* Optional sampled panel pass. The caller owns the GPU device, target,
 * uploaded snapshot texture, command buffer and source-derived placement.
 * A depth-enabled panel loads the scene pass's stored depth. This still does
 * not supply source door geometry or a complete dungeon compositor. */
typedef struct DM2_V2_GPUDoorPanel {
    SDL_GPUDevice *device;
    SDL_GPUGraphicsPipeline *pipeline;
    SDL_GPUSampler *sampler;
    SDL_GPUTextureFormat color_format;
    SDL_GPUTextureFormat depth_format;
} DM2_V2_GPUDoorPanel;

int dm2_v2_gpu_door_panel_init(DM2_V2_GPUDoorPanel *panel,
    SDL_GPUDevice *device, SDL_GPUTextureFormat color_format,
    SDL_GPUTextureFormat depth_format,
    const void *vertex_code, size_t vertex_size,
    const void *fragment_code, size_t fragment_size);
void dm2_v2_gpu_door_panel_destroy(DM2_V2_GPUDoorPanel *panel);

/* Draw a camera-facing panel centered in the supplied world space. The
 * snapshot's source crop controls UVs; its RAW4 destination rect is retained
 * for source comparison, not interpreted as arbitrary 3D geometry. */
int dm2_v2_gpu_door_panel_draw(DM2_V2_GPUDoorPanel *panel,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    SDL_GPUTexture *depth,
    SDL_GPUTexture *material, const DM2_V2_DoorMaterialSnapshot *snapshot,
    const float view_projection[16], const float center[3],
    float width, float height, SDL_GPULoadOp load_op);

/* Draw one clipped world-space leaf using the corresponding portion of a
 * complete closed-panel image. The depth attachment must already be loaded. */
int dm2_v2_gpu_door_leaf_draw(DM2_V2_GPUDoorPanel *panel,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    SDL_GPUTexture *depth, SDL_GPUTexture *material,
    const DM2_V2_DoorMaterialSnapshot *snapshot,
    const float view_projection[16], const DM2_V2_SceneDoorLeaf *leaf);

#endif
