#include "dm2_v2_gpu_scene.h"
#include "dm2_v2_gpu_door_material.h"
#include "dm2_v2_gpu_door_panel.h"
#include "dm2_v2_scene_doors.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32_t hash_bytes(const uint8_t *bytes, size_t count)
{
    uint32_t hash = UINT32_C(2166136261);
    for (size_t i = 0u; i < count; ++i)
        hash = (hash ^ bytes[i]) * UINT32_C(16777619);
    return hash;
}

static uint8_t *read_spv(const char *path, size_t *size)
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

int main(void)
{
    enum { W = 64, H = 64 };
    const float matrix[16] = {
        1, 0, 0, 0, 0, 1, 0, 0,
        0, 0, 0.25f, 0, 0, 0, 0.25f, 1
    };
    uint8_t source_pixels[4] = {2, 1, 1, 1};
    uint8_t rgb8[256][3] = {{0}};
    uint8_t center_samples[7][4] = {{0}}, corner_samples[7][4] = {{0}};
    uint8_t keyed_samples[7][4] = {{0}}, lower_samples[7][4] = {{0}};
    DM2_V1_GdatDoorOverlayM11Command source = {0};
    DM2_V2_DoorMaterialSnapshot *snapshot = NULL;
    DM2_V2_GPUScene scene = {0};
    DM2_V2_GPUDoorPanel panel = {0};
    DM2_V2_GPUSceneShaders shaders = {0};
    DM2_V2_GPUSceneFrame frame = {0};
    DM2_V2_GPU_DoorTextureCache cache = {0};
    DM2_V2_SceneMesh mesh = {0};
    DM2_V2_SceneDoor door = {0};
    DM2_V2_SceneDoorPanelPose pose = {0};
    SDL_GPUDevice *device = NULL;
    SDL_GPUTexture *material = NULL, *color = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUTextureCreateInfo color_info = {0};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    uint8_t *scene_vert = NULL, *scene_frag = NULL;
    uint8_t *door_vert = NULL, *door_frag = NULL;
    size_t scene_vert_size = 0, scene_frag_size = 0;
    size_t door_vert_size = 0, door_frag_size = 0;
    int result = 1;

    scene_vert = read_spv(getenv("FIRESTAFF_DM2_SCENE_VERT_SPV"),
                          &scene_vert_size);
    scene_frag = read_spv(getenv("FIRESTAFF_DM2_SCENE_FRAG_SPV"),
                          &scene_frag_size);
    door_vert = read_spv(getenv("FIRESTAFF_DM2_DOOR_PANEL_VERT_SPV"),
                         &door_vert_size);
    door_frag = read_spv(getenv("FIRESTAFF_DM2_DOOR_PANEL_FRAG_SPV"),
                         &door_frag_size);
    if (!scene_vert || !scene_frag || !door_vert || !door_frag) goto done;
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        result = 77;
        goto done;
    }
    device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
    if (!device) {
        result = 77;
        goto done;
    }
    dm2_v2_gpu_door_texture_cache_init(&cache, device);
    source.pixels = source_pixels;
    source.width = source.source_width = 2;
    source.height = source.source_height = 2;
    source.color_key = 2;
    source.palette16[1] = 9;
    source.decoded_hash = hash_bytes(source_pixels, sizeof(source_pixels));
    source.palette_hash = hash_bytes(source.palette16,
                                     sizeof(source.palette16));
    rgb8[9][0] = 220;
    rgb8[9][1] = 20;
    rgb8[9][2] = 20;
    snapshot = dm2_v2_door_material_snapshot_create(&source, rgb8);
    if (!snapshot) goto done;
    shaders.vertex_code = scene_vert;
    shaders.vertex_size = scene_vert_size;
    shaders.fragment_code = scene_frag;
    shaders.fragment_size = scene_frag_size;
    shaders.format = SDL_GPU_SHADERFORMAT_SPIRV;
    if (!dm2_v2_gpu_scene_init(&scene, device, W, H,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, &shaders) ||
        !dm2_v2_gpu_door_panel_init(&panel, device,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
            door_vert, door_vert_size, door_frag, door_frag_size)) goto done;
    color_info.type = SDL_GPU_TEXTURETYPE_2D;
    color_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    color_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    color_info.width = W;
    color_info.height = H;
    color_info.layer_count_or_depth = 1;
    color_info.num_levels = 1;
    color_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    color = SDL_CreateGPUTexture(device, &color_info);
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    transfer_info.size = W * H * 4;
    download = SDL_CreateGPUTransferBuffer(device, &transfer_info);
    if (!color || !download) goto done;
    memcpy(frame.view_projection, matrix, sizeof(matrix));
    frame.albedo_metallic[0] = frame.albedo_metallic[1] =
        frame.albedo_metallic[2] = 0.7f;
    frame.roughness_exposure[0] = 0.5f;
    frame.roughness_exposure[1] = 1.0f;
    /* Illuminate the camera-facing -Z wall face used by this depth oracle. */
    frame.camera_position[2] = 0.0f;
    frame.light_position_intensity[2] = 0.0f;
    frame.light_position_intensity[3] = 10.0f;
    frame.light_color[0] = frame.light_color[1] =
        frame.light_color[2] = 1.0f;
    mesh.count = 1u;
    mesh.source_hash = 1u;
    mesh.instances[0].kind = DM2_V2_SCENE_MESH_WALL;
    mesh.instances[0].face_mask = DM2_V2_SCENE_FACE_NEG_Z;
    mesh.instances[0].center[2] = 1.0f;
    mesh.instances[0].size[0] = mesh.instances[0].size[1] =
        mesh.instances[0].size[2] = 0.5f;
    door.state = 4u;
    door.record_source_bound = door.gfx_source_bound =
        door.panel_image_source_bound = 1u;
    {
        DM2_V2_SceneDoor invalid = door;
        invalid.state = 3u;
        invalid.open_pct = 25u;
        if (dm2_v2_scene_door_panel_pose(&invalid, &pose)) goto done;
        invalid = door;
        invalid.panel_image_source_bound = 0u;
        if (dm2_v2_scene_door_panel_pose(&invalid, &pose)) goto done;
        invalid = door;
        invalid.forward = 4;
        if (dm2_v2_scene_door_panel_pose(&invalid, &pose)) goto done;
    }
    for (int case_index = 0; case_index < 7; ++case_index) {
        SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(device);
        SDL_GPUCopyPass *pass = NULL;
        SDL_GPUFence *fence = NULL;
        SDL_GPUTextureRegion region = {0};
        SDL_GPUTextureTransferInfo destination = {0};
        const uint8_t *mapped;
        int submitted = 0;
        door.forward = (case_index == 1 || case_index == 5) ? 2 : 0;
        if (case_index == 1 && commands) {
            uint8_t variant_rgba[16];
            DM2_V2_DoorMaterialSnapshot variant = *snapshot;
            SDL_GPUTexture *again, *different;
            material = dm2_v2_gpu_door_texture_cache_get_or_record(
                &cache, commands, snapshot);
            again = dm2_v2_gpu_door_texture_cache_get_or_record(
                &cache, commands, snapshot);
            memcpy(variant_rgba, snapshot->rgba, sizeof(variant_rgba));
            variant_rgba[4] ^= 1u;
            variant.rgba = variant_rgba;
            different = dm2_v2_gpu_door_texture_cache_get_or_record(
                &cache, commands, &variant);
            if (!material || again != material || !different ||
                different == material || cache.count != 2u)
                goto case_fail;
            for (unsigned variation = 2u;
                 variation < DM2_V2_GPU_DOOR_TEXTURE_CACHE_CAPACITY;
                 ++variation) {
                variant_rgba[4] =
                    (uint8_t)(snapshot->rgba[4] + variation);
                if (!dm2_v2_gpu_door_texture_cache_get_or_record(
                        &cache, commands, &variant)) goto case_fail;
            }
            variant_rgba[4] = (uint8_t)(snapshot->rgba[4] + 8u);
            if (cache.count != DM2_V2_GPU_DOOR_TEXTURE_CACHE_CAPACITY ||
                dm2_v2_gpu_door_texture_cache_get_or_record(
                    &cache, commands, &variant) ||
                dm2_v2_gpu_door_texture_cache_get_or_record(
                    &cache, commands, snapshot) != material)
                goto case_fail;
        }
        if (!commands || !dm2_v2_scene_door_panel_pose(&door, &pose) ||
            !dm2_v2_gpu_scene_draw_mesh(&scene, commands,
                color, &frame, &mesh)) goto case_fail;
        if ((case_index == 1 || case_index == 2) &&
            !dm2_v2_gpu_door_panel_draw(&panel, commands,
                color, scene.depth, material, snapshot, matrix, pose.center,
                pose.width, pose.height, SDL_GPU_LOADOP_LOAD)) goto case_fail;
        if (case_index >= 3) {
            DM2_V2_SceneDoorLeaves leaves;
            door.state = case_index >= 5 ? 4u : 2u;
            door.open_pct = case_index >= 5 ? 0u : 50u;
            door.opening_dir = (uint8_t)(case_index == 4);
            if (!dm2_v2_scene_door_leaf_poses(&door, &leaves)) goto case_fail;
            for (unsigned i = 0; i < leaves.count; ++i)
                if (!dm2_v2_gpu_door_leaf_draw(&panel, commands, color,
                        scene.depth, material, snapshot, matrix,
                        &leaves.leaves[i])) goto case_fail;
            door.state = 4u;
            door.open_pct = 0u;
        }
        pass = SDL_BeginGPUCopyPass(commands);
        if (!pass) goto case_fail;
        region.texture = color;
        region.w = W;
        region.h = H;
        region.d = 1;
        destination.transfer_buffer = download;
        destination.pixels_per_row = W;
        destination.rows_per_layer = H;
        SDL_DownloadFromGPUTexture(pass, &region, &destination);
        SDL_EndGPUCopyPass(pass);
        pass = NULL;
        fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
        commands = NULL;
        submitted = 1;
        if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1u) ||
            !(mapped = SDL_MapGPUTransferBuffer(device, download, false)))
            goto case_fail;
        memcpy(center_samples[case_index], mapped + ((H / 2) * W + W / 2) * 4,
               4);
        memcpy(corner_samples[case_index], mapped + (20 * W + 44) * 4, 4);
        memcpy(keyed_samples[case_index], mapped + (28 * W + 28) * 4, 4);
        memcpy(lower_samples[case_index], mapped + (40 * W + 32) * 4, 4);
        SDL_UnmapGPUTransferBuffer(device, download);
        SDL_ReleaseGPUFence(device, fence);
        continue;
