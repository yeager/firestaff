#ifndef FIRESTAFF_CSB_V22_GL_FRAME_BRIDGE_H
#define FIRESTAFF_CSB_V22_GL_FRAME_BRIDGE_H

#include "csb_v22_gl_session.h"
#include "csb_v22_resolution.h"

typedef struct CSB_V22_GLFrameBridge {
    CSB_V22_GLSession session;
    uint8_t *viewport_rgba;
    uint8_t *page_rgba;
    uint8_t *source_indices;
    uint8_t page_palette_rgb6[256][3];
    uint8_t page_colors_rgba[256][4];
    int page_cache_valid;
    int page_origin_x, page_origin_y;
    size_t viewport_size;
    int scale;
} CSB_V22_GLFrameBridge;

/* Column-major projection for the party-relative scene mesh. The camera
 * looks along negative Z and fits the native F31 perspective rectangles. */
int csb_v22_gl_frame_bridge_projection(int width, int height,
                                       float out_projection[16]);

/* SDL video must be initialized. Keep this object on the render thread.
 * Frame is an already scaled source 320x200 RGBA page; only its original
 * dungeon viewport is replaced. Invalid destination geometry is rejected
 * before rendering; a rejected frame leaves the source page unchanged. */
int csb_v22_gl_frame_bridge_open(
    CSB_V22_GLFrameBridge *bridge, int scale,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3]);

int csb_v22_gl_frame_bridge_draw(
    CSB_V22_GLFrameBridge *bridge,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *frame_rgba, size_t frame_size, int frame_stride,
    int *out_quads);

/* Expand the indexed source page with the host's full DAC palette and
 * replace the dungeon aperture. Output is written only after a successful
 * draw. Output dimensions are 320x200 times the bridge scale, with a
 * caller-provided RGBA stride. */
int csb_v22_gl_frame_bridge_draw_indexed(
    CSB_V22_GLFrameBridge *bridge, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t page_palette_rgb6[256][3],
    const uint8_t viewport_palette_rgb6[16][3], const uint8_t *source_page,
    size_t source_size, int source_stride, uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads);

int csb_v22_gl_frame_bridge_set_temporal_aa(
    CSB_V22_GLFrameBridge *bridge, int enabled);
int csb_v22_gl_frame_bridge_reset_temporal_aa(
    CSB_V22_GLFrameBridge *bridge);
int csb_v22_gl_frame_bridge_set_motion_blur(
    CSB_V22_GLFrameBridge *bridge, float strength);

void csb_v22_gl_frame_bridge_close(CSB_V22_GLFrameBridge *bridge);

/* Render-thread owner for the live presentation. Zero-initialize before use.
 * The caller closes it before destroying SDL video or replacing source media.
 * A disabled or rejected frame leaves the caller's output untouched.
 * Passing NULL with zero size and stride selects the bridge's owned page.
 * Its pixels remain valid until the next draw, resize or close. */
typedef struct CSB_V22_GLPresenter {
    CSB_V22_GLFrameBridge bridge;
    const CSB_V1_BootProfile *profile;
    const CSB_V1_RuntimeProfile *runtime;
    const uint8_t *graphics;
    const uint8_t *executable;
    CSB_V1_VariantId variant;
} CSB_V22_GLPresenter;

int csb_v22_gl_presenter_draw(
    CSB_V22_GLPresenter *presenter, int modern_enabled, int scale,
    int discontinuity, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t page_palette_rgb6[256][3],
    const uint8_t viewport_palette_rgb6[16][3], const uint8_t *source_page,
    size_t source_size, int source_stride, uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads);

/* G0077 is owned by the source endgame sequence. Pass its current value
 * when presenting that sequence. The ordinary entry point uses zero. */
int csb_v22_gl_presenter_draw_with_endgame_flag(
    CSB_V22_GLPresenter *presenter, int modern_enabled, int scale,
    int discontinuity, int suppress_fluxcages,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t page_palette_rgb6[256][3],
    const uint8_t viewport_palette_rgb6[16][3], const uint8_t *source_page,
    size_t source_size, int source_stride, uint8_t *output_rgba,
    size_t output_size, int output_stride, int *out_quads);

void csb_v22_gl_presenter_close(CSB_V22_GLPresenter *presenter);

#endif
