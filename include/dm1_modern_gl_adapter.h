#ifndef DM1_MODERN_GL_ADAPTER_H
#define DM1_MODERN_GL_ADAPTER_H

#include "dm1_modern_scene.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Dm1ModernGlAdapter {
    void *state;
    int unavailable;
    /* Physical drawable dimensions. Zero keeps the base quality policy. */
    int drawableWidth,drawableHeight;
    /* The image is upscaled afterwards, so do not supersample it. */
    int upscaled;
} Dm1ModernGlAdapter;

/* Requires SDL video on the calling thread. Lazily owns a hidden GL context.
 * Returns 0 on any failure so the caller can render with the CPU reference.
 * Increment materialRevision when texture pixels, environment, or material
 * constants change. Grid/camera/light changes are read every frame. */
int dm1_modern_gl_adapter_render(Dm1ModernGlAdapter *adapter,
                                 const Dm1ModernScene *scene,
                                 const Dm1ModernCamera *camera,
                                 uint64_t materialRevision,
                                 Dm1ModernFrame *frame);
/* Optional viewport-only LDR presentation after adapter_render. Exposure comes
 * from the caller's existing HDR adaptation. Source primitive contacts are
 * applied to linear HDR before temporal resolve and post effects. */
int dm1_modern_gl_adapter_present(Dm1ModernGlAdapter *adapter,
                                  const Dm1ModernScene *scene,
                                  const Dm1ModernCamera *camera,
                                  uint8_t *rgba8,int strideBytes,float exposure,
                                  const Dm1ModernPostFx *post,
                                  float historyWeight,int cameraCut);
/* Upscale the image that adapter_present returned. */
int dm1_modern_gl_adapter_upscale(void *adapter,const uint8_t *rgba,int width,int height,
    const uint8_t *mask,int maskWidth,int maskHeight,
    uint8_t *output,int outputWidth,int outputHeight);
/* Render a world-only lateral image with an independent adapter/context.
 * Returns zero on failure so the caller can use the CPU reference. */
int dm1_modern_gl_adapter_lateral_hdr(void *adapter,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure,Dm1ModernHdrPlane *hdrOutput);
int dm1_modern_gl_adapter_lateral(void *adapter,const Dm1ModernScene *scene,
    const Dm1ModernCamera *camera,uint64_t revision,int width,int height,
    uint8_t *rgba,float exposure);
void dm1_modern_gl_adapter_destroy(Dm1ModernGlAdapter *adapter);
/* Frames that reused the kept dungeon, for tests. */
uint64_t dm1_modern_gl_adapter_still_frames(const Dm1ModernGlAdapter *adapter);

#ifdef __cplusplus
}
#endif

#endif
