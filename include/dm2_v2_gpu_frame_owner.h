#ifndef FIRESTAFF_DM2_V2_GPU_FRAME_OWNER_H
#define FIRESTAFF_DM2_V2_GPU_FRAME_OWNER_H

#include "dm2_v2_gpu_scene.h"
#include "dm2_v2_gpu_wall_panel.h"
#include "dm2_v2_live_wall_batch.h"
#include "dm2_v2_gpu_rgba_material.h"
#include "dm2_v2_scene_wall_bindings.h"

/* Optional GPU viewport resources. The SDL renderer owns the GPU device and
 * must outlive this owner. Initialize once per renderer, then draw per frame. */
typedef struct DM2_V2_GPUFrameOwner {
    DM2_V2_GPUScene scene;
    SDL_GPUTexture *color;
    SDL_Texture *wrapped;
    SDL_Renderer *renderer;
    SDL_GPUDevice *device;
    DM2_V2_GPUWallPanel wall_panel;
    DM2_V2_GPU_RgbaCache wall_cache;
    uint64_t wall_epoch;
    unsigned presentation_scale;
} DM2_V2_GPUFrameOwner;

/* Accepts only SDL's GPU renderer. The color target is sampler-capable and
 * uses the renderer's device; no CPU readback or separate device is created. */
int dm2_v2_gpu_frame_owner_init(DM2_V2_GPUFrameOwner *owner,
    SDL_Renderer *renderer, unsigned width, unsigned height,
    const DM2_V2_GPUSceneShaders *shaders);
/* Render geometry at a higher resolution while retaining source viewport
 * coordinates for the wall-panel bridge. Supported scales are 1 through 3. */
int dm2_v2_gpu_frame_owner_init_scaled(DM2_V2_GPUFrameOwner *owner,
    SDL_Renderer *renderer, unsigned width, unsigned height, unsigned scale,
    const DM2_V2_GPUSceneShaders *shaders);
/* Record and submit one scene frame. The GPU queue orders the draw before the
 * following SDL renderer sample on the same device. No fence wait occurs. */
int dm2_v2_gpu_frame_owner_draw(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh);
/* Overlay an accepted, owned source wall batch in source draw order. Wall
 * panels remain screen-space source art; they do not establish 3D face UVs. */
int dm2_v2_gpu_frame_owner_draw_with_walls(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh,
    const DM2_V2_LiveWallBatch *walls,
    const DM2_V2_SceneCells *cells,
    const void *wall_vertex, size_t wall_vertex_size,
    const void *wall_fragment, size_t wall_fragment_size);
/* Borrowed until destroy; caller may queue it for one M11 present. */
SDL_Texture *dm2_v2_gpu_frame_owner_texture(
    const DM2_V2_GPUFrameOwner *owner, SDL_Renderer *renderer);
/* Call before destroying or replacing the SDL renderer. */
void dm2_v2_gpu_frame_owner_destroy(DM2_V2_GPUFrameOwner *owner);

#endif
