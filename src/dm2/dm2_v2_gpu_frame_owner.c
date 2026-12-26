#include "dm2_v2_gpu_frame_owner.h"

#include <SDL3/SDL.h>
#include <string.h>

static int dm2_v2_gpu_frame_owner_wall_batch_valid(
    const DM2_V2_GPUFrameOwner *owner, const DM2_V2_LiveWallBatch *walls)
{
    uint32_t seen = 0u;
    size_t total = 0u;
    if (!owner || !owner->presentation_scale || !walls || !walls->count ||
        walls->count > DM2_V2_LIVE_WALL_BATCH_MAX ||
        !walls->frame_generation || !walls->map_load_token ||
        !walls->palette_hash || !walls->wall_plan_hash ||
        !walls->rgb8_hash) return 0;
    for (unsigned i = 0u; i < walls->count; ++i) {
        const DM2_V2_WallMaterialSnapshot *s = walls->panels[i];
        uint32_t bit;
        if (!s || !s->rgba || !s->width || !s->height ||
            s->width > 1024u || s->height > 1024u ||
            s->rgba_size != (size_t)s->width * s->height * 4u ||
            s->rgba_size > DM2_V2_GPU_RGBA_CACHE_MAX_BYTES - total ||
            s->rgb8_hash != walls->rgb8_hash || s->skproject_cell >= 32u ||
            !s->source_width || !s->source_height ||
            (unsigned)s->source_x + s->source_width > s->width ||
            (unsigned)s->source_y + s->source_height > s->height ||
            !s->destination_width || !s->destination_height ||
            (unsigned)s->destination_x + s->destination_width >
                owner->scene.width / owner->presentation_scale ||
            (unsigned)s->destination_y + s->destination_height >
                owner->scene.height / owner->presentation_scale ||
            s->mirror_flip > 3u) return 0;
        bit = UINT32_C(1) << s->skproject_cell;
        if (seen & bit) return 0;
        seen |= bit;
        total += s->rgba_size;
    }
    return seen == walls->mask;
}

void dm2_v2_gpu_frame_owner_destroy(DM2_V2_GPUFrameOwner *owner)
{
    if (!owner) return;
    if (owner->wrapped) SDL_DestroyTexture(owner->wrapped);
    if (owner->color) SDL_ReleaseGPUTexture(owner->device, owner->color);
    dm2_v2_gpu_wall_panel_destroy(&owner->wall_panel);
    dm2_v2_gpu_rgba_cache_clear(&owner->wall_cache);
    dm2_v2_gpu_scene_destroy(&owner->scene);
    memset(owner, 0, sizeof(*owner));
}

int dm2_v2_gpu_frame_owner_init(DM2_V2_GPUFrameOwner *owner,
    SDL_Renderer *renderer, unsigned width, unsigned height,
    const DM2_V2_GPUSceneShaders *shaders)
{
    return dm2_v2_gpu_frame_owner_init_scaled(owner, renderer, width, height,
                                              1u, shaders);
}

int dm2_v2_gpu_frame_owner_init_scaled(DM2_V2_GPUFrameOwner *owner,
    SDL_Renderer *renderer, unsigned width, unsigned height, unsigned scale,
    const DM2_V2_GPUSceneShaders *shaders)
{
    SDL_GPUTextureCreateInfo color_info = {0};
    SDL_PropertiesID properties;
    SDL_GPUDevice *device;
    const char *name;
    if (!owner || !renderer || !shaders || !width || !height ||
        scale < 1u || scale > 3u || width > 65535u / scale ||
        height > 65535u / scale) return 0;
    memset(owner, 0, sizeof(*owner));
    name = SDL_GetRendererName(renderer);
    if (!name || strcmp(name, SDL_GPU_RENDERER) != 0) return 0;
    properties = SDL_GetRendererProperties(renderer);
    device = properties ? SDL_GetPointerProperty(properties,
        SDL_PROP_RENDERER_GPU_DEVICE_POINTER, NULL) : NULL;
    if (!device) return 0;
    owner->renderer = renderer;
    owner->device = device;
    owner->presentation_scale = scale;
    dm2_v2_gpu_rgba_cache_init(&owner->wall_cache, device);
    if (!dm2_v2_gpu_scene_init(&owner->scene, device, width * scale, height * scale,
            SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, shaders)) goto fail;
    color_info.type = SDL_GPU_TEXTURETYPE_2D;
    color_info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    color_info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET |
                       SDL_GPU_TEXTUREUSAGE_SAMPLER;
    color_info.width = width * scale;
    color_info.height = height * scale;
    color_info.layer_count_or_depth = 1u;
    color_info.num_levels = 1u;
    color_info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    owner->color = SDL_CreateGPUTexture(device, &color_info);
    if (!owner->color) goto fail;
    owner->wrapped = dm2_v2_gpu_scene_wrap_for_renderer(
        &owner->scene, renderer, owner->color);
    if (!owner->wrapped ||
        !SDL_SetTextureBlendMode(owner->wrapped, SDL_BLENDMODE_BLEND)) goto fail;
    return 1;
fail:
    dm2_v2_gpu_frame_owner_destroy(owner);
    return 0;
}

