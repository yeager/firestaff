#ifndef FIRESTAFF_CSB_V22_GL_SESSION_H
#define FIRESTAFF_CSB_V22_GL_SESSION_H

#include "csb_v22_gl_viewport.h"

typedef struct CSB_V22_GLSession {
    void *state;
} CSB_V22_GLSession;

/* SDL video must already be initialized on the render thread. This session
 * owns a hidden GL 3.3 window/context and preserves the caller's current GL
 * context. It owns no source game state or media. */
int csb_v22_gl_session_open(
    CSB_V22_GLSession *session, int width, int height,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3]);

/* Publish top-left RGBA only after both source drawing and GL-context
 * restoration succeed. A rejected frame leaves the caller's buffer intact. */
int csb_v22_gl_session_draw(
    CSB_V22_GLSession *session,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride,
    int *out_quads);

/* Draw into a caller-owned scratch buffer. Its contents are undefined on
 * failure. Used by the frame bridge before it publishes a composed page. */
int csb_v22_gl_session_draw_transient(
    CSB_V22_GLSession *session,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride,
    int *out_quads);

/* Configure the 3D postprocess without advancing source game state.
 * Reset temporal history on mode switches or discontinuous source frames. */
int csb_v22_gl_session_set_temporal_aa(
    CSB_V22_GLSession *session, int enabled);
int csb_v22_gl_session_reset_temporal_aa(CSB_V22_GLSession *session);
int csb_v22_gl_session_set_motion_blur(
    CSB_V22_GLSession *session, float strength);
int csb_v22_gl_session_set_fluxcages_suppressed(
    CSB_V22_GLSession *session, int suppressed);

void csb_v22_gl_session_close(CSB_V22_GLSession *session);

#endif
