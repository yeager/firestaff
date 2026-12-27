#include "dm2_v2_gpu_creature.h"
#include "dm2_v2_gpu_rgba_material.h"
#include "dm2_v2_gpu_live_creatures.h"
#include "dm2_v2_live_door_batch.h"
#include "dm2_v1_creature.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *read_shader(const char *path, size_t *size)
{
    FILE *f;
    long n;
    void *p;
    if (!path || !(f = fopen(path, "rb"))) return NULL;
    if (fseek(f, 0, SEEK_END) || (n = ftell(f)) <= 0 ||
        n > 1024 * 1024 || fseek(f, 0, SEEK_SET)) {
        fclose(f);
        return NULL;
    }
    p = malloc((size_t)n);
    if (!p || fread(p, 1, (size_t)n, f) != (size_t)n) {
        free(p);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return p;
}

static int eligible_check(void)
{
    DM2_V2_LiveScene scene = {0};
    DM2_V1_ViewportM11FrameReceipt frame = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    DM2_V2_LiveWallBatch walls = {0};
    DM2_V2_WallMaterialSnapshot wall = {0};
    frame.valid = ownership.valid = 1;
    frame.frame_generation = walls.frame_generation =
        scene.creature_blits.generation = 1;
    frame.creature_material_plan_required =
        frame.creature_material_plan_consumed = 1;
    ownership.creature_gdat_blits = scene.creature_blits.count = 1;
    scene.creature_blits.blits[0].dst_rect = (DM2_V1_ViewportRect){10, 10, 20, 20};
    scene.creature_blits.blits[0].frame_w = 20;
    scene.creature_blits.blits[0].frame_h = 20;
    walls.count = 1;
    walls.panels[0] = &wall;
    wall.destination_x = 40;
    wall.destination_y = 10;
    wall.destination_width = wall.destination_height = 20;
    if (!dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    wall.destination_x = 29;
    wall.skproject_cell = 1;
    {
        int pass = dm2_v1_viewport_draw_dungeon_tiles_pass_for_cell(
            wall.skproject_cell);
        if (pass < 0) return 0;
        scene.creature_blits.blits[0].source_pass = pass + 1;
        if (!dm2_v2_gpu_live_creatures_eligible(
                &scene, &frame, &ownership, &walls)) return 0;
        scene.creature_blits.blits[0].source_pass = pass;
    }
    if (!dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    scene.creature_blits.blits[0].source_pass = -1;
    if (dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    scene.creature_blits.blits[0].source_pass = 21;
    if (!dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    wall.destination_x = 40;
    ownership.item_gdat_blits = 1;
    if (dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    ownership.item_gdat_blits = 0;
    ++frame.frame_generation;
    return !dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls);
}

static int door_creature_guard_check(void)
{
    DM2_V2_LiveScene scene = {0};
    DM2_V1_ViewportM11FrameReceipt frame = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    DM2_V2_LiveWallBatch walls = {0};
    DM2_V2_LiveDoorBatch doors = {0};
    frame.valid = ownership.valid = 1;
    frame.frame_generation = walls.frame_generation =
        scene.creature_blits.generation = doors.generation = 1;
    frame.creature_material_plan_required = frame.creature_material_plan_consumed = 1;
    frame.door_material_plan_consumed = 1;
    frame.door_material_plan_hash = doors.plan_hash = 42;
    frame.door_material_plan_command_count = doors.count = 1;
    ownership.creature_gdat_blits = scene.creature_blits.count = 1;
    scene.creature_blits.blits[0].dst_rect = (DM2_V1_ViewportRect){10, 10, 20, 20};
    scene.creature_blits.blits[0].frame_w = 20;
    scene.creature_blits.blits[0].frame_h = 20;
    scene.doors.count = 1;
    scene.mesh.unresolved_mask = 1;
    if (!dm2_v2_gpu_live_scene_eligible_with_doors(
            &scene, &frame, &ownership, &walls, &doors)) return 0;
    ++doors.generation;
    if (dm2_v2_gpu_live_scene_eligible_with_doors(
            &scene, &frame, &ownership, &walls, &doors)) return 0;
    --doors.generation;
    ++doors.plan_hash;
    if (dm2_v2_gpu_live_scene_eligible_with_doors(
            &scene, &frame, &ownership, &walls, &doors)) return 0;
    --doors.plan_hash;
    scene.mesh.unresolved_mask |= 2;
    return !dm2_v2_gpu_live_scene_eligible_with_doors(
        &scene, &frame, &ownership, &walls, &doors);
}

static int overlay_guard_check(void)
{
    DM2_V2_LiveScene scene = {0};
    DM2_V1_ViewportM11FrameReceipt frame = {0};
    DM2_V1_RuntimeFrameOwnershipReceipt ownership = {0};
    DM2_V2_LiveWallBatch walls = {0};
    int *counts[] = {
        &ownership.door_gdat_blits, &ownership.item_gdat_blits,
        &ownership.projectile_gdat_blits,
        &ownership.live_missile_picst_gdat_blits,
        &ownership.source_teleporter_effect_gdat_blits,
        &ownership.is_outdoor
    };
    frame.valid = ownership.valid = 1;
    frame.frame_generation = walls.frame_generation =
        scene.creature_blits.generation = 1;
    if (!dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); ++i) {
        *counts[i] = 1;
        if (dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
            return 0;
        *counts[i] = 0;
    }
    ownership.wall_ornament_material_required_mask = 1;
    if (dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    ownership.wall_ornament_material_required_mask = 0;
    scene.mesh.unresolved_mask = 1;
    if (dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls))
        return 0;
    scene.mesh.unresolved_mask = 0;
    scene.doors.count = 1;
    return !dm2_v2_gpu_live_creatures_eligible(&scene, &frame, &ownership, &walls);
}

static int real_creature_check(SDL_GPUDevice *device, DM2_V2_GPUScene *scene,
    SDL_GPUTexture *color, const void *vs, size_t vs_size,
    const void *fs, size_t fs_size)
{
    const char *root = getenv("FIRESTAFF_DM2_DATA_DIR");
    DM2_V1_BootProfile profile;
    DM2_V2_GPULiveCreatures *cache = NULL;
    DM2_V2_GPUFrameOwner owner = {0};
    DM2_V2_LiveScene live = {0};
    DM2_V2_LiveWallBatch walls = {0};
    DM2_V2_GPUSceneFrame light = {0};
    uint8_t rgb8[256][3];
    int ok = 0;
    if (!root || !*root) return 77;
    dm2_v1_boot_profile_init(&profile);
    if (dm2_v1_boot_scan_assets(&profile, root) ||
        dm2_v1_boot_enter_game(&profile)) goto done;
    for (int i = 0; i < 256; ++i)
        rgb8[i][0] = rgb8[i][1] = rgb8[i][2] = (uint8_t)i;
    for (int type = 0; type < DM2_AI_TABLE_SIZE; ++type) {
        DM2_V1_BootDynamicCreatureMaterialReceipt material;
        const uint8_t *pixels;
        int w, h, stride, index;
        if (!dm2_v1_boot_dynamic_creature_material_receipt(
                &profile, type, 0, 0xffffu, 2, &material)) continue;
        index = dm2_v1_viewport_creature_field_graphic_index(type,
            material.image_field);
        if (dm2_v1_boot_viewport_asset_fetch(&profile, index, &pixels,
                &w, &h, &stride) || w < 1 || h < 1 || w > 224 || h > 136)
            continue;
        live.creature_blits.count = 1;
        live.creature_blits.blits[0].gdat_index = index;
        live.creature_blits.blits[0].frame_w = w;
        live.creature_blits.blits[0].frame_h = h;
        live.creature_blits.blits[0].src_stride = stride;
        live.creature_blits.blits[0].transparent_color = 10;
        live.creature_blits.blits[0].dst_rect = (DM2_V1_ViewportRect){16,16,32,32};
        owner.device = device;
        owner.scene = *scene;
        owner.color = color;
        owner.presentation_scale = 1;
        light.light_color[0] = light.light_color[1] = light.light_color[2] = 1;
        light.roughness_exposure[0] = .7f;
        light.roughness_exposure[1] = 1;
        if (!dm2_v2_gpu_live_creatures_draw(&cache, &owner, &profile, &live, &walls,
                (const uint8_t (*)[3])rgb8, &light, vs, vs_size, fs, fs_size))
            goto done;
        {
            DM2_V2_GPULiveCreatures *first = cache;
            if (!dm2_v2_gpu_live_creatures_draw(&cache, &owner, &profile,
                    &live, &walls, (const uint8_t (*)[3])rgb8, &light, vs, vs_size,
                    fs, fs_size) || cache != first) goto done;
        }
        ok = 1;
        break;
    }
done:
    if (device) SDL_WaitForGPUIdle(device);
    dm2_v2_gpu_live_creatures_destroy(&cache);
    dm2_v1_boot_cleanup(&profile);
    return ok;
}

int main(int argc, char **argv)
{
    enum { W = 64, H = 64 };
    const uint8_t rgba[] = {240, 20, 20, 255, 20, 240, 20, 255};
    size_t vs_size = 0, fs_size = 0, cube_size = 0;
    void *vs = read_shader(getenv("FIRESTAFF_DM2_CREATURE_VERT_SPV"), &vs_size);
    void *fs = read_shader(getenv("FIRESTAFF_DM2_SCENE_FRAG_SPV"), &fs_size);
    void *cube = read_shader(getenv("FIRESTAFF_DM2_SCENE_VERT_SPV"), &cube_size);
    DM2_V2_GPUSceneShaders shaders = {0};
    DM2_V2_GPUScene scene = {0};
    DM2_V2_GPUCreature actor = {0};
    DM2_V2_GPUSceneFrame light = {0};
    CSB_V22_MummyMesh mesh = {0};
    DM2_V1_ViewportRect rect = {16, 16, 32, 32};
    SDL_GPUDevice *device = NULL;
    SDL_GPUTexture *color = NULL, *texture = NULL;
    SDL_GPUTransferBuffer *download = NULL;
    SDL_GPUCommandBuffer *commands = NULL;
    SDL_GPUFence *fence = NULL;
    SDL_GPUTextureCreateInfo ti = {0};
    SDL_GPUTransferBufferCreateInfo bi = {0};
    SDL_GPUColorTargetInfo target = {0};
    SDL_GPUTextureRegion region = {0};
    SDL_GPUTextureTransferInfo dest = {0};
    SDL_GPUCopyPass *copy;
    SDL_GPURenderPass *pass;
    const uint8_t *pixels;
    int result = 1;
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--real-media"))) goto done;
    if (!vs || !fs || !cube || !eligible_check() || !overlay_guard_check() ||
        !door_creature_guard_check()) goto done;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !(device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL))) {
        result = 77;
        goto done;
    }
    shaders.vertex_code = cube;
    shaders.vertex_size = cube_size;
    shaders.fragment_code = fs;
    shaders.fragment_size = fs_size;
    shaders.format = SDL_GPU_SHADERFORMAT_SPIRV;
    if (!dm2_v2_gpu_scene_init(&scene, device, W, H,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, &shaders) ||
        !dm2_v2_gpu_creature_init(&actor, &scene, vs, vs_size, fs, fs_size))
        goto done;
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    ti.width = W;
    ti.height = H;
    ti.layer_count_or_depth = ti.num_levels = 1;
    ti.sample_count = SDL_GPU_SAMPLECOUNT_1;
    color = SDL_CreateGPUTexture(device, &ti);
    texture = dm2_v2_gpu_rgba_material_upload(device, rgba, 2, 1, sizeof(rgba));
    bi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    bi.size = W * H * 4;
    download = SDL_CreateGPUTransferBuffer(device, &bi);
    commands = SDL_AcquireGPUCommandBuffer(device);
    if (!color || !texture || !download || !commands) goto done;
    target.texture = color;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    target.clear_color = (SDL_FColor){0, 0, 0, 1};
    pass = SDL_BeginGPURenderPass(commands, &target, 1, NULL);
    if (!pass) goto done;
    SDL_EndGPURenderPass(pass);
    /* Front red quad is submitted before the rear green quad. */
    mesh.quad_count = 2;
    for (int q = 0; q < 2; ++q) {
        static const float xy[4][2] = {{-.4f,0},{.4f,0},{.4f,.9f},{-.4f,.9f}};
        mesh.quads[q].normal[2] = 1.0f;
        for (int v = 0; v < 4; ++v) {
            mesh.quads[q].vertices[v].x = xy[v][0];
            mesh.quads[q].vertices[v].y = xy[v][1];
            mesh.quads[q].vertices[v].z = q ? -.1f : .1f;
            mesh.quads[q].vertices[v].u = q ? .75f : .25f;
            mesh.quads[q].vertices[v].v = .5f;
        }
    }
    light.camera_position[2] = 3;
    light.light_position_intensity[2] = 3;
    light.light_position_intensity[3] = 20;
    light.light_color[0] = light.light_color[1] = light.light_color[2] = 1;
    light.roughness_exposure[0] = .7f;
    light.roughness_exposure[1] = 1;
    if (!dm2_v2_gpu_creature_draw(&actor, &scene, commands, color,
            texture, &mesh, &rect, .4f, &light)) goto done;
    copy = SDL_BeginGPUCopyPass(commands);
    if (!copy) goto done;
    region.texture = color;
    region.w = W;
    region.h = H;
    region.d = 1;
    dest.transfer_buffer = download;
    dest.pixels_per_row = W;
    dest.rows_per_layer = H;
    SDL_DownloadFromGPUTexture(copy, &region, &dest);
    SDL_EndGPUCopyPass(copy);
    fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    commands = NULL;
    if (!fence || !SDL_WaitForGPUFences(device, true, &fence, 1)) goto done;
    pixels = SDL_MapGPUTransferBuffer(device, download, false);
    if (!pixels) goto done;
    {
        const uint8_t *center = pixels + (32 * W + 32) * 4;
        const uint8_t *outside = pixels + (4 * W + 4) * 4;
        result = center[0] > center[1] && center[0] > 30 &&
            outside[0] == 0 && outside[1] == 0 ? 0 : 1;
    }
    SDL_UnmapGPUTransferBuffer(device, download);
    if (!result && argc == 2) {
        int real = real_creature_check(device, &scene, color, vs, vs_size,
                                      fs, fs_size);
        result = real == 77 ? 77 : real ? 0 : 1;
    }
done:
    if (commands) SDL_CancelGPUCommandBuffer(commands);
    if (device) SDL_WaitForGPUIdle(device);
    if (fence) SDL_ReleaseGPUFence(device, fence);
    if (download) SDL_ReleaseGPUTransferBuffer(device, download);
    if (texture) SDL_ReleaseGPUTexture(device, texture);
    if (color) SDL_ReleaseGPUTexture(device, color);
    dm2_v2_gpu_creature_destroy(&actor);
    dm2_v2_gpu_scene_destroy(&scene);
    if (device) SDL_DestroyGPUDevice(device);
    SDL_Quit();
    free(vs);
    free(fs);
    free(cube);
    if (result == 0) puts("PASS: creature GPU projection and depth");
    else if (result != 77) fprintf(stderr, "FAIL: creature GPU projection: %s\n", SDL_GetError());
    return result;
}
