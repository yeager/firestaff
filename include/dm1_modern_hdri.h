#ifndef DM1_MODERN_HDRI_H
#define DM1_MODERN_HDRI_H

#include "dm1_modern_scene.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum Dm1ModernHdriProvenance {
    DM1_MODERN_HDRI_PROVENANCE_UNSPECIFIED = 0,
    DM1_MODERN_HDRI_PROVENANCE_AUTHORED_SYNTHETIC = 1
} Dm1ModernHdriProvenance;

typedef struct Dm1ModernHdriAdmission {
    const char *path; /* Linear RGB little-endian PFM, equirectangular 2:1. */
    uint64_t expectedFnv1a64; /* File integrity, not a review credential. */
    int width,height;
    int explicitOptIn;
    Dm1ModernHdriProvenance provenance;
} Dm1ModernHdriAdmission;

typedef struct Dm1ModernHdri {
    float *linearRgb; /* Caller-owned through this object; free with destroy. */
    int width,height;
} Dm1ModernHdri;

#define DM1_MODERN_ATRIUM_WIDTH 128
#define DM1_MODERN_ATRIUM_HEIGHT 64
#define DM1_MODERN_ATRIUM_FLOATS (DM1_MODERN_ATRIUM_WIDTH * DM1_MODERN_ATRIUM_HEIGHT * 3)

/* Generate the authored synthetic atrium environment in caller-owned storage. */
int dm1_modern_hdri_make_atrium(float *pixels,size_t capacity,
                                Dm1ModernEnvironment *environment);
/* Decode the built-in CC0 castle-cellar radiance for Modern image lighting. */
int dm1_modern_hdri_make_cellar(float *pixels,size_t capacity,
                                Dm1ModernEnvironment *environment);

/* Accepts only finite radiance 0..64 and at most 512x256 pixels. A failure
 * leaves an existing owner unchanged. No V2.2 review receipt is touched. */
int dm1_modern_hdri_load(Dm1ModernHdri *owner,
                          const Dm1ModernHdriAdmission *admission);
/* Owner must outlive the scene and must not be reloaded while scene is bound. */
int dm1_modern_hdri_bind(Dm1ModernScene *scene,const Dm1ModernHdri *owner);
void dm1_modern_hdri_destroy(Dm1ModernHdri *owner);

#ifdef __cplusplus
}
#endif
#endif
