#ifndef FIRESTAFF_DM2_V2_GPU_SCENE_H
#define FIRESTAFF_DM2_V2_GPU_SCENE_H

#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_render.h>
#include <stddef.h>
#include "dm2_v2_scene_mesh.h"

/* Optional V2 scene pass. The caller owns the GPU device, command buffer,
 * color target and compiled shaders. V1 gameplay and indexed HUD stay separate.
 * The supplied shaders must use the uniform layout in shaders/dm2_v2_scene.*. */
typedef struct DM2_V2_GPUScene {
    SDL_GPUDevice *device;
    SDL_GPUGraphicsPipeline *pipeline;
    SDL_GPUTexture *depth;
    SDL_GPUTexture *neutral_material;
    SDL_GPUTexture *neutral_normal;
    SDL_GPUTexture *neutral_roughness;
    SDL_GPUSampler *material_sampler;
    SDL_GPUSampler *pbr_sampler;
    SDL_GPUTextureFormat color_format;
    unsigned width;
    unsigned height;
} DM2_V2_GPUScene;

typedef struct DM2_V2_GPUSceneShaders {
    const void *vertex_code;
    size_t vertex_size;
    const void *fragment_code;
    size_t fragment_size;
    SDL_GPUShaderFormat format;
    const char *entrypoint;
} DM2_V2_GPUSceneShaders;

typedef struct DM2_V2_GPUSceneFrame {
    /* Column-major view-projection matrix, compatible with the GLSL source. */
    float view_projection[16];
    /* Material: linear RGB albedo, metallic, roughness, exposure. */
    float albedo_metallic[4];
    float roughness_exposure[4];
    float camera_position[4];
    float light_position_intensity[4];
    float light_color[4];
    /* Linear RGB participating medium and extinction per world unit. */
    float fog_color_density[4];
    /* Per-draw image crop, followed by material mode, flip, and target transfer. */
    float material_uv_rect[4];
    int32_t material_mode_flip[4];
} DM2_V2_GPUSceneFrame;

typedef struct DM2_V2_GPUSceneFaceMaterial {
    /* A source-display panel or unlit PBR material on an admitted face.
     * Current DOS wall panel UVs remain provisional. */
    SDL_GPUTexture *texture;
    SDL_GPUTexture *normal_texture;
    SDL_GPUTexture *roughness_texture;
    float uv_rect[4];
    uint8_t mirror_flip;
    uint8_t mode;
} DM2_V2_GPUSceneFaceMaterial;

#define DM2_V2_GPU_SCENE_MATERIAL_SOURCE_DISPLAY 1u
#define DM2_V2_GPU_SCENE_MATERIAL_PBR 2u

typedef struct DM2_V2_GPUSceneFaceMaterials {
    DM2_V2_GPUSceneFaceMaterial
        faces[DM2_V2_SCENE_CELL_COUNT][6];
} DM2_V2_GPUSceneFaceMaterials;

/* Returns zero on unsupported GPU format, missing shaders, or allocation
 * failure. Color format must match the target passed to draw. */
int dm2_v2_gpu_scene_init(DM2_V2_GPUScene *scene, SDL_GPUDevice *device,
    unsigned width, unsigned height, SDL_GPUTextureFormat color_format,
    const DM2_V2_GPUSceneShaders *shaders);
void dm2_v2_gpu_scene_destroy(DM2_V2_GPUScene *scene);
/* Records one depth-tested 36-vertex cube into the caller's command buffer.
 * The caller submits the command buffer. No V1 state is mutated. */
int dm2_v2_gpu_scene_draw(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame);
/* Draw only admitted wall/floor geometry from an authenticated cell mesh.
 * Unresolved special tiles and record overlays remain absent. */
int dm2_v2_gpu_scene_draw_mesh(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh);
int dm2_v2_gpu_scene_draw_mesh_materials(DM2_V2_GPUScene *scene,
    SDL_GPUCommandBuffer *commands, SDL_GPUTexture *color,
    const DM2_V2_GPUSceneFrame *frame, const DM2_V2_SceneMesh *mesh,
    const DM2_V2_GPUSceneFaceMaterials *materials);
/* Wrap an RGBA8 color target for SDL's GPU renderer without a readback.
 * The scene, renderer and color target must use the same GPU device. The
 * returned SDL_Texture is caller-owned; destroy it before releasing color. */
SDL_Texture *dm2_v2_gpu_scene_wrap_for_renderer(
    const DM2_V2_GPUScene *scene, SDL_Renderer *renderer,
    SDL_GPUTexture *color);

#endif
