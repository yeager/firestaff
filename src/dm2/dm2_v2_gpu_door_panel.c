#include "dm2_v2_gpu_door_panel.h"

#include <string.h>

int dm2_v2_gpu_door_panel_init(DM2_V2_GPUDoorPanel *panel,
    SDL_GPUDevice *device, SDL_GPUTextureFormat color_format,
    SDL_GPUTextureFormat depth_format,
    const void *vertex_code, size_t vertex_size,
    const void *fragment_code, size_t fragment_size)
{
    SDL_GPUShaderCreateInfo shader_info = {0};
    SDL_GPUGraphicsPipelineCreateInfo pipeline_info = {0};
    SDL_GPUColorTargetDescription color_desc = {0};
    SDL_GPUSamplerCreateInfo sampler_info = {0};
    SDL_GPUShader *vertex = NULL, *fragment = NULL;
    if (!panel || !device || !vertex_code || !vertex_size ||
        !fragment_code || !fragment_size) return 0;
    memset(panel, 0, sizeof(*panel));
    panel->device = device;
    panel->color_format = color_format;
    panel->depth_format = depth_format;
    shader_info.entrypoint = "main";
    shader_info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    shader_info.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    shader_info.code = vertex_code;
    shader_info.code_size = vertex_size;
    shader_info.num_uniform_buffers = 1u;
    vertex = SDL_CreateGPUShader(device, &shader_info);
    shader_info.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    shader_info.code = fragment_code;
    shader_info.code_size = fragment_size;
    shader_info.num_uniform_buffers = 1u;
    shader_info.num_samplers = 1u;
    fragment = SDL_CreateGPUShader(device, &shader_info);
    if (!vertex || !fragment) goto fail;
    color_desc.format = color_format;
    pipeline_info.vertex_shader = vertex;
    pipeline_info.fragment_shader = fragment;
    pipeline_info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pipeline_info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    pipeline_info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    pipeline_info.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    if (depth_format != SDL_GPU_TEXTUREFORMAT_INVALID) {
        pipeline_info.depth_stencil_state.enable_depth_test = true;
        pipeline_info.depth_stencil_state.enable_depth_write = true;
        pipeline_info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS;
        pipeline_info.target_info.depth_stencil_format = depth_format;
        pipeline_info.target_info.has_depth_stencil_target = true;
    }
    pipeline_info.target_info.color_target_descriptions = &color_desc;
    pipeline_info.target_info.num_color_targets = 1u;
    panel->pipeline = SDL_CreateGPUGraphicsPipeline(device, &pipeline_info);
    if (!panel->pipeline) goto fail;
    sampler_info.min_filter = SDL_GPU_FILTER_NEAREST;
    sampler_info.mag_filter = SDL_GPU_FILTER_NEAREST;
    sampler_info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    sampler_info.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler_info.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler_info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    panel->sampler = SDL_CreateGPUSampler(device, &sampler_info);
    SDL_ReleaseGPUShader(device, vertex);
    SDL_ReleaseGPUShader(device, fragment);
    if (panel->sampler) return 1;
    dm2_v2_gpu_door_panel_destroy(panel);
    return 0;
fail:
    if (vertex) SDL_ReleaseGPUShader(device, vertex);
    if (fragment) SDL_ReleaseGPUShader(device, fragment);
    dm2_v2_gpu_door_panel_destroy(panel);
    return 0;
}

void dm2_v2_gpu_door_panel_destroy(DM2_V2_GPUDoorPanel *panel)
{
    if (!panel) return;
    if (panel->sampler) SDL_ReleaseGPUSampler(panel->device, panel->sampler);
    if (panel->pipeline)
        SDL_ReleaseGPUGraphicsPipeline(panel->device, panel->pipeline);
    memset(panel, 0, sizeof(*panel));
}

