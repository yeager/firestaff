#include "csb_v22_gl_session.h"
#include "csb_v22_gl_api.h"
#include "csb_v22_dynamic_scale.h"
#include "csb_v22_gpu_timer.h"
#include "csb_v22_render_extent.h"

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct CSB_V22_GLSessionState {
    SDL_Window *window;
    SDL_GLContext context;
    CSB_V22_GLViewport viewport;
    uint8_t *rgba;
    int width, height, shared_context;
    float hdr_headroom;
    CSB_V22_DynamicScale dynamic_scale;
    CSB_V22_GpuTimer shared_timer;
    int shared_timer_attempted;
    CSB_V22_GpuTimer wide_timer;
    double wide_gpu_ms;
    unsigned wide_gpu_samples;
    int wide_timer_failed;
    GLuint wide_texture, wide_read_fbo;
} CSB_V22_GLSessionState;

/* Synchronous output measures wall time. Shared output measures GPU time. */
static int dynamic_scale_enabled(int width, int height)
{
    const char *dynamic = getenv("FIRESTAFF_CSB_DYNAMIC_SCALE");
    return (double)width * height >= 1280.0 * 720.0 &&
        !getenv("FIRESTAFF_CSB_RENDER_SCALE") &&
        (!dynamic || strcmp(dynamic, "0") != 0);
}

int csb_v22_gl_session_shared_extent_supported(int width, int height)
{
    return csb_v22_render_extent_valid(width, height);
}

static int restore_context(SDL_Window *window, SDL_GLContext context,
                           SDL_Window *session_window)
{
    return context ? SDL_GL_MakeCurrent(window, context)
                   : SDL_GL_MakeCurrent(session_window, NULL);
}

int csb_v22_gl_session_set_hdr_output(CSB_V22_GLSession *session, float headroom)
{
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    SDL_Window *window;
    SDL_GLContext context;
    int ok;
    if (!state || state->shared_context) return 0;
    window = SDL_GL_GetCurrentWindow();
    context = SDL_GL_GetCurrentContext();
    if ((context && !window) || !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    ok = csb_v22_gl_viewport_set_hdr_output(&state->viewport, headroom);
    if (ok) {
        state->hdr_headroom = headroom;
        state->wide_texture = 0;
    }
    if (!restore_context(window, context, state->window)) return 0;
    return ok;
}

int csb_v22_gl_session_read_hdr(CSB_V22_GLSession *session, float *rgba, size_t count)
{
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    SDL_Window *window;
    SDL_GLContext context;
    int ok;
    if (!state || state->shared_context || !rgba ||
        count < (size_t)state->width * (size_t)state->height * 4u) return 0;
    window = SDL_GL_GetCurrentWindow();
    context = SDL_GL_GetCurrentContext();
    if ((context && !window) || !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    ok = csb_v22_gl_viewport_read_hdr(&state->viewport, rgba, count);
    if (!restore_context(window, context, state->window)) return 0;
    return ok;
}

int csb_v22_gl_session_read_hdr_half(CSB_V22_GLSession *session, uint16_t *rgba, size_t count)
{
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    SDL_Window *window;
    SDL_GLContext context;
    int ok;
    if (!state || state->shared_context || !rgba ||
        count < (size_t)state->width * (size_t)state->height * 4u) return 0;
    window = SDL_GL_GetCurrentWindow();
    context = SDL_GL_GetCurrentContext();
    if ((context && !window) || !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    ok = csb_v22_gl_viewport_read_hdr_half(&state->viewport, rgba, count);
    if (!restore_context(window, context, state->window)) return 0;
    return ok;
}

/* Count is in components of the given type: 16-bit float or 8-bit. */
static int read_wide_spans(CSB_V22_GLSession *session, void *output,
    size_t count, const CSB_V22_HudRect *rects, int rect_count, GLenum type)
{
    const size_t pixel=type==GL_HALF_FLOAT ? 4u*sizeof(uint16_t) : 4u;
    uint8_t *rgba=output;
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    SDL_Window *window;
    SDL_GLContext context;
    GLint fbo, buffer, alignment, row_length, skip_rows, skip_pixels, swap_bytes;
    int ok=0;
    if (!state || state->shared_context ||
        (state->hdr_headroom>0.0f)!=(type==GL_HALF_FLOAT) ||
        !state->wide_texture || !rgba || !rects || rect_count<1 ||
        rect_count>CSB_V22_HUD_MAX_WORLD_RECTS ||
        count<(size_t)state->width*state->height*4u) return 0;
    for (int i=0;i<rect_count;++i) {
        const CSB_V22_HudRect *r=&rects[i];
        if (r->x<0 || r->y<0 || r->width<1 || r->height<1 ||
            r->x>state->width-r->width || r->y>state->height-r->height) return 0;
    }
    window=SDL_GL_GetCurrentWindow();
    context=SDL_GL_GetCurrentContext();
    if ((context && !window) || !SDL_GL_MakeCurrent(state->window,state->context)) return 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING,&fbo);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&buffer);
    glGetIntegerv(GL_PACK_ALIGNMENT,&alignment);
    glGetIntegerv(GL_PACK_ROW_LENGTH,&row_length);
    glGetIntegerv(GL_PACK_SKIP_ROWS,&skip_rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS,&skip_pixels);
    glGetIntegerv(GL_PACK_SWAP_BYTES,&swap_bytes);
    if (!state->wide_read_fbo) glGenFramebuffers(1,&state->wide_read_fbo);
    if (state->wide_read_fbo) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER,state->wide_read_fbo);
        glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D,state->wide_texture,0);
        if (glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE) {
            glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
            glPixelStorei(GL_PACK_ALIGNMENT,1);
            glPixelStorei(GL_PACK_ROW_LENGTH,state->width);
            glPixelStorei(GL_PACK_SKIP_ROWS,0);
            glPixelStorei(GL_PACK_SKIP_PIXELS,0);
            glPixelStorei(GL_PACK_SWAP_BYTES,GL_FALSE);
            ok=1;
            for (int i=0;i<rect_count;++i) {
                const CSB_V22_HudRect *r=&rects[i];
                glReadPixels(r->x,r->y,r->width,r->height,GL_RGBA,type,
                    rgba+((size_t)r->y*state->width+r->x)*pixel);
                if (glGetError()!=GL_NO_ERROR) { ok=0; break; }
            }
        }
    }
    glBindFramebuffer(GL_READ_FRAMEBUFFER,(GLuint)fbo);
    glPixelStorei(GL_PACK_ALIGNMENT,alignment);
    glPixelStorei(GL_PACK_ROW_LENGTH,row_length);
    glPixelStorei(GL_PACK_SKIP_ROWS,skip_rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS,skip_pixels);
    glPixelStorei(GL_PACK_SWAP_BYTES,swap_bytes);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,(GLuint)buffer);
    if (!restore_context(window,context,state->window)) return 0;
    return ok;
}

