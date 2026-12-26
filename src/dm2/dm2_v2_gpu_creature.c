#include "dm2_v2_gpu_creature.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    float position[3], normal[3], uv[2];
} CreatureVertex;

void dm2_v2_gpu_creature_destroy(DM2_V2_GPUCreature *actor)
{
    if (!actor) return;
    if (actor->vertices) SDL_ReleaseGPUBuffer(actor->device, actor->vertices);
    if (actor->pipeline)
        SDL_ReleaseGPUGraphicsPipeline(actor->device, actor->pipeline);
    memset(actor, 0, sizeof(*actor));
}

int dm2_v2_gpu_creature_init(DM2_V2_GPUCreature *actor,
    const DM2_V2_GPUScene *scene, const void *vertex, size_t vertex_size,
    const void *fragment, size_t fragment_size)
{
    SDL_GPUShaderCreateInfo shader = {0};
    SDL_GPUGraphicsPipelineCreateInfo pipeline = {0};
    SDL_GPUColorTargetDescription color = {0};
    SDL_GPUBufferCreateInfo buffer = {0};
    SDL_GPUVertexBufferDescription layout = {0};
    SDL_GPUVertexAttribute attributes[3] = {0};
    SDL_GPUShader *vs = NULL, *fs = NULL;
    if (!actor || !scene || !scene->device || !vertex || !vertex_size ||
        !fragment || !fragment_size) return 0;
    memset(actor, 0, sizeof(*actor));
    actor->device = scene->device;
    shader.entrypoint = "main";
    shader.format = SDL_GPU_SHADERFORMAT_SPIRV;
    shader.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    shader.code = vertex;
    shader.code_size = vertex_size;
    shader.num_uniform_buffers = 1;
    vs = SDL_CreateGPUShader(actor->device, &shader);
    shader.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    shader.code = fragment;
    shader.code_size = fragment_size;
    shader.num_samplers = 3;
    fs = SDL_CreateGPUShader(actor->device, &shader);
    if (!vs || !fs) goto fail;
    layout.pitch = sizeof(CreatureVertex);
    layout.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
    attributes[1].location = 1;
    attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
    attributes[1].offset = offsetof(CreatureVertex, normal);
    attributes[2].location = 2;
    attributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    attributes[2].offset = offsetof(CreatureVertex, uv);
    color.format = scene->color_format;
    pipeline.vertex_shader = vs;
    pipeline.fragment_shader = fs;
    pipeline.vertex_input_state.vertex_buffer_descriptions = &layout;
    pipeline.vertex_input_state.num_vertex_buffers = 1;
    pipeline.vertex_input_state.vertex_attributes = attributes;
    pipeline.vertex_input_state.num_vertex_attributes = 3;
    pipeline.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipeline.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipeline.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pipeline.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    pipeline.depth_stencil_state.enable_depth_test = true;
    pipeline.depth_stencil_state.enable_depth_write = true;
    pipeline.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
    pipeline.target_info.color_target_descriptions = &color;
    pipeline.target_info.num_color_targets = 1;
    pipeline.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
    pipeline.target_info.has_depth_stencil_target = true;
    actor->pipeline = SDL_CreateGPUGraphicsPipeline(actor->device, &pipeline);
    if (!actor->pipeline) goto fail;
    buffer.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    buffer.size = CSB_V22_MUMMY_MESH_MAX_QUADS * 6u * sizeof(CreatureVertex);
    actor->vertices = SDL_CreateGPUBuffer(actor->device, &buffer);
    if (!actor->vertices) goto fail;
    SDL_ReleaseGPUShader(actor->device, vs);
    SDL_ReleaseGPUShader(actor->device, fs);
    return 1;
fail:
    if (vs) SDL_ReleaseGPUShader(actor->device, vs);
    if (fs) SDL_ReleaseGPUShader(actor->device, fs);
    dm2_v2_gpu_creature_destroy(actor);
    return 0;
}

