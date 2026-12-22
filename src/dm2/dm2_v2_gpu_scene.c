#include "dm2_v2_gpu_scene.h"
#include <string.h>

void dm2_v2_gpu_scene_destroy(DM2_V2_GPUScene *scene)
{
    if (!scene) return;
    if (scene->pipeline) SDL_ReleaseGPUGraphicsPipeline(scene->device, scene->pipeline);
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
    if (!scene || !device || !shaders || !width || !height ||
        !shaders->vertex_code || !shaders->fragment_code ||
        !shaders->vertex_size || !shaders->fragment_size) return 0;
    memset(scene, 0, sizeof(*scene));
    scene->device = device;
    scene->width = width;
    scene->height = height;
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

int dm2_v2_gpu_scene_draw(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame)
{
    SDL_GPUColorTargetInfo target;
    SDL_GPUDepthStencilTargetInfo depth;
    SDL_GPURenderPass *pass;
    if (!scene || !scene->pipeline || !scene->depth || !commands ||
        !color || !frame) return 0;
    memset(&target, 0, sizeof(target));
    target.texture = color;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    target.clear_color = (SDL_FColor){0.025f, 0.035f, 0.05f, 1.0f};
    memset(&depth, 0, sizeof(depth));
    depth.texture = scene->depth;
    depth.load_op = SDL_GPU_LOADOP_CLEAR;
    depth.store_op = SDL_GPU_STOREOP_DONT_CARE;
    depth.clear_depth = 1.0f;
    pass = SDL_BeginGPURenderPass(commands, &target, 1, &depth);
    if (!pass) return 0;
    SDL_BindGPUGraphicsPipeline(pass, scene->pipeline);
    SDL_PushGPUVertexUniformData(commands, 0, frame, sizeof(frame->view_projection));
    SDL_PushGPUFragmentUniformData(commands, 0,
        &frame->albedo_metallic, sizeof(*frame) - sizeof(frame->view_projection));
    SDL_DrawGPUPrimitives(pass, 36, 1, 0, 0);
    SDL_EndGPURenderPass(pass);
    return 1;
}