int csb_v22_gl_session_read_hdr_half_spans(CSB_V22_GLSession *session,
    uint16_t *rgba, size_t count, const CSB_V22_HudRect *rects, int rect_count)
{
    return read_wide_spans(session,rgba,count,rects,rect_count,GL_HALF_FLOAT);
}

int csb_v22_gl_session_read_wide_spans(CSB_V22_GLSession *session,
    uint8_t *rgba, size_t size, const CSB_V22_HudRect *rects, int rect_count)
{
    return read_wide_spans(session,rgba,size,rects,rect_count,GL_UNSIGNED_BYTE);
}

int csb_v22_gl_session_draw_wide(CSB_V22_GLSession *session,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[16][3], const float projection[16], int *out_quads)
{
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    SDL_Window *window;
    SDL_GLContext context;
    unsigned int texture;
    double ms;
    int timed;
    if (!state || state->shared_context || !profile || !runtime || !palette ||
        !projection || !out_quads) return 0;
    window = SDL_GL_GetCurrentWindow();
    context = SDL_GL_GetCurrentContext();
    if ((context && !window) || !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    while (csb_v22_gpu_timer_poll(&state->wide_timer, &ms)) {
        if (!csb_v22_gpu_timer_sample_usable(ms)) {
            csb_v22_gpu_timer_destroy(&state->wide_timer);
            state->wide_gpu_ms = 0.0;
            state->wide_gpu_samples = 0;
            state->wide_timer_failed = 1;
            break;
        }
        state->wide_gpu_ms += ms;
        ++state->wide_gpu_samples;
    }
    timed = csb_v22_gpu_timer_begin(&state->wide_timer);
    texture = csb_v22_gl_viewport_draw_wide_contents_shared(
        &state->viewport, profile, runtime, palette, projection, out_quads);
    state->wide_texture=texture;
    if (timed) csb_v22_gpu_timer_end(&state->wide_timer);
    /* A rejected draw must never contribute a partial timing sample. */
    if (!texture) {
        csb_v22_gpu_timer_destroy(&state->wide_timer);
        state->wide_gpu_ms = 0.0;
        state->wide_gpu_samples = 0;
    }
    if (!restore_context(window, context, state->window)) return 0;
    return texture != 0;
}

int csb_v22_gl_session_enable_wide_gpu_timer(CSB_V22_GLSession *session)
{
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    SDL_Window *window;
    SDL_GLContext context;
    int ok;
    if (!state || state->shared_context) return 0;
    if (state->wide_timer.initialized) return 1;
    window = SDL_GL_GetCurrentWindow();
    context = SDL_GL_GetCurrentContext();
    if ((context && !window) || !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    ok = csb_v22_gpu_timer_init(&state->wide_timer);
    if (!restore_context(window, context, state->window)) return 0;
    return ok;
}

int csb_v22_gl_session_take_wide_gpu_ms(CSB_V22_GLSession *session, double *ms)
{
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    if (!state || !ms) return 0;
    if (state->wide_timer_failed) {
        state->wide_timer_failed = 0;
        return -1;
    }
    if (!state->wide_gpu_samples) return 0;
    *ms = state->wide_gpu_ms / state->wide_gpu_samples;
    state->wide_gpu_ms = 0.0;
    state->wide_gpu_samples = 0;
    return 1;
}

int csb_v22_gl_session_set_scene_scale(CSB_V22_GLSession *session, float scale)
{
    CSB_V22_GLSessionState *state = session ? session->state : NULL;
    SDL_Window *window;
    SDL_GLContext context;
    int ok;
    if (!state || state->shared_context) return 0;
    window = SDL_GL_GetCurrentWindow();
    context = SDL_GL_GetCurrentContext();
    if ((context && !window) || !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    ok = csb_v22_gl_viewport_set_scene_scale(&state->viewport, scale);
    state->wide_texture=0;
    if (!restore_context(window, context, state->window)) return 0;
    return ok;
}

void csb_v22_gl_session_close(CSB_V22_GLSession *session)
{
    CSB_V22_GLSessionState *state;
    SDL_Window *previous_window;
    SDL_GLContext previous_context;
    if (!session || !(state = (CSB_V22_GLSessionState *)session->state))
        return;
    previous_window = SDL_GL_GetCurrentWindow();
    previous_context = SDL_GL_GetCurrentContext();
    if (state->context && state->window &&
        SDL_GL_MakeCurrent(state->window, state->context)) {
        csb_v22_gpu_timer_destroy(&state->shared_timer);
        csb_v22_gpu_timer_destroy(&state->wide_timer);
        if (state->wide_read_fbo) glDeleteFramebuffers(1,&state->wide_read_fbo);
        csb_v22_gl_viewport_close(&state->viewport);
        if (previous_context == state->context) {
            previous_window = NULL;
            previous_context = NULL;
        }
        (void)restore_context(previous_window, previous_context,
                              state->window);
    }
    if (state->context) SDL_GL_DestroyContext(state->context);
    if (state->window) SDL_DestroyWindow(state->window);
    free(state->rgba);
    free(state);
    session->state = NULL;
}

static int session_open_scaled(
    CSB_V22_GLSession *session, int width, int height,
    float scene_scale,
    const CSB_V1_BootProfile *profile,
    const uint8_t active_palette_rgb6[16][3])
{
    CSB_V22_GLSessionState *state;
    SDL_Window *previous_window;
    SDL_GLContext previous_context;
    int major, minor, profile_mask;
    int opened;
    if (!session || session->state || !profile || !active_palette_rgb6 ||
        !csb_v22_render_extent_valid(width, height) ||
        !SDL_WasInit(SDL_INIT_VIDEO) ||
        !SDL_GL_GetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, &major) ||
        !SDL_GL_GetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, &minor) ||
        !SDL_GL_GetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, &profile_mask))
        return 0;
    state = (CSB_V22_GLSessionState *)calloc(1, sizeof(*state));
    if (!state) return 0;
    state->width = width;
    state->height = height;
    csb_v22_dynamic_scale_init(&state->dynamic_scale,
        dynamic_scale_enabled(width, height));
    previous_window = SDL_GL_GetCurrentWindow();
    previous_context = SDL_GL_GetCurrentContext();
    if (previous_context && !previous_window) {
        free(state->rgba); free(state);
        return 0;
    }
    opened = SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3) &&
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3) &&
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                            SDL_GL_CONTEXT_PROFILE_CORE);
    if (!opened) {
        (void)SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
        (void)SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
        (void)SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile_mask);
        free(state->rgba); free(state);
        return 0;
    }
    state->window = SDL_CreateWindow(
        "CSB V2.2 GL", width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    if (state->window) state->context = SDL_GL_CreateContext(state->window);
    (void)SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, major);
    (void)SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
    (void)SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, profile_mask);
    opened = state->context &&
        SDL_GL_MakeCurrent(state->window, state->context) &&
        csb_v22_gl_api_load() &&
        (scene_scale > 0.0f
            ? csb_v22_gl_viewport_open_scaled(&state->viewport, width, height,
                  scene_scale, profile, active_palette_rgb6)
            : csb_v22_gl_viewport_open(&state->viewport, width, height, profile,
                  active_palette_rgb6));
    if (!restore_context(previous_window, previous_context, state->window))
        opened = 0;
    if (!opened) {
        session->state = state;
        csb_v22_gl_session_close(session);
        return 0;
    }
    session->state = state;
    return 1;
}

