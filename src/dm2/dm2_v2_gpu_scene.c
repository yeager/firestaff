#include "dm2_v2_gpu_scene.h"
#include "dm2_v2_gpu_rgba_material.h"
#include <string.h>

void dm2_v2_gpu_scene_destroy(DM2_V2_GPUScene *scene)
{
    if (!scene) return;
    if (scene->pipeline) SDL_ReleaseGPUGraphicsPipeline(scene->device, scene->pipeline);
    if (scene->material_sampler)
        SDL_ReleaseGPUSampler(scene->device, scene->material_sampler);
    if (scene->pbr_sampler)
        SDL_ReleaseGPUSampler(scene->device, scene->pbr_sampler);
    if (scene->neutral_material)
        SDL_ReleaseGPUTexture(scene->device, scene->neutral_material);
    if (scene->neutral_normal)
        SDL_ReleaseGPUTexture(scene->device, scene->neutral_normal);
    if (scene->neutral_roughness)
        SDL_ReleaseGPUTexture(scene->device, scene->neutral_roughness);
    if (scene->depth) SDL_ReleaseGPUTexture(scene->device, scene->depth);
    memset(scene, 0, sizeof(*scene));
}

int dm2_v2_gpu_scene_init(DM2_V2_GPUScene *scene, SDL_GPUDevice *device,
    unsigned width, unsigned height, SDL_GPUTextureFormat color_format,
    const DM2_V2_GPUSceneShaders *shaders)
{
    SDL_GPUShaderCreateInfo info;
    SDL_GPUShader *vertex = NULL, *fragment = NULL;
    SDL_GPUGraphicsPipelineCreateInfo pipeline;
    SDL_GPUColorTargetDescription color_desc;
    SDL_GPUTextureCreateInfo depth;
    SDL_GPUSamplerCreateInfo sampler = {0};
    static const uint8_t white_rgba[4] = {255u, 255u, 255u, 255u};
    static const uint8_t flat_normal[4] = {128u, 128u, 255u, 255u};
    if (!scene || !device || !shaders || !width || !height ||
        !shaders->vertex_code || !shaders->fragment_code ||
        !shaders->vertex_size || !shaders->fragment_size) return 0;
    memset(scene, 0, sizeof(*scene));
    scene->device = device;
    scene->width = width;
    scene->height = height;
    scene->color_format = color_format;
    memset(&info, 0, sizeof(info));
    info.entrypoint = shaders->entrypoint ? shaders->entrypoint : "main";
    info.format = shaders->format;
    info.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    info.code = shaders->vertex_code;
    info.code_size = shaders->vertex_size;
    info.num_uniform_buffers = 1;
    vertex = SDL_CreateGPUShader(device, &info);
    info.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.code = shaders->fragment_code;
    info.code_size = shaders->fragment_size;
    info.num_uniform_buffers = 1;
    info.num_samplers = 3;
    fragment = SDL_CreateGPUShader(device, &info);
    if (!vertex || !fragment) goto fail;
    memset(&depth, 0, sizeof(depth));
    depth.type = SDL_GPU_TEXTURETYPE_2D;
    depth.format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    depth.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    depth.width = width;
    depth.height = height;
    depth.layer_count_or_depth = 1;
    depth.num_levels = 1;
    depth.sample_count = SDL_GPU_SAMPLECOUNT_1;
    scene->depth = SDL_CreateGPUTexture(device, &depth);
    if (!scene->depth) goto fail;
    scene->neutral_material = dm2_v2_gpu_rgba_material_upload(device,
        white_rgba, 1u, 1u, sizeof(white_rgba));
    if (!scene->neutral_material) goto fail;
    scene->neutral_normal = dm2_v2_gpu_rgba_material_upload_format(device,
        flat_normal, 1u, 1u, sizeof(flat_normal),
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);
    scene->neutral_roughness = dm2_v2_gpu_rgba_material_upload_format(device,
        white_rgba, 1u, 1u, sizeof(white_rgba),
        SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM);
    if (!scene->neutral_normal || !scene->neutral_roughness) goto fail;
    sampler.min_filter = SDL_GPU_FILTER_NEAREST;
    sampler.mag_filter = SDL_GPU_FILTER_NEAREST;
    sampler.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    sampler.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    scene->material_sampler = SDL_CreateGPUSampler(device, &sampler);
    if (!scene->material_sampler) goto fail;
    /* Preserve source pixels, but interpolate unlit PBR data in linear
     * texture space when a face projects across more than one texel. */
    sampler.min_filter = SDL_GPU_FILTER_LINEAR;
    sampler.mag_filter = SDL_GPU_FILTER_LINEAR;
    scene->pbr_sampler = SDL_CreateGPUSampler(device, &sampler);
    if (!scene->pbr_sampler) goto fail;
    memset(&pipeline, 0, sizeof(pipeline));
    memset(&color_desc, 0, sizeof(color_desc));
    color_desc.format = color_format;
    pipeline.vertex_shader = vertex;
    pipeline.fragment_shader = fragment;
    pipeline.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipeline.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipeline.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pipeline.rasterizer_state.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;
    pipeline.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    pipeline.depth_stencil_state.enable_depth_test = true;
    pipeline.depth_stencil_state.enable_depth_write = true;
    pipeline.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    pipeline.target_info.color_target_descriptions = &color_desc;
    pipeline.target_info.num_color_targets = 1;
    pipeline.target_info.depth_stencil_format = depth.format;
    pipeline.target_info.has_depth_stencil_target = true;
    scene->pipeline = SDL_CreateGPUGraphicsPipeline(device, &pipeline);
    SDL_ReleaseGPUShader(device, vertex);
    SDL_ReleaseGPUShader(device, fragment);
    if (scene->pipeline) return 1;
    dm2_v2_gpu_scene_destroy(scene);
    return 0;
fail:
    if (vertex) SDL_ReleaseGPUShader(device, vertex);
    if (fragment) SDL_ReleaseGPUShader(device, fragment);
    dm2_v2_gpu_scene_destroy(scene);
    return 0;
}