case_fail:
        if (pass) SDL_EndGPUCopyPass(pass);
        if (commands) SDL_CancelGPUCommandBuffer(commands);
        if (fence) SDL_ReleaseGPUFence(device, fence);
        if (submitted) SDL_WaitForGPUIdle(device);
        goto done;
    }
    if (memcmp(center_samples[0], corner_samples[0], 3) == 0 ||
        memcmp(center_samples[0], center_samples[1], 3) != 0 ||
        memcmp(corner_samples[0], corner_samples[1], 3) == 0 ||
        memcmp(center_samples[0], center_samples[2], 3) == 0 ||
        memcmp(keyed_samples[0], keyed_samples[1], 3) != 0 ||
        memcmp(keyed_samples[0], keyed_samples[2], 3) != 0 ||
        memcmp(center_samples[0], center_samples[3], 3) != 0 ||
        memcmp(corner_samples[0], corner_samples[3], 3) == 0 ||
        memcmp(corner_samples[0], corner_samples[4], 3) != 0 ||
        memcmp(lower_samples[0], lower_samples[4], 3) == 0 ||
        memcmp(center_samples[0], center_samples[5], 3) != 0 ||
        memcmp(center_samples[2], center_samples[6], 3) != 0 ||
        memcmp(keyed_samples[2], keyed_samples[6], 3) != 0) {
        fprintf(stderr, "FAIL: depth samples base=%u,%u,%u behind=%u,%u,%u "
            "front=%u,%u,%u corner=%u,%u,%u\n",
            center_samples[0][0], center_samples[0][1], center_samples[0][2],
            center_samples[1][0], center_samples[1][1], center_samples[1][2],
            center_samples[2][0], center_samples[2][1], center_samples[2][2],
            corner_samples[1][0], corner_samples[1][1], corner_samples[1][2]);
        goto done;
    }
    puts("PASS: scene depth occludes rear door, admits front door, "
         "and preserves scene through keyed pixels");
    result = 0;
done:
    if (device) SDL_WaitForGPUIdle(device);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (color) SDL_ReleaseGPUTexture(device, color);
    dm2_v2_gpu_door_panel_destroy(&panel);
    dm2_v2_gpu_scene_destroy(&scene);
    dm2_v2_gpu_door_texture_cache_clear(&cache);
    dm2_v2_door_material_snapshot_free(snapshot);
    if (device) SDL_DestroyGPUDevice(device);
    free(scene_vert);
    free(scene_frag);
    free(door_vert);
    free(door_frag);
    SDL_Quit();
    return result;
}
