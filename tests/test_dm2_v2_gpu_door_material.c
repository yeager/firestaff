#include "dm2_v2_gpu_door_material.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

static uint32_t hash_bytes(const uint8_t *bytes, size_t count)
{
    uint32_t hash = 2166136261u;
    for (size_t i = 0u; i < count; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

int main(void)
{
    uint8_t pixels[4] = {1u, 2u, 7u, 17u};
    uint8_t rgb8[256][3] = {{0}};
    uint8_t expected[16] = {0};
    DM2_V1_GdatDoorOverlayM11Command command = {0};
    SDL_GPUDevice *device = NULL;
    SDL_GPUTexture *texture = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUCopyPass *pass = NULL;
    SDL_GPUFence *fence = NULL;
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo destination = {0};
    const uint8_t *mapped;
    int result = 1;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        puts("SKIP: SDL video unavailable");
        return 77;
    }
    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
    if (!device) {
        puts("SKIP: SDL GPU device unavailable");
        result = 77;
        goto done;
    }
    command.pixels = pixels;
    command.width = command.height = 2u;
    command.source_width = command.source_height = 2u;
    command.color_key = 2u;
    command.palette16[1] = 9u;
    command.palette16[2] = 7u;
    command.palette16[7] = 11u;
    command.decoded_hash = hash_bytes(pixels, sizeof(pixels));
    command.palette_hash = hash_bytes(command.palette16, 16u);
    for (unsigned i = 0u; i < 256u; ++i) {
        rgb8[i][0] = (uint8_t)i;
        rgb8[i][1] = (uint8_t)(i ^ 0x55u);
        rgb8[i][2] = (uint8_t)(255u - i);
    }
    if (!dm2_v2_door_material_expand_rgba(&command, rgb8, expected,
            sizeof(expected), 8u)) goto done;
    texture = dm2_v2_gpu_door_material_upload(device, &command, rgb8);
    if (!texture) {
        fprintf(stderr, "FAIL: GPU upload: %s\n", SDL_GetError());
        goto done;
    }
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transfer_info.size = sizeof(expected);
    download = SDL_CreateGPUTransferBuffer(device, &transfer_info);
    if (!download) goto done;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) goto done;
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto done;
    region.texture = texture;
    region.w = region.h = 2u;
    region.d = 1u;
    destination.transfer_buffer = download;
    destination.pixels_per_row = 2u;
    destination.rows_per_layer = 2u;
    SDL_DownloadFromGPUTexture(pass, &region, &destination);
    SDL_EndGPUCopyPass(pass);
    pass = NULL;
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1u)) goto done;
    mapped = SDL_MapGPUTransferBuffer(device, download, false);
    if (!mapped) goto done;
    result = memcmp(mapped, expected, sizeof(expected)) == 0 ? 0 : 1;
    SDL_UnmapGPUTransferBuffer(device, download);
    if (result == 0) puts("PASS: SDL GPU sRGB door texture byte readback");
    else fputs("FAIL: GPU door texture bytes differ\n", stderr);
done:
    if (pass) SDL_EndGPUCopyPass(pass);
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (device) SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (texture) SDL_ReleaseGPUTexture(device, texture);
    if (device) SDL_DestroyGPUDevice(device);
    SDL_Quit();
    return result;
}
