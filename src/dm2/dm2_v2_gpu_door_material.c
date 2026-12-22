#include "dm2_v2_gpu_door_material.h"

#include <stdlib.h>
#include <string.h>

SDL_GPUTexture *dm2_v2_gpu_door_material_upload(
    SDL_GPUDevice *device,
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3])
{
    SDL_GPUTextureCreateInfo texture_info = {0};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureTransferInfo source = {0};
    SDL_GPUTextureRegion destination = {0};
    SDL_GPUTexture *texture = NULL;
    SDL_GPUTransferBuffer *transfer = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUCopyPass *pass = NULL;
    SDL_GPUFence *fence = NULL;
    uint8_t *rgba = NULL;
    void *mapped;
    size_t byte_count;
    if (!device || !command || !rgb8 || !command->width || !command->height ||
        command->width > 1024u || command->height > 1024u) return NULL;
    byte_count = (size_t)command->width * command->height * 4u;
    rgba = malloc(byte_count);
    if (!rgba || !dm2_v2_door_material_expand_rgba(command, rgb8, rgba,
            byte_count, (size_t)command->width * 4u)) goto fail;
    texture_info.type = SDL_GPU_TEXTURETYPE_2D;
    texture_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
    texture_info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    texture_info.width = command->width;
    texture_info.height = command->height;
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
    free(rgba);
    rgba = NULL;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) goto fail;
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto fail;
    source.transfer_buffer = transfer;
    source.pixels_per_row = command->width;
    source.rows_per_layer = command->height;
    destination.texture = texture;
    destination.w = command->width;
    destination.h = command->height;
    destination.d = 1u;
    SDL_UploadToGPUTexture(pass, &source, &destination, false);
    SDL_EndGPUCopyPass(pass);
    pass = NULL;
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence) goto fail;
    if (!SDL_WaitForGPUFences(device, true, &fence, 1u)) goto fail;
    SDL_ReleaseGPUFence(device, fence);
    SDL_ReleaseGPUTransferBuffer(device, transfer);
    return texture;
fail:
    if (pass) SDL_EndGPUCopyPass(pass);
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    else if (transfer) SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (transfer) SDL_ReleaseGPUTransferBuffer(device, transfer);
    if (texture) SDL_ReleaseGPUTexture(device, texture);
    free(rgba);
    return NULL;
}
