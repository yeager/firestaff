#ifndef FIRESTAFF_DM2_V2_GPU_WALL_MATERIAL_H
#define FIRESTAFF_DM2_V2_GPU_WALL_MATERIAL_H

#include "dm2_v2_wall_material_rgba.h"
#include <SDL3/SDL_gpu.h>

SDL_GPUTexture *dm2_v2_gpu_wall_material_upload_snapshot(
    SDL_GPUDevice *device, const DM2_V2_WallMaterialSnapshot *snapshot);

#endif
