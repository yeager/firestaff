#ifndef FIRESTAFF_CSB_V22_GL_VIEWPORT_H
#define FIRESTAFF_CSB_V22_GL_VIEWPORT_H

#include "csb_v1_boot.h"

#include <stddef.h>
#include <stdint.h>

typedef struct CSB_V22_GLViewport {
    void *state;
} CSB_V22_GLViewport;

/* Requires a current GL 3.3 core context. The caller retains the original
 * boot-profile graphics and owns the CSB runtime; this session owns only
 * derived CPU materials and GPU resources. */
int csb_v22_gl_viewport_open(
    CSB_V22_GLViewport *viewport, int width, int height,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3]);

/* Allocate scene targets at the requested scale from the start.
 * The display texture retains the full drawable extent. */
int csb_v22_gl_viewport_open_scaled(
    CSB_V22_GLViewport *viewport, int width, int height, float scene_scale,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3]);

/* Read the live PC/I34 dungeon pose and supported active creature groups,
 * refresh derived materials when the palette changes, and return a
 * top-left RGBA8 frame. No game state is advanced. Unsupported Things or
 * unresolved active owners reject the frame without changing output. */
int csb_v22_gl_viewport_draw(
    CSB_V22_GLViewport *viewport,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride,
    int *out_quads);

/* Experimental read-only panoramic submission for wall/corridor scenes
 * with resolved groups, floor objects and bounded source floor/wall decals.
 * Floor decal resolution requires runtime == &profile->runtime. Uses the same actor assets and
 * shared scene depth as the source-framed path. Refreshes source materials
 * on palette changes. Rejects unsupported scene content and persistent
 * shared-output mode without writing pixels.
 * This does not enable the gameplay presenter or HUD. */
int csb_v22_gl_viewport_draw_wide_contents(
    CSB_V22_GLViewport *viewport, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16], uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads);

/* Same admission, material and lighting rules as the wide CPU path.
 * Returns a borrowed full-extent RGBA8 display texture or zero on failure.
 * No readback occurs. The caller owns context sharing and synchronization
 * before consuming or reusing the texture. Close the texture wrapper before
 * closing the viewport. The current context must match open/draw. */
unsigned int csb_v22_gl_viewport_draw_wide_contents_shared(
    CSB_V22_GLViewport *viewport, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16], int *out_quads);

/* A door or a creature of the last view is on its way, so the next frame differs. */
int csb_v22_gl_viewport_things_moving(void);

/* Resize the scene targets without changing viewport output dimensions.
 * Requires the same current context as open and draw. */
int csb_v22_gl_viewport_set_scene_scale(
    CSB_V22_GLViewport *viewport, float scene_scale);

/* Optional temporal resolve for the complete source scene and supported
 * actors. Mode switches and rejected frames reset the history. */
int csb_v22_gl_viewport_set_temporal_aa(
    CSB_V22_GLViewport *viewport, int enabled);
int csb_v22_gl_viewport_reset_temporal_aa(CSB_V22_GLViewport *viewport);
int csb_v22_gl_viewport_set_motion_blur(
    CSB_V22_GLViewport *viewport, float strength);
int csb_v22_gl_viewport_set_contact_occlusion(
    CSB_V22_GLViewport *viewport, float strength);
/* Enable linear HDR output for shared rendering, then read the last
 * successful frame as top-down linear Rec.709 RGBA floats. Zero restores SDR.
 * The current GL context must own the viewport. */
int csb_v22_gl_viewport_set_hdr_output(CSB_V22_GLViewport *viewport, float headroom);
int csb_v22_gl_viewport_read_hdr(CSB_V22_GLViewport *viewport, float *rgba, size_t count);
int csb_v22_gl_viewport_read_hdr_half(CSB_V22_GLViewport *viewport, uint16_t *rgba, size_t count);
int csb_v22_gl_viewport_set_floor_normal_filter(
    CSB_V22_GLViewport *viewport, int enabled);

/* Diagnostic count of successful Dragon CPU material builds in this viewport. */
uint64_t csb_v22_gl_viewport_dragon_material_builds(
    const CSB_V22_GLViewport *viewport);

/* Bind the source G0077 endgame flag. A change resets temporal history. */
int csb_v22_gl_viewport_set_fluxcages_suppressed(
    CSB_V22_GLViewport *viewport, int suppressed);

/* Internal shared-context presentation. The texture remains owned by the viewport. */
unsigned int csb_v22_gl_viewport_shared_output(CSB_V22_GLViewport *viewport, int enabled);

void csb_v22_gl_viewport_close(CSB_V22_GLViewport *viewport);

#endif