int csb_v22_gl_session_open(
    CSB_V22_GLSession *session, int width, int height,
    const CSB_V1_BootProfile *profile, const uint8_t palette[16][3])
{
    return session_open_scaled(session, width, height, 0.0f, profile, palette);
}

int csb_v22_gl_session_open_scaled(
    CSB_V22_GLSession *session, int width, int height, float scene_scale,
    const CSB_V1_BootProfile *profile, const uint8_t palette[16][3])
{
    if (!(scene_scale >= 0.5f && scene_scale <= 1.0f)) return 0;
    return session_open_scaled(session, width, height, scene_scale, profile, palette);
}

static int session_draw(
    CSB_V22_GLSession *session,
    const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3],
    const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride,
    int *out_quads, int transient)
{
    CSB_V22_GLSessionState *state = session
        ? (CSB_V22_GLSessionState *)session->state : NULL;
    SDL_Window *previous_window;
    SDL_GLContext previous_context;
    int quads, drawn, row;
    Uint64 start = 0;
    size_t row_bytes;
    if (!state || !profile || !runtime || !active_palette_rgb6 ||
        !view_projection || !output_rgba || !out_quads ||
        output_stride < state->width * 4) return 0;
    row_bytes = (size_t)state->width * 4u;
    if (output_size < (size_t)(state->height - 1) *
                      (size_t)output_stride + row_bytes) return 0;
    if (!transient && !state->rgba) {
        state->rgba = (uint8_t *)malloc(row_bytes * (size_t)state->height);
        if (!state->rgba) return 0;
    }
    previous_window = SDL_GL_GetCurrentWindow();
    previous_context = SDL_GL_GetCurrentContext();
    if ((previous_context && !previous_window) ||
        !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    state->wide_texture=0;
    if (state->dynamic_scale.enabled) start = SDL_GetTicksNS();
    if (state->hdr_headroom > 0.0f &&
        !csb_v22_gl_viewport_shared_output(&state->viewport, 1)) {
        (void)restore_context(previous_window, previous_context, state->window);
        return 0;
    }
    drawn = csb_v22_gl_viewport_draw(
        &state->viewport, profile, runtime, active_palette_rgb6,
        view_projection, transient ? output_rgba : state->rgba,
        transient ? output_size : row_bytes * (size_t)state->height,
        transient ? output_stride : state->width * 4, &quads);
    if (state->hdr_headroom > 0.0f)
        (void)csb_v22_gl_viewport_shared_output(&state->viewport, 0);
    if (drawn && state->dynamic_scale.enabled) {
        double ms = (double)(SDL_GetTicksNS() - start) / 1000000.0;
        int level = csb_v22_dynamic_scale_observe(&state->dynamic_scale, ms);
        if (level >= 0) {
            int resized = csb_v22_gl_viewport_set_scene_scale(
                &state->viewport, csb_v22_dynamic_scale_value(level));
            csb_v22_dynamic_scale_commit(&state->dynamic_scale, level, resized);
        }
    }
    if (!restore_context(previous_window, previous_context, state->window) ||
        !drawn) return 0;
    if (!transient)
        for (row = 0; row < state->height; ++row)
            memcpy(output_rgba + (size_t)row * output_stride,
                   state->rgba + (size_t)row * row_bytes, row_bytes);
    *out_quads = quads;
    return 1;
}

int csb_v22_gl_session_draw(
    CSB_V22_GLSession *session, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3], const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride, int *out_quads)
{
    return session_draw(session, profile, runtime, active_palette_rgb6,
                        view_projection, output_rgba, output_size,
                        output_stride, out_quads, 0);
}

