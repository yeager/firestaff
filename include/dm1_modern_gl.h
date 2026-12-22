#ifndef DM1_MODERN_GL_H
#define DM1_MODERN_GL_H

#include "dm1_modern_scene.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Dm1ModernGl {
    void *state;
} Dm1ModernGl;

/* Requires a current SDL OpenGL 3.3 core context. Kept separate from the
 * classic renderer and the optional CPU reference path. */
int dm1_modern_gl_create(Dm1ModernGl *backend, int width, int height);
/* Call after reviewed scene textures or HDR environment change. The first
 * render uploads automatically if this was not called yet. */
int dm1_modern_gl_upload_materials(Dm1ModernGl *backend,
                                    const Dm1ModernScene *scene);
int dm1_modern_gl_render(Dm1ModernGl *backend, const Dm1ModernScene *scene,
                          const Dm1ModernCamera *camera, Dm1ModernFrame *readback);
void dm1_modern_gl_destroy(Dm1ModernGl *backend);

#ifdef __cplusplus
}
#endif

#endif