static void dm2_v2_gpu_scene_bind_face(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPURenderPass *pass,
    const DM2_V2_GPUSceneFrame *frame,
    const DM2_V2_GPUSceneFaceMaterial *material)
{
    SDL_GPUTextureSamplerBinding bindings[3] = {{0}};
    DM2_V2_GPUSceneFrame draw_frame = *frame;
    bindings[0].texture = material && material->texture ? material->texture :
        scene->neutral_material;
    bindings[1].texture = material && material->normal_texture ?
        material->normal_texture : scene->neutral_normal;
    bindings[2].texture = material && material->roughness_texture ?
        material->roughness_texture : scene->neutral_roughness;
    for (unsigned i = 0u; i < 3u; ++i)
        bindings[i].sampler = material &&
            material->mode == DM2_V2_GPU_SCENE_MATERIAL_PBR ?
            scene->pbr_sampler : scene->material_sampler;
    SDL_BindGPUFragmentSamplers(pass, 0u, bindings, 3u);
    memset(draw_frame.material_uv_rect, 0,
           sizeof(draw_frame.material_uv_rect));
    memset(draw_frame.material_mode_flip, 0,
           sizeof(draw_frame.material_mode_flip));
    draw_frame.material_mode_flip[2] =
        scene->color_format == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB
            ? 0 : 1;
    if (material && material->texture) {
        memcpy(draw_frame.material_uv_rect, material->uv_rect,
               sizeof(material->uv_rect));
        draw_frame.material_mode_flip[0] = material->mode;
        draw_frame.material_mode_flip[1] = material->mirror_flip;
    }
    SDL_PushGPUFragmentUniformData(commands, 0,
        &draw_frame.albedo_metallic,
        sizeof(draw_frame) - sizeof(draw_frame.view_projection));
}

