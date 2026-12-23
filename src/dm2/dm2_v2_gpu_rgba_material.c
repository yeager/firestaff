#include "dm2_v2_gpu_rgba_material.h"
#include <stdlib.h>
#include <string.h>

SDL_GPUTexture *dm2_v2_gpu_rgba_material_record_upload_format(
    SDL_GPUDevice *device, SDL_GPUCommandBuffer *commands,
    const uint8_t *rgba, uint16_t width, uint16_t height, size_t byte_count,
    SDL_GPUTextureFormat format)
{
    SDL_GPUTextureCreateInfo texture_info = {0};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureTransferInfo source = {0};
    SDL_GPUTextureRegion destination = {0};
    SDL_GPUTexture *texture = NULL;
    SDL_GPUTransferBuffer *transfer = NULL;
    SDL_GPUCopyPass *pass = NULL;
    void *mapped;
    if ((format != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM &&
         format != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB) ||
        !device || !commands || !rgba || !width || !height ||
        width > 1024u || height > 1024u ||
        byte_count != (size_t)width * height * 4u) return NULL;
    texture_info.type = SDL_GPU_TEXTURETYPE_2D;
    texture_info.format = format;
    texture_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    texture_info.width = width;
    texture_info.height = height;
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
    memcpy(mapped, rgba, byte_count);
    SDL_UnmapGPUTransferBuffer(device, transfer);
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto fail;
    source.transfer_buffer = transfer;
    source.pixels_per_row = width;
    source.rows_per_layer = height;
    destination.texture = texture;
    destination.w = width;
    destination.h = height;
    destination.d = 1u;
    SDL_UploadToGPUTexture(pass, &source, &destination, false);
    SDL_EndGPUCopyPass(pass);
    /* SDL retains the transfer until the submitted command completes. */
    SDL_ReleaseGPUTransferBuffer(device, transfer);
    return texture;
fail:
    if (pass) SDL_EndGPUCopyPass(pass);
    if (transfer) SDL_ReleaseGPUTransferBuffer(device, transfer);
    if (texture) SDL_ReleaseGPUTexture(device, texture);
    return NULL;
}

SDL_GPUTexture *dm2_v2_gpu_rgba_material_record_upload(
    SDL_GPUDevice *device, SDL_GPUCommandBuffer *commands,
    const uint8_t *rgba, uint16_t width, uint16_t height, size_t byte_count)
{
    return dm2_v2_gpu_rgba_material_record_upload_format(device, commands,
        rgba, width, height, byte_count,
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB);
}

SDL_GPUTexture *dm2_v2_gpu_rgba_material_upload_format(
    SDL_GPUDevice *device, const uint8_t *rgba,
    uint16_t width, uint16_t height, size_t byte_count,
    SDL_GPUTextureFormat format)
{
    SDL_GPUCommandBuffer *commands;
    SDL_GPUTexture *texture;
    SDL_GPUFence *fence;
    if (!device) return NULL;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) return NULL;
    texture = dm2_v2_gpu_rgba_material_record_upload_format(device, commands,
        rgba, width, height, byte_count, format);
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

SDL_GPUTexture *dm2_v2_gpu_rgba_material_upload(
    SDL_GPUDevice *device, const uint8_t *rgba,
    uint16_t width, uint16_t height, size_t byte_count)
{
    return dm2_v2_gpu_rgba_material_upload_format(device, rgba,
        width, height, byte_count,
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB);
}

void dm2_v2_gpu_rgba_cache_init(DM2_V2_GPU_RgbaCache *cache,
    SDL_GPUDevice *device)
{
    if (!cache) return;
    memset(cache, 0, sizeof(*cache));
    cache->device = device;
}

void dm2_v2_gpu_rgba_cache_clear(DM2_V2_GPU_RgbaCache *cache)
{
    if (!cache) return;
    for (unsigned i = 0u; i < cache->count; ++i) {
        SDL_ReleaseGPUTexture(cache->device, cache->entries[i].texture);
        free(cache->entries[i].rgba);
    }
    memset(cache, 0, sizeof(*cache));
}

