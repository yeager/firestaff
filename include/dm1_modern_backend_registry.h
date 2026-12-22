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

/* A zero result means the host should use dm1_modern_scene_render(). */
void dm1_modern_backend_register(Dm1ModernBackendRender callback,void *user);
int dm1_modern_backend_render(const Dm1ModernScene *scene,
                              const Dm1ModernCamera *camera,
                              uint64_t materialRevision,
                              Dm1ModernFrame *frame);

#ifdef __cplusplus
}
#endif

#endif
