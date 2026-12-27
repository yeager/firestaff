#ifndef FIRESTAFF_DM2_V2_GPU_CREATURE_H
#define FIRESTAFF_DM2_V2_GPU_CREATURE_H

#include "dm2_v2_gpu_scene.h"
#include "csb_v22_mummy_mesh.h"
#include "dm2_v1_viewport_renderer.h"

typedef struct {
    SDL_GPUDevice *device;
    SDL_GPUGraphicsPipeline *pipeline;
    SDL_GPUBuffer *vertices;
} DM2_V2_GPUCreature;

/* Uses the creature vertex shader and the scene fragment shader. The scene
 * and its depth target must outlive this pipeline. */
int dm2_v2_gpu_creature_init(DM2_V2_GPUCreature *actor,
    const DM2_V2_GPUScene *scene, const void *vertex, size_t vertex_size,
    const void *fragment, size_t fragment_size);
void dm2_v2_gpu_creature_destroy(DM2_V2_GPUCreature *actor);

/* Draw one source-selected mesh into its source destination. Color is loaded,
 * depth is cleared for self-occlusion. The caller orders actors and owns
 * material textures and any scene occlusion mask. */
int dm2_v2_gpu_creature_draw(DM2_V2_GPUCreature *actor,
    const DM2_V2_GPUScene *scene, SDL_GPUCommandBuffer *commands,
    SDL_GPUTexture *color, SDL_GPUTexture *albedo,
    const CSB_V22_MummyMesh *mesh, const DM2_V1_ViewportRect *destination,
    float half_width, const DM2_V2_GPUSceneFrame *lighting);

#endif
