#ifndef FIRESTAFF_DM2_V2_GPU_WALL_PANEL_H
#define FIRESTAFF_DM2_V2_GPU_WALL_PANEL_H

#include "dm2_v2_wall_material_rgba.h"
#include <SDL3/SDL_gpu.h>
#include <stddef.h>

typedef struct DM2_V2_GPUWallPanel {
    SDL_GPUDevice *device;
    SDL_GPUGraphicsPipeline *pipeline;
    SDL_GPUSampler *sampler;
    int encode_srgb_output;
} DM2_V2_GPUWallPanel;

int dm2_v2_gpu_wall_panel_init(DM2_V2_GPUWallPanel *panel,
    SDL_GPUDevice *device, SDL_GPUTextureFormat color_format,
    const void *vertex_code, size_t vertex_size,
    const void *fragment_code, size_t fragment_size);
void dm2_v2_gpu_wall_panel_destroy(DM2_V2_GPUWallPanel *panel);
/* Replays one source panel's exact nearest crop/mirror mapping in screen
 * space. The caller owns the target, sampled texture, and command buffer. */
int dm2_v2_gpu_wall_panel_draw(DM2_V2_GPUWallPanel *panel,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    SDL_GPUTexture *material, const DM2_V2_WallMaterialSnapshot *snapshot,
    unsigned viewport_width, unsigned viewport_height,
    SDL_GPULoadOp load_op);

#endif