static void dm2_v2_gpu_scene_push_cube(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPURenderPass *pass,
    const DM2_V2_GPUSceneFrame *frame,
    const DM2_V2_SceneMeshInstance *instance,
    const DM2_V2_GPUSceneFaceMaterials *materials, unsigned instance_index)
{
    struct {
        float matrices[32];
        int32_t selected_face[4];
    } vertex_uniform = {{0}, {0}};
    memcpy(vertex_uniform.matrices, frame->view_projection,
           sizeof(frame->view_projection));
    vertex_uniform.matrices[16] = instance ? instance->size[0] : 1.0f;
    vertex_uniform.matrices[21] = instance ? instance->size[1] : 1.0f;
    vertex_uniform.matrices[26] = instance ? instance->size[2] : 1.0f;
    vertex_uniform.matrices[28] = instance ? instance->center[0] : 0.0f;
    vertex_uniform.matrices[29] = instance ? instance->center[1] : 0.0f;
    vertex_uniform.matrices[30] = instance ? instance->center[2] : 0.0f;
    vertex_uniform.matrices[31] = 1.0f;
    if (instance) {
        for (unsigned face = 0u; face < 6u; ++face)
            if (instance->face_mask & (1u << face)) {
                const DM2_V2_GPUSceneFaceMaterial *material = materials ?
                    &materials->faces[instance_index][face] : NULL;
                /* The live material pass sits over an accepted source view.
                 * An unresolved face must leave that source pixel visible. */
                if (materials && !material->texture) continue;
                vertex_uniform.selected_face[0] = (int32_t)face;
                dm2_v2_gpu_scene_bind_face(scene, commands, pass,
                    frame, material);
                SDL_PushGPUVertexUniformData(commands, 0, &vertex_uniform,
                                            sizeof(vertex_uniform));
                SDL_DrawGPUPrimitives(pass, 6u, 1u, 0u, 0u);
            }
    } else {
        vertex_uniform.selected_face[0] = -1;
        dm2_v2_gpu_scene_bind_face(scene, commands, pass, frame, NULL);
        SDL_PushGPUVertexUniformData(commands, 0, &vertex_uniform,
                                    sizeof(vertex_uniform));
        SDL_DrawGPUPrimitives(pass, 36u, 1u, 0u, 0u);
    }
}

static int dm2_v2_gpu_scene_draw_internal(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh,
    const DM2_V2_GPUSceneFaceMaterials *materials)
{
    SDL_GPUColorTargetInfo target;
    SDL_GPUDepthStencilTargetInfo depth;
    SDL_GPURenderPass *pass;
    if (!scene || !scene->pipeline || !scene->depth ||
        !scene->neutral_material || !scene->neutral_normal ||
        !scene->neutral_roughness || !scene->material_sampler ||
        !scene->pbr_sampler || !commands ||
        !color || !frame) return 0;
    if (materials && !mesh) return 0;
    if (mesh && (mesh->count > DM2_V2_SCENE_CELL_COUNT ||
                 !mesh->source_hash)) return 0;
    if (materials) for (unsigned i = 0u; i < mesh->count; ++i)
        for (unsigned face = 0u; face < 6u; ++face) {
            const DM2_V2_GPUSceneFaceMaterial *m =
                &materials->faces[i][face];
            if (!m->texture) {
                if (m->mode || m->normal_texture || m->roughness_texture)
                    return 0;
                continue;
            }
            if (!(mesh->instances[i].face_mask & (1u << face)) ||
                (m->mode != DM2_V2_GPU_SCENE_MATERIAL_SOURCE_DISPLAY &&
                 m->mode != DM2_V2_GPU_SCENE_MATERIAL_PBR) ||
                (m->mode == DM2_V2_GPU_SCENE_MATERIAL_SOURCE_DISPLAY &&
                 (m->normal_texture || m->roughness_texture)) ||
                m->mirror_flip > 3u ||
                m->uv_rect[0] < 0.0f || m->uv_rect[1] < 0.0f ||
                m->uv_rect[2] <= 0.0f || m->uv_rect[3] <= 0.0f ||
                m->uv_rect[0] + m->uv_rect[2] > 1.0f ||
                m->uv_rect[1] + m->uv_rect[3] > 1.0f) return 0;
        }
    memset(&target, 0, sizeof(target));
    target.texture = color;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    /* Keep the accepted indexed V1 view below the optional 3D geometry. */
    target.clear_color = (SDL_FColor){0.0f, 0.0f, 0.0f, 0.0f};
    memset(&depth, 0, sizeof(depth));
    depth.texture = scene->depth;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_STORE;
    depth.clear_depth = 1.0f;
    pass = SDL_BeginGPURenderPass(commands, &target, 1, &depth);
    if (!pass) return 0;
    SDL_BindGPUGraphicsPipeline(pass, scene->pipeline);
    if (mesh) {
        for (unsigned i = 0u; i < mesh->count; ++i) {
            const DM2_V2_SceneMeshInstance *instance = &mesh->instances[i];
            /* The live material pass is composited over an accepted V1
             * viewport. Its floor plane is source-owned, while this mesh
             * still has no authenticated floor projection or material. */
            if (materials && instance->kind == DM2_V2_SCENE_MESH_FLOOR)
                continue;
            /* The captured camera cell reaches the near plane and a solid
             * cube there projects an unbounded face over the source view.
             * Keep that source art until the camera cell has face geometry. */
            if (instance->center[2] <= 0.0f) continue;
            dm2_v2_gpu_scene_push_cube(scene, commands, pass, frame,
                instance, materials, i);
        }
    } else {
        dm2_v2_gpu_scene_push_cube(scene, commands, pass, frame,
            NULL, NULL, 0u);
    }
    SDL_EndGPURenderPass(pass);
    return 1;
}

