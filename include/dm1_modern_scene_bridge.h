#ifndef DM1_MODERN_SCENE_BRIDGE_H
#define DM1_MODERN_SCENE_BRIDGE_H

#include "dm1_modern_scene.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Return 1 only when a reviewed source texture was resolved. */
typedef int (*Dm1ModernTextureResolver)(void *context, int sourceTextureId,
                                         Dm1ModernTexture *output);

int dm1_modern_scene_bind_v22_materials(Dm1ModernScene *scene,
                                         Dm1ModernTextureResolver resolver,
                                         void *context);
int dm1_modern_scene_set_source_cell(Dm1ModernScene *scene, int x, int z,
                                      unsigned char sourceSquare, int isBlocking);

#ifdef __cplusplus
}
#endif

#endif