SDL_GPUTexture *dm2_v2_gpu_rgba_cache_get_or_record(
    DM2_V2_GPU_RgbaCache *cache, SDL_GPUCommandBuffer *commands,
    const uint8_t *rgba, uint16_t width, uint16_t height,
    size_t byte_count, uint64_t epoch)
{
    DM2_V2_GPU_RgbaCacheEntry *entry;
    SDL_GPUTexture *texture;
    uint8_t *copy;
    if (!cache || !cache->device || !commands || !rgba || !epoch ||
        !width || !height || width > 1024u || height > 1024u ||
        byte_count != (size_t)width * height * 4u ||
        byte_count > DM2_V2_GPU_RGBA_CACHE_MAX_BYTES) return NULL;
    for (unsigned i = 0u; i < cache->count; ++i) {
        entry = &cache->entries[i];
        if (entry->width == width && entry->height == height &&
            entry->size == byte_count &&
            memcmp(entry->rgba, rgba, byte_count) == 0) {
            if (entry->last_epoch != epoch) {
                entry->previous_epoch = entry->last_epoch;
                entry->last_epoch = epoch;
            }
            return entry->texture;
        }
    }
    while (cache->count == DM2_V2_GPU_RGBA_CACHE_CAPACITY ||
           cache->bytes > DM2_V2_GPU_RGBA_CACHE_MAX_BYTES - byte_count) {
        unsigned victim = cache->count;
        for (unsigned i = 0u; i < cache->count; ++i)
            if (cache->entries[i].last_epoch != epoch &&
                (victim == cache->count ||
                 cache->entries[i].last_epoch <
                     cache->entries[victim].last_epoch)) victim = i;
        if (victim == cache->count) return NULL;
        entry = &cache->entries[victim];
        SDL_ReleaseGPUTexture(cache->device, entry->texture);
        free(entry->rgba);
        cache->bytes -= entry->size;
        cache->entries[victim] = cache->entries[--cache->count];
        memset(&cache->entries[cache->count], 0,
               sizeof(cache->entries[cache->count]));
    }
    copy = malloc(byte_count);
    if (!copy) return NULL;
    memcpy(copy, rgba, byte_count);
    texture = dm2_v2_gpu_rgba_material_record_upload(cache->device,
        commands, rgba, width, height, byte_count);
    if (!texture) {
        free(copy);
        return NULL;
    }
    entry = &cache->entries[cache->count++];
    *entry = (DM2_V2_GPU_RgbaCacheEntry){texture, copy, byte_count,
                                         width, height, epoch, epoch, 0u};
    cache->bytes += byte_count;
    ++cache->uploads;
    return texture;
}

void dm2_v2_gpu_rgba_cache_rollback_epoch(
    DM2_V2_GPU_RgbaCache *cache, uint64_t epoch)
{
    if (!cache || !cache->device || !epoch) return;
    for (unsigned i = 0u; i < cache->count;) {
        DM2_V2_GPU_RgbaCacheEntry *entry = &cache->entries[i];
        if (entry->created_epoch != epoch) {
            ++i;
            continue;
        }
        SDL_ReleaseGPUTexture(cache->device, entry->texture);
        free(entry->rgba);
        cache->bytes -= entry->size;
        cache->entries[i] = cache->entries[--cache->count];
        memset(&cache->entries[cache->count], 0,
               sizeof(cache->entries[cache->count]));
        --cache->uploads;
    }
    for (unsigned i = 0u; i < cache->count; ++i) {
        DM2_V2_GPU_RgbaCacheEntry *entry = &cache->entries[i];
        if (entry->last_epoch == epoch) {
            entry->last_epoch = entry->previous_epoch;
            entry->previous_epoch = 0u;
        }
    }
}
