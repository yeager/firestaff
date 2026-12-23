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
/* Linear UNORM is for data maps such as normals and roughness. The existing
 * wrappers retain sRGB decoding for color images. */
SDL_GPUTexture *dm2_v2_gpu_rgba_material_record_upload_format(
    SDL_GPUDevice *device, SDL_GPUCommandBuffer *commands,
    const uint8_t *rgba, uint16_t width, uint16_t height, size_t byte_count,
    SDL_GPUTextureFormat format);
SDL_GPUTexture *dm2_v2_gpu_rgba_material_upload_format(
    SDL_GPUDevice *device, const uint8_t *rgba,
    uint16_t width, uint16_t height, size_t byte_count,
    SDL_GPUTextureFormat format);

#define DM2_V2_GPU_RGBA_CACHE_CAPACITY 20u
#define DM2_V2_GPU_RGBA_CACHE_MAX_BYTES (32u * 1024u * 1024u)

typedef struct DM2_V2_GPU_RgbaCacheEntry {
    SDL_GPUTexture *texture;
    uint8_t *rgba;
    size_t size;
    uint16_t width, height;
    uint64_t last_epoch;
    uint64_t created_epoch;
    uint64_t previous_epoch;
} DM2_V2_GPU_RgbaCacheEntry;

typedef struct DM2_V2_GPU_RgbaCache {
    SDL_GPUDevice *device;
    DM2_V2_GPU_RgbaCacheEntry entries[DM2_V2_GPU_RGBA_CACHE_CAPACITY];
    size_t bytes;
    unsigned count, uploads;
} DM2_V2_GPU_RgbaCache;

void dm2_v2_gpu_rgba_cache_init(DM2_V2_GPU_RgbaCache *cache,
    SDL_GPUDevice *device);
void dm2_v2_gpu_rgba_cache_clear(DM2_V2_GPU_RgbaCache *cache);
/* Exact bytes identify the image. An entry used during epoch cannot be
 * evicted during that epoch; NULL asks the caller to retain the V1 frame. */
SDL_GPUTexture *dm2_v2_gpu_rgba_cache_get_or_record(
    DM2_V2_GPU_RgbaCache *cache, SDL_GPUCommandBuffer *commands,
    const uint8_t *rgba, uint16_t width, uint16_t height,
    size_t byte_count, uint64_t epoch);
/* Discard uploads recorded in a command buffer that was not submitted. */
void dm2_v2_gpu_rgba_cache_rollback_epoch(
    DM2_V2_GPU_RgbaCache *cache, uint64_t epoch);

#endif
