#ifndef FIRESTAFF_TEST_DM2_V2_GPU_PANEL_READBACK_H
#define FIRESTAFF_TEST_DM2_V2_GPU_PANEL_READBACK_H

#include "dm2_v2_gpu_door_panel.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t *read_shader(const char *path, size_t *size)
{
    FILE *file;
    long length;
    uint8_t *bytes;
    if (!path || !size || !(file = fopen(path, "rb"))) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 || length > 1024 * 1024 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    bytes = malloc((size_t)length);
    if (!bytes || fread(bytes, 1u, (size_t)length, file) != (size_t)length) {
        free(bytes);
        fclose(file);
        return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

static int render_panel_readback(SDL_GPUDevice *device,
    SDL_GPUTexture *material, const DM2_V2_DoorMaterialSnapshot *snapshot,
    const uint8_t *expected)
{
    const char *vert_path = getenv("FIRESTAFF_DM2_DOOR_PANEL_VERT_SPV");
    const char *frag_path = getenv("FIRESTAFF_DM2_DOOR_PANEL_FRAG_SPV");
    const float identity[16] = {
        1, 0, 0, 0, 0, 1, 0, 0,
        0, 0, 1, 0, 0, 0, 0, 1
    };
    const float center[3] = {0, 0, 0};
    DM2_V2_GPUDoorPanel panel = {0};
    SDL_GPUTextureCreateInfo color_info = {0};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo destination = {0};
    SDL_GPUTexture *color = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUCopyPass *pass = NULL;
    SDL_GPUFence *fence = NULL;
    uint8_t *vert = NULL, *frag = NULL;
    const uint8_t *mapped;
    size_t vert_size = 0u, frag_size = 0u;
    int ok = 0;
    if (!device || !material || !snapshot || !expected) return 0;
    vert = read_shader(vert_path, &vert_size);
    frag = read_shader(frag_path, &frag_size);
    if (!vert || !frag || !dm2_v2_gpu_door_panel_init(&panel, device,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB,
            SDL_GPU_TEXTUREFORMAT_INVALID,
            vert, vert_size, frag, frag_size)) goto done;
    color_info.type = SDL_GPU_TEXTURETYPE_2D;
    color_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
    color_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    color_info.width = snapshot->width;
    color_info.height = snapshot->height;
    color_info.layer_count_or_depth = 1u;
    color_info.num_levels = 1u;
    color_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    color = SDL_CreateGPUTexture(device, &color_info);
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transfer_info.size = (Uint32)snapshot->rgba_size;
    download = SDL_CreateGPUTransferBuffer(device, &transfer_info);
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!color || !download || !commands ||
        !dm2_v2_gpu_door_panel_draw(&panel, commands, color, NULL, material,
            snapshot, identity, center, 2.0f, 2.0f, SDL_GPU_LOADOP_CLEAR))
        goto done;
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto done;
    region.texture = color;
    region.w = snapshot->width;
    region.h = snapshot->height;
    region.d = 1u;
    destination.transfer_buffer = download;
    destination.pixels_per_row = snapshot->width;
    destination.rows_per_layer = snapshot->height;
    SDL_DownloadFromGPUTexture(pass, &region, &destination);
    SDL_EndGPUCopyPass(pass);
    pass = NULL;
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1u) ||
        !(mapped = SDL_MapGPUTransferBuffer(device, download, false)))
        goto done;
    ok = 1;
    for (unsigned y = 0u; y < snapshot->height && ok; ++y) {
        for (unsigned x = 0u; x < snapshot->width; ++x) {
            unsigned sx = snapshot->source_x +
                x * snapshot->source_width / snapshot->width;
            unsigned sy = snapshot->source_y +
                y * snapshot->source_height / snapshot->height;
            size_t src = ((size_t)sy * snapshot->width + sx) * 4u;
            size_t dst = ((size_t)y * snapshot->width + x) * 4u;
            for (unsigned channel = 0u; channel < 3u; ++channel) {
                int wanted = expected[src + 3u] ? expected[src + channel] : 0;
                int actual = mapped[dst + channel];
                if (actual < wanted - 1 || actual > wanted + 1) ok = 0;
            }
            if (mapped[dst + 3u] != 255u) ok = 0;
        }
    }
    SDL_UnmapGPUTransferBuffer(device, download);
done:
    if (!ok) fprintf(stderr, "FAIL: sampled panel readback: %s\n", SDL_GetError());
    if (pass) SDL_EndGPUCopyPass(pass);
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (color) SDL_ReleaseGPUTexture(device, color);
    dm2_v2_gpu_door_panel_destroy(&panel);
    free(vert);
    free(frag);
    return ok;
}

#endif