int csb_v22_gl_session_draw_transient(
    CSB_V22_GLSession *session, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime,
    const uint8_t active_palette_rgb6[16][3], const float view_projection[16],
    uint8_t *output_rgba, size_t output_size, int output_stride, int *out_quads)
{
    return session_draw(session, profile, runtime, active_palette_rgb6,
                        view_projection, output_rgba, output_size,
                        output_stride, out_quads, 1);
}

int csb_v22_gl_session_set_temporal_aa(
    CSB_V22_GLSession *session, int enabled)
{
    CSB_V22_GLSessionState *state = session
        ? (CSB_V22_GLSessionState *)session->state : NULL;
    return state && csb_v22_gl_viewport_set_temporal_aa(
        &state->viewport, enabled);
}

int csb_v22_gl_session_reset_temporal_aa(CSB_V22_GLSession *session)
{
    CSB_V22_GLSessionState *state = session
        ? (CSB_V22_GLSessionState *)session->state : NULL;
    return state && csb_v22_gl_viewport_reset_temporal_aa(&state->viewport);
}

int csb_v22_gl_session_set_motion_blur(
    CSB_V22_GLSession *session, float strength)
{
    CSB_V22_GLSessionState *state = session
        ? (CSB_V22_GLSessionState *)session->state : NULL;
    return state && csb_v22_gl_viewport_set_motion_blur(
        &state->viewport, strength);
}