static int door_panel_draw(DM2_V2_GPUDoorPanel *panel,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    SDL_GPUTexture *depth,
    SDL_GPUTexture *material, const DM2_V2_DoorMaterialSnapshot *snapshot,
    const float view_projection[16], const float center[3],
    float width, float height, SDL_GPULoadOp load_op, const float *leaf_uv)
{
    SDL_GPUColorTargetInfo target = {0};
    SDL_GPUDepthStencilTargetInfo depth_target = {0};
    SDL_GPUTextureSamplerBinding binding = {0};
    SDL_GPURenderPass *pass;
    float uniforms[28] = {0};
    float output_mode[4] = {0};
    if (!panel || !panel->pipeline || !panel->sampler || !commands ||
        !color || !material || !snapshot || !view_projection || !center ||
        !snapshot->rgba || !snapshot->width || !snapshot->height ||
        ((panel->depth_format == SDL_GPU_TEXTUREFORMAT_INVALID) !=
         (depth == NULL)) ||
        !snapshot->source_width || !snapshot->source_height ||
        (unsigned)snapshot->source_x + snapshot->source_width > snapshot->width ||
        (unsigned)snapshot->source_y + snapshot->source_height > snapshot->height ||
        width <= 0.0f || height <= 0.0f ||
        (load_op != SDL_GPU_LOADOP_CLEAR && load_op != SDL_GPU_LOADOP_LOAD))
        return 0;
    memcpy(uniforms, view_projection, sizeof(float) * 16u);
    memcpy(uniforms + 16, center, sizeof(float) * 3u);
    uniforms[19] = width;
    uniforms[20] = height;
    uniforms[24] = (float)snapshot->source_x / snapshot->width;
    uniforms[25] = (float)snapshot->source_y / snapshot->height;
    uniforms[26] = (float)(snapshot->source_x + snapshot->source_width) /
        snapshot->width;
    uniforms[27] = (float)(snapshot->source_y + snapshot->source_height) /
        snapshot->height;
    if (leaf_uv) {
        float u0 = uniforms[24], v0 = uniforms[25];
        float du = uniforms[26] - u0, dv = uniforms[27] - v0;
        if (!(leaf_uv[0] >= 0.0f && leaf_uv[1] >= 0.0f &&
              leaf_uv[2] <= 1.0f && leaf_uv[3] <= 1.0f &&
              leaf_uv[0] < leaf_uv[2] && leaf_uv[1] < leaf_uv[3])) return 0;
        uniforms[24] = u0 + du * leaf_uv[0];
        uniforms[25] = v0 + dv * leaf_uv[1];
        uniforms[26] = u0 + du * leaf_uv[2];
        uniforms[27] = v0 + dv * leaf_uv[3];
    }
    target.texture = color;
    target.load_op = load_op;
    target.store_op = SDL_GPU_STOREOP_STORE;
    target.clear_color = (SDL_FColor){0, 0, 0, 1};
    if (depth) {
        depth_target.texture = depth;
        depth_target.load_op = SDL_GPU_LOADOP_LOAD;
        depth_target.store_op = SDL_GPU_STOREOP_STORE;
        depth_target.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        depth_target.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    }
    pass = SDL_BeginGPURenderPass(commands, &target, 1u,
                                 depth ? &depth_target : NULL);
    if (!pass) return 0;
    SDL_BindGPUGraphicsPipeline(pass, panel->pipeline);
    binding.texture = material;
    binding.sampler = panel->sampler;
    SDL_BindGPUFragmentSamplers(pass, 0u, &binding, 1u);
    SDL_PushGPUVertexUniformData(commands, 0u, uniforms, sizeof(uniforms));
    output_mode[0] = panel->color_format == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM ||
        panel->color_format == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    SDL_PushGPUFragmentUniformData(commands, 0u, output_mode, sizeof(output_mode));
    SDL_DrawGPUPrimitives(pass, 6u, 1u, 0u, 0u);
    SDL_EndGPURenderPass(pass);
    return 1;
}

int dm2_v2_gpu_door_panel_draw(DM2_V2_GPUDoorPanel *panel,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    SDL_GPUTexture *depth, SDL_GPUTexture *material,
    const DM2_V2_DoorMaterialSnapshot *snapshot,
    const float view_projection[16], const float center[3],
    float width, float height, SDL_GPULoadOp load_op)
{
    return door_panel_draw(panel, commands, color, depth, material, snapshot,
        view_projection, center, width, height, load_op, NULL);
}

int dm2_v2_gpu_door_leaf_draw(DM2_V2_GPUDoorPanel *panel,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    SDL_GPUTexture *depth, SDL_GPUTexture *material,
    const DM2_V2_DoorMaterialSnapshot *snapshot,
    const float view_projection[16], const DM2_V2_SceneDoorLeaf *leaf)
{
    if (!depth || !leaf || !(leaf->width > 0.0f && leaf->width <= 1.0f &&
        leaf->height > 0.0f && leaf->height <= 1.0f) ||
        !(leaf->center[0] >= -1.5f && leaf->center[0] <= 1.5f &&
          leaf->center[1] >= -0.5f && leaf->center[1] <= 0.5f &&
          leaf->center[2] >= 0.0f && leaf->center[2] <= 3.0f)) return 0;
    return door_panel_draw(panel, commands, color, depth, material, snapshot,
        view_projection, leaf->center, leaf->width, leaf->height,
        SDL_GPU_LOADOP_LOAD, leaf->uv);
}
