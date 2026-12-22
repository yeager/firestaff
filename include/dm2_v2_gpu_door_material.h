#ifndef FIRESTAFF_DM2_V2_GPU_DOOR_MATERIAL_H
#define FIRESTAFF_DM2_V2_GPU_DOOR_MATERIAL_H

#include "dm2_v2_door_material_rgba.h"
#include <SDL3/SDL_gpu.h>

/* Load-time transfer of a validated source door image to an sRGB sampled
 * texture. The upload waits for its fence before releasing staging memory;
 * callers cache the returned texture and release it with SDL_ReleaseGPUTexture.
 * Do not call this once per frame. The optional door-panel pass can sample it;
 * the playable GPU scene does not yet compose that pass. */
SDL_GPUTexture *dm2_v2_gpu_door_material_upload(
    SDL_GPUDevice *device,
    const DM2_V1_GdatDoorOverlayM11Command *command,
    const uint8_t rgb8[256][3]);

/* Upload an owned material after the source command has been freed. This is
 * the lifetime-safe intake for a later frame-owned V2 scene bridge. */
SDL_GPUTexture *dm2_v2_gpu_door_material_upload_snapshot(
    SDL_GPUDevice *device,
    const DM2_V2_DoorMaterialSnapshot *snapshot);

#endif
