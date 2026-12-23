#ifndef FIRESTAFF_TEST_DM2_V2_GPU_WALL_COMPOSITE_CHECK_H
#define FIRESTAFF_TEST_DM2_V2_GPU_WALL_COMPOSITE_CHECK_H

#include "dm2_v2_gpu_wall_panel.h"
#include "dm2_v2_gpu_wall_material.h"

static int dm2_v2_gpu_wall_composite_check(SDL_GPUDevice *device,
    const DM2_V2_WallMaterialSnapshot *const *snapshots, unsigned count)
{
    enum { W = 224, H = 136, MAX = 32 };
    DM2_V2_GPUWallPanel panel = {0};
    SDL_GPUTextureCreateInfo color_info = {0};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTexture *color = NULL, *materials[MAX] = {0};
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUCopyPass *pass = NULL;
    SDL_GPUFence *fence = NULL;
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo destination = {0};
    uint8_t expected[W * H * 4];
    uint8_t coverage[W * H] = {0};
    uint8_t *vert = NULL, *frag = NULL;
    const uint8_t *actual = NULL;
    size_t vert_size = 0, frag_size = 0;
    unsigned opaque = 0, overlap = 0, different_overlap = 0;
    int ok = 0;
    if (!device || !snapshots || count < 2 || count > MAX) return 0;
    vert = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_VERT_SPV"), &vert_size);
    frag = read_shader(getenv("FIRESTAFF_DM2_WALL_PANEL_FRAG_SPV"), &frag_size);
    if (!vert || !frag || !dm2_v2_gpu_wall_panel_init(&panel, device,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB,
            vert, vert_size, frag, frag_size)) goto done;
    color_info.type = SDL_GPU_TEXTURETYPE_2D;
    color_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
    color_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    color_info.width = W;
    color_info.height = H;
    color_info.layer_count_or_depth = 1u;
    color_info.num_levels = 1u;
    color_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    color = SDL_CreateGPUTexture(device, &color_info);
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transfer_info.size = sizeof(expected);
    download = SDL_CreateGPUTransferBuffer(device, &transfer_info);
    if (!color || !download) goto done;
    memset(expected, 0, sizeof(expected));
    for (size_t p = 0; p < W * H; ++p) expected[p * 4 + 3] = 255u;
    for (unsigned i = 0; i < count; ++i) {
        const DM2_V2_WallMaterialSnapshot *s = snapshots[i];
        if (!s || !s->rgba || !s->destination_width || !s->destination_height ||
            (unsigned)s->destination_x + s->destination_width > W ||
            (unsigned)s->destination_y + s->destination_height > H)
            goto done;
        materials[i] = dm2_v2_gpu_wall_material_upload_snapshot(device, s);
        if (!materials[i]) goto done;
        for (unsigned y = 0; y < s->destination_height; ++y)
            for (unsigned x = 0; x < s->destination_width; ++x) {
                unsigned sx = x * s->source_width / s->destination_width;
                unsigned sy = y * s->source_height / s->destination_height;
                unsigned dx = s->destination_x + x;
                unsigned dy = s->destination_y + y;
                size_t dst = (size_t)dy * W + dx;
                const uint8_t *src;
                if (s->mirror_flip & 1u) sx = s->source_width - 1u - sx;
                if (s->mirror_flip & 2u) sy = s->source_height - 1u - sy;
                src = s->rgba + ((size_t)(s->source_y + sy) * s->width +
                    s->source_x + sx) * 4u;
                if (!src[3]) continue;
                if (coverage[dst]) {
                    ++overlap;
                    if (memcmp(expected + dst * 4u, src, 3u) != 0)
                        ++different_overlap;
                }
                coverage[dst] = 1u;
                memcpy(expected + dst * 4u, src, 3u);
                ++opaque;
            }
    }
    if (!opaque || overlap < 2u || !different_overlap) goto done;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) goto done;
    for (unsigned i = 0; i < count; ++i)
        if (!dm2_v2_gpu_wall_panel_draw(&panel, commands, color, materials[i],
                snapshots[i], W, H,
                i ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR)) goto done;
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto done;
    region.texture = color;
    region.w = W;
    region.h = H;
    region.d = 1u;
    destination.transfer_buffer = download;
    destination.pixels_per_row = W;
    destination.rows_per_layer = H;
    SDL_DownloadFromGPUTexture(pass, &region, &destination);
    SDL_EndGPUCopyPass(pass);
    pass = NULL;
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1u) ||
        !(actual = SDL_MapGPUTransferBuffer(device, download, false))) goto done;
    ok = 1;
    for (size_t p = 0; p < W * H && ok; ++p) {
        for (unsigned c = 0; c < 3u; ++c) {
            int diff = (int)actual[p * 4u + c] - expected[p * 4u + c];
            if (diff < -1 || diff > 1) ok = 0;
        }
        if (actual[p * 4u + 3u] != 255u) ok = 0;
        if (!ok) fprintf(stderr, "wall composite mismatch at %zu,%zu\n",
            p % W, p / W);
    }
    SDL_UnmapGPUTransferBuffer(device, download);
done:
    if (pass) SDL_EndGPUCopyPass(pass);
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (color) SDL_ReleaseGPUTexture(device, color);
    for (unsigned i = 0; i < count; ++i)
        if (materials[i]) SDL_ReleaseGPUTexture(device, materials[i]);
    dm2_v2_gpu_wall_panel_destroy(&panel);
    free(vert);
    free(frag);
    return ok;
}

#endif