int dm2_v2_gpu_scene_draw(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame)
{
    return dm2_v2_gpu_scene_draw_internal(scene, commands, color,
        frame, NULL, NULL);
}

int dm2_v2_gpu_scene_draw_mesh(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh)
{
    if (!mesh) return 0;
    return dm2_v2_gpu_scene_draw_internal(scene, commands, color,
        frame, mesh, NULL);
}

int dm2_v2_gpu_scene_draw_mesh_materials(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh,
    const DM2_V2_GPUSceneFaceMaterials *materials)
{
    if (!mesh || !materials) return 0;
    return dm2_v2_gpu_scene_draw_internal(scene, commands, color,
        frame, mesh, materials);
}

SDL_Texture *dm2_v2_gpu_scene_wrap_for_renderer(
    const DM2_V2_GPUScene *scene, SDL_Renderer *renderer,
    SDL_GPUTexture *color)
{
    SDL_PropertiesID renderer_props, texture_props;
    SDL_Texture *wrapped;
    const char *name;
    if (!scene || !scene->device || !renderer || !color ||
        scene->color_format != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM)
        return NULL;
    name = SDL_GetRendererName(renderer);
    if (!name || strcmp(name, SDL_GPU_RENDERER) != 0) return NULL;
    renderer_props = SDL_GetRendererProperties(renderer);
    if (!renderer_props || SDL_GetPointerProperty(renderer_props,
            SDL_PROP_RENDERER_GPU_DEVICE_POINTER, NULL) != scene->device)
        return NULL;
    texture_props = SDL_CreateProperties();
    if (!texture_props) return NULL;
    if (!SDL_SetPointerProperty(texture_props,
            SDL_PROP_TEXTURE_CREATE_GPU_TEXTURE_POINTER, color) ||
        !SDL_SetNumberProperty(texture_props,
            SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32) ||
        !SDL_SetNumberProperty(texture_props,
            SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, scene->width) ||
        !SDL_SetNumberProperty(texture_props,
            SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, scene->height)) {
        SDL_DestroyProperties(texture_props);
        return NULL;
    }
    wrapped = SDL_CreateTextureWithProperties(renderer, texture_props);
    SDL_DestroyProperties(texture_props);
    return wrapped;
}
