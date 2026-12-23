#include "dm2_v2_gpu_wall_panel.h"
#include <stdint.h>
#include <string.h>

int dm2_v2_gpu_wall_panel_init(DM2_V2_GPUWallPanel *panel,
    SDL_GPUDevice *device, SDL_GPUTextureFormat color_format,
    const void *vertex_code, size_t vertex_size,
    const void *fragment_code, size_t fragment_size)
{
    SDL_GPUShaderCreateInfo shader = {0};
    SDL_GPUGraphicsPipelineCreateInfo info = {0};
    SDL_GPUColorTargetDescription color = {0};
    SDL_GPUSamplerCreateInfo sampler = {0};
    SDL_GPUShader *vs = NULL, *fs = NULL;
    if (!panel || !device || !vertex_code || !vertex_size ||
        !fragment_code || !fragment_size) return 0;
    memset(panel, 0, sizeof(*panel));
    panel->device = device;
    panel->encode_srgb_output =
        color_format == SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    shader.entrypoint = "main";
    shader.format = SDL_GPU_SHADERFORMAT_SPIRV;
    shader.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    shader.code = vertex_code;
    shader.code_size = vertex_size;
    shader.num_uniform_buffers = 1u;
    vs = SDL_CreateGPUShader(device, &shader);
    shader.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    shader.code = fragment_code;
    shader.code_size = fragment_size;
    shader.num_samplers = 1u;
    shader.num_uniform_buffers = 1u;
    fs = SDL_CreateGPUShader(device, &shader);
    if (!vs || !fs) goto fail;
    color.format = color_format;
    info.vertex_shader = vs;
    info.fragment_shader = fs;
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.fill_mode = SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;
    info.multisample_state.sample_count = SDL_GPU_SAMPLECOUNT_1;
    info.target_info.color_target_descriptions = &color;
    info.target_info.num_color_targets = 1u;
    panel->pipeline = SDL_CreateGPUGraphicsPipeline(device, &info);
    if (!panel->pipeline) goto fail;
    sampler.min_filter = SDL_GPU_FILTER_NEAREST;
    sampler.mag_filter = SDL_GPU_FILTER_NEAREST;
    sampler.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    sampler.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    sampler.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    panel->sampler = SDL_CreateGPUSampler(device, &sampler);
    if (!panel->sampler) goto fail;
    SDL_ReleaseGPUShader(device, vs);
    SDL_ReleaseGPUShader(device, fs);
    return 1;
fail:
    if (vs) SDL_ReleaseGPUShader(device, vs);
    if (fs) SDL_ReleaseGPUShader(device, fs);
    dm2_v2_gpu_wall_panel_destroy(panel);
    return 0;
}

void dm2_v2_gpu_wall_panel_destroy(DM2_V2_GPUWallPanel *panel)
{
    if (!panel) return;
    if (panel->sampler) SDL_ReleaseGPUSampler(panel->device, panel->sampler);
    if (panel->pipeline)
        SDL_ReleaseGPUGraphicsPipeline(panel->device, panel->pipeline);
    memset(panel, 0, sizeof(*panel));
}

int dm2_v2_gpu_wall_panel_draw(DM2_V2_GPUWallPanel *panel,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    SDL_GPUTexture *material, const DM2_V2_WallMaterialSnapshot *snapshot,
    unsigned viewport_width, unsigned viewport_height, SDL_GPULoadOp load_op)
{
    SDL_GPUColorTargetInfo target = {0};
    SDL_GPUTextureSamplerBinding binding = {0};
    SDL_GPURenderPass *pass;
    float vertex_uniform[8] = {0};
    int32_t fragment_uniform[12] = {0};
    if (!panel || !panel->pipeline || !panel->sampler || !commands ||
        !color || !material || !snapshot || !snapshot->rgba ||
        !snapshot->source_width || !snapshot->source_height ||
        !snapshot->destination_width || !snapshot->destination_height ||
        (unsigned)snapshot->source_x + snapshot->source_width > snapshot->width ||
        (unsigned)snapshot->source_y + snapshot->source_height > snapshot->height ||
        (unsigned)snapshot->destination_x + snapshot->destination_width > viewport_width ||
        (unsigned)snapshot->destination_y + snapshot->destination_height > viewport_height ||
        snapshot->mirror_flip > 3u || !viewport_width || !viewport_height ||
        (load_op != SDL_GPU_LOADOP_CLEAR && load_op != SDL_GPU_LOADOP_LOAD))
        return 0;
    vertex_uniform[0] = (float)snapshot->destination_x;
    vertex_uniform[1] = (float)snapshot->destination_y;
    vertex_uniform[2] = (float)snapshot->destination_width;
    vertex_uniform[3] = (float)snapshot->destination_height;
    vertex_uniform[4] = (float)viewport_width;
    vertex_uniform[5] = (float)viewport_height;
    fragment_uniform[0] = snapshot->source_x;
    fragment_uniform[1] = snapshot->source_y;
    fragment_uniform[2] = snapshot->source_width;
    fragment_uniform[3] = snapshot->source_height;
    fragment_uniform[4] = snapshot->destination_x;
    fragment_uniform[5] = snapshot->destination_y;
    fragment_uniform[6] = snapshot->destination_width;
    fragment_uniform[7] = snapshot->destination_height;
    fragment_uniform[8] = snapshot->mirror_flip;
    fragment_uniform[9] = panel->encode_srgb_output;
    target.texture = color;
    target.load_op = load_op;
    target.store_op = SDL_GPU_STOREOP_STORE;
    target.clear_color = (SDL_FColor){0, 0, 0, 1};
    pass = SDL_BeginGPURenderPass(commands, &target, 1u, NULL);
    if (!pass) return 0;
    SDL_BindGPUGraphicsPipeline(pass, panel->pipeline);
    binding.texture = material;
    binding.sampler = panel->sampler;
    SDL_BindGPUFragmentSamplers(pass, 0u, &binding, 1u);
    SDL_PushGPUVertexUniformData(commands, 0u, vertex_uniform, sizeof(vertex_uniform));
    SDL_PushGPUFragmentUniformData(commands, 0u, fragment_uniform, sizeof(fragment_uniform));
    SDL_DrawGPUPrimitives(pass, 6u, 1u, 0u, 0u);
    SDL_EndGPURenderPass(pass);
    return 1;
}