int csb_v22_gl_session_set_fluxcages_suppressed(
    CSB_V22_GLSession *session, int suppressed)
{
    CSB_V22_GLSessionState *state = session
        ? (CSB_V22_GLSessionState *)session->state : NULL;
    return state && csb_v22_gl_viewport_set_fluxcages_suppressed(
        &state->viewport, suppressed);
}

int csb_v22_gl_session_open_shared(CSB_V22_GLSession *session, int width, int height,
    const CSB_V1_BootProfile *profile, const uint8_t palette[16][3])
{
    int previous, opened;
    if (!session || session->state || !SDL_GL_GetCurrentWindow() ||
        !SDL_GL_GetCurrentContext() ||
        !SDL_GL_GetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, &previous) ||
        !SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 1)) return 0;
    opened = csb_v22_gl_session_open(session, width, height, profile, palette);
    if (!SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, previous)) {
        csb_v22_gl_session_close(session);
        return 0;
    }
    if (opened) ((CSB_V22_GLSessionState *)session->state)->shared_context = 1;
    return opened;
}

int csb_v22_gl_session_shared_supported(const CSB_V22_GLSession *session)
{
    const CSB_V22_GLSessionState *state = session
        ? (const CSB_V22_GLSessionState *)session->state : NULL;
    return state && state->shared_context;
}

