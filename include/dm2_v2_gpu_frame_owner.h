#ifndef FIRESTAFF_DM2_V2_GPU_FRAME_OWNER_H
#define FIRESTAFF_DM2_V2_GPU_FRAME_OWNER_H

#include "dm2_v2_gpu_scene.h"

/* Optional GPU viewport resources. The SDL renderer owns the GPU device and
 * must outlive this owner. Initialize once per renderer, then draw per frame. */
typedef struct DM2_V2_GPUFrameOwner {
    DM2_V2_GPUScene scene;
    SDL_GPUTexture *color;
    SDL_Texture *wrapped;
    SDL_Renderer *renderer;
    SDL_GPUDevice *device;
} DM2_V2_GPUFrameOwner;

/* Accepts only SDL's GPU renderer. The color target is sampler-capable and
 * uses the renderer's device; no CPU readback or separate device is created. */
int dm2_v2_gpu_frame_owner_init(DM2_V2_GPUFrameOwner *owner,
    SDL_Renderer *renderer, unsigned width, unsigned height,
    const DM2_V2_GPUSceneShaders *shaders);
/* Record and submit one scene frame. The GPU queue orders the draw before the
 * following SDL renderer sample on the same device. No fence wait occurs. */
int dm2_v2_gpu_frame_owner_draw(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh);
/* Borrowed until destroy; caller may queue it for one M11 present. */
SDL_Texture *dm2_v2_gpu_frame_owner_texture(
    const DM2_V2_GPUFrameOwner *owner, SDL_Renderer *renderer);
/* Call before destroying or replacing the SDL renderer. */
void dm2_v2_gpu_frame_owner_destroy(DM2_V2_GPUFrameOwner *owner);

#endif
