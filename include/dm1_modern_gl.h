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
/* Replace viewport-sized targets in the owner context. Material uploads and
 * shaders survive the resize. Failure leaves the previous targets usable.
 * Temporal history and supersampling targets are discarded on success. */
int dm1_modern_gl_resize(Dm1ModernGl *backend, int width, int height);
/* Factor 2 adds a 2x-per-axis geometry pass, resolving linear color only
 * within the base material owner. Factor 1 (default) restores single sampling.
 * Requires the owner context. Allocation failure leaves the base path usable. */
int dm1_modern_gl_set_supersampling(Dm1ModernGl *backend,int factor);
/* Let posed mesh triangles cast point-light shadows onto static surfaces.
 * Off for standalone backends. Grid and contact shadows remain independent. */
void dm1_modern_gl_set_mesh_shadows(Dm1ModernGl *backend,int enabled);
/* Reuse the finished walls, floor, ceiling and doors of source-owned views
 * while the party stands still. Off by default in the backend and on in
 * the game's adapter. The picture is the same either way. */
void dm1_modern_gl_set_keep_still(Dm1ModernGl *backend,int enabled);
/* Frames that reused a kept dungeon, for tests. */
uint64_t dm1_modern_gl_still_frames(const Dm1ModernGl *backend);
/* Carve high-resolution wall, floor and ceiling stone for the built-in
 * materials. Side is a power of two from 256 to 4096 texels per 1.5 cells,
 * or 0 for the base maps (default). Requires the owner context. Failure
 * keeps the previous maps. */
int dm1_modern_gl_set_stone_maps(Dm1ModernGl *backend,int side);
/* Call after reviewed scene textures or HDR environment change. The first
 * render uploads automatically if this was not called yet. */
int dm1_modern_gl_upload_materials(Dm1ModernGl *backend,
                                    const Dm1ModernScene *scene);
/* A readback with only materialId populated transfers just ownership IDs.
 * The HDR target remains available to the GPU presenter. */
int dm1_modern_gl_render(Dm1ModernGl *backend, const Dm1ModernScene *scene,
                          const Dm1ModernCamera *camera, Dm1ModernFrame *readback);
/* Read a rectangle of the most recent render's depth-winning material IDs. */
int dm1_modern_gl_read_material_region(Dm1ModernGl *backend,Dm1ModernMaterialRegion *region);
/* Upload a caller-owned HDR reference frame for presenter verification.
 * This replaces only the optional backend's current HDR target. */
int dm1_modern_gl_upload_reference_hdr(Dm1ModernGl *backend,
                                       const Dm1ModernFrame *frame);
/* Select depth-aware subpixel five-tap blur for subsequent presentations. */
void dm1_modern_gl_set_motion_blur_quality(Dm1ModernGl *backend,int quality);
/* Set a forward-distance focal plane and maximum aperture radius in pixels.
 * A zero radius disables the depth-aware presentation effect. */
void dm1_modern_gl_set_depth_of_field(Dm1ModernGl *backend,
                                      float focusDistance,float radiusPixels);
/* Optional GPU HDR->LDR presentation. Call after render on the same context.
 * bloomStrength=0 matches the CPU ACES-like tone curve up to shader precision.
 * Caller supplies its existing exposure value; no eye adaptation is changed. */
int dm1_modern_gl_present_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold);
/* Optional velocity-based three-tap motion blur on the same HDR target.
 * Strength 0 reproduces the original presentation path. */
int dm1_modern_gl_present_effects_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength);
/* Optional four-neighbor depth/normal contact AO, matching CPU postprocess.
 * This operates on current depth/normal even after temporal HDR resolve. */
int dm1_modern_gl_present_full_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength);
/* Optional normalized 3x3 Gaussian bright-pass. The legacy presenter keeps
 * its four-neighbor kernel unless gaussianBloom is explicitly enabled. */
int dm1_modern_gl_present_bloom_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength,
                                 int gaussianBloom);
/* Optional depth-aware far-field lens blur. Zero aperture preserves the
 * existing presenter. Distances use the scene's camera-forward units.
 * The dual variant returns SDR success. Check output->valid independently
 * before consuming the optional bottom-up linear FP16 attachment. */
int dm1_modern_gl_present_dof_dual(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength,
                                 int gaussianBloom,float focusDistance,float aperture, Dm1ModernHdrPlane *output);
int dm1_modern_gl_present_dof_rgba8(Dm1ModernGl *backend,uint8_t *rgba8,
                                 int strideBytes,float exposure,
                                 float bloomStrength,float bloomThreshold,
                                 float motionBlurStrength,float contactAoStrength,
                                 int gaussianBloom,float focusDistance,float aperture);
/* Optional GPU temporal resolve for the latest rendered HDR frame. The caller
 * supplies camera jitter and calls reset (or cameraCut=1) on cuts/scene changes.
 * Present then uses the resolved color; HDR readback remains the raw frame. */
int dm1_modern_gl_temporal_resolve(Dm1ModernGl *backend,float historyWeight,
                                    int cameraCut);
void dm1_modern_gl_temporal_reset(Dm1ModernGl *backend);
/* Apply source primitive floor contacts to a separate linear HDR target before
 * temporal resolve and post effects. Call once after render, before resolve. */
int dm1_modern_gl_apply_contacts_hdr(Dm1ModernGl *backend,
                                      const Dm1ModernScene *scene,
                                      const Dm1ModernCamera *camera);
/* Optional bounded screen-space floor reflections. Apply after contacts and
 * before temporal resolve. Unavailable depth, targets or shader leave the
 * original HDR frame usable. Off-screen and rejected rays retain HDR IBL. */
int dm1_modern_gl_apply_reflections_hdr(Dm1ModernGl *backend,
                                       const Dm1ModernScene *scene,
                                       const Dm1ModernCamera *camera,float strength);
/* Optional source-primitive floor contact presentation. For parity this
 * excludes bloom, motion blur, and temporal resolve. Call after GL render. */
int dm1_modern_gl_present_scene_rgba8(Dm1ModernGl *backend,
                                       const Dm1ModernScene *scene,
                                       const Dm1ModernCamera *camera,
                                       uint8_t *rgba8,int strideBytes,
                                       float exposure,float contactAoStrength);
/* Wait for the graphics card and charge the time, see dm1_modern_stage.h. */
void dm1_modern_gl_stage(const Dm1ModernGl *backend,const char *name);
/* FSR 1 for a finished sRGB image with the top row first. mask holds
 * maskWidth x maskHeight bytes: only samples where it equals 1 belong to
 * the scene. Others stay nearest and never bleed into the result. The
 * output is tightly packed RGBA. */
int dm1_modern_gl_fsr(Dm1ModernGl *backend,const uint8_t *rgba,int width,int height,
                      const uint8_t *mask,int maskWidth,int maskHeight,
                      uint8_t *output,int outputWidth,int outputHeight);
void dm1_modern_gl_destroy(Dm1ModernGl *backend);

#ifdef __cplusplus
}
#endif

#endif
