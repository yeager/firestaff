#include "dm2_v2_gpu_door_material.h"

#include <stdlib.h>
#include <string.h>

SDL_GPUTexture *dm2_v2_gpu_door_material_record_upload(
    SDL_GPUDevice *device, SDL_GPUCommandBuffer *commands,
    const DM2_V2_DoorMaterialSnapshot *snapshot)
{
    SDL_GPUTextureCreateInfo texture_info = {0};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureTransferInfo source = {0};
    SDL_GPUTextureRegion destination = {0};
    SDL_GPUTexture *texture = NULL;
    SDL_GPUTransferBuffer *transfer = NULL;
    SDL_GPUCopyPass *pass = NULL;
    void *mapped;
    size_t byte_count;
    if (!device || !commands || !snapshot || !snapshot->rgba || !snapshot->width ||
        !snapshot->height || snapshot->width > 1024u ||
        snapshot->height > 1024u) return NULL;
    byte_count = (size_t)snapshot->width * snapshot->height * 4u;
    if (snapshot->rgba_size != byte_count) return NULL;
    texture_info.type = SDL_GPU_TEXTURETYPE_2D;
    texture_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
    texture_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    texture_info.width = snapshot->width;
    texture_info.height = snapshot->height;
    texture_info.layer_count_or_depth = 1u;
    texture_info.num_levels = 1u;
    texture_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    texture = SDL_CreateGPUTexture(device, &texture_info);
    if (!texture) goto fail;
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transfer_info.size = (Uint32)byte_count;
    transfer = SDL_CreateGPUTransferBuffer(device, &transfer_info);
    if (!transfer) goto fail;
    mapped = SDL_MapGPUTransferBuffer(device, transfer, false);
    if (!mapped) goto fail;
    memcpy(mapped, snapshot->rgba, byte_count);
    SDL_UnmapGPUTransferBuffer(device, transfer);
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto fail;
    source.transfer_buffer = transfer;
    source.pixels_per_row = snapshot->width;
    source.rows_per_layer = snapshot->height;
    destination.texture = texture;
    destination.w = snapshot->width;
    destination.h = snapshot->height;
    destination.d = 1u;
    SDL_UploadToGPUTexture(pass, &source, &destination, false);
    SDL_EndGPUCopyPass(pass);
    pass = NULL;
    /* SDL defers destruction while the recorded upload still references
     * staging memory; a following render pass in commands sees the copy. */
    SDL_ReleaseGPUTransferBuffer(device, transfer);
    return texture;
fail:
    if (pass) SDL_EndGPUCopyPass(pass);
    if (transfer) SDL_ReleaseGPUTransferBuffer(device, transfer);
    if (texture) SDL_ReleaseGPUTexture(device, texture);
    return NULL;
}

SDL_GPUTexture *dm2_v2_gpu_door_material_upload_snapshot(
    SDL_GPUDevice *device,
    const DM2_V2_DoorMaterialSnapshot *snapshot)
{
    SDL_GPUCommandBuffer *commands;
    SDL_GPUTexture *texture;
    SDL_GPUFence *fence;
    if (!device) return NULL;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) return NULL;
    texture = dm2_v2_gpu_door_material_record_upload(device, commands,
                                                      snapshot);
    if (!texture) {
        SDL_CancelGPUCommandBuffer(commands);
        return NULL;
    }
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    if (!fence) {
        SDL_ReleaseGPUTexture(device, texture);
        return NULL;
    }
    if (!SDL_WaitForGPUFences(device, true, &fence, 1u)) {
        SDL_ReleaseGPUFence(device, fence);
        SDL_ReleaseGPUTexture(device, texture);
        return NULL;
    }
    SDL_ReleaseGPUFence(device, fence);
    return texture;
}

SDL_GPUTexture *dm2_v2_gpu_door_material_upload(
    SDL_GPUDevice *device,
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3])
{
    DM2_V2_DoorMaterialSnapshot *snapshot =
        dm2_v2_door_material_snapshot_create(command, rgb8);
    SDL_GPUTexture *texture;
    if (!snapshot) return NULL;
    texture = dm2_v2_gpu_door_material_upload_snapshot(device, snapshot);
    dm2_v2_door_material_snapshot_free(snapshot);
    return texture;
}

void dm2_v2_gpu_door_texture_cache_init(DM2_V2_GPU_DoorTextureCache *cache,
    SDL_GPUDevice *device)
{
    if (!cache) return;
    memset(cache, 0, sizeof(*cache));
    cache->device = device;
}

void dm2_v2_gpu_door_texture_cache_clear(DM2_V2_GPU_DoorTextureCache *cache)
{
    if (!cache) return;
    for (unsigned i = 0u; i < cache->count; ++i) {
        DM2_V2_GPU_DoorTextureCacheEntry *entry = &cache->entries[i];
        if (entry->texture)
            SDL_ReleaseGPUTexture(cache->device, entry->texture);
        free(entry->rgba);
    }
    memset(cache, 0, sizeof(*cache));
}

SDL_GPUTexture *dm2_v2_gpu_door_texture_cache_get_or_record(
    DM2_V2_GPU_DoorTextureCache *cache, SDL_GPUCommandBuffer *commands,
    const DM2_V2_DoorMaterialSnapshot *snapshot)
{
    DM2_V2_GPU_DoorTextureCacheEntry *entry;
    SDL_GPUTexture *texture;
    uint8_t *copy;
    size_t byte_count;
    if (!cache || !cache->device || !commands || !snapshot ||
        !snapshot->rgba || !snapshot->width || !snapshot->height ||
        snapshot->width > 1024u || snapshot->height > 1024u)
        return NULL;
    byte_count = (size_t)snapshot->width * snapshot->height * 4u;
    if (snapshot->rgba_size != byte_count) return NULL;
    for (unsigned i = 0u; i < cache->count; ++i) {
        entry = &cache->entries[i];
        if (entry->width == snapshot->width &&
            entry->height == snapshot->height &&
            entry->rgba_size == byte_count &&
            memcmp(entry->rgba, snapshot->rgba, byte_count) == 0)
            return entry->texture;
    }
    if (cache->count == DM2_V2_GPU_DOOR_TEXTURE_CACHE_CAPACITY)
        return NULL;
    copy = malloc(byte_count);
    if (!copy) return NULL;
    memcpy(copy, snapshot->rgba, byte_count);
    texture = dm2_v2_gpu_door_material_record_upload(cache->device,
                                                      commands, snapshot);
    if (!texture) {
        free(copy);
        return NULL;
    }
    entry = &cache->entries[cache->count++];
    entry->texture = texture;
    entry->rgba = copy;
    entry->rgba_size = byte_count;
    entry->width = snapshot->width;
    entry->height = snapshot->height;
    return texture;
}
