#include "csb_v22_gl_session.h"
#include "csb_v22_dynamic_scale.h"
#include "csb_v22_render_extent.h"

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

typedef struct CSB_V22_GLSessionState {
    SDL_Window *window;
    SDL_GLContext context;
    CSB_V22_GLViewport viewport;
    uint8_t *rgba;
    int width, height;
    CSB_V22_DynamicScale dynamic_scale;
} CSB_V22_GLSessionState;

static int restore_context(SDL_Window *window, SDL_GLContext context,
                           SDL_Window *session_window)
{
    return context ? SDL_GL_MakeCurrent(window, context)
                   : SDL_GL_MakeCurrent(session_window, NULL);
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

int csb_v22_gl_session_open(
    CSB_V22_GLSession *session, int width, int height,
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
    /* Explicit render scale settings always take precedence. Small scenes
     * retain native resolution without timing or allocation overhead. */
    const char *dynamic = getenv("FIRESTAFF_CSB_DYNAMIC_SCALE");
    csb_v22_dynamic_scale_init(&state->dynamic_scale,
        (double)width * height >= 1280.0 * 720.0 &&
        !getenv("FIRESTAFF_CSB_RENDER_SCALE") &&
        (!dynamic || strcmp(dynamic, "0") != 0));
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
        csb_v22_gl_viewport_open(&state->viewport, width, height, profile,
                                  active_palette_rgb6);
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
    if (state->dynamic_scale.enabled) start = SDL_GetTicksNS();
    drawn = csb_v22_gl_viewport_draw(
        &state->viewport, profile, runtime, active_palette_rgb6,
        view_projection, transient ? output_rgba : state->rgba,
        transient ? output_size : row_bytes * (size_t)state->height,
        transient ? output_stride : state->width * 4, &quads);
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
