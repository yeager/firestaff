#ifndef DM1_MODERN_BACKEND_REGISTRY_H
#define DM1_MODERN_BACKEND_REGISTRY_H

#include "dm1_modern_scene.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*Dm1ModernBackendRender)(void *user,
                                      const Dm1ModernScene *scene,
                                      const Dm1ModernCamera *camera,
                                      uint64_t materialRevision,
                                      Dm1ModernFrame *frame);

typedef int (*Dm1ModernBackendPresent)(void *user,
                                      const Dm1ModernScene *scene,
                                      const Dm1ModernCamera *camera,
                                      uint8_t *rgba8,int strideBytes,
                                      float exposure,const Dm1ModernPostFx *post,
                                      float historyWeight,int cameraCut);

/* A zero result means the host should use dm1_modern_scene_render(). */
void dm1_modern_backend_register(Dm1ModernBackendRender callback,void *user);
/* Optional renderer supporting material-ID-only readback. */
void dm1_modern_backend_register_materials(Dm1ModernBackendRender callback,void *user);
int dm1_modern_backend_can_render_materials(void);
int dm1_modern_backend_can_present(void);
int dm1_modern_backend_render_materials(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t materialRevision,Dm1ModernFrame *frame);
void dm1_modern_backend_register_present(Dm1ModernBackendPresent callback,void *user);
int dm1_modern_backend_present(const Dm1ModernScene *scene,
                                const Dm1ModernCamera *camera,
                                uint8_t *rgba8,int strideBytes,
                                float exposure,const Dm1ModernPostFx *post,
                                float historyWeight,int cameraCut);
int dm1_modern_backend_render(const Dm1ModernScene *scene,
                              const Dm1ModernCamera *camera,
                              uint64_t materialRevision,
                              Dm1ModernFrame *frame);

#ifdef __cplusplus
}
#endif

#endif
