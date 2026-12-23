#ifndef FIRESTAFF_DM2_V2_GPU_RGBA_MATERIAL_H
#define FIRESTAFF_DM2_V2_GPU_RGBA_MATERIAL_H

#include <SDL3/SDL_gpu.h>
#include <stddef.h>
#include <stdint.h>

/* Upload an owned RGBA8 source image to an sRGB sampled texture. Record in
 * the caller's command buffer for frame batching, or use the fence-waiting
 * wrapper at load time. Neither route chooses geometry or texture UVs. */
SDL_GPUTexture *dm2_v2_gpu_rgba_material_record_upload(
    SDL_GPUDevice *device, SDL_GPUCommandBuffer *commands,
    const uint8_t *rgba, uint16_t width, uint16_t height, size_t byte_count);
SDL_GPUTexture *dm2_v2_gpu_rgba_material_upload(
    SDL_GPUDevice *device, const uint8_t *rgba,
    uint16_t width, uint16_t height, size_t byte_count);

#endif
