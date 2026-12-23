#include "dm2_v2_gpu_frame_owner.h"

#include <SDL3/SDL.h>
#include <string.h>

void dm2_v2_gpu_frame_owner_destroy(DM2_V2_GPUFrameOwner *owner)
{
    if (!owner) return;
    if (owner->wrapped) SDL_DestroyTexture(owner->wrapped);
    if (owner->color) SDL_ReleaseGPUTexture(owner->device, owner->color);
    dm2_v2_gpu_scene_destroy(&owner->scene);
    memset(owner, 0, sizeof(*owner));
}

int dm2_v2_gpu_frame_owner_init(DM2_V2_GPUFrameOwner *owner,
    SDL_Renderer *renderer, unsigned width, unsigned height,
    const DM2_V2_GPUSceneShaders *shaders)
{
    SDL_GPUTextureCreateInfo color_info = {0};
    SDL_PropertiesID properties;
    SDL_GPUDevice *device;
    const char *name;
    if (!owner || !renderer || !shaders || !width || !height) return 0;
    memset(owner, 0, sizeof(*owner));
    name = SDL_GetRendererName(renderer);
    if (!name || strcmp(name, SDL_GPU_RENDERER) != 0) return 0;
    properties = SDL_GetRendererProperties(renderer);
    device = properties ? SDL_GetPointerProperty(properties,
        SDL_PROP_RENDERER_GPU_DEVICE_POINTER, NULL) : NULL;
    if (!device) return 0;
    owner->renderer = renderer;
    owner->device = device;
    if (!dm2_v2_gpu_scene_init(&owner->scene, device, width, height,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, shaders)) goto fail;
    color_info.type = SDL_GPU_TEXTURETYPE_2D;
    color_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    color_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET |
                       SDL_GPU_TEXTUREUSAGE_SAMPLER;
    color_info.width = width;
    color_info.height = height;
    color_info.layer_count_or_depth = 1u;
    color_info.num_levels = 1u;
    color_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    owner->color = SDL_CreateGPUTexture(device, &color_info);
    if (!owner->color) goto fail;
    owner->wrapped = dm2_v2_gpu_scene_wrap_for_renderer(
        &owner->scene, renderer, owner->color);
    if (!owner->wrapped ||
        !SDL_SetTextureBlendMode(owner->wrapped, SDL_BLENDMODE_BLEND)) goto fail;
    return 1;
fail:
    dm2_v2_gpu_frame_owner_destroy(owner);
    return 0;
}

int dm2_v2_gpu_frame_owner_draw(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh)
{
    SDL_GPUCommandBuffer *commands;
    int recorded;
    if (!owner || !owner->device || !owner->wrapped || !frame) return 0;
    commands = SDL_AcquireGPUCommandBuffer(owner->device);
    if (!commands) return 0;
    recorded = mesh ? dm2_v2_gpu_scene_draw_mesh(&owner->scene,
        commands, owner->color, frame, mesh) :
        dm2_v2_gpu_scene_draw(&owner->scene, commands, owner->color, frame);
    if (!recorded) {
        SDL_CancelGPUCommandBuffer(commands);
        return 0;
    }
    return SDL_SubmitGPUCommandBuffer(commands);
}

SDL_Texture *dm2_v2_gpu_frame_owner_texture(
    const DM2_V2_GPUFrameOwner *owner, SDL_Renderer *renderer)
{
    return owner && renderer == owner->renderer ? owner->wrapped : NULL;
}
