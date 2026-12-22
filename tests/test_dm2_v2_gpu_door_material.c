#include "dm2_v2_gpu_door_material.h"
#include "dm2_v2_gpu_door_panel.h"
#include "dm2_v1_asset_loader.h"
#include "dm2_v1_door_mechanics.h"
#include "firestaff_zip_extract.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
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
        !dm2_v2_gpu_door_panel_draw(&panel, commands, color, material,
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

int main(int argc, char **argv)
{
    uint8_t pixels[4] = {1u, 2u, 7u, 17u};
    uint8_t rgb8[256][3] = {{0}};
    uint8_t *expected = NULL, *graphics = NULL, *owned_pixels = NULL;
    size_t graphics_size = 0u, byte_count;
    DM2_V1_AssetLoader loader = {0};
    DM2_V1_GdatDoorOverlayM11Command command = {0};
    DM2_V2_DoorMaterialSnapshot *snapshot = NULL;
    SDL_GPUDevice *device = NULL;
    SDL_GPUTexture *texture = NULL;
    SDL_GPUTexture *wrapped_texture = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUCopyPass *pass = NULL;
    SDL_GPUFence *fence = NULL;
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo destination = {0};
    const uint8_t *mapped;
    int render_mode = argc == 2 && (strcmp(argv[1], "--render") == 0 ||
        strcmp(argv[1], "--render-real-media") == 0);
    int real_mode = argc == 2 && (strcmp(argv[1], "--real-media") == 0 ||
        strcmp(argv[1], "--render-real-media") == 0);
    int loader_ready = 0;
    int result = 1;
    if (argc > 2 || (argc == 2 && !real_mode && !render_mode)) return 1;
    if (real_mode) {
        const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");
        int width = 0, height = 0;
        uint32_t palette_receipt = 0u;
        DM2_V1_InterfacePalette scene_palette;
        if (!archive || !archive[0]) {
            puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not set");
            return 77;
        }
        if (firestaff_zip_extract_by_suffix(archive, "data/graphics.dat",
                &graphics, &graphics_size) != 0 || !graphics ||
            dm2_v1_asset_loader_init(&loader, graphics, graphics_size) != 0)
            goto done;
        loader_ready = 1;
        owned_pixels = dm2_v1_asset_load_image_field(&loader,
            DM2_GDAT_CATEGORY_DOORS, 0, 0, &width, &height, NULL);
        if (!owned_pixels || width <= 0 || height <= 0 ||
            width > 1024 || height > 1024 ||
            !dm2_v1_asset_load_image_local_palette(&loader,
                DM2_GDAT_CATEGORY_DOORS, 0, 0, command.palette16,
                &palette_receipt) || !palette_receipt ||
            !dm2_v1_asset_load_word_value(&loader, DM2_GDAT_CATEGORY_DOORS,
                0, DM2_V1_DOOR_GDAT_COLORKEY_FIELD,
                &command.color_key) ||
            !dm2_v1_asset_load_interface_palette(&loader,
                DM2_GDAT_CATEGORY_INTERFACE_GENERAL, 0,
                DM2_GDAT_INTERFACE_PALETTE_FIELD, &scene_palette) ||
            !scene_palette.hash) goto done;
        /* render_sdl_m11.c::M11_Render_SetIndexedPaletteRgb6 expands the
         * mounted DOS VGA DAC channels to RGB8 by (value<<2)|(value>>4). */
        for (unsigned i = 0u; i < 256u; ++i)
            for (unsigned channel = 0u; channel < 3u; ++channel) {
                uint8_t value = scene_palette.rgb6[i][channel];
                rgb8[i][channel] = (uint8_t)((value << 2) | (value >> 4));
            }
        command.pixels = owned_pixels;
        command.width = command.source_width = (uint16_t)width;
        command.height = command.source_height = (uint16_t)height;
    } else {
        command.pixels = pixels;
        command.width = command.height = 2u;
        command.source_width = command.source_height = 2u;
        command.color_key = 2u;
        command.palette16[1] = 9u;
        command.palette16[2] = 7u;
        command.palette16[7] = 11u;
    }
    byte_count = (size_t)command.width * command.height * 4u;
    expected = malloc(byte_count);
    if (!expected) goto done;
    command.decoded_hash = hash_bytes(command.pixels, byte_count / 4u);
    command.palette_hash = hash_bytes(command.palette16, 16u);
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        puts("SKIP: SDL video unavailable");
        result = 77;
        goto done;
    }
    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
    if (!device) {
        puts("SKIP: SDL GPU device unavailable");
        result = 77;
        goto done;
    }
    if (!real_mode)
        for (unsigned i = 0u; i < 256u; ++i) {
            rgb8[i][0] = (uint8_t)i;
            rgb8[i][1] = (uint8_t)(i ^ 0x55u);
            rgb8[i][2] = (uint8_t)(255u - i);
        }
    if (!dm2_v2_door_material_expand_rgba(&command, rgb8, expected,
            byte_count, (size_t)command.width * 4u)) goto done;
    wrapped_texture = dm2_v2_gpu_door_material_upload(device, &command, rgb8);
    if (!wrapped_texture) goto done;
    SDL_ReleaseGPUTexture(device, wrapped_texture);
    wrapped_texture = NULL;
    snapshot = dm2_v2_door_material_snapshot_create(&command, rgb8);
    if (!snapshot || snapshot->rgba_size != byte_count ||
        snapshot->width != command.width ||
        snapshot->height != command.height ||
        snapshot->source_width != command.source_width ||
        snapshot->source_height != command.source_height ||
        memcmp(snapshot->rgba, expected, byte_count) != 0) goto done;
    /* V1 may release the command's decoded image on the next render.
     * The GPU transfer must consume only this owned copy. */
    if (real_mode) {
        dm2_v1_asset_free_pixels(owned_pixels);
        owned_pixels = NULL;
    } else {
        memset(pixels, 0, sizeof(pixels));
    }
    texture = dm2_v2_gpu_door_material_upload_snapshot(device, snapshot);
    if (!texture) {
        fprintf(stderr, "FAIL: GPU upload: %s\n", SDL_GetError());
        goto done;
    }
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transfer_info.size = (Uint32)byte_count;
    download = SDL_CreateGPUTransferBuffer(device, &transfer_info);
    if (!download) goto done;
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!commands) goto done;
    pass = SDL_BeginGPUCopyPass(commands);
    if (!pass) goto done;
    region.texture = texture;
    region.w = command.width;
    region.h = command.height;
    region.d = 1u;
    destination.transfer_buffer = download;
    destination.pixels_per_row = command.width;
    destination.rows_per_layer = command.height;
    SDL_DownloadFromGPUTexture(pass, &region, &destination);
    SDL_EndGPUCopyPass(pass);
    pass = NULL;
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1u)) goto done;
    mapped = SDL_MapGPUTransferBuffer(device, download, false);
    if (!mapped) goto done;
    result = memcmp(mapped, expected, byte_count) == 0 ? 0 : 1;
    SDL_UnmapGPUTransferBuffer(device, download);
    if (result == 0 && render_mode) {
        if (!real_mode) {
            /* The crop chooses only the left column of the 2x2 source. */
            snapshot->source_width = 1u;
        }
        result = render_panel_readback(device, texture, snapshot, expected) ?
            0 : 1;
    }
    if (result == 0) printf("PASS: %s SDL GPU sRGB door image %ux%u %s readback\n",
        real_mode ? "original-media" : "synthetic", command.width,
        command.height, render_mode ? "upload and sampled panel" : "byte");
    else fputs("FAIL: GPU door texture bytes differ\n", stderr);
done:
    if (pass) SDL_EndGPUCopyPass(pass);
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (device) SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (texture) SDL_ReleaseGPUTexture(device, texture);
    if (wrapped_texture) SDL_ReleaseGPUTexture(device, wrapped_texture);
    if (device) SDL_DestroyGPUDevice(device);
    dm2_v2_door_material_snapshot_free(snapshot);
    if (owned_pixels) dm2_v1_asset_free_pixels(owned_pixels);
    if (loader_ready) dm2_v1_asset_loader_free(&loader);
    free(graphics);
    free(expected);
    SDL_Quit();
    return result;
}