int dm2_v2_gpu_creature_draw(DM2_V2_GPUCreature *actor,
    const DM2_V2_GPUScene *scene, SDL_GPUCommandBuffer *commands,
    SDL_GPUTexture *color, SDL_GPUTexture *albedo,
    const CSB_V22_MummyMesh *mesh, const DM2_V1_ViewportRect *destination,
    float half_width, const DM2_V2_GPUSceneFrame *lighting)
{
    static const int corners[6] = {0, 1, 2, 0, 2, 3};
    SDL_GPUTransferBufferCreateInfo transfer_info = {0};
    SDL_GPUTransferBuffer *transfer;
    SDL_GPUTransferBufferLocation source = {0};
    SDL_GPUBufferRegion region = {0};
    SDL_GPUCopyPass *copy;
    SDL_GPURenderPass *pass;
    SDL_GPUColorTargetInfo target = {0};
    SDL_GPUDepthStencilTargetInfo depth = {0};
    SDL_GPUBufferBinding vertex_binding = {0};
    SDL_GPUTextureSamplerBinding textures[3] = {{0}};
    DM2_V2_GPUSceneFrame material;
    float projection[8];
    CreatureVertex *vertices;
    if (!actor || !actor->pipeline || !actor->vertices || !scene ||
        actor->device != scene->device || !scene->depth || !scene->width ||
        !scene->height || !scene->neutral_normal || !scene->neutral_roughness ||
        !scene->pbr_sampler || !commands || !color || !albedo || !mesh ||
        mesh->quad_count < 1 || mesh->quad_count > CSB_V22_MUMMY_MESH_MAX_QUADS ||
        !destination || destination->w <= 0 || destination->h <= 0 ||
        !isfinite(half_width) || half_width <= 0 || !lighting) return 0;
    transfer_info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    transfer_info.size = (Uint32)mesh->quad_count * 6u * sizeof(CreatureVertex);
    transfer = SDL_CreateGPUTransferBuffer(actor->device, &transfer_info);
    if (!transfer) return 0;
    vertices = SDL_MapGPUTransferBuffer(actor->device, transfer, false);
    if (!vertices) {
        SDL_ReleaseGPUTransferBuffer(actor->device, transfer);
        return 0;
    }
    for (int q = 0; q < mesh->quad_count; ++q) {
        for (int k = 0; k < 6; ++k) {
            const CSB_V22_MummyMeshVertex *v = &mesh->quads[q].vertices[corners[k]];
            CreatureVertex *out = &vertices[q * 6 + k];
            out->position[0] = v->x;
            out->position[1] = v->y;
            out->position[2] = v->z;
            memcpy(out->normal, mesh->quads[q].normal, sizeof(out->normal));
            out->uv[0] = v->u;
            out->uv[1] = v->v;
        }
    }
    SDL_UnmapGPUTransferBuffer(actor->device, transfer);
    copy = SDL_BeginGPUCopyPass(commands);
    if (!copy) {
        SDL_ReleaseGPUTransferBuffer(actor->device, transfer);
        return 0;
    }
    source.transfer_buffer = transfer;
    region.buffer = actor->vertices;
    region.size = transfer_info.size;
    SDL_UploadToGPUBuffer(copy, &source, &region, true);
    SDL_EndGPUCopyPass(copy);
    SDL_ReleaseGPUTransferBuffer(actor->device, transfer);
    projection[0] = (float)destination->x;
    projection[1] = (float)destination->y;
    projection[2] = (float)destination->w;
    projection[3] = (float)destination->h;
    projection[4] = (float)scene->width;
    projection[5] = (float)scene->height;
    projection[6] = 2.0f * half_width;
    projection[7] = 0.0f;
    material = *lighting;
    /* Creature mesh positions are local to the actor, unlike the scene's
     * camera-relative wall coordinates. Place the key light in front of it. */
    material.camera_position[0] = 0.0f;
    material.camera_position[1] = 0.45f;
    material.camera_position[2] = 3.0f;
    material.light_position_intensity[0] = -0.5f;
    material.light_position_intensity[1] = 1.2f;
    material.light_position_intensity[2] = 2.5f;
    material.light_position_intensity[3] = 14.0f;
    material.material_uv_rect[0] = material.material_uv_rect[1] = 0.0f;
    material.material_uv_rect[2] = material.material_uv_rect[3] = 1.0f;
    material.material_mode_flip[0] = DM2_V2_GPU_SCENE_MATERIAL_PBR;
    material.material_mode_flip[1] = 0;
    material.material_mode_flip[2] =
        scene->color_format != SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM_SRGB;
    target.texture = color;
    target.load_op = SDL_GPU_LOADOP_LOAD;
    target.store_op = SDL_GPU_STOREOP_STORE;
    depth.texture = scene->depth;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.clear_depth = 1.0f;
    pass = SDL_BeginGPURenderPass(commands, &target, 1, &depth);
    if (!pass) return 0;
    SDL_BindGPUGraphicsPipeline(pass, actor->pipeline);
    vertex_binding.buffer = actor->vertices;
    SDL_BindGPUVertexBuffers(pass, 0, &vertex_binding, 1);
    textures[0].texture = albedo;
    textures[1].texture = scene->neutral_normal;
    textures[2].texture = scene->neutral_roughness;
    for (int i = 0; i < 3; ++i) textures[i].sampler = scene->pbr_sampler;
    SDL_BindGPUFragmentSamplers(pass, 0, textures, 3);
    SDL_PushGPUVertexUniformData(commands, 0, projection, sizeof(projection));
    SDL_PushGPUFragmentUniformData(commands, 0, &material.albedo_metallic,
        sizeof(material) - sizeof(material.view_projection));
    SDL_DrawGPUPrimitives(pass, (Uint32)mesh->quad_count * 6u, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
    return 1;
}
