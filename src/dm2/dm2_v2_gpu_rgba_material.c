#include "dm2_v2_gpu_rgba_material.h"
#include <string.h>

SDL_GPUTexture *dm2_v2_gpu_rgba_material_record_upload(
    SDL_GPUDevice *device, SDL_GPUCommandBuffer *commands,
    const uint8_t *rgba, uint16_t width, uint16_t height, size_t byte_count)
{
    SDL_GPUTextureCreateInfo texture_info = {0};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureTransferInfo source = {0};
    SDL_GPUTextureRegion destination = {0};
    SDL_GPUTexture *texture = NULL;
    SDL_GPUTransferBuffer *transfer = NULL;
    SDL_GPUCopyPass *pass = NULL;
    void *mapped;
    if (!device || !commands || !rgba || !width || !height ||
        width > 1024u || height > 1024u ||
        byte_count != (size_t)width * height * 4u) return NULL;
    texture_info.type = SDL_GPU_TEXTURETYPE_2D;
    texture_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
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

SDL_GPUTexture *dm2_v2_gpu_rgba_material_upload(
    SDL_GPUDevice *device, const uint8_t *rgba,
    uint16_t width, uint16_t height, size_t byte_count)
{
    SDL_GPUCommandBuffer *commands;
    SDL_GPUTexture *texture;
    SDL_GPUFence *fence;
    if (!device) return NULL;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) return NULL;
    texture = dm2_v2_gpu_rgba_material_record_upload(device, commands,
        rgba, width, height, byte_count);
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
