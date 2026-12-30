#ifndef FIRESTAFF_CSB_V22_GL_SESSION_H
#define FIRESTAFF_CSB_V22_GL_SESSION_H

#include "csb_v22_gl_viewport.h"
#include "csb_v22_wide_hud.h"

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

/* Open a session sharing with the current destination GL context.
 * The previous SDL share attribute is restored on every exit. */
int csb_v22_gl_session_open_shared(CSB_V22_GLSession *session, int width, int height,
    const CSB_V1_BootProfile *profile, const uint8_t palette[16][3]);

/* Shared output requires the destination GL context to be current at open.
 * A zero texture rejects the frame, including source post overlays. */
/* Shared presentation currently requires fixed scene scale. The CPU
 * session retains its adaptive timing when this returns false. */
int csb_v22_gl_session_shared_extent_supported(int width, int height);
int csb_v22_gl_session_shared_supported(const CSB_V22_GLSession *session);
unsigned int csb_v22_gl_session_draw_shared(
    CSB_V22_GLSession *session, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t palette[16][3],
    const float projection[16], int *out_quads);
int csb_v22_gl_session_read_shared(CSB_V22_GLSession *session,
    unsigned char *rgba, size_t size);

/* Extended-range, linear Rec.709 output. Zero restores the SDR pass.
 * The session owns its GL context and restores the caller's context. */
int csb_v22_gl_session_set_hdr_output(CSB_V22_GLSession *session, float headroom);
int csb_v22_gl_session_read_hdr(CSB_V22_GLSession *session, float *rgba, size_t count);
/* Same top-down output, packed IEEE binary16 components. */
int csb_v22_gl_session_read_hdr_half(CSB_V22_GLSession *session, uint16_t *rgba, size_t count);
/* Read only world spans into a full-size top-down binary16 buffer. Pixels
 * outside those spans are untouched and must be supplied by the HUD. A
 * failed read may have written some spans, so the caller must replace them. */
int csb_v22_gl_session_read_hdr_half_spans(CSB_V22_GLSession *session,
    uint16_t *rgba, size_t count, const CSB_V22_HudRect *rects, int rect_count);
/* The same read of an SDR picture from draw_wide, as sRGB RGBA8. */
int csb_v22_gl_session_read_wide_spans(CSB_V22_GLSession *session,
    uint8_t *rgba, size_t size, const CSB_V22_HudRect *rects, int rect_count);
/* Private-context panoramic rendering. Call read_hdr after a successful draw
 * when HDR output is enabled. Both operations restore the caller's context. */
int csb_v22_gl_session_open_scaled(CSB_V22_GLSession *session, int width, int height,
    float scene_scale, const CSB_V1_BootProfile *profile, const uint8_t palette[16][3]);
int csb_v22_gl_session_draw_wide(CSB_V22_GLSession *session,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[16][3], const float projection[16], int *out_quads);
/* Optional nonblocking GPU timing for private panoramic draws. Completed
 * samples exclude HDR readback and host presentation. The timer belongs to
 * the session context. Enabling can fail on unsupported drivers. Taking
 * returns -1 once if the driver reports an unusable elapsed time. */
int csb_v22_gl_session_enable_wide_gpu_timer(CSB_V22_GLSession *session);
int csb_v22_gl_session_take_wide_gpu_ms(CSB_V22_GLSession *session, double *ms);
int csb_v22_gl_session_set_scene_scale(CSB_V22_GLSession *session, float scene_scale);

void csb_v22_gl_session_close(CSB_V22_GLSession *session);

#endif
