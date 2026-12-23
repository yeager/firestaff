#include "dm2_v2_gpu_wall_material.h"
#include "dm2_v2_gpu_rgba_material.h"

SDL_GPUTexture *dm2_v2_gpu_wall_material_upload_snapshot(
    SDL_GPUDevice *device, const DM2_V2_WallMaterialSnapshot *snapshot)
{
    if (!snapshot) return NULL;
    return dm2_v2_gpu_rgba_material_upload(device, snapshot->rgba,
        snapshot->width, snapshot->height, snapshot->rgba_size);
}