int dm2_v2_gpu_frame_owner_draw(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh)
{
    SDL_GPUCommandBuffer *commands;
    int recorded;
    if (!owner || !owner->device || !owner->wrapped || !frame) return 0;
    commands = SDL_AcquireGPUCommandBuffer(owner->device);
    if (!commands) return 0;
    recorded = mesh ? dm2_v2_gpu_scene_draw_mesh(&owner->scene,
        commands, owner->color, frame, mesh) :
        dm2_v2_gpu_scene_draw(&owner->scene, commands, owner->color, frame);
    if (!recorded) {
        SDL_CancelGPUCommandBuffer(commands);
        return 0;
    }
    return SDL_SubmitGPUCommandBuffer(commands);
}

int dm2_v2_gpu_frame_owner_draw_with_walls(DM2_V2_GPUFrameOwner *owner,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh,
    const DM2_V2_LiveWallBatch *walls,
    const DM2_V2_SceneCells *cells,
    const void *wall_vertex, size_t wall_vertex_size,
    const void *wall_fragment, size_t wall_fragment_size)
{
    SDL_GPUTexture *panel_textures[DM2_V2_LIVE_WALL_BATCH_MAX] = {0};
    DM2_V2_GPUSceneFaceMaterials face_materials = {0};
    DM2_V2_SceneWallBindings binding_storage = {0};
    const DM2_V2_SceneWallBindings *bindings = NULL;
    SDL_GPUCommandBuffer *commands;
    int recorded = 0, submitted = 0;
    uint64_t epoch;
    if (!owner || !owner->device || !owner->wrapped || !frame || !mesh ||
        !dm2_v2_gpu_frame_owner_wall_batch_valid(owner, walls) ||
        !wall_vertex || !wall_vertex_size || !wall_fragment ||
        !wall_fragment_size) return 0;
    if (cells) {
        if (!dm2_v2_scene_bind_wall_panels(cells, mesh, walls,
                &binding_storage)) return 0;
        bindings = &binding_storage;
    }
    if (!owner->wall_panel.pipeline && !dm2_v2_gpu_wall_panel_init(
            &owner->wall_panel, owner->device, owner->scene.color_format,
            wall_vertex, wall_vertex_size,
            wall_fragment, wall_fragment_size)) return 0;
    commands = SDL_AcquireGPUCommandBuffer(owner->device);
    if (!commands) return 0;
    epoch = ++owner->wall_epoch;
    if (!epoch) epoch = ++owner->wall_epoch;
    for (unsigned i = 0u; i < walls->count; ++i) {
        const DM2_V2_WallMaterialSnapshot *snapshot = walls->panels[i];
        panel_textures[i] = dm2_v2_gpu_rgba_cache_get_or_record(
            &owner->wall_cache, commands, snapshot->rgba,
            snapshot->width, snapshot->height, snapshot->rgba_size, epoch);
        if (!panel_textures[i]) goto done;
    }
    if (bindings) {
        for (unsigned i = 0u; i < mesh->count; ++i)
            for (unsigned face = 0u; face < 6u; ++face) {
                int p = bindings->panel_index[i][face];
                DM2_V2_GPUSceneFaceMaterial *m;
                const DM2_V2_WallMaterialSnapshot *s;
                if (p < 0) continue;
                if (p >= (int)walls->count) goto done;
                s = walls->panels[p];
                m = &face_materials.faces[i][face];
                m->texture = panel_textures[p];
                m->uv_rect[0] = (float)s->source_x / s->width;
                m->uv_rect[1] = (float)s->source_y / s->height;
                m->uv_rect[2] = (float)s->source_width / s->width;
                m->uv_rect[3] = (float)s->source_height / s->height;
                m->mirror_flip = s->mirror_flip;
                m->mode = DM2_V2_GPU_SCENE_MATERIAL_SOURCE_DISPLAY;
            }
    }
    if (bindings ? !dm2_v2_gpu_scene_draw_mesh_materials(&owner->scene,
            commands, owner->color, frame, mesh, &face_materials) :
        !dm2_v2_gpu_scene_draw_mesh(&owner->scene, commands,
            owner->color, frame, mesh)) goto done;
    for (unsigned i = 0u; i < walls->count; ++i) {
        DM2_V2_WallMaterialSnapshot panel = *walls->panels[i];
        /* Source rectangles remain in texture coordinates. Only the
         * destination moves to the higher-resolution render target. */
        panel.destination_x *= owner->presentation_scale;
        panel.destination_y *= owner->presentation_scale;
        panel.destination_width *= owner->presentation_scale;
        panel.destination_height *= owner->presentation_scale;
        if (!dm2_v2_gpu_wall_panel_draw(&owner->wall_panel, commands,
                owner->color, panel_textures[i], &panel,
                owner->scene.width, owner->scene.height,
                SDL_GPU_LOADOP_LOAD)) goto done;
    }
    recorded = 1;
done:
    if (recorded) submitted = SDL_SubmitGPUCommandBuffer(commands);
    else SDL_CancelGPUCommandBuffer(commands);
    if (!submitted)
        dm2_v2_gpu_rgba_cache_rollback_epoch(&owner->wall_cache, epoch);
    return submitted;
}

SDL_Texture *dm2_v2_gpu_frame_owner_texture(
    const DM2_V2_GPUFrameOwner *owner, SDL_Renderer *renderer)
{
    return owner && renderer == owner->renderer ? owner->wrapped : NULL;
}