unsigned int csb_v22_gl_session_draw_shared(
    CSB_V22_GLSession *session, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t palette[16][3],
    const float projection[16], int *out_quads)
{
    CSB_V22_GLSessionState *state = session ? (CSB_V22_GLSessionState *)session->state : NULL;
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    SDL_GLContext context = SDL_GL_GetCurrentContext();
    unsigned int texture = 0;
    uint8_t unused_pixel;
    GLsync consumed, produced = NULL;
    int major = 0, minor = 0;
    const char *version;
    if (!state || !csb_v22_gl_session_shared_supported(session) ||
        !window || !context || !out_quads ||
        !(version = (const char *)glGetString(GL_VERSION)) ||
        sscanf(version, "%d.%d", &major, &minor) != 2 ||
        major < 3 || (major == 3 && minor < 3)) return 0;
    /* SDL has submitted the preceding use of the shared texture. Order
     * producer writes after those reads without a CPU pixel transfer. */
    consumed = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    if (!consumed) return 0;
    glFlush();
    if (!SDL_GL_MakeCurrent(state->window, state->context)) {
        glDeleteSync(consumed);
        return 0;
    }
    if (!glIsSync(consumed)) {
        if (SDL_GL_MakeCurrent(window, context)) glDeleteSync(consumed);
        return 0;
    }
    glWaitSync(consumed, 0, GL_TIMEOUT_IGNORED);
    glDeleteSync(consumed);
    if (state->dynamic_scale.enabled) {
        double ms;
        if (!state->shared_timer_attempted) {
            state->shared_timer_attempted = 1;
            if (!csb_v22_gpu_timer_init(&state->shared_timer)) {
                /* Without a timer, keep the GPU-only presentation path and
                 * use the established fixed 70% scene fallback. */
                csb_v22_dynamic_scale_fallback(&state->dynamic_scale,
                    csb_v22_gl_viewport_set_scene_scale(&state->viewport, 0.70f));
            }
        }
        while (csb_v22_gpu_timer_poll(&state->shared_timer, &ms)) {
            if (!csb_v22_gpu_timer_sample_usable(ms)) {
                csb_v22_gpu_timer_destroy(&state->shared_timer);
                if (csb_v22_gl_viewport_set_scene_scale(&state->viewport, 0.70f))
                    state->dynamic_scale.level = 2;
                state->dynamic_scale.enabled = 0;
                break;
            }
            int level = csb_v22_dynamic_scale_observe(&state->dynamic_scale, ms);
            if (level >= 0) {
                int resized = csb_v22_gl_viewport_set_scene_scale(&state->viewport,
                    csb_v22_dynamic_scale_value(level));
                csb_v22_dynamic_scale_commit(&state->dynamic_scale, level, resized);
                break;
            }
        }
    }
    int timed = state->dynamic_scale.enabled &&
        csb_v22_gpu_timer_begin(&state->shared_timer);
    /* Shared output rejects CPU-only overlays before drawing and never
     * writes the output buffer. Allocate the CPU buffer only on fallback. */
    int drawn = csb_v22_gl_viewport_shared_output(&state->viewport, 1) &&
        csb_v22_gl_viewport_draw(&state->viewport, profile, runtime, palette,
            projection, &unused_pixel, 0, state->width * 4, out_quads);
    if (timed) csb_v22_gpu_timer_end(&state->shared_timer);
    if (drawn) {
        texture = csb_v22_gl_viewport_shared_output(&state->viewport, 0);
        produced = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
        if (produced) glFlush();
        else texture = 0;
    } else {
        (void)csb_v22_gl_viewport_shared_output(&state->viewport, 0);
    }
    if (!SDL_GL_MakeCurrent(window, context)) {
        /* A failed host restore must not strand the shared fence. */
        if (produced && SDL_GL_MakeCurrent(state->window, state->context))
            glDeleteSync(produced);
        (void)SDL_GL_MakeCurrent(window, context);
        return 0;
    }
    if (produced && !glIsSync(produced)) {
        if (SDL_GL_MakeCurrent(state->window, state->context)) {
            glDeleteSync(produced);
            (void)SDL_GL_MakeCurrent(window, context);
        }
        return 0;
    }
    if (produced) {
        glWaitSync(produced, 0, GL_TIMEOUT_IGNORED);
        glDeleteSync(produced);
    }
    return texture;
}

int csb_v22_gl_session_read_shared(CSB_V22_GLSession *session,
    unsigned char *rgba, size_t size)
{
    CSB_V22_GLSessionState *state = session ? (CSB_V22_GLSessionState *)session->state : NULL;
    SDL_Window *window = SDL_GL_GetCurrentWindow();
    SDL_GLContext context = SDL_GL_GetCurrentContext();
    GLint binding, alignment, pack_buffer, row_length, skip_rows, skip_pixels;
    unsigned int texture;
    int ok;
    if (!state || !rgba || size < (size_t)state->width * state->height * 4u ||
        !SDL_GL_MakeCurrent(state->window, state->context)) return 0;
    texture = csb_v22_gl_viewport_shared_output(&state->viewport, 0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &binding);
    glGetIntegerv(GL_PACK_ALIGNMENT, &alignment);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pack_buffer);
    glGetIntegerv(GL_PACK_ROW_LENGTH, &row_length);
    glGetIntegerv(GL_PACK_SKIP_ROWS, &skip_rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS, &skip_pixels);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glBindTexture(GL_TEXTURE_2D, texture);
    /* This is the private producer context. Clear any earlier errors so
     * only the read operation determines capture success. */
    for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; ++i) {}
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    ok = glGetError() == GL_NO_ERROR;
    glBindTexture(GL_TEXTURE_2D, (GLuint)binding);
    glPixelStorei(GL_PACK_ALIGNMENT, alignment);
    glPixelStorei(GL_PACK_ROW_LENGTH, row_length);
    glPixelStorei(GL_PACK_SKIP_ROWS, skip_rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS, skip_pixels);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, (GLuint)pack_buffer);
    if (!restore_context(window, context, state->window)) return 0;
    return ok;
}
