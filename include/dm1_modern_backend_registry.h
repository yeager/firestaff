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

/* Independent backend state keeps lateral rendering out of central TAA history. */
typedef int (*Dm1ModernBackendLateral)(void *user,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure,Dm1ModernHdrPlane *hdrOutput);
void dm1_modern_backend_register_lateral(Dm1ModernBackendLateral callback,void *user);
int dm1_modern_backend_can_render_lateral(void);
int dm1_modern_backend_lateral(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure,Dm1ModernHdrPlane *hdrOutput);

/* A zero result means the host should use dm1_modern_scene_render(). */
void dm1_modern_backend_register(Dm1ModernBackendRender callback,void *user);
/* Optional renderer supporting material-ID-only readback. */
void dm1_modern_backend_register_materials(Dm1ModernBackendRender callback,void *user);
/* Optional GPU-only rendering. The frame carries dimensions and no CPU
 * output pointers. The caller must present through the same backend. */
void dm1_modern_backend_register_present_only(Dm1ModernBackendRender callback,void *user);
int dm1_modern_backend_can_render_present_only(void);
int dm1_modern_backend_render_present_only(const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height);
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
/* Optional spatial upscaler for the image that present returned. */
typedef int (*Dm1ModernBackendUpscale)(void *user,const uint8_t *rgba,int width,int height,
    const uint8_t *mask,int maskWidth,int maskHeight,
    uint8_t *output,int outputWidth,int outputHeight);
void dm1_modern_backend_register_upscale(Dm1ModernBackendUpscale callback,void *user);
int dm1_modern_backend_can_upscale(void);
int dm1_modern_backend_upscale(const uint8_t *rgba,int width,int height,
    const uint8_t *mask,int maskWidth,int maskHeight,
    uint8_t *output,int outputWidth,int outputHeight);
int dm1_modern_backend_render(const Dm1ModernScene *scene,
                              const Dm1ModernCamera *camera,
                              uint64_t materialRevision,
                              Dm1ModernFrame *frame);

#ifdef __cplusplus
}
#endif

#endif
