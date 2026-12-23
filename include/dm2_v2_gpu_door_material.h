#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_MATERIAL_H
#define FIRESTAFF_DM2_V2_GPU_DOOR_MATERIAL_H

#include "dm2_v2_door_material_rgba.h"
#include <SDL3/SDL_gpu.h>

/* Load-time transfer of a validated source door image to an sRGB sampled
 * texture. The upload waits for its fence before releasing staging memory;
 * callers cache the returned texture and release it with SDL_ReleaseGPUTexture.
 * Do not call this once per frame. The optional door-panel pass can sample it;
 * the playable GPU scene does not yet compose that pass. */
SDL_GPUTexture *dm2_v2_gpu_door_material_upload(
    SDL_GPUDevice *device,
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3]);

/* Upload an owned material after the source command has been freed. This is
 * the lifetime-safe intake for a later frame-owned V2 scene bridge. */
SDL_GPUTexture *dm2_v2_gpu_door_material_upload_snapshot(
    SDL_GPUDevice *device,
    const DM2_V2_DoorMaterialSnapshot *snapshot);

/* Record an upload in the caller's command buffer before its render pass.
 * SDL retains the staging resource until pending GPU use completes. The
 * caller owns and submits commands, and releases the returned texture after
 * its last frame use. No fence or GPU idle wait occurs in this function. */
SDL_GPUTexture *dm2_v2_gpu_door_material_record_upload(
    SDL_GPUDevice *device, SDL_GPUCommandBuffer *commands,
    const DM2_V2_DoorMaterialSnapshot *snapshot);

#define DM2_V2_GPU_DOOR_TEXTURE_CACHE_CAPACITY 8u

typedef struct DM2_V2_GPU_DoorTextureCacheEntry {
    SDL_GPUTexture *texture;
    uint8_t *rgba;
    size_t rgba_size;
    uint16_t width, height;
} DM2_V2_GPU_DoorTextureCacheEntry;

typedef struct DM2_V2_GPU_DoorTextureCache {
    SDL_GPUDevice *device;
    DM2_V2_GPU_DoorTextureCacheEntry
        entries[DM2_V2_GPU_DOOR_TEXTURE_CACHE_CAPACITY];
    unsigned count;
} DM2_V2_GPU_DoorTextureCache;

void dm2_v2_gpu_door_texture_cache_init(DM2_V2_GPU_DoorTextureCache *cache,
    SDL_GPUDevice *device);
void dm2_v2_gpu_door_texture_cache_clear(DM2_V2_GPU_DoorTextureCache *cache);
/* Cache exact expanded pixels, not a 32-bit source hash. The caller records
 * and submits the command buffer. If the bounded cache is full, NULL allows
 * the caller to retain the source viewport for that frame. */
SDL_GPUTexture *dm2_v2_gpu_door_texture_cache_get_or_record(
    DM2_V2_GPU_DoorTextureCache *cache, SDL_GPUCommandBuffer *commands,
    const DM2_V2_DoorMaterialSnapshot *snapshot);

#endif
