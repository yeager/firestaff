/*
 * render_sdl_m11.c — M11 Phase A implementation.
 *
 * SDL3 is preferred; SDL2 is a drop-in fallback behind a version check.
 * No platform ifdefs (no __APPLE__, no _WIN32) in this file; the
 * SDL_VERSION_ATLEAST gate selects API shapes, not platforms.
 *
 * The module keeps a single internal state block. All public functions
 * are safe to call in any order — double-init returns an error, calls
 * before init return errors without crashing, shutdown is idempotent.
 */

#include "render_sdl_m11.h"
#include "m11_render_rgba_tiles.h"
#include "csb_v22_half.h"
#include "dm1_modern_lateral_layout.h"
#include "m11_dm1_modern_glide.h"
#include "dm1_modern_stage.h"
#include "m11_rgba_overlay.h"
#include "firestaff_version.h"
#include <stdio.h>

#include <SDL3/SDL.h>
#if SDL_VERSION_ATLEAST(3, 0, 0)
#include "m11_dm1_hdr_display.h"
#include "m11_csb_hdr_display.h"
#include "m11_csb_pq.h"
#include "m11_csb_pq_threads.h"
#include "m11_dm1_pq_gpu.h"
#endif

#if !SDL_VERSION_ATLEAST(3, 0, 0)
/* Fall back to SDL2 header if someone pointed us at an SDL2 install via
   a pkg-config that emitted -I.../SDL2. */
#include <SDL.h>
#endif

#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#include "vga_palette_pc34_compat.h"
#include "dm1v2/dm1_v2_filters.h"
#include "color_presets_m11.h"
#include "dm2_v1_boot.h"
#include "dm2_v1_viewport_renderer.h"
#if defined(FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE)
#include "dm2_v2_gpu_live_preview.h"
#include "dm2_v2_gpu_frame_owner.h"
#include "dm2_v2_live_scene.h"
#include "dm2_v2_live_wall_batch.h"
#include "dm2_v2_scene_embedded.h"
#include "dm2_v2_wall_panel_embedded.h"
#include "dm2_v2_creature_embedded.h"
#include "dm2_v2_door_panel_embedded.h"
#include "dm2_v2_gpu_live_creatures.h"
#include "dm2_v2_live_door_batch.h"
#endif

/* When the logical resolution is larger than this, fall back to a
 * bounded line count for the pixel-grid overlay. */
#define M11_PIXEL_GRID_MAX_LINES 4096

#if SDL_VERSION_ATLEAST(3, 0, 0)
#define M11_SDL_MAJOR 3
#else
#define M11_SDL_MAJOR 2
#endif

/* ---------------- Internal state ---------------- */

typedef struct {
    int initialised;
    int windowW;       /* logical window size (for mouse coordinate mapping) */
    int windowH;
    int renderW;       /* pixel-level render output size (for destRect computation) */
    int renderH;
    int scaleMode;
    int displayAspectMode;
    int presentationFillWindow;
    int presentationFitWindow;
    int presentationFitAspect;
    int paletteLevel;
    int windowMode;
    int integerScaling;
    int scaleFilter;
    int engineFilter; /* FSR 1 or Real-ESRGAN. scaleFilter is linear then. */
    int vsync;
    int globalBrightness;
    int sideDim;  /* Percent of light taken from the next side pictures. */
    int pageFade; /* Percent of black over the next page. */
    int backendPreference;
    int quitRequested;
    int contentW;
    int contentH;
    int textureW;
    int textureH;
    int presentedW;
    int presentedH;

    SDL_Window*   window;
    SDL_Renderer* renderer;
    SDL_Texture*  texture;
    SDL_Texture *shared_hud, *shared_view, *shared_page;
    int shared_page_w, shared_page_h;
    unsigned int shared_name;
    M11_SharedCapture shared_capture;
    void *shared_context;
    const void *csb_hdr_capture_pixels;
    int csb_hdr_capture_half;
    const unsigned char *csb_hdr_capture_page;
    unsigned char *csb_hdr_page_copy;
    size_t csb_hdr_page_capacity;
    uint16_t *csb_pq_pixels;
    size_t csb_pq_capacity;
    int csb_hdr_capture_w, csb_hdr_capture_h, csb_hdr_capture_x, csb_hdr_capture_y;
    SDL_Texture*  nextViewportTexture;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    M11_PQDisplay pq;
    int pqDeferredSide;
#endif
    SDL_Texture *dm1HdrTexture;
    int dm1HdrWidth,dm1HdrHeight;
    uint16_t *dm1HdrPixels;
    size_t dm1HdrCapacity;
    int dm1HdrFailedScale;
    Dm1ModernHdrPlane dm1HdrScene,dm1HdrSide;
    SDL_Texture *dm1HdrSideTexture;
    int dm1HdrSideUploaded,dm1HdrSidePending,dm1HdrSideFailed;
    uint64_t dm1HdrSideRevision;
    const unsigned char *dm1HdrCanvas;
    int dm1HdrEnabled,dm1HdrBrightness;
    float dm1HdrHeadroom;
    SDL_Texture*  dm1LateralTexture;
    unsigned char *dm1LateralPixels;
    size_t dm1LateralCapacity;
    int dm1LateralW,dm1LateralH,dm1LateralCenterX,dm1LateralCenterW;
    int dm1LateralPending;
    M11_Dm1LateralTarget dm1LateralTarget;
    int dm1LateralUploadValid,dm1LateralBrightness;
    uint64_t dm1LateralRevision;
    /* A glide of DM1 Modern: the page and the side picture of the square the
     * party left. `Shown` and `Fresh` say that the current textures hold
     * those of the square it is in. */
    SDL_Texture *dm1GlidePage,*dm1GlideSide;
    SDL_Texture *dm1GlideThings[2]; /* cut out of the old and new side picture */
    int dm1GlideThingsW[2],dm1GlideThingsH[2];
    int dm1GlidePageW,dm1GlidePageH,dm1GlideScale,dm1GlideSideW,dm1GlideSideH;
    int dm1GlideWanted,dm1GlideArmed,dm1GlideShown,dm1GlideQueued,dm1GlideFresh,dm1GlideOldSide;
    const M11_Dm1GlideMesh *dm1GlideMesh;
    SDL_Vertex *dm1GlideVertices;
    int *dm1GlideIndices;
    int dm1GlideCapacity;
    SDL_Rect      nextViewportRect;
#if defined(FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE)
    DM2_V2_GPUFrameOwner dm2PreviewOwner;
    DM2_V2_LiveWallBatchCache dm2WallCache;
    DM2_V2_GPULiveCreatures *dm2CreatureCache;
    DM2_V2_GPUCreature dm2DoorVolume;
    DM2_V2_GPUDoorPanel dm2DoorPanel;
    int dm2PreviewOwnerTried;
    int dm2PreviewReported;
#endif
    SDL_Texture*  retiredTextures[8];
    int retiredTextureCount;

    unsigned char  framebuffer[M11_FB_BYTES];
    unsigned char* presentBuffer;
    size_t presentCapacity;
    unsigned char* pendingRGBA;
    size_t pendingCapacity;
    int pendingW, pendingH;

    /* DM1 V2.0 filter chain (V2-only; V1 launch path leaves these zero). */
    int v2_crt_enabled;
    int v2_crt_strength;
    int v2_palette_enabled;
    int v2_palette_gamma100;
    int v2_palette_brightness;
    int v2_palette_contrast;
    int v2_dither_enabled;
    int v2_palette_interp_enabled;
    int v2_palette_interp_strength;  /* 0..100 */
    int v2_sharpen_enabled;
    int v2_sharpen_strength;
    int v2_palette_lut_built;
    unsigned char v2_palette_corrected[M11_PALETTE_LEVELS][16][3];

    /* DM2 SkWinCore::INIT installs a 256-colour IRGB table before title,
     * menu and HUD rendering.  This mode consumes raw 8-bit GDAT indices. */
    int indexed_palette_rgb6_active;
    unsigned char indexed_palette_rgb6[256][3];
    unsigned char indexed_palette_rgb8[256][3];

    /* V2.0 visual extras (Firestaff-only, no ReDMCSB analogue). */
    int v2_phosphor_enabled;
    int v2_phosphor_decay;          /* 0..100 percent of previous frame */
    int v2_color_preset;            /* 0..M11_COLOR_PRESET_COUNT-1 */
    int v2_pixel_grid_enabled;
    int v2_pixel_grid_intensity;    /* 0..100 percent darken */
    int v2_motion_blur_enabled;
    int v2_motion_blur_strength;    /* 0..100 percent of previous frame */
    int v2_movement_active;
    int v2_presentation_active;
    int modern_presentation_active;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_Texture *csb_hdr_view;
    int csb_hdr_w, csb_hdr_h;
    SDL_PixelFormat csb_hdr_format;
#endif
    int dm1_modern_canvas_fit;

    /* DM1 V2 Phase 5 smooth movement camera offset (pixels in 320x200 logical space).
     * These are the presentation-layer interpolation deltas produced by
     * dm1_v2_camera_controller_pc34 after a source-locked movement tick.
     * Source-lock anchors: ReDMCSB DUNGEON.C:1371-1391 direction-step tables
     * update map coordinates; ReDMCSB DUNVIEW.C:8606-8612 draw the viewport
     * from G0306/G0307/G0308 logical state without any presentation offset.
     * The offset is purely a V2 presentation layer — V1 cooldowns, collision,
     * sensors, creature timing, and redraw cadence are unchanged. */
    int camera_offset_x;  /* sub-pixel pixel offset for movement interpolation */
    int camera_offset_y;
    int16_t camera_interpolated_dir;  /* interpolated facing dir during turn */

    unsigned char* previousFrameBuffer;  /* prev RGBA frame at logical size */
    int previousFrameW;
    int previousFrameH;
} M11_RenderState;

static M11_RenderState g_state = {0};
static int g_present_timing_enabled = 0;
static M11_RenderPresentTiming g_last_present_timing = {0};
static unsigned char *g_epx_present_buffer = NULL;
static int g_epx_present_w = 0;
static int g_epx_present_h = 0;
static unsigned char *g_epx_second_present_buffer = NULL;
static int g_epx_second_present_w = 0;
static int g_epx_second_present_h = 0;
static Uint64 m11_present_timing_now(void) {
    return g_present_timing_enabled ? SDL_GetPerformanceCounter() : 0;
}

static double m11_present_timing_elapsed_ms(Uint64 start) {
    Uint64 frequency;
    if (!g_present_timing_enabled || start == 0) return 0.0;
    frequency = SDL_GetPerformanceFrequency();
    if (frequency == 0) return 0.0;
    return (double)(SDL_GetPerformanceCounter() - start) * 1000.0 /
           (double)frequency;
}

void M11_Render_SetPresentTimingEnabled(int enabled) {
    g_present_timing_enabled = enabled ? 1 : 0;
    memset(&g_last_present_timing, 0, sizeof(g_last_present_timing));
}

int M11_Render_GetLastPresentTiming(M11_RenderPresentTiming* outTiming) {
    if (!outTiming || !g_last_present_timing.valid) return 0;
    *outTiming = g_last_present_timing;
    return 1;
}

static const unsigned char *m11_palette_rgb_for_pixel(unsigned char raw,
                                                       int *out_level)
{
    unsigned char index;
    int level;

    if (g_state.indexed_palette_rgb6_active) {
        if (out_level) *out_level = 0;
        return g_state.indexed_palette_rgb8[raw];
    }
    index = raw & M11_FB_INDEX_MASK;
    level = (raw & M11_FB_LEVEL_MASK) >> M11_FB_LEVEL_SHIFT;
    if (level == 0) level = g_state.paletteLevel;
    if (level >= M11_PALETTE_LEVELS) level = M11_PALETTE_LEVELS - 1;
    if (out_level) *out_level = level;
    return (g_state.v2_palette_enabled && g_state.v2_palette_lut_built)
        ? g_state.v2_palette_corrected[level][index]
        : G9010_auc_VgaPaletteAll_Compat[level][index];
}

/* ---------------- Helpers ---------------- */

static void m11_free_present_buffer(void) {
    free(g_state.pendingRGBA);
    g_state.pendingRGBA = NULL;
    if (g_state.presentBuffer) {
        free(g_state.presentBuffer);
        g_state.presentBuffer = NULL;
    }
    if (g_state.previousFrameBuffer) {
        free(g_state.previousFrameBuffer);
        g_state.previousFrameBuffer = NULL;
    }
    g_state.previousFrameW = 0;
    g_state.previousFrameH = 0;
    if (g_epx_present_buffer) {
        free(g_epx_present_buffer);
        g_epx_present_buffer = NULL;
    }
    if (g_epx_second_present_buffer) {
        free(g_epx_second_present_buffer);
        g_epx_second_present_buffer = NULL;
    }
    g_epx_present_w = 0;
    g_epx_present_h = 0;
    g_epx_second_present_w = 0;
    g_epx_second_present_h = 0;
}

/* Ensure previousFrameBuffer matches the requested size.  On size
 * change, the buffer is reallocated and zeroed so the first blend pass
 * does not pull in stale pixels.  Returns 0 on success, -1 on alloc
 * failure (the caller should treat that as "skip the effect"). */
static int m11_ensure_prev_frame_buffer(int w, int h) {
    size_t bytes;
    unsigned char* nb;
    if (w <= 0 || h <= 0) {
        return -1;
    }
    if (g_state.previousFrameBuffer
            && g_state.previousFrameW == w
            && g_state.previousFrameH == h) {
        return 0;
    }
    bytes = (size_t)w * (size_t)h * 4U;
    nb = (unsigned char*)realloc(g_state.previousFrameBuffer, bytes);
    if (!nb) {
        return -1;
    }
    g_state.previousFrameBuffer = nb;
    memset(g_state.previousFrameBuffer, 0, bytes);
    g_state.previousFrameW = w;
    g_state.previousFrameH = h;
    return 0;
}

static void m11_retire_texture(SDL_Texture* texture) {
    if (!texture) {
        return;
    }
    if (g_state.retiredTextureCount < (int)(sizeof(g_state.retiredTextures) /
                                            sizeof(g_state.retiredTextures[0]))) {
        g_state.retiredTextures[g_state.retiredTextureCount++] = texture;
        return;
    }
    SDL_DestroyTexture(texture);
}

static void m11_discard_presentation_texture(void) {
    if (g_state.texture) {
        m11_retire_texture(g_state.texture);
        g_state.texture = NULL;
    }
    g_state.textureW = 0;
    g_state.textureH = 0;
}

static int m11_min_texture_w(void) { return 480; }
static int m11_min_texture_h(void) { return 270; }

static int m11_validate_scale(int mode) {
    return (mode >= M11_SCALE_1X && mode <= M11_SCALE_STRETCH) ? 1 : 0;
}

static int m11_validate_window_mode(int mode) {
    return mode == M11_WINDOW_MODE_WINDOWED ||
           mode == M11_WINDOW_MODE_MAXIMIZED ||
           mode == M11_WINDOW_MODE_FULLSCREEN;
}

static int m11_validate_display_aspect(int mode) {
    return mode >= M11_DISPLAY_ASPECT_4_3 && mode <= M11_DISPLAY_ASPECT_21_9;
}

static int m11_window_mode_from_sdl_window(void) {
    Uint32 flags;
    if (!g_state.window) {
        return g_state.windowMode;
    }
    flags = SDL_GetWindowFlags(g_state.window);
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if ((flags & SDL_WINDOW_FULLSCREEN) != 0U) {
        return M11_WINDOW_MODE_FULLSCREEN;
    }
#else
    if ((flags & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP)) != 0U) {
        return M11_WINDOW_MODE_FULLSCREEN;
    }
#endif
    if ((flags & SDL_WINDOW_MAXIMIZED) != 0U) {
        return M11_WINDOW_MODE_MAXIMIZED;
    }
    return M11_WINDOW_MODE_WINDOWED;
}

static int m11_validate_binary_setting(int mode) {
    return mode == 0 || mode == 1;
}

static void m11_apply_texture_scale_filter(SDL_Texture* texture) {
    if (!texture) {
        return;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_SetTextureScaleMode(texture,
                            g_state.scaleFilter == M11_SCALE_FILTER_LINEAR
                                ? SDL_SCALEMODE_LINEAR
                                : SDL_SCALEMODE_NEAREST);
#else
    SDL_SetTextureScaleMode(texture,
                            g_state.scaleFilter == M11_SCALE_FILTER_LINEAR
                                ? SDL_ScaleModeLinear
                                : SDL_ScaleModeNearest);
#endif
}

static int m11_reserve_rgba(unsigned char** buffer, size_t* capacity,
                            int width, int height) {
    if (width <= 0 || height <= 0 || width > INT_MAX / 4 ||
        (size_t)height > SIZE_MAX / 4u / (size_t)width) {
        return 0;
    }
    size_t bytes = (size_t)width * (size_t)height * 4u;
    if (*capacity < bytes) {
        unsigned char* resized = (unsigned char*)realloc(*buffer, bytes);
        if (!resized) {
            return 0;
        }
        *buffer = resized;
        *capacity = bytes;
    }
    return 1;
}

static int m11_recreate_texture_if_needed(int logicalWidth,
                                          int logicalHeight) {
    SDL_Texture* texture;
    g_state.pendingW = g_state.pendingH = 0;
    g_state.dm1GlideShown = 0;
    /* A small acquired frame can replace a larger presented frame while
     * the SDL texture stays large. Check the CPU allocation independently. */
    if (!m11_reserve_rgba(&g_state.presentBuffer, &g_state.presentCapacity,
                          logicalWidth, logicalHeight)) {
        return M11_RENDER_ERR_TEXTURE;
    }
    if (g_state.texture &&
        g_state.textureW >= logicalWidth &&
        g_state.textureH >= logicalHeight) {
        return M11_RENDER_OK;
    }
    if (logicalWidth < m11_min_texture_w()) {
        logicalWidth = m11_min_texture_w();
    }
    if (logicalHeight < m11_min_texture_h()) {
        logicalHeight = m11_min_texture_h();
    }
    if (g_state.texture) {
        m11_retire_texture(g_state.texture);
        g_state.texture = NULL;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    texture = SDL_CreateTexture(
        g_state.renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        logicalWidth,
        logicalHeight);
#else
    texture = SDL_CreateTexture(
        g_state.renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        logicalWidth,
        logicalHeight);
#endif
    if (!texture) {
        return M11_RENDER_ERR_TEXTURE;
    }
    m11_apply_texture_scale_filter(texture);
    g_state.texture = texture;
    g_state.textureW = logicalWidth;
    g_state.textureH = logicalHeight;
    return M11_RENDER_OK;
}

int M11_Render_ComputePresentationRect(int windowW,
                                       int windowH,
                                       int contentW,
                                       int contentH,
                                       int scaleMode,
                                       int integerScaling,
                                       int displayAspectMode,
                                       int* outX,
                                       int* outY,
                                       int* outW,
                                       int* outH) {
    int x = 0;
    int y = 0;
    int w = windowW;
    int h = windowH;
    int ratioW, ratioH;
    if (displayAspectMode == M11_DISPLAY_ASPECT_CONTENT) {
        ratioW = contentW;
        ratioH = contentH;
    } else if (displayAspectMode == M11_DISPLAY_ASPECT_4_3) {
        ratioW = 4;
        ratioH = 3;
    } else if (displayAspectMode == M11_DISPLAY_ASPECT_16_9) {
        ratioW = 16;
        ratioH = 9;
    } else if (displayAspectMode == M11_DISPLAY_ASPECT_16_10) {
        ratioW = 16;
        ratioH = 10;
    } else if (displayAspectMode == M11_DISPLAY_ASPECT_21_9) {
        ratioW = 21;
        ratioH = 9;
    } else {
        ratioW = 32;
        ratioH = 9;
    }

    if (contentW <= 0 || contentH <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (!m11_validate_scale(scaleMode) || !m11_validate_display_aspect(displayAspectMode)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }

    if (windowW <= 0 || windowH <= 0) {
        w = M11_FB_WIDTH;
        h = M11_FB_HEIGHT;
    } else {
        switch (scaleMode) {
            case M11_SCALE_1X:
            case M11_SCALE_2X:
            case M11_SCALE_3X:
            case M11_SCALE_4X: {
                int factor = scaleMode + 1;
                w = contentW * factor;
                h = contentH * factor;
                break;
            }
            case M11_SCALE_FIT: {
                int fitW = windowW;
                int fitH = (fitW * ratioH) / ratioW;
                if (fitH > windowH) {
                    fitH = windowH;
                    fitW = (fitH * ratioW) / ratioH;
                }
                if (integerScaling && (contentW * ratioH) == (contentH * ratioW)) {
                    int factorW = windowW / contentW;
                    int factorH = windowH / contentH;
                    int factor = factorW < factorH ? factorW : factorH;
                    if (factor >= 1) {
                        fitW = contentW * factor;
                        fitH = contentH * factor;
                    }
                }
                if (fitW < 1) fitW = 1;
                if (fitH < 1) fitH = 1;
                w = fitW;
                h = fitH;
                break;
            }
            case M11_SCALE_STRETCH:
            default:
                w = windowW;
                h = (w * ratioH) / ratioW;
                if (h > windowH) {
                    h = windowH;
                    w = (h * ratioW) / ratioH;
                }
                break;
        }
    }

    x = (windowW - w) / 2;
    y = (windowH - h) / 2;
    if (outX) *outX = x;
    if (outY) *outY = y;
    if (outW) *outW = w;
    if (outH) *outH = h;
    return M11_RENDER_OK;
}

int M11_Render_ComputeDrawablePresentationRect(int windowW,
                                                int windowH,
                                                int drawableW,
                                                int drawableH,
                                                int contentW,
                                                int contentH,
                                                int scaleMode,
                                                int integerScaling,
                                                int displayAspectMode,
                                                int* outX,
                                                int* outY,
                                                int* outW,
                                                int* outH) {
    int logicalX = 0;
    int logicalY = 0;
    int logicalW = 0;
    int logicalH = 0;
    int drawableX;
    int drawableY;
    int drawableRight;
    int drawableBottom;

    if (drawableW <= 0) drawableW = windowW;
    if (drawableH <= 0) drawableH = windowH;
    if (windowW <= 0) windowW = drawableW;
    if (windowH <= 0) windowH = drawableH;

    /* A normal FIT rectangle is scale-invariant. Integer FIT is not: on a
     * Retina drawable it may select a factor twice as large as the logical
     * SDL mouse surface. Choose that factor in logical coordinates, then
     * scale its two edges to pixels. This makes the rendered image and the
     * input hit rectangle identical rather than merely similar. */
    if (!integerScaling) {
        return M11_Render_ComputePresentationRect(drawableW, drawableH,
                                                  contentW, contentH,
                                                  scaleMode, 0,
                                                  displayAspectMode,
                                                  outX, outY, outW, outH);
    }
    if (M11_Render_ComputePresentationRect(windowW, windowH,
                                           contentW, contentH,
                                           scaleMode, integerScaling,
                                           displayAspectMode,
                                           &logicalX, &logicalY,
                                           &logicalW, &logicalH) != M11_RENDER_OK ||
        windowW <= 0 || windowH <= 0 || drawableW <= 0 || drawableH <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    drawableX = (logicalX * drawableW) / windowW;
    drawableY = (logicalY * drawableH) / windowH;
    drawableRight = ((logicalX + logicalW) * drawableW) / windowW;
    drawableBottom = ((logicalY + logicalH) * drawableH) / windowH;
    if (outX) *outX = drawableX;
    if (outY) *outY = drawableY;
    if (outW) *outW = drawableRight - drawableX;
    if (outH) *outH = drawableBottom - drawableY;
    return M11_RENDER_OK;
}

int M11_Render_MapPointToDrawableFramebuffer(int windowX,
                                              int windowY,
                                              int windowW,
                                              int windowH,
                                              int drawableW,
                                              int drawableH,
                                              int contentW,
                                              int contentH,
                                              int scaleMode,
                                              int integerScaling,
                                              int displayAspectMode,
                                              int* outFbX,
                                              int* outFbY) {
    int drawableX;
    int drawableY;
    int rectX;
    int rectY;
    int rectW;
    int rectH;
    int localX;
    int localY;

    if (!outFbX || !outFbY || windowW <= 0 || windowH <= 0 ||
        drawableW <= 0 || drawableH <= 0 || contentW <= 0 || contentH <= 0 ||
        windowX < 0 || windowY < 0 || windowX >= windowW || windowY >= windowH) {
        return 0;
    }

    /* SDL mouse positions and SDL_GetWindowSize are in window coordinates,
     * while SDL_RenderTexture's destination rectangle is in drawable pixels.
     * Convert each axis independently: mixed-density displays and fractional
     * desktop scaling need not have equal X/Y ratios.  Use a 64-bit product so
     * large desktop sizes cannot overflow before division. */
    drawableX = (int)(((int64_t)windowX * drawableW) / windowW);
    drawableY = (int)(((int64_t)windowY * drawableH) / windowH);

    if (M11_Render_ComputeDrawablePresentationRect(
            windowW, windowH, drawableW, drawableH,
            contentW, contentH, scaleMode, integerScaling, displayAspectMode,
            &rectX, &rectY, &rectW, &rectH) != M11_RENDER_OK ||
        rectW <= 0 || rectH <= 0) {
        return 0;
    }
    /* Reject both letterbox bars and the clipped part of fixed-scale content
     * when its drawable rectangle is larger than the host window. */
    if (drawableX < rectX || drawableY < rectY ||
        drawableX >= rectX + rectW || drawableY >= rectY + rectH) {
        return 0;
    }
    localX = drawableX - rectX;
    localY = drawableY - rectY;
    *outFbX = (int)(((int64_t)localX * contentW) / rectW);
    *outFbY = (int)(((int64_t)localY * contentH) / rectH);
    if (*outFbX < 0) *outFbX = 0;
    if (*outFbY < 0) *outFbY = 0;
    if (*outFbX >= contentW) *outFbX = contentW - 1;
    if (*outFbY >= contentH) *outFbY = contentH - 1;
    return 1;
}

int M11_Render_ResolveSdl3ResizeEvent(int eventW,
                                      int eventH,
                                      int liveWindowW,
                                      int liveWindowH,
                                      int liveRenderW,
                                      int liveRenderH,
                                      int* outWindowW,
                                      int* outWindowH,
                                      int* outRenderW,
                                      int* outRenderH) {
    int eventMatchesLiveWindow;
    int eventMatchesLiveRender;
    if (eventW <= 0 || eventH <= 0 ||
        !outWindowW || !outWindowH || !outRenderW || !outRenderH) {
        return M11_RENDER_ERR_INVALID_ARG;
    }

    eventMatchesLiveWindow =
        liveWindowW > 0 && liveWindowH > 0 &&
        eventW == liveWindowW && eventH == liveWindowH;
    eventMatchesLiveRender =
        liveWindowW > 0 && liveWindowH > 0 &&
        liveRenderW > 0 && liveRenderH > 0 &&
        eventW == liveRenderW && eventH == liveRenderH;

    if (eventMatchesLiveWindow || eventMatchesLiveRender) {
        *outWindowW = liveWindowW;
        *outWindowH = liveWindowH;
        *outRenderW = liveRenderW > 0 ? liveRenderW : liveWindowW;
        *outRenderH = liveRenderH > 0 ? liveRenderH : liveWindowH;
    } else {
        *outWindowW = eventW;
        *outWindowH = eventH;
        *outRenderW = eventW;
        *outRenderH = eventH;
    }
    return M11_RENDER_OK;
}

int M11_Render_ResolveSdl3LiveDimensions(int liveWindowW,
                                         int liveWindowH,
                                         int liveRenderW,
                                         int liveRenderH,
                                         int* outWindowW,
                                         int* outWindowH,
                                         int* outRenderW,
                                         int* outRenderH) {
    if (liveWindowW <= 0 || liveWindowH <= 0 ||
        liveRenderW <= 0 || liveRenderH <= 0 ||
        !outWindowW || !outWindowH || !outRenderW || !outRenderH) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    *outWindowW = liveWindowW;
    *outWindowH = liveWindowH;
    *outRenderW = liveRenderW;
    *outRenderH = liveRenderH;
    return M11_RENDER_OK;
}

/* Keep the presentation transform on the same current logical/drawable pair
 * used by pointer mapping. SDL3 can change these values before its resize
 * event is delivered (notably on macOS window maximize/restore). Dummy video
 * deliberately stays cache-backed for deterministic resize probes. */
static int m11_refresh_presentation_dimensions(int* outWindowW,
                                               int* outWindowH,
                                               int* outRenderW,
                                               int* outRenderH) {
    int ww = g_state.windowW;
    int wh = g_state.windowH;
    int rw = g_state.renderW > 0 ? g_state.renderW : ww;
    int rh = g_state.renderH > 0 ? g_state.renderH : wh;

    if (!outWindowW || !outWindowH || !outRenderW || !outRenderH) return 0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (g_state.window) {
        const char* driver = SDL_GetCurrentVideoDriver();
        if (!driver) return 0;
        if (strcmp(driver, "dummy") != 0) {
            int liveWindowW = 0;
            int liveWindowH = 0;
            int liveRenderW = 0;
            int liveRenderH = 0;
            if (!SDL_GetWindowSize(g_state.window, &liveWindowW, &liveWindowH) ||
                !SDL_GetRenderOutputSize(g_state.renderer,
                                         &liveRenderW, &liveRenderH) ||
                M11_Render_ResolveSdl3LiveDimensions(
                    liveWindowW, liveWindowH, liveRenderW, liveRenderH,
                    &ww, &wh, &rw, &rh) != M11_RENDER_OK) {
                return 0;
            }
        }
    }
#endif
    if (ww <= 0 || wh <= 0 || rw <= 0 || rh <= 0) return 0;
    *outWindowW = ww;
    *outWindowH = wh;
    *outRenderW = rw;
    *outRenderH = rh;
    return 1;
}

void M11_Render_SetPresentationFitAspect(int enabled)
{
    g_state.presentationFitAspect = enabled ? 1 : 0;
}

void M11_Render_SetDm1ModernCanvasFit(int enabled)
{
    g_state.dm1HdrCanvas=NULL;
    g_state.dm1_modern_canvas_fit = enabled ? 1 : 0;
}

void M11_Render_ResolvePresentationPolicy(int modern, int selectedAspect,
                                        int selectedScale, int integerScaling,
                                        int *aspect, int *scale, int *integer)
{
    /* Fit the authored canvas without stretching the HUD. The separate
     * Modern side pass fills the available width when it can be verified. */
    if (modern && (selectedAspect == M11_DISPLAY_ASPECT_32_9 ||
                   selectedAspect == M11_DISPLAY_ASPECT_21_9)) {
        selectedAspect = M11_DISPLAY_ASPECT_CONTENT;
        selectedScale = M11_SCALE_FIT;
        integerScaling = 0;
    }
    if (aspect) *aspect = selectedAspect;
    if (scale) *scale = selectedScale;
    if (integer) *integer = integerScaling;
}

int M11_Render_ComputeActivePresentationRect(
    int windowW, int windowH, int drawableW, int drawableH,
    int contentW, int contentH, int *x, int *y, int *w, int *h)
{
    int aspect, scale, integer;
    if (g_state.presentationFillWindow)
        return M11_Render_ComputeFillWindowPresentationRect(
            drawableW, drawableH, x, y, w, h);
    M11_Render_ResolvePresentationPolicy(g_state.dm1_modern_canvas_fit,
        g_state.displayAspectMode, g_state.scaleMode, g_state.integerScaling,
        &aspect, &scale, &integer);
    if (g_state.presentationFitAspect) {
        scale = M11_SCALE_FIT;
        integer = 0;
    }
    if (g_state.presentationFitWindow) {
        aspect = M11_DISPLAY_ASPECT_CONTENT;
        scale = M11_SCALE_FIT;
        integer = 0;
    }
    return M11_Render_ComputeDrawablePresentationRect(
        windowW, windowH, drawableW, drawableH, contentW, contentH,
        scale, integer, aspect, x, y, w, h);
}

static void m11_compute_present_rect(int* outX, int* outY, int* outW, int* outH)
{
    int contentW = g_state.contentW > 0 ? g_state.contentW : M11_FB_WIDTH;
    int contentH = g_state.contentH > 0 ? g_state.contentH : M11_FB_HEIGHT;
    int windowW = g_state.windowW, windowH = g_state.windowH;
    int rw = g_state.renderW > 0 ? g_state.renderW : windowW;
    int rh = g_state.renderH > 0 ? g_state.renderH : windowH;
    (void)m11_refresh_presentation_dimensions(&windowW, &windowH, &rw, &rh);
    (void)M11_Render_ComputeActivePresentationRect(
        windowW, windowH, rw, rh, contentW, contentH, outX, outY, outW, outH);
}

static int m11_apply_window_mode(int windowMode) {
    if (!g_state.window) {
        return M11_RENDER_ERR_WINDOW;
    }
    if (!m11_validate_window_mode(windowMode)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (!SDL_SetWindowFullscreen(g_state.window,
                                 windowMode == M11_WINDOW_MODE_FULLSCREEN)) {
        return M11_RENDER_ERR_WINDOW;
    }
    if (windowMode == M11_WINDOW_MODE_MAXIMIZED) {
        SDL_MaximizeWindow(g_state.window);
    } else if (windowMode == M11_WINDOW_MODE_WINDOWED) {
        SDL_RestoreWindow(g_state.window);
    }
#else
    if (SDL_SetWindowFullscreen(g_state.window,
                                windowMode == M11_WINDOW_MODE_FULLSCREEN
                                    ? SDL_WINDOW_FULLSCREEN_DESKTOP
                                    : 0) != 0) {
        return M11_RENDER_ERR_WINDOW;
    }
    if (windowMode == M11_WINDOW_MODE_MAXIMIZED) {
        SDL_MaximizeWindow(g_state.window);
    } else if (windowMode == M11_WINDOW_MODE_WINDOWED) {
        SDL_RestoreWindow(g_state.window);
    }
#endif
    g_state.windowMode = windowMode;
    return M11_RENDER_OK;
}

/* Build the 32-bit RGBA presentation pixels from the framebuffer.
 *
 * Each source byte encodes both a 4-bit VGA palette colour index
 * (bits 0-3) and a per-pixel palette brightness level (bits 4-7).
 * This matches the original game's approach of using VGA DAC
 * register switching for depth-based dimming: the same colour
 * index produces different RGB values at different brightness
 * levels.
 *
 * When no per-pixel level is encoded (upper bits zero), the global
 * paletteLevel acts as a fallback, preserving backward compatibility
 * with code that writes bare 4-bit indices.
 *
 * Pixel format: SDL_PIXELFORMAT_RGBA32 — R, G, B, A in memory order. */
static void m11_framebuffer_to_rgba(const unsigned char* src,
                                    int logicalWidth,
                                    int logicalHeight) {
    unsigned char* dst = g_state.presentBuffer;
    const int globalLevel = g_state.paletteLevel;
    const int useV2Palette = (g_state.v2_palette_enabled && g_state.v2_palette_lut_built);
    int pixelCount;
    if (!dst) {
        return;
    }
    pixelCount = logicalWidth * logicalHeight;
    for (int i = 0; i < pixelCount; ++i) {
        unsigned char raw = src[i];
        int level = globalLevel;
        const unsigned char* rgb;
        (void)useV2Palette;
        rgb = m11_palette_rgb_for_pixel(raw, &level);
        dst[i * 4 + 0] = rgb[0];
        dst[i * 4 + 1] = rgb[1];
        dst[i * 4 + 2] = rgb[2];
        dst[i * 4 + 3] = 0xFF;
    }
}

static void m11_framebuffer_to_rgba_scaled(const unsigned char* src,
                                           int logicalWidth,
                                           int logicalHeight,
                                           int scale) {
    unsigned char* dst = g_state.presentBuffer;
    const int globalLevel = g_state.paletteLevel;
    const int useV2Palette = (g_state.v2_palette_enabled && g_state.v2_palette_lut_built);
    int outW;
    int y;
    if (!dst || !src || logicalWidth <= 0 || logicalHeight <= 0 || scale <= 1) {
        return;
    }
    outW = logicalWidth * scale;
    for (y = 0; y < logicalHeight; ++y) {
        int x;
        for (x = 0; x < logicalWidth; ++x) {
            unsigned char raw = src[y * logicalWidth + x];
            int level = globalLevel;
            const unsigned char* rgb;
            int sy;
            (void)useV2Palette;
            rgb = m11_palette_rgb_for_pixel(raw, &level);
            for (sy = 0; sy < scale; ++sy) {
                int sx;
                unsigned char* row = dst + ((y * scale + sy) * outW + x * scale) * 4;
                for (sx = 0; sx < scale; ++sx) {
                    unsigned char* px = row + sx * 4;
                    px[0] = rgb[0];
                    px[1] = rgb[1];
                    px[2] = rgb[2];
                    px[3] = 0xFF;
                }
            }
        }
    }
}

static void m11_framebuffer_to_rgba_resampled(const unsigned char* src,
                                              int logicalWidth,
                                              int logicalHeight,
                                              int targetWidth,
                                              int targetHeight) {
    unsigned char* dst = g_state.presentBuffer;
    const int globalLevel = g_state.paletteLevel;
    const int useV2Palette = (g_state.v2_palette_enabled && g_state.v2_palette_lut_built);
    int xAdvance;
    int xRemainder;
    int yAdvance;
    int yRemainder;
    int srcY = 0;
    int previousSrcY = -1;
    int yError = 0;
    unsigned char rgbaLut[256][4];
    int lutIndex;
    int y;
    if (!dst || !src ||
        logicalWidth <= 0 || logicalHeight <= 0 ||
        targetWidth <= 0 || targetHeight <= 0) {
        return;
    }
    xAdvance = logicalWidth / targetWidth;
    xRemainder = logicalWidth % targetWidth;
    yAdvance = logicalHeight / targetHeight;
    yRemainder = logicalHeight % targetHeight;
    for (lutIndex = 0; lutIndex < 256; ++lutIndex) {
        int level = globalLevel;
        const unsigned char* rgb;
        (void)useV2Palette;
        rgb = m11_palette_rgb_for_pixel((unsigned char)lutIndex, &level);
        rgbaLut[lutIndex][0] = rgb[0];
        rgbaLut[lutIndex][1] = rgb[1];
        rgbaLut[lutIndex][2] = rgb[2];
        rgbaLut[lutIndex][3] = 0xffu;
    }
    for (y = 0; y < targetHeight; ++y) {
        const unsigned char* srcRow = src + (size_t)srcY * (size_t)logicalWidth;
        unsigned char* dstRow = dst + (size_t)y * (size_t)targetWidth * 4u;
        int srcX = 0;
        int xError = 0;
        int x;
        /* Nearest upscaling repeats source rows. Reuse the completed RGBA
         * row within this call; the palette and sampling stay identical.
         * Advance the vertical remainder below on copied rows as well. */
        if (srcY == previousSrcY) {
            memcpy(dstRow, dstRow - (size_t)targetWidth * 4u,
                   (size_t)targetWidth * 4u);
        } else for (x = 0; x < targetWidth; ++x) {
            unsigned char raw = srcRow[srcX];
            unsigned char* px = dstRow + (size_t)x * 4u;
            memcpy(px, rgbaLut[raw], 4u);
            srcX += xAdvance;
            xError += xRemainder;
            if (xError >= targetWidth) {
                ++srcX;
                xError -= targetWidth;
            }
        }
        previousSrcY = srcY;
        srcY += yAdvance;
        yError += yRemainder;
        if (yError >= targetHeight) {
            ++srcY;
            yError -= targetHeight;
        }
    }
}

/* DM1 V2.0 post-process hook. Called from M11_Render_PresentIndexed
 * after framebuffer-to-RGBA expansion, before SDL_UpdateTexture.
 * V1 launch path leaves all v2_* flags zero so this short-circuits. */
static void m11_apply_v2_filters_indexed_pre(unsigned char* fb,
                                             int w,
                                             int h) {
    /* Run on indexed framebuffer before palette expansion.
     * Order: palette_interpolate -> dither_cleanup.
     * Palette interpolation requires the original indexed level field
     * to compute smooth blend factors; dither cleanup refines the
     * resulting index field afterward. */
    if (g_state.v2_palette_interp_enabled && g_state.v2_palette_interp_strength > 0) {
        (void)dm1_v2_filter_palette_interpolate_indexed(fb, w, h, g_state.v2_palette_interp_strength);
    }
    if (g_state.v2_dither_enabled) {
        (void)dm1_v2_filter_dither_cleanup_indexed(fb, w, h);
    }
}

/* Apply both temporal effects and publish their next-frame history in one
 * traversal.  The previous implementation made one full-resolution pass for
 * motion blur, another for phosphor and a third memcpy for the snapshot.  At
 * a 4K Modern target that needlessly touched almost 100 MiB per frame.
 *
 * Ordering is unchanged: motion uses the unmodified previous pixel, phosphor
 * then compares against that same previous pixel, and only the final result is
 * stored as next frame's history.  We still snapshot idle frames whenever a
 * temporal effect is enabled, so the first movement frame blends with the
 * immediately preceding presented frame rather than stale history. */
static void m11_apply_temporal_filters_and_snapshot(int w, int h) {
    unsigned char* cur;
    unsigned char* prev;
    int pixelCount;
    int i;
    int motionStrength = g_state.v2_motion_blur_strength;
    int phosphorDecay = g_state.v2_phosphor_decay;
    int applyMotion;
    int applyPhosphor;
    if (motionStrength < 0) motionStrength = 0;
    if (motionStrength > 100) motionStrength = 100;
    if (phosphorDecay < 0) phosphorDecay = 0;
    if (phosphorDecay > 100) phosphorDecay = 100;
    /* An enabled effect at 0% must be a genuine no-op.  Previously it still
     * allocated a second full-resolution RGBA frame and copied it every
     * present; at a 4K Modern target that turns an invisible setting into
     * substantial memory bandwidth.  Motion retains history while idle only
     * when it has a non-zero strength, so its next movement frame still
     * blends with the immediately preceding image. */
    if ((!g_state.v2_phosphor_enabled || phosphorDecay == 0) &&
        (!g_state.v2_motion_blur_enabled || motionStrength == 0)) return;
    cur = g_state.presentBuffer;
    if (!cur || m11_ensure_prev_frame_buffer(w, h) != 0) return;
    prev = g_state.previousFrameBuffer;
    pixelCount = w * h;
    applyMotion = g_state.v2_motion_blur_enabled &&
                  g_state.v2_movement_active && motionStrength > 0;
    applyPhosphor = g_state.v2_phosphor_enabled && phosphorDecay > 0;
    for (i = 0; i < pixelCount; ++i) {
        int o = i * 4;
        int cr = cur[o + 0];
        int cg = cur[o + 1];
        int cb = cur[o + 2];
        int pr = prev[o + 0];
        int pg = prev[o + 1];
        int pb = prev[o + 2];
        int outR = cr;
        int outG = cg;
        int outB = cb;
        if (applyMotion) {
            outR = (cr * (100 - motionStrength) + pr * motionStrength) / 100;
            outG = (cg * (100 - motionStrength) + pg * motionStrength) / 100;
            outB = (cb * (100 - motionStrength) + pb * motionStrength) / 100;
        }
        if (applyPhosphor) {
            int persistedR = (pr * phosphorDecay) / 100;
            int persistedG = (pg * phosphorDecay) / 100;
            int persistedB = (pb * phosphorDecay) / 100;
            if (persistedR > outR) outR = persistedR;
            if (persistedG > outG) outG = persistedG;
            if (persistedB > outB) outB = persistedB;
        }
        cur[o + 0] = prev[o + 0] = (unsigned char)outR;
        cur[o + 1] = prev[o + 1] = (unsigned char)outG;
        cur[o + 2] = prev[o + 2] = (unsigned char)outB;
        prev[o + 3] = cur[o + 3];
    }
}

static void m11_apply_v2_filters_rgba_post(int w, int h) {
    unsigned char* rgba = g_state.presentBuffer;
    if (!rgba) {
        return;
    }
    if (g_state.globalBrightness != 100) {
        int i;
        for (i = 0; i < w * h * 4; i += 4) {
            int c;
            for (c = 0; c < 3; ++c) {
                int value = (rgba[i + c] * g_state.globalBrightness) / 100;
                rgba[i + c] = (unsigned char)(value > 255 ? 255 : value);
            }
        }
    }
    if (g_state.v2_sharpen_enabled && g_state.v2_sharpen_strength > 0) {
        (void)dm1_v2_filter_sharpen_rgba(rgba, w, h, g_state.v2_sharpen_strength);
    }
    if (g_state.v2_crt_enabled && g_state.v2_crt_strength > 0) {
        (void)dm1_v2_filter_crt_scanlines_rgba(rgba, w, h, g_state.v2_crt_strength);
    }
    if (g_state.v2_color_preset > 0
            && M11_ColorPreset_IsValid(g_state.v2_color_preset)) {
        M11_ColorPreset_ApplyRGBA(g_state.v2_color_preset, rgba, w, h);
    }
    m11_apply_temporal_filters_and_snapshot(w, h);
    /* Movement flag is one-shot per present so the gameplay code does
     * not need to clear it after every tick. */
    g_state.v2_movement_active = 0;
}

static int m11_epx_expand_indexed_to(const unsigned char *src, int w, int h,
                                     unsigned char **buffer_ptr,
                                     int *buffer_w, int *buffer_h) {
    size_t bytes;
    unsigned char *buffer;
    int x;
    int y;

    if (!src || w <= 0 || h <= 0) {
        return 0;
    }
    bytes = (size_t)w * 2u * (size_t)h * 2u;
    if (!buffer_ptr || !buffer_w || !buffer_h) {
        return 0;
    }
    if (*buffer_w != w * 2 || *buffer_h != h * 2) {
        buffer = (unsigned char*)realloc(*buffer_ptr, bytes);
        if (!buffer) {
            return 0;
        }
        *buffer_ptr = buffer;
        *buffer_w = w * 2;
        *buffer_h = h * 2;
    }

    for (y = 0; y < h; ++y) {
        for (x = 0; x < w; ++x) {
            const unsigned char p = src[(size_t)y * (size_t)w + (size_t)x];
            const unsigned char a = (y > 0) ? src[(size_t)(y - 1) * (size_t)w + (size_t)x] : p;
            const unsigned char b = (x + 1 < w) ? src[(size_t)y * (size_t)w + (size_t)(x + 1)] : p;
            const unsigned char c = (x > 0) ? src[(size_t)y * (size_t)w + (size_t)(x - 1)] : p;
            const unsigned char d = (y + 1 < h) ? src[(size_t)(y + 1) * (size_t)w + (size_t)x] : p;
            const size_t dst = ((size_t)y * 2u * (size_t)*buffer_w) + (size_t)x * 2u;

            if (c == a && c != d && a != b) (*buffer_ptr)[dst] = a;
            else (*buffer_ptr)[dst] = p;
            if (a == b && a != c && b != d) (*buffer_ptr)[dst + 1u] = b;
            else (*buffer_ptr)[dst + 1u] = p;
            if (d == c && d != b && c != a) (*buffer_ptr)[dst + (size_t)*buffer_w] = c;
            else (*buffer_ptr)[dst + (size_t)*buffer_w] = p;
            if (b == d && b != a && d != c) (*buffer_ptr)[dst + (size_t)*buffer_w + 1u] = d;
            else (*buffer_ptr)[dst + (size_t)*buffer_w + 1u] = p;
        }
    }
    return 1;
}

static int m11_epx_expand_indexed(const unsigned char *src, int w, int h) {
    return m11_epx_expand_indexed_to(src, w, h, &g_epx_present_buffer,
                                     &g_epx_present_w, &g_epx_present_h);
}

/* Special TITLE/ENTRANCE palettes are source-owned RGB rows rather than a
 * G9010 palette index, so the normal indexed LUT cannot correct them. Apply
 * the same V2.0 transfer curve only after that source palette has expanded. */
static void m11_apply_v2_special_palette_correction(int w, int h) {
    unsigned char* rgba = g_state.presentBuffer;
    double gamma;
    double brightness;
    double gain;

    if (!g_state.v2_presentation_active || !rgba ||
        !g_state.v2_palette_enabled) {
        return;
    }
    gamma = (double)g_state.v2_palette_gamma100 / 100.0;
    brightness = (double)g_state.v2_palette_brightness / 100.0;
    gain = 1.0 + ((double)g_state.v2_palette_contrast / 100.0);
    for (int i = 0; i < w * h * 4; i += 4) {
        for (int channel = 0; channel < 3; ++channel) {
            double value = (double)rgba[i + channel] / 255.0;
            value = pow(value, 1.0 / gamma);
            value = (value - 0.5) * gain + 0.5 + brightness;
            if (value < 0.0) value = 0.0;
            if (value > 1.0) value = 1.0;
            rgba[i + channel] = (unsigned char)(value * 255.0 + 0.5);
        }
    }
}

/* Pixel-grid overlay: draw thin darkening lines at every scaled-pixel
 * boundary in the destination rect.  Called after SDL_RenderTexture
 * (so the upscale is already on the back buffer) but before
 * SDL_RenderPresent.  Uses SDL_BLENDMODE_BLEND so the grid darkens
 * whatever colour is currently behind it without needing to read the
 * back buffer back. */
static void m11_apply_pixel_grid_overlay(int destX, int destY,
                                        int destW, int destH,
                                        int logicalW, int logicalH) {
    int intensity;
    int alpha;
    int i;
    float scaleX;
    float scaleY;
    if (!g_state.v2_presentation_active ||
        !g_state.v2_pixel_grid_enabled ||
        g_state.v2_pixel_grid_intensity <= 0) {
        return;
    }
    if (logicalW <= 0 || logicalH <= 0 || destW <= 0 || destH <= 0) {
        return;
    }
    if (!g_state.renderer) {
        return;
    }
    scaleX = (float)destW / (float)logicalW;
    scaleY = (float)destH / (float)logicalH;
    /* Only draw the grid when each logical pixel is at least 3 device
     * pixels wide — below that the grid swamps the image. */
    if (scaleX < 3.0f || scaleY < 3.0f) {
        return;
    }
    intensity = g_state.v2_pixel_grid_intensity;
    if (intensity > 100) intensity = 100;
    alpha = (intensity * 255) / 100;
    if (alpha > 255) alpha = 255;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_SetRenderDrawBlendMode(g_state.renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_state.renderer, 0, 0, 0, (Uint8)alpha);
    for (i = 1; i < logicalW && i < M11_PIXEL_GRID_MAX_LINES; ++i) {
        float x = (float)destX + (float)i * scaleX;
        SDL_RenderLine(g_state.renderer,
                       x, (float)destY,
                       x, (float)(destY + destH));
    }
    for (i = 1; i < logicalH && i < M11_PIXEL_GRID_MAX_LINES; ++i) {
        float y = (float)destY + (float)i * scaleY;
        SDL_RenderLine(g_state.renderer,
                       (float)destX, y,
                       (float)(destX + destW), y);
    }
    SDL_SetRenderDrawBlendMode(g_state.renderer, SDL_BLENDMODE_NONE);
#else
    SDL_SetRenderDrawBlendMode(g_state.renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_state.renderer, 0, 0, 0, (Uint8)alpha);
    for (i = 1; i < logicalW && i < M11_PIXEL_GRID_MAX_LINES; ++i) {
        int x = destX + (int)((float)i * scaleX);
        SDL_RenderDrawLine(g_state.renderer, x, destY, x, destY + destH);
    }
    for (i = 1; i < logicalH && i < M11_PIXEL_GRID_MAX_LINES; ++i) {
        int y = destY + (int)((float)i * scaleY);
        SDL_RenderDrawLine(g_state.renderer, destX, y, destX + destW, y);
    }
    SDL_SetRenderDrawBlendMode(g_state.renderer, SDL_BLENDMODE_NONE);
#endif
}

static void m11_framebuffer_to_rgba_special(const unsigned char* src,
                                            int logicalWidth,
                                            int logicalHeight,
                                            int specialPalette) {
    unsigned char* dst = g_state.presentBuffer;
    int pixelCount;
    if (!dst) {
        return;
    }
    pixelCount = logicalWidth * logicalHeight;
    for (int i = 0; i < pixelCount; ++i) {
        unsigned char idx = src[i] & M11_FB_INDEX_MASK;
        const unsigned char* rgb = F9011_VGA_GetSpecialColorRgb_Compat(idx, (unsigned int)specialPalette);
        if (!rgb) {
            rgb = G9010_auc_VgaPaletteAll_Compat[g_state.paletteLevel][idx];
        }
        dst[i * 4 + 0] = rgb[0];
        dst[i * 4 + 1] = rgb[1];
        dst[i * 4 + 2] = rgb[2];
        dst[i * 4 + 3] = 0xFF;
    }
}

static void m11_framebuffer_to_rgba_special_resampled(const unsigned char* src,
                                                      int logicalWidth,
                                                      int logicalHeight,
                                                      int targetWidth,
                                                      int targetHeight,
                                                      int specialPalette) {
    unsigned char* dst = g_state.presentBuffer;
    int xAdvance;
    int xRemainder;
    int yAdvance;
    int yRemainder;
    int srcY = 0;
    int yError = 0;
    unsigned char rgbaLut[16][4];
    int lutIndex;
    int y;
    if (!dst || !src ||
        logicalWidth <= 0 || logicalHeight <= 0 ||
        targetWidth <= 0 || targetHeight <= 0) {
        return;
    }
    xAdvance = logicalWidth / targetWidth;
    xRemainder = logicalWidth % targetWidth;
    yAdvance = logicalHeight / targetHeight;
    yRemainder = logicalHeight % targetHeight;
    for (lutIndex = 0; lutIndex < 16; ++lutIndex) {
        const unsigned char* rgb = F9011_VGA_GetSpecialColorRgb_Compat(
            (unsigned int)lutIndex, (unsigned int)specialPalette);
        if (!rgb) {
            rgb = G9010_auc_VgaPaletteAll_Compat[g_state.paletteLevel][lutIndex];
        }
        rgbaLut[lutIndex][0] = rgb[0];
        rgbaLut[lutIndex][1] = rgb[1];
        rgbaLut[lutIndex][2] = rgb[2];
        rgbaLut[lutIndex][3] = 0xffu;
    }
    for (y = 0; y < targetHeight; ++y) {
        const unsigned char* srcRow = src + (size_t)srcY * (size_t)logicalWidth;
        unsigned char* dstRow = dst + (size_t)y * (size_t)targetWidth * 4u;
        int srcX = 0;
        int xError = 0;
        int x;
        for (x = 0; x < targetWidth; ++x) {
            unsigned char idx = srcRow[srcX] & M11_FB_INDEX_MASK;
            unsigned char* px = dstRow + (size_t)x * 4u;
            memcpy(px, rgbaLut[idx], 4u);
            srcX += xAdvance;
            xError += xRemainder;
            if (xError >= targetWidth) {
                ++srcX;
                xError -= targetWidth;
            }
        }
        srcY += yAdvance;
        yError += yRemainder;
        if (yError >= targetHeight) {
            ++srcY;
            yError -= targetHeight;
        }
    }
}

/* ---------------- Public API ---------------- */

#if SDL_VERSION_ATLEAST(3, 0, 0)
/* SDL's GPU renderer owns the SDR backbuffer. Restore its composition
 * before it acquires a swapchain texture for a menu or fallback frame. */
static int m11_renderer_present(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (g_state.pageFade) {
        SDL_BlendMode mode;
        Uint8 r,g,b,a;
        (void)SDL_GetRenderDrawBlendMode(g_state.renderer,&mode);
        (void)SDL_GetRenderDrawColor(g_state.renderer,&r,&g,&b,&a);
        (void)SDL_SetRenderDrawBlendMode(g_state.renderer,SDL_BLENDMODE_BLEND);
        (void)SDL_SetRenderDrawColor(g_state.renderer,0,0,0,(Uint8)(g_state.pageFade*255/100));
        (void)SDL_RenderFillRect(g_state.renderer,NULL);
        (void)SDL_SetRenderDrawColor(g_state.renderer,r,g,b,a);
        (void)SDL_SetRenderDrawBlendMode(g_state.renderer,mode);
        g_state.pageFade=0;
    }
#endif
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (!m11_pq_switch(&g_state.pq,g_state.window,g_state.vsync,0)) return 0;
#endif
    return SDL_RenderPresent(g_state.renderer);
}

static SDL_Renderer *m11_create_hdr_renderer(SDL_Window *window)
{
    enum M11_HdrRequest request=m11_hdr_request(g_state.backendPreference,
        getenv("FIRESTAFF_DM1_MODERN_HDR10"),SDL_GetHint(SDL_HINT_RENDER_DRIVER),
        SDL_GetWindowProperties(window));
#if SDL_VERSION_ATLEAST(3, 4, 0)
    g_state.pq.device=NULL;
    if (request==M11_HDR_PQ || request==M11_HDR_AUTO) {
        SDL_Renderer *native=m11_pq_create(&g_state.pq,window);
        if (native) return native;
    }
#endif
    if (request==M11_HDR_OFF) return NULL;
    SDL_PropertiesID props=SDL_CreateProperties();
    if (!props) return NULL;
    SDL_Renderer *renderer=NULL;
    if (SDL_SetPointerProperty(props,SDL_PROP_RENDERER_CREATE_WINDOW_POINTER,window) &&
        SDL_SetNumberProperty(props,SDL_PROP_RENDERER_CREATE_OUTPUT_COLORSPACE_NUMBER,
                             SDL_COLORSPACE_SRGB_LINEAR))
        renderer=SDL_CreateRendererWithProperties(props);
    SDL_DestroyProperties(props);
    if (renderer) {
        SDL_PropertiesID output=SDL_GetRendererProperties(renderer);
        if (!m11_hdr_keep_renderer(SDL_GetWindowProperties(window),output,request)) {
            SDL_DestroyRenderer(renderer);
            return NULL;
        }
    }
    return renderer;
}

static float m11_dm1_hdr_headroom(void)
{
    /* SDL updates these properties after a display change. Recheck at
     * submission as well as composition, even without a window resize. */
    if (!g_state.initialised || !g_state.dm1_modern_canvas_fit || !g_state.dm1HdrEnabled) return 0;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (g_state.pq.device) return m11_pq_display_range(&g_state.pq,g_state.window);
#endif
    return m11_hdr_headroom(SDL_GetWindowProperties(g_state.window),
                            SDL_GetRendererProperties(g_state.renderer));
}
#endif

int M11_Render_Dm1HDRAvailable(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    return m11_dm1_hdr_headroom()>1;
#else
    return 0;
#endif
}

#if SDL_VERSION_ATLEAST(3, 0, 0)
static int m11_hdr_reserve(uint16_t **pixels,size_t *capacity,int width,int height)
{
    size_t count=(size_t)width*height;
    if (*capacity<count) {
        uint16_t *next=realloc(*pixels,count*8u);
        if (!next) return 0;
        *pixels=next;
        *capacity=count;
    }
    return 1;
}

static int m11_hdr_texture(SDL_Texture **slot,int width,int height)
{
    if (!*slot || (*slot)->w!=width || (*slot)->h!=height) {
        SDL_PropertiesID props=SDL_CreateProperties();
        SDL_Texture *texture=NULL;
        if (props &&
            SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_COLORSPACE_NUMBER,SDL_COLORSPACE_SRGB_LINEAR) &&
            SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER,SDL_PIXELFORMAT_RGBA64_FLOAT) &&
            SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER,SDL_TEXTUREACCESS_STREAMING) &&
            SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER,width) &&
            SDL_SetNumberProperty(props,SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER,height) &&
            SDL_SetFloatProperty(props,SDL_PROP_TEXTURE_CREATE_SDR_WHITE_POINT_FLOAT,1.0f))
            texture=SDL_CreateTextureWithProperties(g_state.renderer,props);
        if (props) SDL_DestroyProperties(props);
        if (!texture || texture->format!=SDL_PIXELFORMAT_RGBA64_FLOAT ||
            SDL_GetNumberProperty(SDL_GetTextureProperties(texture),SDL_PROP_TEXTURE_COLORSPACE_NUMBER,0)
                !=SDL_COLORSPACE_SRGB_LINEAR ||
            !SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_NONE) ||
            !SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_LINEAR)) {
            if (texture) SDL_DestroyTexture(texture);
            return 0;
        }
        if (*slot) SDL_DestroyTexture(*slot);
        *slot=texture;
    }
    return 1;
}

static int m11_hdr_upload(const unsigned char *canvas,int width,int height,float headroom)
{
#if SDL_VERSION_ATLEAST(3, 4, 0)
    /* The PQ path uploads the staged pixels in its own command buffer.
     * Avoid queuing SDL_Renderer texture writes until it presents. */
    if (!g_state.pq.device)
#endif
    {
        if (!m11_hdr_texture(&g_state.dm1HdrTexture,width,height)) return 0;
        if (!SDL_UpdateTexture(g_state.dm1HdrTexture,NULL,g_state.dm1HdrPixels,width*8)) return 0;
    }
    g_state.dm1HdrWidth=width;
    g_state.dm1HdrHeight=height;
    g_state.dm1HdrCanvas=canvas;
    g_state.dm1HdrBrightness=g_state.globalBrightness;
    g_state.dm1HdrHeadroom=headroom;
    return 1;
}
#endif

Dm1ModernHdrPlane *M11_Render_AcquireDm1HDRPlane(int scale,int sceneScale)
{
    g_state.dm1HdrCanvas=NULL;
    Dm1ModernHdrPlane *plane=&g_state.dm1HdrScene;
    plane->valid=0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    float headroom=m11_dm1_hdr_headroom();
    if (!headroom || scale<4 || scale>12 || scale%2 || sceneScale<4 ||
        sceneScale>scale || sceneScale%2 ||
        (g_state.dm1HdrFailedScale && scale>=g_state.dm1HdrFailedScale)) return NULL;
    if (!m11_hdr_reserve(&plane->pixels,&plane->capacity,224*sceneScale,136*sceneScale) ||
        !m11_hdr_reserve(&g_state.dm1HdrPixels,&g_state.dm1HdrCapacity,320*scale,200*scale)) {
        g_state.dm1HdrFailedScale=scale;
        return NULL;
    }
    plane->width=224*sceneScale;
    plane->height=136*sceneScale;
    plane->headroom=headroom;
    plane->brightness=g_state.globalBrightness;
    return plane;
#else
    (void)scale;(void)sceneScale;
    return NULL;
#endif
}

int M11_Render_QueueDm1HDRPlane(const unsigned char *canvas,int scale,
                               const unsigned char *ownership,Dm1ModernHdrPlane *plane)
{
    g_state.dm1HdrCanvas=NULL;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (plane!=&g_state.dm1HdrScene || !plane->pixels || !plane->headroom ||
        plane->headroom!=m11_dm1_hdr_headroom() || plane->brightness!=g_state.globalBrightness ||
        scale<4 || scale>12 || scale%2 || g_state.dm1HdrCapacity<320u*200u*scale*scale) return 0;
    int ok=m11_hdr_overlay(canvas,scale,ownership,plane,g_state.dm1HdrPixels) &&
        m11_hdr_upload(canvas,320*scale,200*scale,plane->headroom);
    plane->valid=0;
    if (!ok) g_state.dm1HdrFailedScale=scale;
    return ok;
#else
    (void)canvas;(void)scale;(void)ownership;(void)plane;
    return 0;
#endif
}

int M11_Render_QueueDm1HDR(const unsigned char *canvas,int scale,
                           const unsigned char *ownership,const float *cpuRgb,float exposure)
{
    g_state.dm1HdrCanvas=NULL;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    float headroom=m11_dm1_hdr_headroom();
    if (!headroom || scale!=M11_HDR_SCALE || !canvas || !cpuRgb ||
        !isfinite(exposure) || exposure<=0) return 0;
    if (!m11_hdr_reserve(&g_state.dm1HdrPixels,&g_state.dm1HdrCapacity,M11_HDR_WIDTH,M11_HDR_HEIGHT) ||
        !m11_hdr_encode(canvas,ownership,cpuRgb,exposure,headroom,g_state.globalBrightness,
                        g_state.dm1HdrPixels) ||
        !m11_hdr_upload(canvas,M11_HDR_WIDTH,M11_HDR_HEIGHT,headroom)) {
        g_state.dm1HdrEnabled=0;
        return 0;
    }
    return 1;
#else
    (void)canvas;(void)scale;(void)ownership;(void)cpuRgb;(void)exposure;
    return 0;
#endif
}

int M11_Render_Init(int windowWidth, int windowHeight, int scaleMode) {
    return M11_Render_InitWithWindowMode(windowWidth, windowHeight, scaleMode,
                                         M11_WINDOW_MODE_MAXIMIZED);
}

int M11_Render_InitWithWindowMode(int windowWidth, int windowHeight,
                                  int scaleMode, int windowMode) {
    if (g_state.initialised) {
        return M11_RENDER_ERR_ALREADY_INIT;
    }
    if (windowWidth <= 0 || windowHeight <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (!m11_validate_scale(scaleMode)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (windowMode < M11_WINDOW_MODE_WINDOWED ||
        windowMode > M11_WINDOW_MODE_FULLSCREEN) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (g_state.globalBrightness == 0) g_state.globalBrightness = 100;

#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL3 init failed: %s\n", SDL_GetError());
        return M11_RENDER_ERR_SDL_INIT;
    }
#else
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL2 init failed: %s\n", SDL_GetError());
        return M11_RENDER_ERR_SDL_INIT;
    }
#endif

#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_SetAppMetadata("Firestaff", FIRESTAFF_VERSION_STRING,
                       "se.danielnylander.firestaff");
    SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_CREATOR_STRING,
                               "Daniel Nylander");
    SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_COPYRIGHT_STRING,
                               "\xC2\xA9 2026 Daniel Nylander");
    SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_URL_STRING,
                               "https://www.github.com/yeager/firestaff");
    SDL_SetAppMetadataProperty(SDL_PROP_APP_METADATA_TYPE_STRING, "game");
#endif

#if SDL_VERSION_ATLEAST(3, 0, 0)
    g_state.window = SDL_CreateWindow(
        "Firestaff",
        windowWidth,
        windowHeight,
        SDL_WINDOW_RESIZABLE |
            (windowMode == M11_WINDOW_MODE_MAXIMIZED
                 ? SDL_WINDOW_MAXIMIZED : 0) |
            SDL_WINDOW_HIGH_PIXEL_DENSITY);
#else
    g_state.window = SDL_CreateWindow(
        "Firestaff",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        windowWidth,
        windowHeight,
        SDL_WINDOW_RESIZABLE |
            (windowMode == M11_WINDOW_MODE_MAXIMIZED
                 ? SDL_WINDOW_MAXIMIZED : 0));
#endif

    if (!g_state.window) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return M11_RENDER_ERR_WINDOW;
    }

#if SDL_VERSION_ATLEAST(3, 0, 0)
    /* SDL's linear renderer transports extended-range Rec.709 through
     * the platform compositor. Request it only on supported drivers.
     * SDR source textures remain sRGB and SDL converts them to SDR white. */
    g_state.renderer = m11_create_hdr_renderer(g_state.window);
    g_state.dm1HdrEnabled = g_state.renderer != NULL;
    {
        const char *request = getenv("FIRESTAFF_CSB_HDR10");
        static const char *const drivers[] = {"direct3d12", "direct3d11", "metal"};
        if (!g_state.renderer && request &&
            (!strcmp(request,"1") || !strcmp(request,"pq")) && g_state.backendPreference != 1) {
#if SDL_VERSION_ATLEAST(3, 4, 0)
            if (!strcmp(request,"pq"))
                g_state.renderer=m11_pq_create(&g_state.pq,g_state.window);
#endif
            for (size_t i = 0; !g_state.renderer && i < sizeof(drivers) / sizeof(drivers[0]); ++i) {
                SDL_PropertiesID props = SDL_CreateProperties();
                if (!props) break;
                if (SDL_SetStringProperty(props, SDL_PROP_RENDERER_CREATE_NAME_STRING, drivers[i]) &&
                    SDL_SetPointerProperty(props, SDL_PROP_RENDERER_CREATE_WINDOW_POINTER, g_state.window) &&
                    SDL_SetNumberProperty(props, SDL_PROP_RENDERER_CREATE_OUTPUT_COLORSPACE_NUMBER,
                                          SDL_COLORSPACE_SRGB_LINEAR))
                    g_state.renderer = SDL_CreateRendererWithProperties(props);
                SDL_DestroyProperties(props);
                if (g_state.renderer && !m11_csb_hdr_renderer_supported(
                        SDL_GetRendererProperties(g_state.renderer))) {
                    SDL_DestroyRenderer(g_state.renderer);
                    g_state.renderer = NULL;
                }
                if (g_state.renderer) break;
            }
        }
    }
    if (!g_state.renderer)
        g_state.renderer = SDL_CreateRenderer(g_state.window,
            g_state.backendPreference == 1 ? "software" : NULL);
#else
    g_state.renderer = SDL_CreateRenderer(g_state.window, -1, 0);
#endif
    if (!g_state.renderer) {
        SDL_DestroyWindow(g_state.window);
        g_state.window = NULL;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return M11_RENDER_ERR_RENDERER;
    }

#if SDL_VERSION_ATLEAST(3, 0, 0)
    g_state.texture = SDL_CreateTexture(
        g_state.renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        m11_min_texture_w(),
        m11_min_texture_h());
#else
    g_state.texture = SDL_CreateTexture(
        g_state.renderer,
        SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STREAMING,
        m11_min_texture_w(),
        m11_min_texture_h());
#endif
    if (!g_state.texture) {
        SDL_DestroyRenderer(g_state.renderer);
        SDL_DestroyWindow(g_state.window);
        g_state.renderer = NULL;
        g_state.window = NULL;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return M11_RENDER_ERR_TEXTURE;
    }
    m11_apply_texture_scale_filter(g_state.texture);

    g_state.presentBuffer =
        (unsigned char*)calloc((size_t)m11_min_texture_w() * (size_t)m11_min_texture_h(), 4);
    if (!g_state.presentBuffer) {
        SDL_DestroyTexture(g_state.texture);
        SDL_DestroyRenderer(g_state.renderer);
        SDL_DestroyWindow(g_state.window);
        g_state.texture = NULL;
        g_state.renderer = NULL;
        g_state.window = NULL;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return M11_RENDER_ERR_TEXTURE;
    }

    g_state.presentCapacity = (size_t)m11_min_texture_w() * (size_t)m11_min_texture_h() * 4u;
    memset(g_state.framebuffer, 0, M11_FB_BYTES);
    /* Store LOGICAL window size for mouse coordinate mapping.
     * SDL3: mouse events use logical (window) coordinates.
     * SDL2: use SDL_GL_GetDrawableSize for pixel-accurate rendering.
     *
     * Separately store PIXEL render output size for destRect computation.
     * SDL3 SDL_RenderTexture operates in pixel coordinates, not logical
     * window points.  On macOS Retina (2× scale), the render output is
     * 2× the logical window size.  Using logical size for destRect causes
     * the game content to render at half size — filling only the center
     * quarter of the window.  This was the "small content" bug on Mac. */
    {
        int ww = windowWidth, wh = windowHeight;
#if SDL_VERSION_ATLEAST(3, 0, 0)
        SDL_GetWindowSize(g_state.window, &ww, &wh);
#else
        SDL_GL_GetDrawableSize(g_state.window, &ww, &wh);
        if (ww <= 0 || wh <= 0) { ww = windowWidth; wh = windowHeight; }
#endif
        /* SDL's dummy driver ignores the requested size for a maximized
         * window and reports its tiny fallback surface.  Keep the explicitly
         * requested logical geometry for deterministic input probes; real
         * desktop drivers still use SDL's current window dimensions below. */
        {
            const char* videoDriver = SDL_GetCurrentVideoDriver();
            if (videoDriver && strcmp(videoDriver, "dummy") == 0) {
                ww = windowWidth;
                wh = windowHeight;
            }
        }
        g_state.windowW = (ww > 0) ? ww : windowWidth;
        g_state.windowH = (wh > 0) ? wh : windowHeight;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    {
        int rw = 0, rh = 0;
        SDL_GetRenderOutputSize(g_state.renderer, &rw, &rh);
        g_state.renderW = (rw > 0) ? rw : g_state.windowW;
        g_state.renderH = (rh > 0) ? rh : g_state.windowH;
    }
#else
    g_state.renderW = g_state.windowW;
    g_state.renderH = g_state.windowH;
#endif
    g_state.scaleMode = scaleMode;
    g_state.displayAspectMode = M11_DISPLAY_ASPECT_CONTENT; /* content-native aspect */
    g_state.presentationFillWindow = 0;
    g_state.presentationFitWindow = 0;
    g_state.presentationFitAspect = 0;
    g_state.dm1_modern_canvas_fit = 0;
    g_state.paletteLevel = 0;
    g_state.windowMode = M11_WINDOW_MODE_WINDOWED;
    g_state.integerScaling = 0; /* non-integer scaling for full-window FIT */
    g_state.scaleFilter = M11_SCALE_FILTER_NEAREST;
    g_state.engineFilter = 0;
    /* SDL renderers commonly start with VSync disabled. Keep the value read
     * from the backend here so M11_ApplyStartupMenuRuntime applies the user's
     * saved VSync choice instead of assuming that the renderer already did. */
    g_state.vsync = M11_VSYNC_OFF;
#if SDL_VERSION_ATLEAST(3, 2, 0)
    (void)SDL_GetRenderVSync(g_state.renderer, &g_state.vsync);
#endif
    g_state.quitRequested = 0;
    g_state.contentW = M11_FB_WIDTH;
    g_state.contentH = M11_FB_HEIGHT;
    g_state.textureW = m11_min_texture_w();
    g_state.textureH = m11_min_texture_h();
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = 0;
    g_state.presentedH = 0;
    g_state.initialised = 1;
    if (M11_Render_SetWindowMode(windowMode) != M11_RENDER_OK) {
        M11_Render_Shutdown();
        return M11_RENDER_ERR_WINDOW;
    }
    return M11_RENDER_OK;
}

void M11_Render_Shutdown(void) {
    if (!g_state.initialised) {
        return;
    }
    M11_Render_ReleaseSharedGL();
    M11_Render_ClearNextViewportTexture();
#if SDL_VERSION_ATLEAST(3, 4, 0)
    m11_pq_release(g_state.pq.device,&g_state.pq.center);
    m11_pq_release(g_state.pq.device,&g_state.pq.sides);
#endif
    if (g_state.dm1HdrTexture) SDL_DestroyTexture(g_state.dm1HdrTexture);
    g_state.dm1HdrTexture=NULL;
    free(g_state.dm1HdrPixels);
    g_state.dm1HdrPixels=NULL;
    g_state.dm1HdrCapacity=0;
    free(g_state.dm1HdrScene.pixels);
    g_state.dm1HdrScene=(Dm1ModernHdrPlane){0};
    free(g_state.dm1HdrSide.pixels);
    g_state.dm1HdrSide=(Dm1ModernHdrPlane){0};
    if (g_state.dm1HdrSideTexture) SDL_DestroyTexture(g_state.dm1HdrSideTexture);
    g_state.dm1HdrSideTexture=NULL;
    g_state.dm1HdrSidePending=g_state.dm1HdrSideUploaded=g_state.dm1HdrSideFailed=0;
    g_state.dm1HdrFailedScale=0;
    g_state.dm1HdrCanvas=NULL;
    g_state.dm1HdrEnabled=0;
    M11_Render_Dm1GlideForget();
    if (g_state.dm1LateralTexture) {
        SDL_DestroyTexture(g_state.dm1LateralTexture);
        g_state.dm1LateralTexture = NULL;
    }
    g_state.dm1LateralPending = 0;
    g_state.dm1LateralUploadValid=0;
    free(g_state.dm1LateralPixels);
    g_state.dm1LateralPixels=NULL;
    g_state.dm1LateralCapacity=0;
#if defined(FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE)
    dm2_v2_live_wall_batch_cache_destroy(&g_state.dm2WallCache);
    dm2_v2_gpu_live_creatures_destroy(&g_state.dm2CreatureCache);
    dm2_v2_gpu_creature_destroy(&g_state.dm2DoorVolume);
    dm2_v2_gpu_door_panel_destroy(&g_state.dm2DoorPanel);
    dm2_v2_gpu_frame_owner_destroy(&g_state.dm2PreviewOwner);
#endif
    m11_free_present_buffer();
    if (g_state.texture) {
        SDL_DestroyTexture(g_state.texture);
        g_state.texture = NULL;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (g_state.csb_hdr_view) {
        SDL_DestroyTexture(g_state.csb_hdr_view);
        g_state.csb_hdr_view = NULL;
        g_state.csb_hdr_w = g_state.csb_hdr_h = 0;
    }
    free(g_state.csb_hdr_page_copy);
    g_state.csb_hdr_page_copy = NULL;
    g_state.csb_hdr_page_capacity = 0;
    free(g_state.csb_pq_pixels);
    g_state.csb_pq_pixels=NULL;
    g_state.csb_pq_capacity=0;
#endif
    for (int i = 0; i < g_state.retiredTextureCount; ++i) {
        if (g_state.retiredTextures[i]) {
            SDL_DestroyTexture(g_state.retiredTextures[i]);
            g_state.retiredTextures[i] = NULL;
        }
    }
    g_state.retiredTextureCount = 0;
    if (g_state.renderer) {
        SDL_DestroyRenderer(g_state.renderer);
        g_state.renderer = NULL;
    }
    if (g_state.window) {
        SDL_DestroyWindow(g_state.window);
        g_state.window = NULL;
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    /* Re-initialisation must start from a completely clean renderer state;
     * reset all scalar, palette, indexed-mode, and V2 presentation fields
     * after the owned SDL resources and buffers have been released. */
    memset(&g_state, 0, sizeof(g_state));
    g_present_timing_enabled = 0;
    memset(&g_last_present_timing, 0, sizeof(g_last_present_timing));
}

void M11_Render_DiscardPresentationTexture(void) {
    if (!g_state.initialised) {
        return;
    }
    m11_discard_presentation_texture();
}

int M11_Render_IsInitialized(void) {
    return g_state.initialised ? 1 : 0;
}

unsigned char* M11_Render_GetFramebuffer(void) {
    if (!g_state.initialised) {
        return NULL;
    }
    return g_state.framebuffer;
}

size_t M11_Render_GetFramebufferSize(void) {
    return (size_t)M11_FB_BYTES;
}

int M11_Render_SetPaletteLevel(int level) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (level < 0 || level >= M11_PALETTE_LEVELS) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    g_state.paletteLevel = level;
    return M11_RENDER_OK;
}

int M11_Render_GetPaletteLevel(void) {
    return g_state.paletteLevel;
}

int M11_Render_SetIndexedPaletteRgb6(const uint8_t rgb6[256][3]) {
    int color;
    int channel;

    if (!rgb6) return M11_RENDER_ERR_INVALID_ARG;
    memcpy(g_state.indexed_palette_rgb6, rgb6,
           sizeof(g_state.indexed_palette_rgb6));
    /* SKProject startend.cpp::DM2_INIT reads GDAT dtPalIRGB and calls
     * DM2_CONVERT_DRIVERPALETTE before SHOW_MENU_SCREEN. The source channels
     * are VGA DAC six-bit values, whereas SDL_RGBA needs the full eight-bit
     * expansion. Preserve the raw receipt separately for provenance. */
    for (color = 0; color < 256; ++color) {
        for (channel = 0; channel < 3; ++channel) {
            const uint8_t value = rgb6[color][channel];
            g_state.indexed_palette_rgb8[color][channel] =
                (uint8_t)((value << 2) | (value >> 4));
        }
    }
    g_state.indexed_palette_rgb6_active = 1;
    return M11_RENDER_OK;
}

int M11_Render_SetIndexedPaletteRgb8(const uint8_t rgb8[256][3]) {
    int color;
    int channel;

    if (!rgb8) return M11_RENDER_ERR_INVALID_ARG;
    memcpy(g_state.indexed_palette_rgb8, rgb8,
           sizeof(g_state.indexed_palette_rgb8));
    /* Retain the corresponding VGA-DAC receipt for existing diagnostics,
     * but never reconstruct the presented value from that lossy copy. */
    for (color = 0; color < 256; ++color) {
        for (channel = 0; channel < 3; ++channel) {
            g_state.indexed_palette_rgb6[color][channel] =
                (uint8_t)(rgb8[color][channel] >> 2u);
        }
    }
    g_state.indexed_palette_rgb6_active = 1;
    return M11_RENDER_OK;
}

int M11_Render_SetIndexedPaletteRgb4(const uint8_t rgb4[256][3]) {
    int color;
    int channel;

    if (!rgb4) return M11_RENDER_ERR_INVALID_ARG;
    /* Amiga color registers are 0x0RGB.  Expanding them through the VGA
     * six-bit setter used to turn 0xf into 0xf3 and 0x8 into 0x82.  Keep a
     * six-bit copy for callers that mix with VGA colors, rounded so that it
     * expands to the same brightness, but derive presented pixels directly
     * from the authentic four-bit register value. */
    for (color = 0; color < 256; ++color) {
        for (channel = 0; channel < 3; ++channel) {
            const uint8_t value = (uint8_t)(rgb4[color][channel] & 0x0fu);
            g_state.indexed_palette_rgb6[color][channel] =
                (uint8_t)((value * 63u + 7u) / 15u);
            g_state.indexed_palette_rgb8[color][channel] =
                (uint8_t)((value << 4) | value);
        }
    }
    g_state.indexed_palette_rgb6_active = 1;
    return M11_RENDER_OK;
}

void M11_Render_ClearIndexedPaletteRgb6(void) {
    g_state.indexed_palette_rgb6_active = 0;
    memset(g_state.indexed_palette_rgb6, 0,
           sizeof(g_state.indexed_palette_rgb6));
    memset(g_state.indexed_palette_rgb8, 0,
           sizeof(g_state.indexed_palette_rgb8));
}

int M11_Render_CopyIndexedPaletteRgb6(uint8_t out_rgb6[256][3]) {
    if (!out_rgb6 || !g_state.indexed_palette_rgb6_active) return 0;
    memcpy(out_rgb6, g_state.indexed_palette_rgb6,
           sizeof(g_state.indexed_palette_rgb6));
    return 1;
}

int M11_Render_CopyIndexedPaletteRgb8(uint8_t out_rgb8[256][3]) {
    if (!out_rgb8 || !g_state.indexed_palette_rgb6_active) return 0;
    memcpy(out_rgb8, g_state.indexed_palette_rgb8,
           sizeof(g_state.indexed_palette_rgb8));
    return 1;
}

int M11_Render_ExpandIndexedRGBA(const uint8_t* indexed, int width, int height,
                                  uint8_t* rgba, int strideBytes) {
    int x, y;
    if (!indexed || !rgba || width <= 0 || height <= 0 ||
        width > 4096 || height > 4096 || strideBytes < width * 4) return 0;
    for (y = 0; y < height; ++y) for (x = 0; x < width; ++x) {
        int level = g_state.paletteLevel;
        const unsigned char* rgb = m11_palette_rgb_for_pixel(indexed[y * width + x], &level);
        uint8_t* dst = rgba + (size_t)y * (size_t)strideBytes + (size_t)x * 4u;
        dst[0] = rgb[0]; dst[1] = rgb[1]; dst[2] = rgb[2]; dst[3] = 255;
    }
    return 1;
}

int M11_Render_ExpandEpxIndexedRGBA(const uint8_t* indexed, int width, int height,
                                     uint8_t* rgba, int strideBytes) {
    static unsigned char* scratch;
    static int scratchW, scratchH;
    if (!indexed || !rgba || width <= 0 || height <= 0 ||
        width > 2048 || height > 2048 || strideBytes < width * 8) return 0;
    if (!m11_epx_expand_indexed_to(indexed, width, height,
                                   &scratch, &scratchW, &scratchH)) return 0;
    return M11_Render_ExpandIndexedRGBA(scratch, width * 2, height * 2,
                                        rgba, strideBytes);
}

long M11_Render_ClearFramebuffer(unsigned char colorIndex) {
    if (!g_state.initialised) {
        return -1;
    }
    unsigned char v = colorIndex & 0x0F;
    memset(g_state.framebuffer, v, M11_FB_BYTES);
    return (long)M11_FB_BYTES;
}

int M11_Render_SetNextViewportTexture(SDL_Texture *texture,
                                      int x, int y, int width, int height)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    float texture_width = 0.0f, texture_height = 0.0f;
    if (!g_state.initialised) return M11_RENDER_ERR_NOT_INIT;
    if (!texture || x < 0 || y < 0 || width <= 0 || height <= 0 ||
        x + width > M11_FB_WIDTH || y + height > M11_FB_HEIGHT ||
        SDL_GetRendererFromTexture(texture) != g_state.renderer ||
        !SDL_GetTextureSize(texture, &texture_width, &texture_height) ||
        !((texture_width == (float)width &&
           texture_height == (float)height) ||
          (texture_width == (float)(width * 2) &&
           texture_height == (float)(height * 2)) ||
          (texture_width == (float)(width * 3) &&
           texture_height == (float)(height * 3))))
        return M11_RENDER_ERR_INVALID_ARG;
    g_state.nextViewportTexture = texture;
    g_state.nextViewportRect = (SDL_Rect){x, y, width, height};
    return M11_RENDER_OK;
#else
    (void)texture; (void)x; (void)y; (void)width; (void)height;
    return M11_RENDER_ERR_INVALID_ARG;
#endif
}

void M11_Render_ClearNextViewportTexture(void)
{
    g_state.nextViewportTexture = NULL;
    memset(&g_state.nextViewportRect, 0, sizeof(g_state.nextViewportRect));
}

struct DM2_V2_LiveDoorBatch;
static int m11_render_queue_dm2_v2_gpu_scene(
    const struct DM2_V2_LiveScene *scene,
    const struct DM2_V2_LiveWallBatch *walls,
    const struct DM2_V2_LiveDoorBatch *doors,
    DM2_V1_BootProfile *profile, const uint8_t rgb8[256][3],
    const DM2_V1_ViewportM11FrameReceipt *receipt)
{
#if defined(FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE)
    DM2_V2_GPUSceneShaders shaders = {0};
    DM2_V2_GPUSceneFrame frame = {0};
    SDL_Texture *texture;
    const float near_plane = 0.1f, far_plane = 6.0f;
    const float aspect = 224.0f / 136.0f;
    const float a = far_plane / (far_plane - near_plane);
    const float b = -far_plane * near_plane / (far_plane - near_plane);
    if (!g_state.initialised || !scene || !scene->mesh.source_hash ||
        !scene->mesh.count || !scene->viewport_raw4_hash ||
        !scene->viewport_receipt_hash || scene->viewport_rect.x != 0 ||
        scene->viewport_rect.y != 40 || scene->viewport_rect.w != 224 ||
        scene->viewport_rect.h != 136 ||
        (scene->creature_blits.count && (!profile || !rgb8))) return 0;
    if (!g_state.dm2PreviewOwnerTried) {
        g_state.dm2PreviewOwnerTried = 1;
        shaders.vertex_code = dm2_v2_scene_vertex_spirv;
        shaders.vertex_size = sizeof(dm2_v2_scene_vertex_spirv);
        shaders.fragment_code = dm2_v2_scene_fragment_spirv;
        shaders.fragment_size = sizeof(dm2_v2_scene_fragment_spirv);
        shaders.format = SDL_GPU_SHADERFORMAT_SPIRV;
        if (!dm2_v2_gpu_frame_owner_init_scaled(&g_state.dm2PreviewOwner,
                g_state.renderer, 224u, 136u, 3u, &shaders)) return 0;
        /* The scene is rendered at 672x408. Linear presentation avoids
         * reintroducing large nearest-neighbor pixels on larger displays. */
        texture = dm2_v2_gpu_frame_owner_texture(&g_state.dm2PreviewOwner,
                                                  g_state.renderer);
        if (!texture) return 0;
        /* Some SDL renderer backends do not expose scale-mode changes for
         * wrapped GPU textures. Keep the backend default in that case. */
        (void)SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
    }
    frame.view_projection[0] = 1.0f / aspect;
    frame.view_projection[5] = 1.0f;
    frame.view_projection[10] = a;
    frame.view_projection[11] = 1.0f;
    frame.view_projection[14] = a * 0.5f + b;
    frame.view_projection[15] = 0.5f;
    frame.albedo_metallic[0] = 0.55f;
    frame.albedo_metallic[1] = 0.42f;
    frame.albedo_metallic[2] = 0.26f;
    frame.roughness_exposure[0] = 0.8f;
    frame.roughness_exposure[1] = 1.0f;
    frame.camera_position[2] = -0.5f;
    frame.light_position_intensity[1] = 0.25f;
    frame.light_position_intensity[2] = 0.5f;
    frame.light_position_intensity[3] = 4.0f;
    frame.light_color[0] = 1.0f;
    frame.light_color[1] = 0.85f;
    frame.light_color[2] = 0.7f;
    frame.fog_color_density[0] = 0.11f;
    frame.fog_color_density[1] = 0.085f;
    frame.fog_color_density[2] = 0.06f;
    frame.fog_color_density[3] = 0.16f;
    if (walls) {
        if (!dm2_v2_gpu_frame_owner_draw_with_walls(
                &g_state.dm2PreviewOwner, &frame, &scene->mesh, walls,
                &scene->cells,
                dm2_v2_wall_panel_vertex_spirv,
                sizeof(dm2_v2_wall_panel_vertex_spirv),
                dm2_v2_wall_panel_fragment_spirv,
                sizeof(dm2_v2_wall_panel_fragment_spirv))) return 0;
    } else if (!dm2_v2_gpu_frame_owner_draw(&g_state.dm2PreviewOwner,
                   &frame, &scene->mesh)) return 0;
    if (doors) {
        const char *volume = getenv("FIRESTAFF_DM2_V2_GPU_DOOR_VOLUME");
        const char *world = getenv("FIRESTAFF_DM2_V2_GPU_WORLD_DOORS");
        if (world && strcmp(world, "1") == 0) {
            if (!profile || !receipt ||
                (!g_state.dm2DoorPanel.pipeline &&
                 !dm2_v2_gpu_door_panel_init(&g_state.dm2DoorPanel,
                    g_state.dm2PreviewOwner.device,
                    g_state.dm2PreviewOwner.scene.color_format,
                    SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
                    dm2_v2_door_panel_vertex_spirv,
                    sizeof(dm2_v2_door_panel_vertex_spirv),
                    dm2_v2_door_panel_fragment_spirv,
                    sizeof(dm2_v2_door_panel_fragment_spirv))) ||
                !dm2_v2_gpu_draw_door_batch_with_world_leaves(
                    &g_state.dm2PreviewOwner, doors, &g_state.dm2DoorPanel,
                    dm2_v1_boot_asset_loader(profile), &scene->doors,
                    receipt, rgb8, &frame)) return 0;
        } else if (volume && strcmp(volume, "1") == 0) {
            if (!g_state.dm2DoorVolume.pipeline &&
                !dm2_v2_gpu_creature_init(&g_state.dm2DoorVolume,
                    &g_state.dm2PreviewOwner.scene,
                    dm2_v2_creature_vertex_spirv, sizeof(dm2_v2_creature_vertex_spirv),
                    dm2_v2_scene_fragment_spirv, sizeof(dm2_v2_scene_fragment_spirv)))
                return 0;
            if (!dm2_v2_gpu_draw_door_batch_with_volume(&g_state.dm2PreviewOwner,
                    doors, &g_state.dm2DoorVolume, &frame)) return 0;
        } else if (!dm2_v2_gpu_draw_door_batch(&g_state.dm2PreviewOwner, doors))
            return 0;
    }
    if (profile && scene->creature_blits.count &&
        !dm2_v2_gpu_live_creatures_draw(&g_state.dm2CreatureCache,
            &g_state.dm2PreviewOwner, profile, scene, walls, rgb8, &frame,
            dm2_v2_creature_vertex_spirv, sizeof(dm2_v2_creature_vertex_spirv),
            dm2_v2_creature_fragment_spirv,
            sizeof(dm2_v2_creature_fragment_spirv))) return 0;
    texture = dm2_v2_gpu_frame_owner_texture(&g_state.dm2PreviewOwner,
                                               g_state.renderer);
    if (!texture || M11_Render_SetNextViewportTexture(texture,
            scene->viewport_rect.x, scene->viewport_rect.y,
            scene->viewport_rect.w, scene->viewport_rect.h) != M11_RENDER_OK)
        return 0;
    if (!g_state.dm2PreviewReported) {
        fprintf(stderr, "firestaff: dm2-v2-gpu-preview active\n");
        g_state.dm2PreviewReported = 1;
    }
    return 1;
#else
    (void)scene;
    (void)walls;
    (void)doors;
    (void)profile;
    (void)rgb8;
    (void)receipt;
    return 0;
#endif
}

int M11_Render_QueueDm2V2GpuScene(const struct DM2_V2_LiveScene *scene)
{
    return m11_render_queue_dm2_v2_gpu_scene(scene, NULL, NULL, NULL, NULL, NULL);
}

int M11_Render_QueueDm2V2GpuSceneWithWalls(
    const struct DM2_V2_LiveScene *scene,
    const struct DM2_V2_LiveWallBatch *walls)
{
    return walls ? m11_render_queue_dm2_v2_gpu_scene(
        scene, walls, NULL, NULL, NULL, NULL) : 0;
}

#if defined(FIRESTAFF_EXPERIMENTAL_DM2_GPU_SCENE)
int M11_Render_QueueDm2V2GpuSceneWithLiveWalls(
    const DM2_V2_LiveScene *scene,
    DM2_V1_BootProfile *profile,
    const DM2_V1_ViewportM11FrameReceipt *frame,
    const DM2_V1_RuntimeFrameOwnershipReceipt *ownership,
    const uint8_t rgb8[256][3], const uint8_t *viewport, size_t stride)
{
    DM2_V2_LiveDoorBatch doors = {0};
    int result;
    if (!g_state.initialised || !scene ||
        !dm2_v2_live_wall_batch_cache_capture(
            &g_state.dm2WallCache, frame, ownership, rgb8, NULL)) return 0;
    if (!profile) return 0;
    if (scene->doors.count &&
        (ownership->gdat_scene_colorkey > 255u ||
         !dm2_v2_live_door_batch_capture(frame,
            (uint8_t)ownership->gdat_scene_colorkey, rgb8, viewport, stride, &doors))) return 0;
    if (!dm2_v2_gpu_live_scene_eligible_with_doors(scene, frame, ownership,
            &g_state.dm2WallCache.batch, doors.count ? &doors : NULL)) {
        dm2_v2_live_door_batch_destroy(&doors);
        return 0;
    }
    result = m11_render_queue_dm2_v2_gpu_scene(scene, &g_state.dm2WallCache.batch,
        doors.count ? &doors : NULL, profile, rgb8, frame);
    dm2_v2_live_door_batch_destroy(&doors);
    return result;
}

void M11_Render_ClearDm2V2LiveWallCache(void)
{
    dm2_v2_gpu_live_creatures_destroy(&g_state.dm2CreatureCache);
    dm2_v2_gpu_creature_destroy(&g_state.dm2DoorVolume);
    dm2_v2_gpu_door_panel_destroy(&g_state.dm2DoorPanel);
    if (g_state.dm2WallCache.batch.count ||
        g_state.dm2WallCache.rgb8_valid ||
        g_state.dm2WallCache.reuse_count ||
        g_state.dm2WallCache.rebuild_count)
        dm2_v2_live_wall_batch_cache_destroy(&g_state.dm2WallCache);
}
#endif

int M11_Render_Dm1LateralRequested(void)
{
    int ww,wh,dw,dh;
    if (!g_state.initialised || !g_state.dm1_modern_canvas_fit ||
        (g_state.displayAspectMode != M11_DISPLAY_ASPECT_32_9 &&
         g_state.displayAspectMode != M11_DISPLAY_ASPECT_21_9) ||
        g_state.presentationFillWindow || g_state.presentationFitWindow ||
        !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh)) return 0;
    return dm1_modern_lateral_drawable(dw,dh);
}

Dm1ModernHdrPlane *M11_Render_AcquireDm1LateralHDR(int scale)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    float headroom=m11_dm1_hdr_headroom();
    int brightness=g_state.globalBrightness;
    Dm1ModernHdrPlane *plane=&g_state.dm1HdrSide;
    if (!headroom || g_state.dm1HdrSideFailed || !M11_Render_Dm1LateralRequested() ||
        scale<1 || scale>DM1_LATERAL_CPU_MAX_SCALE) return NULL;
    int width=712*scale,height=200*scale;
    if (!m11_hdr_reserve(&plane->pixels,&plane->capacity,width,height)) {
        g_state.dm1HdrSideFailed=1;
        return NULL;
    }
    if (plane->width!=width || plane->height!=height || plane->headroom!=headroom ||
        plane->brightness!=brightness) {
        plane->valid=0;
        g_state.dm1HdrSideUploaded=0;
    }
    plane->width=width;
    plane->height=height;
    plane->headroom=headroom;
    plane->brightness=brightness;
    return plane;
#else
    (void)scale;
    return NULL;
#endif
}

int M11_Render_QueueDm1LateralHDR(Dm1ModernHdrPlane *plane,uint64_t revision,
                                  const float *cpuRgb,float exposure)
{
    g_state.dm1HdrSidePending=0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (!g_state.dm1LateralPending || g_state.dm1HdrSideFailed ||
        plane!=&g_state.dm1HdrSide || !plane->pixels ||
        plane->width!=g_state.dm1LateralW || plane->height!=g_state.dm1LateralH ||
        plane->headroom!=m11_dm1_hdr_headroom() || plane->brightness!=g_state.globalBrightness ||
        revision!=g_state.dm1LateralRevision) return 0;
    if (cpuRgb) {
        plane->valid=m11_hdr_lateral_encode(plane,cpuRgb,exposure);
        g_state.dm1HdrSideUploaded=0;
    }
    if (!plane->valid) goto failed;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (g_state.pq.device) {
        g_state.dm1HdrSidePending=1;
        return 1;
    }
#endif
    if (!g_state.dm1HdrSideUploaded || g_state.dm1HdrSideRevision!=revision) {
        if (!m11_hdr_texture(&g_state.dm1HdrSideTexture,plane->width,plane->height) ||
            !SDL_UpdateTexture(g_state.dm1HdrSideTexture,NULL,plane->pixels,plane->width*8))
            goto failed;
        g_state.dm1HdrSideUploaded=1;
        g_state.dm1HdrSideRevision=revision;
    }
    g_state.dm1HdrSidePending=1;
    return 1;
failed:
    /* The SDR upload is still valid. Avoid retrying a failed allocation
     * or readback on every frame of this renderer session. */
    g_state.dm1HdrSideFailed=1;
#else
    (void)plane;(void)revision;(void)cpuRgb;(void)exposure;
#endif
    return 0;
}

void M11_Render_FadeNextPage(int percent)
{
    g_state.pageFade=percent<0?0:percent>100?100:percent;
}

void M11_Render_DimNextSides(int percent)
{
    g_state.sideDim=percent<0?0:percent>100?100:percent;
}

void M11_Render_DropDm1HDR(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    g_state.dm1HdrCanvas=NULL;
#endif
}

void M11_Render_ClearDm1Lateral(void)
{
    g_state.dm1HdrSidePending=0;
    g_state.dm1LateralPending = 0;
    g_state.dm1GlideQueued = 0;
    g_state.dm1GlideWanted = 0;
}

int M11_Render_QueueDm1LateralRGBA(const uint8_t *rgba,int width,int height,
                                   int centerX,int centerWidth,uint64_t revision)
{
    return M11_Render_QueueDm1LateralForTarget(rgba,width,height,centerX,centerWidth,revision,NULL);
}

int M11_Render_QueueDm1LateralForTarget(const uint8_t *rgba,int width,int height,
    int centerX,int centerWidth,uint64_t revision,const M11_Dm1LateralTarget *target)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (!rgba || width <= 0 || width > 8544 || height <= 0 ||
        height > 4096 || centerX <= 0 ||
        centerWidth <= 0 || centerX > width - centerWidth ||
        centerX + centerWidth >= width ||
        (!M11_Render_Dm1LateralRequested() && !g_state.dm1GlideWanted))
        return 0;
    M11_Render_ClearDm1Lateral();
    if (!g_state.dm1LateralTexture || g_state.dm1LateralW != width ||
        g_state.dm1LateralH != height) {
        SDL_Texture *next=SDL_CreateTexture(g_state.renderer,SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING,width,height);
        if (!next) return 0;
        (void)SDL_SetTextureScaleMode(next,SDL_SCALEMODE_LINEAR);
        if (g_state.dm1LateralTexture) SDL_DestroyTexture(g_state.dm1LateralTexture);
        g_state.dm1LateralTexture=next;
        g_state.dm1LateralUploadValid=0;
        g_state.dm1LateralW=width;g_state.dm1LateralH=height;
    }
    if (!g_state.dm1LateralUploadValid || g_state.dm1LateralRevision!=revision ||
        g_state.dm1LateralBrightness!=g_state.globalBrightness) {
      int defer=0;
#if SDL_VERSION_ATLEAST(3, 4, 0)
      defer=g_state.pq.device && width<=712*DM1_LATERAL_CPU_MAX_SCALE &&
          height<=200*DM1_LATERAL_CPU_MAX_SCALE && m11_dm1_hdr_headroom()>1;
#endif
      if (defer || g_state.globalBrightness != 100) {
        size_t bytes=(size_t)width*(size_t)height*4u;
        if(bytes>g_state.dm1LateralCapacity) {
            unsigned char *p=realloc(g_state.dm1LateralPixels,bytes);
            if(!p)return 0;
            g_state.dm1LateralPixels=p;
            g_state.dm1LateralCapacity=bytes;
        }
        if (g_state.globalBrightness==100) memcpy(g_state.dm1LateralPixels,rgba,bytes);
        else for(size_t i=0;i<bytes;i+=4u) {
            for(int c=0;c<3;c++) {
                int value=(rgba[i+c]*g_state.globalBrightness)/100;
                g_state.dm1LateralPixels[i+c]=(unsigned char)(value>255?255:value);
            }
            g_state.dm1LateralPixels[i+3u]=rgba[i+3u];
        }
        rgba=g_state.dm1LateralPixels;
      }
#if SDL_VERSION_ATLEAST(3, 4, 0)
      g_state.pqDeferredSide=defer;
#endif
      if (!defer && !SDL_UpdateTexture(g_state.dm1LateralTexture,NULL,rgba,width*4)) {
        g_state.dm1LateralUploadValid=0;
        return 0;
      }
      g_state.dm1LateralUploadValid=1;
      g_state.dm1LateralRevision=revision;
      g_state.dm1LateralBrightness=g_state.globalBrightness;
    }
    g_state.dm1LateralCenterX=centerX;
    g_state.dm1LateralCenterW=centerWidth;
    g_state.dm1LateralTarget=target?*target:(M11_Dm1LateralTarget){0};
    g_state.dm1LateralPending=1;
    return 1;
#else
    (void)target;
    (void)rgba;(void)width;(void)height;(void)centerX;(void)centerWidth;(void)revision;
    return 0;
#endif
}

#if SDL_VERSION_ATLEAST(3, 0, 0)
/* The parts of the side picture that the display shows now. */
static int m11_dm1_lateral_layout(Dm1LateralLayout *layout)
{
    int ww,wh,dw,dh,x=0,y=0,w=0,h=0;
    if (!g_state.dm1LateralTexture || !M11_Render_Dm1LateralRequested() ||
        !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh)) return 0;
    m11_compute_present_rect(&x,&y,&w,&h);
    return dm1_modern_lateral_layout_ratio(dw,dh,x,y,w,h,g_state.dm1LateralW,g_state.dm1LateralH,
        g_state.dm1LateralCenterX,g_state.dm1LateralCenterX+g_state.dm1LateralCenterW,
        g_state.displayAspectMode == M11_DISPLAY_ASPECT_21_9 ? 21 : 32,9,layout);
}
#endif

void M11_Render_Dm1GlideForget(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (g_state.dm1GlidePage) SDL_DestroyTexture(g_state.dm1GlidePage);
    if (g_state.dm1GlideSide) SDL_DestroyTexture(g_state.dm1GlideSide);
    for (int i=0;i<2;i++) {
        if (g_state.dm1GlideThings[i]) SDL_DestroyTexture(g_state.dm1GlideThings[i]);
        g_state.dm1GlideThings[i]=NULL;
        g_state.dm1GlideThingsW[i]=g_state.dm1GlideThingsH[i]=0;
    }
#endif
    free(g_state.dm1GlideVertices);
    free(g_state.dm1GlideIndices);
    g_state.dm1GlideVertices=NULL;
    g_state.dm1GlideIndices=NULL;
    g_state.dm1GlidePage=g_state.dm1GlideSide=NULL;
    g_state.dm1GlideCapacity=0;
    g_state.dm1GlidePageW=g_state.dm1GlidePageH=g_state.dm1GlideSideW=g_state.dm1GlideSideH=0;
    g_state.dm1GlideArmed=g_state.dm1GlideShown=g_state.dm1GlideFresh=g_state.dm1GlideOldSide=0;
    g_state.dm1GlideMesh=NULL;
}

int M11_Render_Dm1GlideKeep(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_Texture *page=g_state.dm1GlidePage,*side=g_state.dm1GlideSide;
    int w=g_state.dm1GlidePageW,h=g_state.dm1GlidePageH;
    const int fresh=g_state.dm1GlideFresh;
    g_state.dm1GlideFresh=g_state.dm1GlideOldSide=0;
    if (!g_state.dm1GlideShown || !g_state.texture || !g_state.contentW) return 0;
    g_state.dm1GlidePage=g_state.texture;
    g_state.dm1GlidePageW=g_state.textureW;
    g_state.dm1GlidePageH=g_state.textureH;
    g_state.dm1GlideScale=g_state.contentW/320;
    g_state.texture=page;
    g_state.textureW=w;
    g_state.textureH=h;
    if (page) m11_apply_texture_scale_filter(page);
    if (fresh) {
        w=g_state.dm1GlideSideW;h=g_state.dm1GlideSideH;
        g_state.dm1GlideSide=g_state.dm1LateralTexture;
        g_state.dm1GlideSideW=g_state.dm1LateralW;
        g_state.dm1GlideSideH=g_state.dm1LateralH;
        g_state.dm1LateralTexture=side;
        g_state.dm1LateralW=w;g_state.dm1LateralH=h;
        g_state.dm1LateralUploadValid=0;
        g_state.dm1GlideOldSide=1;
    }
    side=g_state.dm1GlideThings[0];
    w=g_state.dm1GlideThingsW[0];h=g_state.dm1GlideThingsH[0];
    g_state.dm1GlideThings[0]=g_state.dm1GlideThings[1];
    g_state.dm1GlideThingsW[0]=g_state.dm1GlideThingsW[1];
    g_state.dm1GlideThingsH[0]=g_state.dm1GlideThingsH[1];
    g_state.dm1GlideThings[1]=side;
    g_state.dm1GlideThingsW[1]=w;g_state.dm1GlideThingsH[1]=h;
    return 1;
#else
    return 0;
#endif
}

int M11_Render_Dm1GlideSideFresh(void) { return g_state.dm1GlideFresh; }

void M11_Render_Dm1GlideWantSide(void) { g_state.dm1GlideWanted=1; }

void M11_Render_Dm1GlideSideQueued(void) { g_state.dm1GlideQueued=g_state.dm1LateralPending; }

int M11_Render_Dm1GlideThings(const uint8_t *rgba,const uint8_t *cover,int width,int height)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    uint8_t *pixels;
    int pitch;
    if (!g_state.initialised || !rgba || !cover || width<1 || height<1) return 0;
    if (!g_state.dm1GlideThings[1] || g_state.dm1GlideThingsW[1]!=width ||
        g_state.dm1GlideThingsH[1]!=height) {
        if (g_state.dm1GlideThings[1]) SDL_DestroyTexture(g_state.dm1GlideThings[1]);
        g_state.dm1GlideThings[1]=SDL_CreateTexture(g_state.renderer,SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING,width,height);
        if (!g_state.dm1GlideThings[1]) return 0;
        g_state.dm1GlideThingsW[1]=width;g_state.dm1GlideThingsH[1]=height;
    }
    if (!SDL_LockTexture(g_state.dm1GlideThings[1],NULL,(void **)&pixels,&pitch)) return 0;
    for (int y=0;y<height;y++) {
        const uint8_t *from=rgba+(size_t)y*width*4u,*mask=cover+(size_t)y*width;
        uint8_t *to=pixels+(size_t)y*pitch;
        for (int x=0;x<width;x++,from+=4,to+=4) {
            for (int c=0;c<3;c++) {
                const int value=from[c]*g_state.globalBrightness/100;
                to[c]=(uint8_t)(value>255?255:value);
            }
            to[3]=mask[x]?255:0;
        }
    }
    SDL_UnlockTexture(g_state.dm1GlideThings[1]);
    return 1;
#else
    (void)rgba;(void)cover;(void)width;(void)height;
    return 0;
#endif
}

int M11_Render_Dm1GlideSides(int *newSide,int *bands)
{
    *newSide=g_state.dm1GlideFresh || g_state.dm1GlideQueued;
    *bands=0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    Dm1LateralLayout layout;
    if (m11_dm1_lateral_layout(&layout)) {
        const float unit=(float)g_state.dm1LateralW/712.0f;
        *bands=(int)ceilf(layout.source[0].w/unit-0.01f);
    }
#endif
    return g_state.dm1GlideOldSide;
}

void M11_Render_Dm1GlideShow(const M11_Dm1GlideMesh *mesh)
{
    g_state.dm1GlideArmed=1;
    g_state.dm1GlideMesh=mesh;
}

/* Lay the two pictures on the mesh, over the view and the side pictures. */
static int m11_draw_dm1_glide(int x,int y,int w,int h)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    const M11_Dm1GlideMesh *mesh=g_state.dm1GlideMesh;
    Dm1LateralLayout layout;
    SDL_Rect clip={x,y,w,h};
    int ok=1,most=0;
    if (!mesh) return 1;
    const float unit=(float)h/200.0f;
    float leftUnit=unit,rightUnit=unit;
    if (m11_dm1_lateral_layout(&layout)) {
        const float scale=(float)g_state.dm1LateralW/712.0f;
        leftUnit=layout.destination[0].w*scale/layout.source[0].w;
        rightUnit=layout.destination[1].w*scale/layout.source[1].w;
        clip=(SDL_Rect){(int)layout.destination[0].x,y,0,h};
        clip.w=(int)(layout.destination[1].x+layout.destination[1].w)-clip.x;
    }
    for (int i=0;i<M11_DM1_GLIDE_LISTS;i++)if (mesh->list[i].quads>most) most=mesh->list[i].quads;
    if (most>g_state.dm1GlideCapacity) {
        SDL_Vertex *vertices=realloc(g_state.dm1GlideVertices,(size_t)most*4u*sizeof(*vertices));
        if (vertices) g_state.dm1GlideVertices=vertices;
        int *indices=realloc(g_state.dm1GlideIndices,(size_t)most*6u*sizeof(*indices));
        if (indices) g_state.dm1GlideIndices=indices;
        if (!vertices || !indices) return 1;
        for (int i=g_state.dm1GlideCapacity;i<most;i++) {
            static const int corner[6]={0,1,2,2,1,3};
            for (int c=0;c<6;c++) indices[i*6+c]=i*4+corner[c];
        }
        g_state.dm1GlideCapacity=most;
    }
    if (!SDL_SetRenderClipRect(g_state.renderer,&clip)) return 1;
    for (int i=0;i<M11_DM1_GLIDE_LISTS && ok;i++) {
        const M11_Dm1GlideList *list=&mesh->list[i];
        const int things=i>=M11_DM1_GLIDE_OLD_THINGS;
        const int old=i<M11_DM1_GLIDE_NEW_VIEW,side=things || (i&1);
        SDL_Texture *texture=things?g_state.dm1GlideThings[i-M11_DM1_GLIDE_OLD_THINGS]:old?(side?g_state.dm1GlideSide:g_state.dm1GlidePage):
                                 (side?g_state.dm1LateralTexture:g_state.texture);
        if (!list->quads || !texture) continue;
        float fx,fy,ox,oy;
        if (side) {
            fx=1.0f/712.0f;fy=1.0f/200.0f;ox=-(float)M11_DM1_GLIDE_LEFT;oy=-(float)M11_DM1_GLIDE_TOP;
        } else {
            const float scale=old?(float)g_state.dm1GlideScale:(float)g_state.contentW/320.0f;
            fx=scale/(float)(old?g_state.dm1GlidePageW:g_state.textureW);
            fy=scale/(float)(old?g_state.dm1GlidePageH:g_state.textureH);
            ox=0.0f;oy=-(float)M11_DM1_GLIDE_TOP;
        }
        for (int n=0;n<list->quads*4;n++) {
            const M11_Dm1GlideVertex *v=&list->vertex[n];
            const float across=v->x<0.0f?v->x*leftUnit:v->x<=320.0f?v->x*(float)w/320.0f:
                (float)w+(v->x-320.0f)*rightUnit;
            g_state.dm1GlideVertices[n]=(SDL_Vertex){
                {(float)x+across,(float)y+(v->y-(float)M11_DM1_GLIDE_TOP)*unit},
                {1.0f,1.0f,1.0f,v->alpha},{(v->u+ox)*fx,(v->v+oy)*fy}};
            SDL_FColor *color=&g_state.dm1GlideVertices[n].color;
            color->r=fminf(v->light,1.0f);
            /* Bright stone is pale in the pictures, and darker stone brown. */
            color->g=powf(color->r,1.12f);
            color->b=powf(color->r,1.35f);
        }
        SDL_BlendMode before;
        SDL_ScaleMode filter;
        (void)SDL_GetTextureBlendMode(texture,&before);
        (void)SDL_GetTextureScaleMode(texture,&filter);
        (void)SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_LINEAR);
        (void)SDL_SetTextureBlendMode(texture,old?SDL_BLENDMODE_NONE:SDL_BLENDMODE_BLEND);
        /* Things show in the view and beside the page, never on its panels. */
        const SDL_Rect part[3]={{x,y+(int)lroundf(33.0f*unit),w*224/320,(int)lroundf(136.0f*unit)},
            {clip.x,y,x-clip.x,h},{x+w,y,clip.x+clip.w-x-w,h}};
        for (int p=0;p<(things?3:1) && ok;p++) {
            if (things && (part[p].w<1 || !SDL_SetRenderClipRect(g_state.renderer,&part[p]))) continue;
            ok=SDL_RenderGeometry(g_state.renderer,texture,g_state.dm1GlideVertices,list->quads*4,
                                  g_state.dm1GlideIndices,list->quads*6);
        }
        /* A color over 1 may be cut off. Add what is missing. */
        int bright=0;
        for (int q=0;q<list->quads;q++) {
            const M11_Dm1GlideVertex *v=&list->vertex[q*4];
            if (v[0].light<1.02f && v[1].light<1.02f && v[2].light<1.02f && v[3].light<1.02f) continue;
            for (int c=0;c<4;c++) {
                SDL_Vertex vertex=g_state.dm1GlideVertices[q*4+c];
                vertex.color.r=vertex.color.g=vertex.color.b=fmaxf(v[c].light-1.0f,0.0f);
                g_state.dm1GlideVertices[bright*4+c]=vertex;
            }
            bright++;
        }
        if (ok && bright) {
            (void)SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_ADD);
            for (int p=0;p<(things?3:1) && ok;p++) {
                if (things && (part[p].w<1 || !SDL_SetRenderClipRect(g_state.renderer,&part[p]))) continue;
                ok=SDL_RenderGeometry(g_state.renderer,texture,g_state.dm1GlideVertices,bright*4,
                                      g_state.dm1GlideIndices,bright*6);
            }
        }
        (void)SDL_SetTextureBlendMode(texture,before);
        (void)SDL_SetTextureScaleMode(texture,filter);
    }
    (void)SDL_SetRenderClipRect(g_state.renderer,NULL);
    return ok;
#else
    (void)x;(void)y;(void)w;(void)h;
    return 1;
#endif
}

int M11_Render_Dm1GlidePresent(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    int x=0,y=0,w=0,h=0;
    if (!g_state.initialised || !g_state.dm1GlideShown || !g_state.dm1GlideMesh ||
        !g_state.texture) return 0;
    m11_compute_present_rect(&x,&y,&w,&h);
    const SDL_FRect from={0,0,(float)g_state.contentW,(float)g_state.contentH};
    const SDL_FRect to={(float)x,(float)y,(float)w,(float)h};
    SDL_ScaleMode filter;
    (void)SDL_GetTextureScaleMode(g_state.texture,&filter);
    (void)SDL_SetTextureScaleMode(g_state.texture,SDL_SCALEMODE_LINEAR);
    int ok=SDL_RenderClear(g_state.renderer) &&
        SDL_RenderTexture(g_state.renderer,g_state.texture,&from,&to) &&
        m11_draw_dm1_glide(x,y,w,h);
    (void)SDL_SetTextureScaleMode(g_state.texture,filter);
    if (!ok) return 0;
    m11_apply_pixel_grid_overlay(x,y,w,h,g_state.contentW,g_state.contentH);
    return m11_renderer_present();
#else
    return 0;
#endif
}

static int m11_draw_dm1_lateral(int centerX,int centerY,int centerW,int centerH,int hdr)
{
    const int dim=g_state.sideDim;
    g_state.sideDim=0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    int ww,wh,dw,dh;
    SDL_FRect src,dst;
    Dm1LateralLayout layout;
    int left=g_state.dm1LateralCenterX;
    int right=left+g_state.dm1LateralCenterW;
    if (!g_state.dm1LateralPending) return 1;
    int linear=hdr && g_state.dm1HdrSidePending && g_state.dm1HdrSideTexture &&
        g_state.dm1HdrSide.headroom==m11_dm1_hdr_headroom() &&
        g_state.dm1HdrSide.brightness==g_state.globalBrightness;
    M11_Render_ClearDm1Lateral();
    if (!g_state.dm1LateralTexture || !M11_Render_Dm1LateralRequested()) return 1;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (g_state.pqDeferredSide) {
        if (!SDL_UpdateTexture(g_state.dm1LateralTexture,NULL,g_state.dm1LateralPixels,
                               g_state.dm1LateralW*4)) return 0;
        g_state.pqDeferredSide=0;
    }
#endif
    /* A resize between source validation and presentation can expose
     * unverified columns. Consume this queue entry without drawing it. */
    const M11_Dm1LateralTarget *t=&g_state.dm1LateralTarget;
    if (!M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh) ||
        (t->dw && (dw!=t->dw || dh!=t->dh || centerX!=t->x || centerY!=t->y ||
                   centerW!=t->w || centerH!=t->h)) ||
        !dm1_modern_lateral_layout_ratio(dw,dh,centerX,centerY,centerW,centerH,
            g_state.dm1LateralW,g_state.dm1LateralH,left,right,
            g_state.displayAspectMode == M11_DISPLAY_ASPECT_21_9 ? 21 : 32,9,&layout)) return 1;
    const Uint8 light=(Uint8)(255*(100-dim)/100);
    (void)SDL_SetTextureColorMod(g_state.dm1LateralTexture,light,light,light);
    for (int i=0;i<2;i++) {
        Dm1LateralRect s=layout.source[i],d=layout.destination[i];
        src=(SDL_FRect){s.x,s.y,s.w,s.h};
        dst=(SDL_FRect){d.x,d.y,d.w,d.h};
        if (linear) {
            if (SDL_RenderTextureRotated(g_state.renderer,g_state.dm1HdrSideTexture,
                                         &src,&dst,0,NULL,SDL_FLIP_VERTICAL)) continue;
            /* If the second strip failed, overwrite the first as well. */
            g_state.dm1HdrSideFailed=1;
            linear=0;
            i=-1;
            continue;
        }
        if (!SDL_RenderTexture(g_state.renderer,g_state.dm1LateralTexture,&src,&dst)) return 0;
    }
#else
    (void)hdr;
    (void)centerX;(void)centerY;(void)centerW;(void)centerH;
#endif
    return 1;
}

static int m11_draw_next_viewport_texture(int dest_x, int dest_y,
                                          int dest_w, int dest_h)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_Texture *texture = g_state.nextViewportTexture;
    SDL_Rect source_rect = g_state.nextViewportRect;
    SDL_FRect destination;
    M11_Render_ClearNextViewportTexture();
    if (!texture) return 1;
    if (dest_w <= 0 || dest_h <= 0) return 0;
    destination.x = (float)dest_x + (float)source_rect.x * dest_w /
                    M11_FB_WIDTH;
    destination.y = (float)dest_y + (float)source_rect.y * dest_h /
                    M11_FB_HEIGHT;
    destination.w = (float)source_rect.w * dest_w / M11_FB_WIDTH;
    destination.h = (float)source_rect.h * dest_h / M11_FB_HEIGHT;
    return SDL_RenderTexture(g_state.renderer, texture, NULL, &destination);
#else
    (void)dest_x; (void)dest_y; (void)dest_w; (void)dest_h;
    return 1;
#endif
}

int M11_Render_Present(void) {
    return M11_Render_PresentIndexed(g_state.framebuffer, M11_FB_WIDTH, M11_FB_HEIGHT);
}

int M11_Render_PresentScaledIndexed(const unsigned char* framebuffer,
                                    int logicalWidth,
                                    int logicalHeight,
                                    int scale) {
    g_state.dm1HdrCanvas=NULL;
    int scaledWidth;
    int scaledHeight;
    int uploadW;
    int uploadH;
    int cpuNearestPresent = 0;
    int destX = 0;
    int destY = 0;
    int destW = 0;
    int destH = 0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_FRect sourceRect;
    SDL_FRect destRect;
#else
    SDL_Rect sourceRect;
    SDL_Rect destRect;
#endif

    if (scale == 1) {
        return M11_Render_PresentIndexed(framebuffer, logicalWidth, logicalHeight);
    }
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!framebuffer || logicalWidth <= 0 || logicalHeight <= 0 || scale <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (logicalWidth > 4096 / scale || logicalHeight > 4096 / scale) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    scaledWidth = logicalWidth * scale;
    scaledHeight = logicalHeight * scale;
    g_state.contentW = scaledWidth;
    g_state.contentH = scaledHeight;
    m11_compute_present_rect(&destX, &destY, &destW, &destH);
    uploadW = scaledWidth;
    uploadH = scaledHeight;
    /* ReDMCSB DUNVIEW.C F0115 draws DM1 wall inscriptions as hard M648
     * 8x8 cells before presentation.  V2.0 reaches this scaled path
     * (320x200 -> 640x400) and may still be stretched again by SDL to a
     * Retina/non-integer drawable.  Build that final nearest image on the
     * CPU so Metal/SDL cannot soften inscription strokes during the last
     * presentation stretch. */
    /* V1 is deliberately CPU-nearest-scaled to protect its original pixel
     * grid on HiDPI backends.  Doing that in Modern turns a Retina drawable
     * into the post-process working surface (often several million pixels),
     * which makes every enabled filter run at display resolution and also
     * erases the user-selected internal-resolution boundary.  Modern keeps
     * its selected texture size and lets the GPU perform the final nearest
     * or linear presentation. */
    if (!g_state.modern_presentation_active &&
        g_state.scaleFilter == M11_SCALE_FILTER_NEAREST &&
        destW > 0 && destH > 0 &&
        (destW != scaledWidth || destH != scaledHeight)) {
        uploadW = destW;
        uploadH = destH;
        cpuNearestPresent = 1;
    }
    if (m11_recreate_texture_if_needed(uploadW, uploadH) != M11_RENDER_OK) {
        return M11_RENDER_ERR_TEXTURE;
    }
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = uploadW;
    g_state.presentedH = uploadH;
    if (g_state.v2_dither_enabled
            && logicalWidth == M11_FB_WIDTH
            && logicalHeight == M11_FB_HEIGHT) {
        static unsigned char v2DitherScratch[M11_FB_BYTES];
        memcpy(v2DitherScratch, framebuffer, (size_t)M11_FB_BYTES);
        m11_apply_v2_filters_indexed_pre(v2DitherScratch, logicalWidth, logicalHeight);
        if (cpuNearestPresent) {
            m11_framebuffer_to_rgba_resampled(v2DitherScratch,
                                              logicalWidth,
                                              logicalHeight,
                                              uploadW,
                                              uploadH);
        } else {
            m11_framebuffer_to_rgba_scaled(v2DitherScratch, logicalWidth, logicalHeight, scale);
        }
    } else {
        if (cpuNearestPresent) {
            m11_framebuffer_to_rgba_resampled(framebuffer,
                                              logicalWidth,
                                              logicalHeight,
                                              uploadW,
                                              uploadH);
        } else {
            m11_framebuffer_to_rgba_scaled(framebuffer, logicalWidth, logicalHeight, scale);
        }
    }
    m11_apply_v2_filters_rgba_post(uploadW, uploadH);

#if SDL_VERSION_ATLEAST(3, 0, 0)
    sourceRect.x = 0.0f;
    sourceRect.y = 0.0f;
    sourceRect.w = (float)uploadW;
    sourceRect.h = (float)uploadH;
    {
        SDL_Rect updateRect;
        updateRect.x = 0;
        updateRect.y = 0;
        updateRect.w = uploadW;
        updateRect.h = uploadH;
        if (!SDL_UpdateTexture(
                g_state.texture,
                &updateRect,
                g_state.presentBuffer,
                uploadW * 4)) {
            return M11_RENDER_ERR_TEXTURE;
        }
    }
    if (!SDL_RenderClear(g_state.renderer)) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = (float)destX;
    destRect.y = (float)destY;
    destRect.w = (float)destW;
    destRect.h = (float)destH;
    if (cpuNearestPresent) {
        destRect.w = (float)uploadW;
        destRect.h = (float)uploadH;
    }
    if (!SDL_RenderTexture(g_state.renderer, g_state.texture, &sourceRect, &destRect)) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 scaledWidth, scaledHeight);
    if (!m11_draw_next_viewport_texture(destX, destY, destW, destH)) {
        return M11_RENDER_ERR_RENDERER;
    }
    if (!m11_renderer_present()) {
        return M11_RENDER_ERR_RENDERER;
    }
#else
    sourceRect.x = 0;
    sourceRect.y = 0;
    sourceRect.w = uploadW;
    sourceRect.h = uploadH;
    if (SDL_UpdateTexture(
            g_state.texture,
            &sourceRect,
            g_state.presentBuffer,
            uploadW * 4) != 0) {
        return M11_RENDER_ERR_TEXTURE;
    }
    if (SDL_RenderClear(g_state.renderer) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = destX;
    destRect.y = destY;
    destRect.w = destW;
    destRect.h = destH;
    if (cpuNearestPresent) {
        destRect.w = uploadW;
        destRect.h = uploadH;
    }
    if (SDL_RenderCopy(g_state.renderer, g_state.texture, &sourceRect, &destRect) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 scaledWidth, scaledHeight);
    SDL_RenderPresent(g_state.renderer);
#endif
    return M11_RENDER_OK;
}

/* Keep the previous 4096-square pixel budget while allowing 32:9 targets.
 * Both normal and special-palette frames must accept the same sizes. */
static int m11_indexed_target_valid(int width, int height) {
    return width > 0 && width <= M11_MAX_WINDOW_WIDTH &&
           height > 0 && height <= M11_MAX_WINDOW_HEIGHT &&
           width <= (4096 * 4096) / height;
}

int M11_Render_PresentIndexedToResolution(const unsigned char* framebuffer,
                                          int logicalWidth,
                                          int logicalHeight,
                                          int targetWidth,
                                          int targetHeight) {
    g_state.dm1HdrCanvas=NULL;
    int destX = 0;
    int destY = 0;
    int destW = 0;
    int destH = 0;
    int uploadW;
    int uploadH;
    int cpuNearestPresent = 0;
    int tiledPresent = 0;
    Uint64 stageStart;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_FRect sourceRect;
    SDL_FRect destRect;
#else
    SDL_Rect sourceRect;
    SDL_Rect destRect;
#endif

    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!framebuffer ||
        logicalWidth <= 0 || logicalHeight <= 0 ||
        !m11_indexed_target_valid(targetWidth, targetHeight)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (g_present_timing_enabled) {
        memset(&g_last_present_timing, 0, sizeof(g_last_present_timing));
    }
    if (targetWidth == logicalWidth && targetHeight == logicalHeight) {
        return M11_Render_PresentIndexed(framebuffer, logicalWidth, logicalHeight);
    }
    g_state.contentW = targetWidth;
    g_state.contentH = targetHeight;
    m11_compute_present_rect(&destX, &destY, &destW, &destH);
    uploadW = targetWidth;
    uploadH = targetHeight;
    /* Same V1 clarity guard as M11_Render_PresentIndexed(): when nearest
     * filtering is active and SDL would still stretch the texture to the
     * current drawable, CPU-resample to the exact destination size and render
     * 1:1. This keeps ReDMCSB's hard 8x8 wall-inscription glyphs readable on
     * HiDPI/non-integer window sizes that use the explicit-resolution path. */
    if (!g_state.modern_presentation_active &&
        g_state.scaleFilter == M11_SCALE_FILTER_NEAREST &&
        destW > 0 && destH > 0 &&
        (destW != targetWidth || destH != targetHeight)) {
        uploadW = destW;
        uploadH = destH;
        cpuNearestPresent = 1;
    }
    if (m11_recreate_texture_if_needed(uploadW, uploadH) != M11_RENDER_OK) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
        /* Upload the final drawable rectangle in 1:1 tiles. This avoids
         * filtering seams on renderers with small maximum textures. */
        if (destW <= 0 || destH <= 0) {
            return M11_RENDER_ERR_TEXTURE;
        }
        /* recreate_texture already reserved the target-sized RGBA buffer. */
        if (!g_state.presentBuffer ||
            g_state.presentCapacity / 4u / (size_t)uploadH < (size_t)uploadW)
            return M11_RENDER_ERR_TEXTURE;
        tiledPresent = 1;
#else
        return M11_RENDER_ERR_TEXTURE;
#endif
    }
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = uploadW;
    g_state.presentedH = uploadH;
    stageStart = m11_present_timing_now();
    if (g_state.v2_dither_enabled
            && logicalWidth == M11_FB_WIDTH
            && logicalHeight == M11_FB_HEIGHT) {
        static unsigned char v2DitherScratch[M11_FB_BYTES];
        memcpy(v2DitherScratch, framebuffer, (size_t)M11_FB_BYTES);
        m11_apply_v2_filters_indexed_pre(v2DitherScratch, logicalWidth, logicalHeight);
        m11_framebuffer_to_rgba_resampled(v2DitherScratch,
                                          logicalWidth,
                                          logicalHeight,
                                          uploadW,
                                          uploadH);
    } else {
        m11_framebuffer_to_rgba_resampled(framebuffer,
                                          logicalWidth,
                                          logicalHeight,
                                          uploadW,
                                          uploadH);
    }
    m11_apply_v2_filters_rgba_post(uploadW, uploadH);
    m11_apply_next_rgba_overlay(g_state.presentBuffer, logicalWidth, logicalHeight,
                                        uploadW, uploadH);
    g_last_present_timing.framebufferConvertMs =
        m11_present_timing_elapsed_ms(stageStart);
    g_last_present_timing.width = uploadW;
    g_last_present_timing.height = uploadH;
    g_last_present_timing.cpuNearestUpscale = cpuNearestPresent;
    stageStart = m11_present_timing_now();

#if SDL_VERSION_ATLEAST(3, 0, 0)
    sourceRect.x = 0.0f;
    sourceRect.y = 0.0f;
    sourceRect.w = (float)uploadW;
    sourceRect.h = (float)uploadH;
    if (!tiledPresent) {
        SDL_Rect updateRect;
        updateRect.x = 0;
        updateRect.y = 0;
        updateRect.w = uploadW;
        updateRect.h = uploadH;
        if (!SDL_UpdateTexture(g_state.texture,
                               &updateRect,
                               g_state.presentBuffer,
                               uploadW * 4)) {
            return M11_RENDER_ERR_TEXTURE;
        }
    }
    g_last_present_timing.textureUploadMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    if (!SDL_RenderClear(g_state.renderer)) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = (float)destX;
    destRect.y = (float)destY;
    destRect.w = (float)destW;
    destRect.h = (float)destH;
    if (cpuNearestPresent) {
        destRect.w = (float)uploadW;
        destRect.h = (float)uploadH;
    }
    if (tiledPresent) {
        bool ok = g_state.scaleFilter == M11_SCALE_FILTER_LINEAR ?
            m11_render_rgba_tiles_linear(g_state.renderer, g_state.presentBuffer,
                uploadW, uploadH, destX, destY, destW, destH, 2048) :
            m11_render_rgba_tiles(g_state.renderer, g_state.presentBuffer,
                uploadW, uploadH, destX, destY, destW, destH, 2048);
        if (!ok) return M11_RENDER_ERR_RENDERER;
    } else if (!SDL_RenderTexture(g_state.renderer, g_state.texture, &sourceRect, &destRect)) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 targetWidth, targetHeight);
    g_last_present_timing.rendererSubmitMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    if (!m11_draw_next_viewport_texture(destX, destY, destW, destH)) {
        return M11_RENDER_ERR_RENDERER;
    }
    if (!m11_renderer_present()) {
        return M11_RENDER_ERR_RENDERER;
    }
    g_last_present_timing.presentCallMs =
        m11_present_timing_elapsed_ms(stageStart);
#else
    sourceRect.x = 0;
    sourceRect.y = 0;
    sourceRect.w = uploadW;
    sourceRect.h = uploadH;
    if (SDL_UpdateTexture(g_state.texture,
                          &sourceRect,
                          g_state.presentBuffer,
                          uploadW * 4) != 0) {
        return M11_RENDER_ERR_TEXTURE;
    }
    g_last_present_timing.textureUploadMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    if (SDL_RenderClear(g_state.renderer) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = destX;
    destRect.y = destY;
    destRect.w = destW;
    destRect.h = destH;
    if (cpuNearestPresent) {
        destRect.w = uploadW;
        destRect.h = uploadH;
    }
    if (SDL_RenderCopy(g_state.renderer, g_state.texture, &sourceRect, &destRect) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 targetWidth, targetHeight);
    g_last_present_timing.rendererSubmitMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    SDL_RenderPresent(g_state.renderer);
    g_last_present_timing.presentCallMs =
        m11_present_timing_elapsed_ms(stageStart);
#endif
    g_last_present_timing.valid = g_present_timing_enabled;
    return M11_RENDER_OK;
}

int M11_Render_PresentIndexedToResolutionWithSpecialPalette(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int targetWidth,
    int targetHeight,
    int specialPalette) {
    g_state.dm1HdrCanvas=NULL;
    int destX = 0;
    int destY = 0;
    int destW = 0;
    int destH = 0;
    int uploadW;
    int uploadH;
    int cpuNearestPresent = 0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_FRect sourceRect;
    SDL_FRect destRect;
#else
    SDL_Rect sourceRect;
    SDL_Rect destRect;
#endif

    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!framebuffer ||
        logicalWidth <= 0 || logicalHeight <= 0 ||
        !m11_indexed_target_valid(targetWidth, targetHeight) ||
        specialPalette < 0 ||
        specialPalette >= VGA_PALETTE_PC34_SPECIAL_PALETTE_COUNT) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (targetWidth == logicalWidth && targetHeight == logicalHeight) {
        return M11_Render_PresentIndexedWithSpecialPalette(framebuffer,
                                                           logicalWidth,
                                                           logicalHeight,
                                                           specialPalette);
    }
    g_state.contentW = targetWidth;
    g_state.contentH = targetHeight;
    m11_compute_present_rect(&destX, &destY, &destW, &destH);
    uploadW = targetWidth;
    uploadH = targetHeight;
    if (!g_state.modern_presentation_active &&
        g_state.scaleFilter == M11_SCALE_FILTER_NEAREST &&
        destW > 0 && destH > 0 &&
        (destW != targetWidth || destH != targetHeight)) {
        uploadW = destW;
        uploadH = destH;
        cpuNearestPresent = 1;
    }
    if (m11_recreate_texture_if_needed(uploadW, uploadH) != M11_RENDER_OK) {
        return M11_RENDER_ERR_TEXTURE;
    }
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = uploadW;
    g_state.presentedH = uploadH;
    m11_framebuffer_to_rgba_special_resampled(framebuffer,
                                              logicalWidth,
                                              logicalHeight,
                                              uploadW,
                                              uploadH,
                                              specialPalette);
    /* TITLE.C and SWSH.C own the indexed pixels and special VGA palette.
     * V2.0 may only filter their expanded presentation copy, just as it
     * does for the ordinary indexed path. */
    m11_apply_v2_special_palette_correction(uploadW, uploadH);
    m11_apply_v2_filters_rgba_post(uploadW, uploadH);

#if SDL_VERSION_ATLEAST(3, 0, 0)
    sourceRect.x = 0.0f;
    sourceRect.y = 0.0f;
    sourceRect.w = (float)uploadW;
    sourceRect.h = (float)uploadH;
    {
        SDL_Rect updateRect;
        updateRect.x = 0;
        updateRect.y = 0;
        updateRect.w = uploadW;
        updateRect.h = uploadH;
        if (!SDL_UpdateTexture(g_state.texture,
                               &updateRect,
                               g_state.presentBuffer,
                               uploadW * 4)) {
            return M11_RENDER_ERR_TEXTURE;
        }
    }
    if (!SDL_RenderClear(g_state.renderer)) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = (float)destX;
    destRect.y = (float)destY;
    destRect.w = (float)destW;
    destRect.h = (float)destH;
    if (cpuNearestPresent) {
        destRect.w = (float)uploadW;
        destRect.h = (float)uploadH;
    }
    if (!SDL_RenderTexture(g_state.renderer, g_state.texture, &sourceRect, &destRect)) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 targetWidth, targetHeight);
    if (!m11_draw_next_viewport_texture(destX, destY, destW, destH)) {
        return M11_RENDER_ERR_RENDERER;
    }
    if (!m11_renderer_present()) {
        return M11_RENDER_ERR_RENDERER;
    }
#else
    sourceRect.x = 0;
    sourceRect.y = 0;
    sourceRect.w = uploadW;
    sourceRect.h = uploadH;
    if (SDL_UpdateTexture(g_state.texture,
                          &sourceRect,
                          g_state.presentBuffer,
                          uploadW * 4) != 0) {
        return M11_RENDER_ERR_TEXTURE;
    }
    if (SDL_RenderClear(g_state.renderer) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = destX;
    destRect.y = destY;
    destRect.w = destW;
    destRect.h = destH;
    if (cpuNearestPresent) {
        destRect.w = uploadW;
        destRect.h = uploadH;
    }
    if (SDL_RenderCopy(g_state.renderer, g_state.texture, &sourceRect, &destRect) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 targetWidth, targetHeight);
    SDL_RenderPresent(g_state.renderer);
#endif
    return M11_RENDER_OK;
}

int M11_Render_PresentIndexed(const unsigned char* framebuffer,
                              int logicalWidth,
                              int logicalHeight) {
    g_state.dm1HdrCanvas=NULL;
    int uploadW;
    int uploadH;
    int cpuNearestPresent = 0;
    Uint64 stageStart;
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!framebuffer || logicalWidth <= 0 || logicalHeight <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (g_present_timing_enabled) {
        memset(&g_last_present_timing, 0, sizeof(g_last_present_timing));
    }

    int destX = 0;
    int destY = 0;
    int destW = 0;
    int destH = 0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_FRect sourceRect;
    SDL_FRect destRect;
#else
    SDL_Rect sourceRect;
    SDL_Rect destRect;
#endif

    g_state.contentW = logicalWidth;
    g_state.contentH = logicalHeight;
    m11_compute_present_rect(&destX, &destY, &destW, &destH);
    uploadW = logicalWidth;
    uploadH = logicalHeight;
    /* DM1 V1 original must keep hard pixel edges for 32x29 wall portraits
     * and 8x8 inscription glyphs.  The main loop forces NEAREST for V1, but
     * some SDL3/Metal/HiDPI paths can still soften a tiny source texture while
     * stretching it to the drawable.  For plain nearest presentations with no
     * active V2 post-processing, build the stretched RGBA frame ourselves with
     * integer nearest sampling, then ask SDL to render that texture 1:1. */
    if (!g_state.modern_presentation_active &&
        g_state.scaleFilter == M11_SCALE_FILTER_NEAREST &&
        destW > 0 && destH > 0 &&
        (destW != logicalWidth || destH != logicalHeight)) {
        uploadW = destW;
        uploadH = destH;
        cpuNearestPresent = 1;
    }
    if (m11_recreate_texture_if_needed(uploadW, uploadH) != M11_RENDER_OK) {
        return M11_RENDER_ERR_TEXTURE;
    }
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = uploadW;
    g_state.presentedH = uploadH;
    stageStart = m11_present_timing_now();
    if (g_state.v2_dither_enabled
            && logicalWidth == M11_FB_WIDTH
            && logicalHeight == M11_FB_HEIGHT) {
        static unsigned char v2DitherScratch[M11_FB_BYTES];
        memcpy(v2DitherScratch, framebuffer, (size_t)M11_FB_BYTES);
        m11_apply_v2_filters_indexed_pre(v2DitherScratch, logicalWidth, logicalHeight);
        if (cpuNearestPresent) {
            m11_framebuffer_to_rgba_resampled(v2DitherScratch,
                                              logicalWidth,
                                              logicalHeight,
                                              uploadW,
                                              uploadH);
        } else {
            m11_framebuffer_to_rgba(v2DitherScratch, logicalWidth, logicalHeight);
        }
    } else {
        if (cpuNearestPresent) {
            m11_framebuffer_to_rgba_resampled(framebuffer,
                                              logicalWidth,
                                              logicalHeight,
                                              uploadW,
                                              uploadH);
        } else {
            m11_framebuffer_to_rgba(framebuffer, logicalWidth, logicalHeight);
        }
    }
    m11_apply_v2_filters_rgba_post(uploadW, uploadH);
    m11_apply_next_rgba_overlay(g_state.presentBuffer, logicalWidth, logicalHeight,
                                        uploadW, uploadH);
    g_last_present_timing.framebufferConvertMs =
        m11_present_timing_elapsed_ms(stageStart);
    g_last_present_timing.width = uploadW;
    g_last_present_timing.height = uploadH;
    g_last_present_timing.cpuNearestUpscale = cpuNearestPresent;
    stageStart = m11_present_timing_now();

#if SDL_VERSION_ATLEAST(3, 0, 0)
    sourceRect.x = 0.0f;
    sourceRect.y = 0.0f;
    sourceRect.w = (float)uploadW;
    sourceRect.h = (float)uploadH;
    {
        SDL_Rect updateRect;
        updateRect.x = 0;
        updateRect.y = 0;
        updateRect.w = uploadW;
        updateRect.h = uploadH;
        if (!SDL_UpdateTexture(
                g_state.texture,
                &updateRect,
                g_state.presentBuffer,
                uploadW * 4)) {
            return M11_RENDER_ERR_TEXTURE;
        }
    }
    g_last_present_timing.textureUploadMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    if (!SDL_RenderClear(g_state.renderer)) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = (float)destX;
    destRect.y = (float)destY;
    destRect.w = (float)destW;
    destRect.h = (float)destH;
    if (cpuNearestPresent) {
        destRect.w = (float)uploadW;
        destRect.h = (float)uploadH;
    }
    if (!SDL_RenderTexture(g_state.renderer, g_state.texture, &sourceRect, &destRect)) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 logicalWidth, logicalHeight);
    g_last_present_timing.rendererSubmitMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    if (!m11_draw_next_viewport_texture(destX, destY, destW, destH)) {
        return M11_RENDER_ERR_RENDERER;
    }
    if (!m11_renderer_present()) {
        return M11_RENDER_ERR_RENDERER;
    }
    g_last_present_timing.presentCallMs =
        m11_present_timing_elapsed_ms(stageStart);
#else
    sourceRect.x = 0;
    sourceRect.y = 0;
    sourceRect.w = uploadW;
    sourceRect.h = uploadH;
    if (SDL_UpdateTexture(
            g_state.texture,
            &sourceRect,
            g_state.presentBuffer,
            uploadW * 4) != 0) {
        return M11_RENDER_ERR_TEXTURE;
    }
    g_last_present_timing.textureUploadMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    if (SDL_RenderClear(g_state.renderer) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = destX;
    destRect.y = destY;
    destRect.w = destW;
    destRect.h = destH;
    if (cpuNearestPresent) {
        destRect.w = uploadW;
        destRect.h = uploadH;
    }
    if (SDL_RenderCopy(g_state.renderer, g_state.texture, &sourceRect, &destRect) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 logicalWidth, logicalHeight);
    g_last_present_timing.rendererSubmitMs =
        m11_present_timing_elapsed_ms(stageStart);
    stageStart = m11_present_timing_now();
    SDL_RenderPresent(g_state.renderer);
    g_last_present_timing.presentCallMs =
        m11_present_timing_elapsed_ms(stageStart);
#endif
    g_last_present_timing.valid = g_present_timing_enabled;
    return M11_RENDER_OK;
}

int M11_Render_PresentEpxIndexed(const unsigned char* framebuffer,
                                 int logicalWidth,
                                 int logicalHeight) {
    if (!m11_epx_expand_indexed(framebuffer, logicalWidth, logicalHeight)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    return M11_Render_PresentIndexed(g_epx_present_buffer,
                                     logicalWidth * 2,
                                     logicalHeight * 2);
}

int M11_Render_PresentEpxIndexedToResolution(const unsigned char* framebuffer,
                                             int logicalWidth,
                                             int logicalHeight,
                                             int targetWidth,
                                             int targetHeight) {
    if (!m11_epx_expand_indexed(framebuffer, logicalWidth, logicalHeight)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    return M11_Render_PresentIndexedToResolution(g_epx_present_buffer,
                                                 logicalWidth * 2,
                                                 logicalHeight * 2,
                                                 targetWidth,
                                                 targetHeight);
}

int M11_Render_PresentEpxIndexedToResolutionAtScale(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int targetWidth,
    int targetHeight,
    int epxScale) {
    if (epxScale == 1) {
        return M11_Render_PresentIndexedToResolution(framebuffer, logicalWidth,
                                                      logicalHeight, targetWidth,
                                                      targetHeight);
    }
    if (epxScale == 2) {
        return M11_Render_PresentEpxIndexedToResolution(framebuffer, logicalWidth,
                                                         logicalHeight, targetWidth,
                                                         targetHeight);
    }
    if (epxScale != 4 ||
        !m11_epx_expand_indexed(framebuffer, logicalWidth, logicalHeight) ||
        !m11_epx_expand_indexed_to(g_epx_present_buffer, logicalWidth * 2,
                                   logicalHeight * 2, &g_epx_second_present_buffer,
                                   &g_epx_second_present_w,
                                   &g_epx_second_present_h)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    return M11_Render_PresentIndexedToResolution(g_epx_second_present_buffer,
                                                  logicalWidth * 4,
                                                  logicalHeight * 4,
                                                  targetWidth, targetHeight);
}


int M11_Render_PresentIndexedWithSpecialPalette(const unsigned char* framebuffer,
                                                int logicalWidth,
                                                int logicalHeight,
                                                int specialPalette) {
    g_state.dm1HdrCanvas=NULL;
    int destX = 0;
    int destY = 0;
    int destW = 0;
    int destH = 0;
    int uploadW;
    int uploadH;
    int cpuNearestPresent = 0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_FRect sourceRect;
    SDL_FRect destRect;
#else
    SDL_Rect sourceRect;
    SDL_Rect destRect;
#endif
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!framebuffer || logicalWidth <= 0 || logicalHeight <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (specialPalette < 0 || specialPalette >= VGA_PALETTE_PC34_SPECIAL_PALETTE_COUNT) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    g_state.contentW = logicalWidth;
    g_state.contentH = logicalHeight;
    m11_compute_present_rect(&destX, &destY, &destW, &destH);
    uploadW = logicalWidth;
    uploadH = logicalHeight;
    /* ReDMCSB TITLE.C F0437 and SWSH.C F2255 drive their boot animations by
     * changing VGA palettes around fixed 320x200 indexed pixels (TITLE.C:
     * 312-367; SWSH.C:281-307).  Firestaff's special-palette path is the
     * modern presentation of those hardware palette switches, so it must use
     * the same CPU-nearest V1 scaling as M11_Render_PresentIndexed.  Otherwise
     * the DM title/intro animation can look like it has the wrong palette on
     * SDL3/Metal/HiDPI paths even though the source palette table is correct. */
    if (g_state.scaleFilter == M11_SCALE_FILTER_NEAREST &&
        destW > 0 && destH > 0 &&
        (destW != logicalWidth || destH != logicalHeight)) {
        uploadW = destW;
        uploadH = destH;
        cpuNearestPresent = 1;
    }
    if (m11_recreate_texture_if_needed(uploadW, uploadH) != M11_RENDER_OK) {
        return M11_RENDER_ERR_TEXTURE;
    }
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = uploadW;
    g_state.presentedH = uploadH;
    if (cpuNearestPresent) {
        m11_framebuffer_to_rgba_special_resampled(framebuffer,
                                                  logicalWidth,
                                                  logicalHeight,
                                                  uploadW,
                                                  uploadH,
                                                  specialPalette);
    } else {
        m11_framebuffer_to_rgba_special(framebuffer,
                                        logicalWidth,
                                        logicalHeight,
                                        specialPalette);
    }
    /* TITLE.C, SWSH.C and ENTRANCE.C own both the indexed pixels and the
     * complete VGA palette at this boundary.  Applying the optional V2
     * gamma/CRT/motion passes here mutates that source-owned RGB result and
     * is especially visible on the Metal/HiDPI path as a wrong DM title or
     * entrance palette.  V2 filtering resumes with the ordinary game-frame
     * presenter; special palettes always reach the host unchanged. */
#if SDL_VERSION_ATLEAST(3, 0, 0)
    sourceRect.x = 0.0f;
    sourceRect.y = 0.0f;
    sourceRect.w = (float)uploadW;
    sourceRect.h = (float)uploadH;
    {
        SDL_Rect updateRect;
        updateRect.x = 0;
        updateRect.y = 0;
        updateRect.w = uploadW;
        updateRect.h = uploadH;
        if (!SDL_UpdateTexture(g_state.texture, &updateRect, g_state.presentBuffer, uploadW * 4)) {
            return M11_RENDER_ERR_TEXTURE;
        }
    }
    if (!SDL_RenderClear(g_state.renderer)) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = (float)destX;
    destRect.y = (float)destY;
    destRect.w = (float)destW;
    destRect.h = (float)destH;
    if (cpuNearestPresent) {
        destRect.w = (float)uploadW;
        destRect.h = (float)uploadH;
    }
    if (!SDL_RenderTexture(g_state.renderer, g_state.texture, &sourceRect, &destRect)) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 logicalWidth, logicalHeight);
    if (!m11_draw_next_viewport_texture(destX, destY, destW, destH)) {
        return M11_RENDER_ERR_RENDERER;
    }
    if (!m11_renderer_present()) {
        return M11_RENDER_ERR_RENDERER;
    }
#else
    sourceRect.x = 0;
    sourceRect.y = 0;
    sourceRect.w = uploadW;
    sourceRect.h = uploadH;
    if (SDL_UpdateTexture(g_state.texture, &sourceRect, g_state.presentBuffer, uploadW * 4) != 0) {
        return M11_RENDER_ERR_TEXTURE;
    }
    if (SDL_RenderClear(g_state.renderer) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = destX;
    destRect.y = destY;
    destRect.w = destW;
    destRect.h = destH;
    if (cpuNearestPresent) {
        destRect.w = uploadW;
        destRect.h = uploadH;
    }
    if (SDL_RenderCopy(g_state.renderer, g_state.texture, &sourceRect, &destRect) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 logicalWidth, logicalHeight);
    SDL_RenderPresent(g_state.renderer);
#endif
    return M11_RENDER_OK;
}

int M11_Render_PresentEpxIndexedWithSpecialPalette(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int specialPalette) {
    if (!m11_epx_expand_indexed(framebuffer, logicalWidth, logicalHeight)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    return M11_Render_PresentIndexedWithSpecialPalette(g_epx_present_buffer,
                                                        logicalWidth * 2,
                                                        logicalHeight * 2,
                                                        specialPalette);
}

int M11_Render_PresentEpxIndexedToResolutionWithSpecialPalette(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int targetWidth,
    int targetHeight,
    int specialPalette) {
    if (!m11_epx_expand_indexed(framebuffer, logicalWidth, logicalHeight)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    return M11_Render_PresentIndexedToResolutionWithSpecialPalette(
        g_epx_present_buffer,
        logicalWidth * 2,
        logicalHeight * 2,
        targetWidth,
        targetHeight,
        specialPalette);
}

unsigned char* M11_Render_AcquireRGBA(int logicalWidth, int logicalHeight) {
    g_state.pendingW = g_state.pendingH = 0;
    if (!g_state.initialised ||
        !m11_reserve_rgba(&g_state.pendingRGBA, &g_state.pendingCapacity,
                          logicalWidth, logicalHeight)) {
        return NULL;
    }
    g_state.pendingW = logicalWidth;
    g_state.pendingH = logicalHeight;
    return g_state.pendingRGBA;
}

#if SDL_VERSION_ATLEAST(3, 4, 0)
static int m11_present_pq(SDL_Rect rect,int w,int h)
{
    M11_PQDisplay *pq=&g_state.pq;
    int ww,wh,dw,dh;
    Dm1LateralLayout layout;
    int sides=g_state.dm1LateralPending;
    /* Leave late overlays and changed crops on the SDL path. */
    if (g_state.nextViewportTexture || SDL_GetRenderTarget(g_state.renderer) ||
        (g_state.v2_presentation_active && g_state.v2_pixel_grid_enabled &&
         g_state.v2_pixel_grid_intensity>0 && rect.w>=w*3 && rect.h>=h*3) ||
        !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh) ||
        rect.x<0 || rect.y<0 || rect.w<=0 || rect.h<=0 ||
        rect.x>dw-rect.w || rect.y>dh-rect.h) return 0;
    const Dm1ModernHdrPlane *side=&g_state.dm1HdrSide;
    if (sides) {
        const M11_Dm1LateralTarget *t=&g_state.dm1LateralTarget;
        int left=g_state.dm1LateralCenterX;
        if (!g_state.dm1HdrSidePending || !side->valid ||
            side->headroom!=g_state.dm1HdrHeadroom || side->brightness!=g_state.globalBrightness ||
            !M11_Render_Dm1LateralRequested() ||
            (t->dw && (dw!=t->dw || dh!=t->dh || rect.x!=t->x || rect.y!=t->y ||
                       rect.w!=t->w || rect.h!=t->h)) ||
            !dm1_modern_lateral_layout_ratio(dw,dh,rect.x,rect.y,rect.w,rect.h,side->width,
                side->height,left,left+g_state.dm1LateralCenterW,
                g_state.displayAspectMode == M11_DISPLAY_ASPECT_21_9 ? 21 : 32,9,&layout)) return 0;
    }
    float white=m11_pq_white(SDL_GetWindowProperties(g_state.window));
    if (!white) return 0;
    if (white!=pq->table.white) g_state.dm1HdrSideUploaded=0;
    int uploadSides=sides && (!g_state.dm1HdrSideUploaded ||
        g_state.dm1HdrSideRevision!=g_state.dm1LateralRevision);
    m11_pq_prepare(&pq->table,white);
    if (!m11_pq_stage(pq,&pq->center,g_state.dm1HdrPixels,w,h) ||
        (uploadSides && !m11_pq_stage(pq,&pq->sides,side->pixels,side->width,side->height))) {
        g_state.dm1HdrEnabled=0;
        return 0;
    }
    int result=m11_pq_present(pq,g_state.window,g_state.vsync,dw,dh,rect,
                               sides?&layout:NULL,uploadSides);
    if (result<=0) {
        g_state.dm1HdrSideUploaded=0;
        if (!result) g_state.dm1HdrEnabled=0;
        return 0;
    }
    if (uploadSides) {
        g_state.dm1HdrSideUploaded=1;
        g_state.dm1HdrSideRevision=g_state.dm1LateralRevision;
    }
    M11_Render_ClearDm1Lateral();
    return 1;
}
#endif

/* The launcher has smooth lettering at 1920x1080. Nearest-neighbour scaling to
 * another window size would drop or double rows in it, so it is always scaled
 * smoothly, whatever filter the player chose for the games. */
int M11_Render_PresentLauncherRGBA(const unsigned char* rgba,
                                   int logicalWidth,
                                   int logicalHeight) {
    int chosen = g_state.scaleFilter;
    int result;
    g_state.scaleFilter = M11_SCALE_FILTER_LINEAR;
    if (g_state.texture) m11_apply_texture_scale_filter(g_state.texture);
    result = M11_Render_PresentRGBA(rgba, logicalWidth, logicalHeight);
    g_state.scaleFilter = chosen;
    if (g_state.texture) m11_apply_texture_scale_filter(g_state.texture);
    return result;
}

int M11_Render_PresentRGBA(const unsigned char* rgba,
                           int logicalWidth,
                           int logicalHeight) {
    const int glide=g_state.dm1GlideArmed;
    g_state.dm1GlideArmed=0;
    if (!glide) g_state.dm1GlideMesh=NULL;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    int hdr=rgba && rgba==g_state.dm1HdrCanvas &&
        logicalWidth==g_state.dm1HdrWidth && logicalHeight==g_state.dm1HdrHeight &&
        g_state.globalBrightness==g_state.dm1HdrBrightness &&
        m11_dm1_hdr_headroom()==g_state.dm1HdrHeadroom;
    g_state.dm1HdrCanvas=NULL;
#endif
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!rgba || logicalWidth <= 0 || logicalHeight <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    /* A failed shared-page restore may leave our target selected.
     * Recover it before the CPU fallback tries to present the window. */
    if (g_state.shared_page &&
        SDL_GetRenderTarget(g_state.renderer) == g_state.shared_page &&
        (!SDL_SetRenderTarget(g_state.renderer, NULL) ||
         SDL_GetRenderTarget(g_state.renderer))) {
        return M11_RENDER_ERR_RENDERER;
    }
#endif

    const int acquired = rgba == g_state.pendingRGBA;
    const int repeat = rgba == g_state.presentBuffer;
    if ((acquired && (logicalWidth != g_state.pendingW || logicalHeight != g_state.pendingH)) ||
        (repeat && (logicalWidth != g_state.presentedW || logicalHeight != g_state.presentedH))) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    int destX = 0;
    int destY = 0;
    int destW = 0;
    int destH = 0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_FRect sourceRect;
    SDL_FRect destRect;
#else
    SDL_Rect sourceRect;
    SDL_Rect destRect;
#endif

    if (m11_recreate_texture_if_needed(logicalWidth, logicalHeight) != M11_RENDER_OK) {
        return M11_RENDER_ERR_TEXTURE;
    }
    g_state.contentW = logicalWidth;
    g_state.contentH = logicalHeight;
    unsigned char* pixels = acquired ? g_state.pendingRGBA : g_state.presentBuffer;
    size_t bytes = (size_t)logicalWidth * (size_t)logicalHeight * 4u;
    if (rgba != pixels) {
        memcpy(pixels, rgba, bytes);
    }
    /* A repeated screenshot already includes global brightness. */
    if (!repeat && g_state.globalBrightness != 100) {
        for (size_t i = 0; i < bytes; i += 4) {
            for (int c = 0; c < 3; ++c) {
                int value = (pixels[i + c] * g_state.globalBrightness) / 100;
                pixels[i + c] = (unsigned char)(value > 255 ? 255 : value);
            }
        }
    }
    m11_compute_present_rect(&destX, &destY, &destW, &destH);
    dm1_modern_stage("present setup");

#if SDL_VERSION_ATLEAST(3, 0, 0)
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (g_state.pq.device) {
        SDL_Rect rect={destX,destY,destW,destH};
        if (hdr && m11_present_pq(rect,logicalWidth,logicalHeight)) goto published;
        hdr=0;
    }
#endif
    sourceRect.x = 0.0f;
    sourceRect.y = 0.0f;
    sourceRect.w = (float)logicalWidth;
    sourceRect.h = (float)logicalHeight;
    {
        SDL_Rect updateRect;
        updateRect.x = 0;
        updateRect.y = 0;
        updateRect.w = logicalWidth;
        updateRect.h = logicalHeight;
        if (!SDL_UpdateTexture(
                g_state.texture,
                &updateRect,
                pixels,
                logicalWidth * 4)) {
            return M11_RENDER_ERR_TEXTURE;
        }
    }
    dm1_modern_stage("texture upload");
    if (!SDL_RenderClear(g_state.renderer)) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = (float)destX;
    destRect.y = (float)destY;
    destRect.w = (float)destW;
    destRect.h = (float)destH;
    if (hdr && !SDL_RenderTexture(g_state.renderer,g_state.dm1HdrTexture,&sourceRect,&destRect)) {
        hdr=0;
        g_state.dm1HdrEnabled=0;
    }
    const int glideSide=glide && g_state.dm1GlideQueued;
    if (!m11_draw_dm1_lateral(destX,destY,destW,destH,hdr))
        return M11_RENDER_ERR_RENDERER;
    if (!hdr && !SDL_RenderTexture(g_state.renderer,g_state.texture,&sourceRect,&destRect))
        return M11_RENDER_ERR_RENDERER;
    if (glide && !hdr) {
        g_state.dm1GlideShown=1;
        if (glideSide) g_state.dm1GlideFresh=1;
        if (!m11_draw_dm1_glide(destX,destY,destW,destH)) return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 logicalWidth, logicalHeight);
    if (!m11_draw_next_viewport_texture(destX, destY, destW, destH)) {
        return M11_RENDER_ERR_RENDERER;
    }
    if (!m11_renderer_present()) {
        return M11_RENDER_ERR_RENDERER;
    }
#else
    sourceRect.x = 0;
    sourceRect.y = 0;
    sourceRect.w = logicalWidth;
    sourceRect.h = logicalHeight;
    if (SDL_UpdateTexture(
            g_state.texture,
            &sourceRect,
            pixels,
            logicalWidth * 4) != 0) {
        return M11_RENDER_ERR_TEXTURE;
    }
    if (SDL_RenderClear(g_state.renderer) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    destRect.x = destX;
    destRect.y = destY;
    destRect.w = destW;
    destRect.h = destH;
    if (SDL_RenderCopy(g_state.renderer, g_state.texture, &sourceRect, &destRect) != 0) {
        return M11_RENDER_ERR_RENDERER;
    }
    m11_apply_pixel_grid_overlay(destX, destY, destW, destH,
                                 logicalWidth, logicalHeight);
    SDL_RenderPresent(g_state.renderer);
#endif
#if SDL_VERSION_ATLEAST(3, 4, 0)
published:
#endif
    if (acquired) {
        /* Publish only a completed frame. Recycle the prior screenshot as
         * the next writable canvas without copying either allocation. */
        g_state.pendingRGBA = g_state.presentBuffer;
        g_state.presentBuffer = pixels;
        size_t previousCapacity = g_state.presentCapacity;
        g_state.presentCapacity = g_state.pendingCapacity;
        g_state.pendingCapacity = previousCapacity;
    }
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = logicalWidth;
    g_state.presentedH = logicalHeight;
    return M11_RENDER_OK;
}

float M11_Render_CsbHdrHeadroom(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    const char *request = getenv("FIRESTAFF_CSB_HDR10");
    /* A linear renderer may also be owned by the independent DM1 path. */
    if (request && (!strcmp(request,"1") || !strcmp(request,"pq")) &&
        g_state.initialised && g_state.renderer) {
#if SDL_VERSION_ATLEAST(3, 4, 0)
        if (g_state.pq.device) {
            float range=m11_pq_display_range(&g_state.pq,g_state.window);
            return range>16.0f?16.0f:range;
        }
#endif
        SDL_PropertiesID props = SDL_GetRendererProperties(g_state.renderer);
        /* SDL's linear output uses its SDR white point automatically.
         * Reject invalid display properties before submitting HDR pixels. */
        if (!m11_csb_hdr_renderer_supported(props)) return 0.0f;
        float headroom = m11_hdr_headroom(SDL_GetWindowProperties(g_state.window), props);
        return headroom > 16.0f ? 16.0f : headroom;
    }
#endif
    return 0.0f;
}

#if SDL_VERSION_ATLEAST(3, 4, 0)
/* Native ST2084 uses the same 10-bit swapchain transport as DM1. The
 * caller retains ownership of its linear input for screenshot capture. */
static int m11_csb_pq_present(const uint16_t *pixels,int width,int height,SDL_Rect rect)
{
    int ww,wh,dw,dh;
    float white=m11_pq_white(SDL_GetWindowProperties(g_state.window));
    if (!g_state.pq.device || !white ||
        !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh) ||
        width<=0 || height<=0 || width>7680 || height>4320 ||
        rect.x<0 || rect.y<0 || rect.w<=0 || rect.h<=0 ||
        rect.x>dw-rect.w || rect.y>dh-rect.h) return 0;
    m11_pq_prepare(&g_state.pq.table,white);
    if (!m11_pq_stage_encoded(&g_state.pq,&g_state.pq.center,pixels,width,height,
                               m11_csb_pq_pack)) return 0;
    int result=m11_pq_present(&g_state.pq,g_state.window,g_state.vsync,dw,dh,rect,NULL,0);
    if (result<=0) {
        m11_pq_switch(&g_state.pq,g_state.window,g_state.vsync,0);
        return 0;
    }
    return 1;
}
#endif

#if SDL_VERSION_ATLEAST(3, 0, 0)
/* SDR screenshot encoding only. HDR presentation keeps the float values.
 * The table avoids a power operation per channel per displayed pixel. */
static unsigned char m11_csb_linear_to_srgb8(float value)
{
    static unsigned char table[65536];
    static int ready;
    if (!ready) {
        for (int i = 0; i < 65536; ++i) {
            float v = (float)i / 65535.0f;
            float srgb = v <= 0.0031308f ? 12.92f * v :
                1.055f * powf(v, 1.0f / 2.4f) - 0.055f;
            table[i] = (unsigned char)(srgb * 255.0f + 0.5f);
        }
        ready = 1;
    }
    value = fminf(1.0f, fmaxf(0.0f, value));
    return table[(unsigned int)(value * 65535.0f + 0.5f)];
}

static int m11_csb_hdr_texture(int width, int height, SDL_PixelFormat format)
{
    if (g_state.csb_hdr_view &&
        (g_state.csb_hdr_w != width || g_state.csb_hdr_h != height || g_state.csb_hdr_format != format)) {
        SDL_DestroyTexture(g_state.csb_hdr_view);
        g_state.csb_hdr_view = NULL;
    }
    if (!g_state.csb_hdr_view) {
        g_state.csb_hdr_view = SDL_CreateTexture(g_state.renderer,
            format, SDL_TEXTUREACCESS_STREAMING, width, height);
        if (!g_state.csb_hdr_view ||
            !SDL_SetTextureBlendMode(g_state.csb_hdr_view, SDL_BLENDMODE_NONE)) {
            if (g_state.csb_hdr_view) SDL_DestroyTexture(g_state.csb_hdr_view);
            g_state.csb_hdr_view = NULL;
            return 0;
        }
        g_state.csb_hdr_w = width;
        g_state.csb_hdr_h = height;
        g_state.csb_hdr_format = format;
    }
    return 1;
}
#endif

int M11_Render_PresentCsbHdr(const unsigned char *page, int page_width,
    int page_height, const float *viewport, int viewport_width,
    int viewport_height, int origin_x, int origin_y)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_FRect dst, view;
    SDL_Rect update;
    int x, y, w, h;
    if (!M11_Render_CsbHdrHeadroom() || !page || !viewport ||
        page_width <= 0 || page_height <= 0 || viewport_width <= 0 ||
        viewport_height <= 0 || origin_x < 0 || origin_y < 0 ||
        viewport_width > page_width || viewport_height > page_height ||
        origin_x > page_width - viewport_width ||
        origin_y > page_height - viewport_height ||
        g_state.globalBrightness != 100 || g_state.nextViewportTexture ||
        SDL_GetRenderTarget(g_state.renderer)) return 0;
    if (!m11_reserve_rgba(&g_state.csb_hdr_page_copy, &g_state.csb_hdr_page_capacity,
                          page_width, page_height)) return 0;
    if (g_state.csb_hdr_capture_page)
        g_state.csb_hdr_capture_page = g_state.csb_hdr_page_copy;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (g_state.pq.device) {
        if (page_width>7680 || page_height>4320 ||
            !m11_hdr_reserve(&g_state.csb_pq_pixels,&g_state.csb_pq_capacity,
                             page_width,page_height) ||
            !m11_csb_pq_page(page,page_width,page_height,viewport,viewport_width,
                             viewport_height,origin_x,origin_y,g_state.csb_pq_pixels,
                             g_state.csb_pq_capacity)) return 0;
        m11_compute_present_rect(&x,&y,&w,&h);
        if (!m11_csb_pq_present(g_state.csb_pq_pixels,page_width,page_height,
                                (SDL_Rect){x,y,w,h})) return 0;
        goto presented;
    }
#endif
    if (m11_recreate_texture_if_needed(page_width, page_height) != M11_RENDER_OK) return 0;
    if (!m11_csb_hdr_texture(viewport_width, viewport_height, SDL_PIXELFORMAT_RGBA128_FLOAT)) return 0;
    update = (SDL_Rect){0, 0, page_width, page_height};
    if (!SDL_UpdateTexture(g_state.texture, &update, page, page_width * 4) ||
        !SDL_UpdateTexture(g_state.csb_hdr_view, NULL, viewport,
                           viewport_width * 4 * (int)sizeof(float))) return 0;
    m11_compute_present_rect(&x, &y, &w, &h);
    if (w <= 0 || h <= 0) return 0;
    dst = (SDL_FRect){(float)x, (float)y, (float)w, (float)h};
    view = (SDL_FRect){
        x + (float)origin_x * w / page_width,
        y + (float)origin_y * h / page_height,
        (float)viewport_width * w / page_width,
        (float)viewport_height * h / page_height
    };
    if (!SDL_RenderClear(g_state.renderer) ||
        !SDL_RenderTexture(g_state.renderer, g_state.texture,
                           &(SDL_FRect){0, 0, (float)page_width, (float)page_height}, &dst) ||
        !SDL_RenderTexture(g_state.renderer, g_state.csb_hdr_view, NULL, &view) ||
        !SDL_RenderPresent(g_state.renderer)) return 0;
#if SDL_VERSION_ATLEAST(3, 4, 0)
presented:
#endif
    g_state.contentW = g_state.presentedW = page_width;
    g_state.contentH = g_state.presentedH = page_height;
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.csb_hdr_capture_pixels = viewport;
    g_state.csb_hdr_capture_half = 0;
    memcpy(g_state.csb_hdr_page_copy, page, (size_t)page_width * page_height * 4u);
    g_state.csb_hdr_capture_page = g_state.csb_hdr_page_copy;
    g_state.csb_hdr_capture_w = viewport_width;
    g_state.csb_hdr_capture_h = viewport_height;
    g_state.csb_hdr_capture_x = origin_x;
    g_state.csb_hdr_capture_y = origin_y;
    return 1;
#else
    (void)page; (void)page_width; (void)page_height; (void)viewport;
    (void)viewport_width; (void)viewport_height; (void)origin_x; (void)origin_y;
    return 0;
#endif
}

static int present_csb_hdr_full(const void *pixels, int width, int height, int half)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (!M11_Render_CsbHdrHeadroom() || !pixels || width <= 0 || height <= 0 ||
        width > INT_MAX / (4 * (int)sizeof(float)) ||
        g_state.globalBrightness != 100 || g_state.nextViewportTexture ||
        SDL_GetRenderTarget(g_state.renderer)) return 0;
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (g_state.pq.device) {
        int ww,wh,dw,dh;
        const uint16_t *input=pixels;
        if (width>7680 || height>4320 ||
            !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh)) return 0;
        if (!half) {
            if (!m11_hdr_reserve(&g_state.csb_pq_pixels,&g_state.csb_pq_capacity,width,height))
                return 0;
            m11_csb_pq_float_to_half(pixels,g_state.csb_pq_pixels,(size_t)width*height);
            input=g_state.csb_pq_pixels;
        }
        if (!m11_csb_pq_present(input,width,height,(SDL_Rect){0,0,dw,dh})) return 0;
        goto presented;
    }
#endif
    if (!m11_csb_hdr_texture(width, height, half ? SDL_PIXELFORMAT_RGBA64_FLOAT : SDL_PIXELFORMAT_RGBA128_FLOAT) ||
        !SDL_UpdateTexture(g_state.csb_hdr_view, NULL, pixels, width * 4 * (int)(half ? sizeof(uint16_t) : sizeof(float))) ||
        !SDL_RenderClear(g_state.renderer) ||
        !SDL_RenderTexture(g_state.renderer, g_state.csb_hdr_view, NULL, NULL) ||
        !SDL_RenderPresent(g_state.renderer)) return 0;
#if SDL_VERSION_ATLEAST(3, 4, 0)
presented:
#endif
    g_state.contentW = g_state.presentedW = width;
    g_state.contentH = g_state.presentedH = height;
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.csb_hdr_capture_pixels = pixels;
    g_state.csb_hdr_capture_half = half;
    g_state.csb_hdr_capture_page = NULL;
    g_state.csb_hdr_capture_w = width;
    g_state.csb_hdr_capture_h = height;
    g_state.csb_hdr_capture_x = g_state.csb_hdr_capture_y = 0;
    return 1;
#else
    (void)pixels; (void)width; (void)height; (void)half;
    return 0;
#endif
}

int M11_Render_PresentCsbHdrFull(const float *pixels, int width, int height)
{
    return present_csb_hdr_full(pixels, width, height, 0);
}

int M11_Render_PresentCsbHdrFullHalf(const uint16_t *pixels, int width, int height)
{
    return present_csb_hdr_full(pixels, width, height, 1);
}

int M11_Render_PumpEvents(void) {
    if (!g_state.initialised) {
        return 0;
    }
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
        if (ev.type == SDL_EVENT_QUIT ||
            (ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
             g_state.window &&
             ev.window.windowID == SDL_GetWindowID(g_state.window))) {
            g_state.quitRequested = 1;
        } else if (ev.type == SDL_EVENT_KEY_DOWN) {
            if (ev.key.key == SDLK_ESCAPE) {
                g_state.quitRequested = 1;
            }
        } else if ((ev.type == SDL_EVENT_WINDOW_RESIZED ||
                    ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) &&
                   ev.window.windowID == SDL_GetWindowID(g_state.window)) {
            /* SDL3: WINDOW_RESIZED reports logical size and
             * WINDOW_PIXEL_SIZE_CHANGED reports drawable pixels on high-DPI
             * displays.  HandleResize resolves them back to logical mouse
             * space plus pixel render-output space. */
            if (ev.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
                int windowW = 0, windowH = 0;
                int pixelW = 0, pixelH = 0;
                if (SDL_GetWindowSize(g_state.window, &windowW, &windowH) &&
                    SDL_GetRenderOutputSize(g_state.renderer, &pixelW, &pixelH) &&
                    windowW > 0 && windowH > 0 && pixelW > 0 && pixelH > 0) {
                    M11_Render_HandleResize(windowW, windowH);
                } else {
                    M11_Render_HandleResize(ev.window.data1, ev.window.data2);
                }
            } else {
                M11_Render_HandleResize(ev.window.data1, ev.window.data2);
            }
        }
#else
        if (ev.type == SDL_QUIT) {
            g_state.quitRequested = 1;
        } else if (ev.type == SDL_WINDOWEVENT &&
                   ev.window.event == SDL_WINDOWEVENT_CLOSE &&
                   g_state.window &&
                   ev.window.windowID == SDL_GetWindowID(g_state.window)) {
            g_state.quitRequested = 1;
        } else if (ev.type == SDL_KEYDOWN) {
            if (ev.key.keysym.sym == SDLK_ESCAPE) {
                g_state.quitRequested = 1;
            }
        } else if (ev.type == SDL_WINDOWEVENT &&
                   (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                    ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
            /* On macOS HiDPI/Retina, SDL_WINDOWEVENT_RESIZED gives
             * logical coordinates (e.g. 960x540) but the renderer
             * needs pixel coordinates (1920x1080).  Use
             * SDL_GL_GetDrawableSize for correct Retina scaling. */
            int pw = ev.window.data1;
            int ph = ev.window.data2;
            SDL_GL_GetDrawableSize(g_state.window, &pw, &ph);
            M11_Render_HandleResize(pw, ph);
        }
#endif
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    /* Deterministically exercise the close-request fallback after polling.
     * A native close can arrive at this boundary while a synchronous asset
     * scan is returning control to the renderer. Keep the injection behind
     * the explicit autotest environment so it cannot affect normal runs. */
    if (SDL_getenv_unsafe("FIRESTAFF_AUTOTEST") &&
        SDL_getenv_unsafe("FIRESTAFF_AUTOTEST_CLOSE_AFTER_POLL") &&
        strcmp(SDL_getenv_unsafe("FIRESTAFF_AUTOTEST_CLOSE_AFTER_POLL"), "1") == 0) {
        SDL_Event closeEvent;
        (void)SDL_setenv_unsafe("FIRESTAFF_AUTOTEST_CLOSE_AFTER_POLL", "0", 1);
        if (g_state.window) {
            SDL_zero(closeEvent);
            closeEvent.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
            closeEvent.window.windowID = SDL_GetWindowID(g_state.window);
            /* SDL_PushEvent can filter window lifecycle events on some
             * platforms. Add directly to the queue so this autotest always
             * exercises the post-poll SDL_PeepEvents drain. */
            (void)SDL_PeepEvents(&closeEvent, 1, SDL_ADDEVENT,
                                SDL_EVENT_WINDOW_CLOSE_REQUESTED,
                                SDL_EVENT_WINDOW_CLOSE_REQUESTED);
        }
    }
    /* A queued close request may remain after SDL_PollEvent drains the input
     * queue. Consume it here so synchronous asset scans can stop too. */
    while (SDL_PeepEvents(&ev, 1, SDL_GETEVENT,
                          SDL_EVENT_WINDOW_CLOSE_REQUESTED,
                          SDL_EVENT_WINDOW_CLOSE_REQUESTED) > 0) {
        if (g_state.window &&
            ev.window.windowID == SDL_GetWindowID(g_state.window)) {
            g_state.quitRequested = 1;
        }
    }
#endif
    return g_state.quitRequested;
}

int M11_Render_HandleResize(int newWidth, int newHeight) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (newWidth <= 0 || newHeight <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    /* SDL3 HiDPI fix: query authoritative sizes from SDL when the SDL
     * window has actually changed.  Headless probes and direct callers can
     * exercise this resize path without an SDL window event, so only trust
     * live SDL sizes when the event matches either SDL's logical window size
     * or SDL's pixel render-output size:
     * - windowW/H = logical (for mouse coordinate mapping)
     * - renderW/H = pixels (for SDL_RenderTexture destRect) */
    {
        int ww = 0, wh = 0;
        int rw = 0, rh = 0;
        int resolvedWindowW = 0;
        int resolvedWindowH = 0;
        int resolvedRenderW = 0;
        int resolvedRenderH = 0;
        const char *driver = SDL_GetCurrentVideoDriver();

        /* SDL's dummy backend does not honor maximized window geometry.
         * Headless callers pass the requested logical/render dimensions
         * explicitly, so retain that deterministic surface rather than
         * replacing it with the dummy window's fallback size. */
        if (driver && strcmp(driver, "dummy") == 0) {
            g_state.windowW = newWidth;
            g_state.windowH = newHeight;
            g_state.renderW = newWidth;
            g_state.renderH = newHeight;
            M11_Render_SyncWindowModeFromWindow();
            return M11_RENDER_OK;
        }
        SDL_GetWindowSize(g_state.window, &ww, &wh);
        SDL_GetRenderOutputSize(g_state.renderer, &rw, &rh);
        /* Always prefer SDL's current logical/drawable pair. Resize events
         * can be queued across multiple window changes, and their dimensions
         * may refer to a superseded size or to the other coordinate space. */
        if (ww > 0 && wh > 0 && rw > 0 && rh > 0 &&
            M11_Render_ResolveSdl3LiveDimensions(
                ww, wh, rw, rh,
                &resolvedWindowW, &resolvedWindowH,
                &resolvedRenderW, &resolvedRenderH) == M11_RENDER_OK) {
            g_state.windowW = ww;
            g_state.windowH = wh;
            g_state.renderW = rw;
            g_state.renderH = rh;
        } else {
            if (M11_Render_ResolveSdl3ResizeEvent(newWidth,
                                                  newHeight,
                                                  ww,
                                                  wh,
                                                  rw,
                                                  rh,
                                                  &resolvedWindowW,
                                                  &resolvedWindowH,
                                                  &resolvedRenderW,
                                                  &resolvedRenderH) != M11_RENDER_OK) {
                return M11_RENDER_ERR_INVALID_ARG;
            }
            g_state.windowW = resolvedWindowW;
            g_state.windowH = resolvedWindowH;
            g_state.renderW = resolvedRenderW;
            g_state.renderH = resolvedRenderH;
        }
    }
#else
    g_state.windowW = newWidth;
    g_state.windowH = newHeight;
    g_state.renderW = newWidth;
    g_state.renderH = newHeight;
#endif
    M11_Render_SyncWindowModeFromWindow();
    return M11_RENDER_OK;
}

int M11_Render_GetWindowWidth(void) {
    int windowW = g_state.windowW;
    int windowH = g_state.windowH;
    int renderW = g_state.renderW;
    int renderH = g_state.renderH;
    (void)m11_refresh_presentation_dimensions(&windowW, &windowH,
                                              &renderW, &renderH);
    return windowW;
}

int M11_Render_GetWindowHeight(void) {
    int windowW = g_state.windowW;
    int windowH = g_state.windowH;
    int renderW = g_state.renderW;
    int renderH = g_state.renderH;
    (void)m11_refresh_presentation_dimensions(&windowW, &windowH,
                                              &renderW, &renderH);
    return windowH;
}

struct SDL_Window* M11_Render_GetWindow(void) {
    return g_state.initialised ? g_state.window : NULL;
}

struct SDL_Renderer* M11_Render_GetRenderer(void) {
    return g_state.initialised ? g_state.renderer : NULL;
}

int M11_Render_HasHostPresentationWindow(void) {
    const char* videoDriver;

    if (!g_state.initialised || !g_state.window || !g_state.renderer) {
        return 0;
    }
    videoDriver = SDL_GetCurrentVideoDriver();
    return videoDriver && strcmp(videoDriver, "dummy") != 0;
}

int M11_Render_SetWindowSize(int width, int height) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    /* Preserve the pixel budget while admitting 4K-height ultrawide windows. */
    if (width <= 0 || height <= 0 || width > M11_MAX_WINDOW_WIDTH ||
        height > M11_MAX_WINDOW_HEIGHT || (int64_t)width * height > 16777216) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (g_state.windowMode != M11_WINDOW_MODE_WINDOWED) {
        return M11_RENDER_OK;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (!SDL_SetWindowSize(g_state.window, width, height)) {
        return M11_RENDER_ERR_WINDOW;
    }
#else
    SDL_SetWindowSize(g_state.window, width, height);
#endif
    return M11_Render_HandleResize(width, height);
}

int M11_Render_SetScaleMode(int scaleMode) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!m11_validate_scale(scaleMode)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    g_state.scaleMode = scaleMode;
    return M11_RENDER_OK;
}

int M11_Render_GetScaleMode(void) {
    return g_state.scaleMode;
}

int M11_Render_CycleScaleMode(void) {
    int next;
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    next = g_state.scaleMode + 1;
    if (next > M11_SCALE_STRETCH) {
        next = M11_SCALE_1X;
    }
    g_state.scaleMode = next;
    return g_state.scaleMode;
}

int M11_Render_SetPresentationFillWindow(int enabled) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!m11_validate_binary_setting(enabled)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    g_state.presentationFillWindow = enabled;
    g_state.presentationFitWindow = 0;
    if (enabled) g_state.presentationFitAspect = 0;
    return M11_RENDER_OK;
}

int M11_Render_GetPresentationFillWindow(void) {
    return g_state.presentationFillWindow;
}

int M11_Render_SetPresentationFitWindow(int enabled) {
    if (!g_state.initialised) return M11_RENDER_ERR_NOT_INIT;
    if (!m11_validate_binary_setting(enabled)) return M11_RENDER_ERR_INVALID_ARG;
    g_state.presentationFitWindow = enabled;
    if (enabled) g_state.presentationFillWindow = 0;
    return M11_RENDER_OK;
}

int M11_Render_ComputeFillWindowPresentationRect(int windowW,
                                                  int windowH,
                                                  int* outX,
                                                  int* outY,
                                                  int* outW,
                                                  int* outH) {
    if (windowW <= 0 || windowH <= 0) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    if (outX) *outX = 0;
    if (outY) *outY = 0;
    if (outW) *outW = windowW;
    if (outH) *outH = windowH;
    return M11_RENDER_OK;
}

int M11_Render_MapPointToFillWindowFramebuffer(int windowX,
                                                int windowY,
                                                int windowW,
                                                int windowH,
                                                int contentW,
                                                int contentH,
                                                int* outFbX,
                                                int* outFbY) {
    if (!outFbX || !outFbY || windowW <= 0 || windowH <= 0 ||
        contentW <= 0 || contentH <= 0 ||
        windowX < 0 || windowY < 0 ||
        windowX >= windowW || windowY >= windowH) {
        return 0;
    }
    *outFbX = (windowX * contentW) / windowW;
    *outFbY = (windowY * contentH) / windowH;
    if (*outFbX >= contentW) *outFbX = contentW - 1;
    if (*outFbY >= contentH) *outFbY = contentH - 1;
    return 1;
}

int M11_Render_SetDisplayAspectMode(int aspectMode) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!m11_validate_display_aspect(aspectMode)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    g_state.displayAspectMode = aspectMode;
    return M11_RENDER_OK;
}

int M11_Render_GetDisplayAspectMode(void) {
    return g_state.displayAspectMode;
}

/* M11_Render_SetCameraOffset — Phase 5 smooth movement integration.
 *
 * Called once per render frame from the V2 presentation lane with the
 * camera-controller offsets produced by dm1_v2_camera_controller_pc34.
 * The offsets are in logical 320x200 pixel space (sub-pixel resolution
 * via DM1_V2_SUBPIXEL_SCALE 8.8 fixed-point, scaled down to integer pixels
 * here for the framebuffer blit path).
 *
 * The offset is applied as a presentation nudge only — it does NOT mutate
 * game state, collision, sensors, creature timing, or redraw cadence.
 * Source-lock anchors: DUNGEON.C:1371-1391 movement, DUNVIEW.C:8606-8612
 * viewport draw, CLIKMENU.C:278-329 collision, GAMELOOP.C:69-155 cadence.
 *
 * The facing dir is forwarded to m11_draw_viewport to shift creature
 * animation frames during a turn animation. */
int M11_Render_SetCameraOffset(int offsetX, int offsetY, int16_t facingDir) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    g_state.camera_offset_x = offsetX;
    g_state.camera_offset_y = offsetY;
    g_state.camera_interpolated_dir = facingDir;
    return M11_RENDER_OK;
}

int M11_Render_ToggleFullscreen(void) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    return m11_apply_window_mode(g_state.windowMode == M11_WINDOW_MODE_FULLSCREEN
                                     ? M11_WINDOW_MODE_WINDOWED
                                     : M11_WINDOW_MODE_FULLSCREEN);
}

int M11_Render_GetPresentRect(int* outX, int* outY, int* outW, int* outH) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    m11_compute_present_rect(outX, outY, outW, outH);
    return M11_RENDER_OK;
}

int M11_Render_MapWindowToFramebuffer(int windowX,
                                      int windowY,
                                      int* outFbX,
                                      int* outFbY) {
    int mapWindowW;
    int mapWindowH;
    int mapDrawableW;
    int mapDrawableH;

    if (!g_state.initialised || !outFbX || !outFbY) {
        return 0;
    }

    /* Render and input now share one authoritative SDL3 dimension refresh,
     * so a native resize that precedes its event cannot split their rects. */
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (!m11_refresh_presentation_dimensions(&mapWindowW, &mapWindowH,
                                             &mapDrawableW, &mapDrawableH)) {
        return 0;
    }
#else
    mapWindowW = g_state.windowW;
    mapWindowH = g_state.windowH;
    mapDrawableW = mapWindowW;
    mapDrawableH = mapWindowH;
    if (g_state.window) {
        int ww = 0;
        int wh = 0;
        const char* videoDriver = SDL_GetCurrentVideoDriver();
        SDL_GetWindowSize(g_state.window, &ww, &wh);
        if (ww <= 0 || wh <= 0) SDL_GL_GetDrawableSize(g_state.window, &ww, &wh);
        if (ww > 0 && wh > 0 && videoDriver && strcmp(videoDriver, "dummy") != 0) {
            mapWindowW = ww;
            mapWindowH = wh;
            mapDrawableW = ww;
            mapDrawableH = wh;
        }
    }
#endif

    {
        int rectX, rectY, rectW, rectH;
        int contentW = g_state.contentW > 0 ? g_state.contentW : M11_FB_WIDTH;
        int contentH = g_state.contentH > 0 ? g_state.contentH : M11_FB_HEIGHT;
        int dx, dy;
        if (windowX < 0 || windowY < 0 || windowX >= mapWindowW ||
            windowY >= mapWindowH ||
            M11_Render_ComputeActivePresentationRect(mapWindowW, mapWindowH,
                mapDrawableW, mapDrawableH, contentW, contentH,
                &rectX, &rectY, &rectW, &rectH) != M11_RENDER_OK ||
            rectW <= 0 || rectH <= 0) return 0;
        dx = (int)(((int64_t)windowX * mapDrawableW) / mapWindowW);
        dy = (int)(((int64_t)windowY * mapDrawableH) / mapWindowH);
        if (dx < rectX || dy < rectY || dx >= rectX + rectW ||
            dy >= rectY + rectH) return 0;
        *outFbX = (int)(((int64_t)(dx - rectX) * contentW) / rectW);
        *outFbY = (int)(((int64_t)(dy - rectY) * contentH) / rectH);
        return 1;
    }
}

int M11_Render_GetContentSize(int* outWidth, int* outHeight) {
    if (!g_state.initialised || !outWidth || !outHeight ||
        g_state.contentW <= 0 || g_state.contentH <= 0) {
        return 0;
    }
    *outWidth = g_state.contentW;
    *outHeight = g_state.contentH;
    return 1;
}

int M11_Render_GetPresentedSize(int* outWidth, int* outHeight) {
    if (!g_state.initialised || !outWidth || !outHeight ||
        g_state.presentedW <= 0 || g_state.presentedH <= 0) {
        return 0;
    }
    *outWidth = g_state.presentedW;
    *outHeight = g_state.presentedH;
    return 1;
}

int M11_Render_GetWindowAndDrawableSize(int* outWindowWidth,
                                       int* outWindowHeight,
                                       int* outDrawableWidth,
                                       int* outDrawableHeight) {
    int windowWidth = 0;
    int windowHeight = 0;
    int drawableWidth = 0;
    int drawableHeight = 0;

    if (!g_state.initialised || !outWindowWidth || !outWindowHeight ||
        !outDrawableWidth || !outDrawableHeight ||
        !m11_refresh_presentation_dimensions(&windowWidth, &windowHeight,
                                             &drawableWidth,
                                             &drawableHeight)) {
        return 0;
    }
    *outWindowWidth = windowWidth;
    *outWindowHeight = windowHeight;
    *outDrawableWidth = drawableWidth;
    *outDrawableHeight = drawableHeight;
    return 1;
}

int M11_Render_MapPointToFramebuffer(int windowX,
                                     int windowY,
                                     int windowW,
                                     int windowH,
                                     int contentW,
                                     int contentH,
                                     int scaleMode,
                                     int integerScaling,
                                     int displayAspectMode,
                                     int* outFbX,
                                     int* outFbY) {
    int rectX;
    int rectY;
    int rectW;
    int rectH;
    int localX;
    int localY;

    if (!outFbX || !outFbY || contentW <= 0 || contentH <= 0) {
        return 0;
    }

    if (M11_Render_ComputePresentationRect(windowW,
                                           windowH,
                                           contentW,
                                           contentH,
                                           scaleMode,
                                           integerScaling,
                                           displayAspectMode,
                                           &rectX,
                                           &rectY,
                                           &rectW,
                                           &rectH) != M11_RENDER_OK) {
        return 0;
    }
    if (rectW <= 0 || rectH <= 0) {
        return 0;
    }
    if (windowX < rectX || windowY < rectY || windowX >= rectX + rectW || windowY >= rectY + rectH) {
        return 0;
    }

    localX = windowX - rectX;
    localY = windowY - rectY;
    *outFbX = (localX * contentW) / rectW;
    *outFbY = (localY * contentH) / rectH;
    if (*outFbX < 0) *outFbX = 0;
    if (*outFbY < 0) *outFbY = 0;
    if (*outFbX >= contentW) *outFbX = contentW - 1;
    if (*outFbY >= contentH) *outFbY = contentH - 1;
    return 1;
}

int M11_Render_SetWindowMode(int windowModeIndex) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    return m11_apply_window_mode(windowModeIndex);
}

int M11_Render_GetWindowMode(void) {
    return g_state.windowMode;
}

int M11_Render_SyncWindowModeFromWindow(void) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    g_state.windowMode = m11_window_mode_from_sdl_window();
    return g_state.windowMode;
}

int M11_Render_SetIntegerScaling(int enabled) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!m11_validate_binary_setting(enabled)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    g_state.integerScaling = enabled;
    return M11_RENDER_OK;
}

int M11_Render_GetIntegerScaling(void) {
    return g_state.integerScaling;
}

int M11_Render_SetScaleFilter(int filterIndex) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (filterIndex < 0 || filterIndex >= M11_SCALE_FILTER_COUNT) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
    g_state.engineFilter = filterIndex > M11_SCALE_FILTER_LINEAR ? filterIndex : 0;
    g_state.scaleFilter = g_state.engineFilter ? M11_SCALE_FILTER_LINEAR : filterIndex;
    m11_apply_texture_scale_filter(g_state.texture);
    return M11_RENDER_OK;
}

int M11_Render_GetScaleFilter(void) {
    return g_state.engineFilter ? g_state.engineFilter : g_state.scaleFilter;
}

int M11_Render_SetVSync(int vsyncIndex) {
    if (!g_state.initialised) {
        return M11_RENDER_ERR_NOT_INIT;
    }
    if (!m11_validate_binary_setting(vsyncIndex)) {
        return M11_RENDER_ERR_INVALID_ARG;
    }
#if SDL_VERSION_ATLEAST(3, 0, 0)
#if SDL_VERSION_ATLEAST(3, 4, 0)
    if (!m11_pq_switch(&g_state.pq,g_state.window,g_state.vsync,0)) return M11_RENDER_ERR_RENDERER;
#endif
    (void)SDL_SetRenderVSync(g_state.renderer, vsyncIndex ? 1 : 0);
#elif SDL_VERSION_ATLEAST(2, 0, 18)
    (void)SDL_RenderSetVSync(g_state.renderer, vsyncIndex ? 1 : 0);
#endif
    g_state.vsync = vsyncIndex;
#if SDL_VERSION_ATLEAST(3, 2, 0)
    {
        int effectiveVsync = M11_VSYNC_OFF;
        if (SDL_GetRenderVSync(g_state.renderer, &effectiveVsync))
            g_state.vsync = effectiveVsync != M11_VSYNC_OFF
                ? M11_VSYNC_ON : M11_VSYNC_OFF;
    }
#endif
    return M11_RENDER_OK;
}

int M11_Render_GetVSync(void) {
#if SDL_VERSION_ATLEAST(3, 2, 0)
    if (g_state.initialised && g_state.renderer) {
        int effectiveVsync = M11_VSYNC_OFF;
        if (SDL_GetRenderVSync(g_state.renderer, &effectiveVsync))
            g_state.vsync = effectiveVsync != M11_VSYNC_OFF
                ? M11_VSYNC_ON : M11_VSYNC_OFF;
    }
#endif
    return g_state.vsync;
}

int M11_Render_SetGlobalBrightness(int percent) {
    if (percent < 50 || percent > 150) return M11_RENDER_ERR_INVALID_ARG;
    g_state.globalBrightness = percent;
    return M11_RENDER_OK;
}

int M11_Render_GetGlobalBrightness(void) { return g_state.globalBrightness ? g_state.globalBrightness : 100; }

void M11_Render_SetBackendPreference(int backend) {
    if (!g_state.initialised) g_state.backendPreference = backend;
}

void M11_Render_RaiseWindow(void) {
    if (!g_state.initialised || !g_state.window) {
        return;
    }
    SDL_ShowWindow(g_state.window);
    SDL_RaiseWindow(g_state.window);
}

/* Resolve the exact source-page composite only when a CPU consumer asks.
 * Failure leaves the previous CPU buffer unpublished. */
static int m11_resolve_shared(void)
{
    size_t bytes;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (g_state.csb_hdr_capture_pixels) {
        int w = g_state.csb_hdr_capture_w, h = g_state.csb_hdr_capture_h;
        if (!m11_reserve_rgba(&g_state.presentBuffer, &g_state.presentCapacity,
                              g_state.presentedW, g_state.presentedH)) return 0;
        if (g_state.csb_hdr_capture_page) {
            bytes = (size_t)g_state.presentedW * g_state.presentedH * 4u;
            memcpy(g_state.presentBuffer, g_state.csb_hdr_capture_page, bytes);
        }
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                size_t src = ((size_t)y * w + x) * 4u;
                size_t dst = ((size_t)(y + g_state.csb_hdr_capture_y) *
                    g_state.presentedW + x + g_state.csb_hdr_capture_x) * 4u;
                for (int c = 0; c < 3; ++c)
                    g_state.presentBuffer[dst + c] =
                        m11_csb_linear_to_srgb8(g_state.csb_hdr_capture_half ?
                            csb_v22_half_to_float(((const uint16_t *)g_state.csb_hdr_capture_pixels)[src + c]) :
                            ((const float *)g_state.csb_hdr_capture_pixels)[src + c]);
                g_state.presentBuffer[dst + 3] = 255;
            }
        }
        g_state.csb_hdr_capture_pixels = NULL;
        g_state.csb_hdr_capture_page = NULL;
    }
#endif
    if (!g_state.shared_capture) return 1;
    if (!m11_reserve_rgba(&g_state.presentBuffer, &g_state.presentCapacity,
                          g_state.presentedW, g_state.presentedH)) return 0;
    bytes = (size_t)g_state.presentedW * g_state.presentedH * 4u;
    if (!g_state.shared_capture(g_state.shared_context, g_state.presentBuffer,
                                bytes, g_state.presentedW * 4)) return 0;
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    return 1;
}

void M11_Render_ReleaseCsbHdr(void)
{
    /* Resolve borrowed CPU pixels before their owner resizes or frees them. */
    if (g_state.csb_hdr_capture_pixels && !m11_resolve_shared()) {
        g_state.csb_hdr_capture_pixels = NULL;
        g_state.csb_hdr_capture_page = NULL;
        g_state.presentedW = g_state.presentedH = 0;
    }
}

void M11_Render_ReleaseSharedGL(void)
{
    if (!m11_resolve_shared()) g_state.presentedW = g_state.presentedH = 0;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (g_state.shared_view) SDL_DestroyTexture(g_state.shared_view);
    if (g_state.shared_hud) SDL_DestroyTexture(g_state.shared_hud);
    if (g_state.shared_page) SDL_DestroyTexture(g_state.shared_page);
#endif
    g_state.shared_view = g_state.shared_hud = g_state.shared_page = NULL;
    g_state.shared_page_w = g_state.shared_page_h = 0;
    g_state.shared_name = 0;
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
}

int M11_Render_HasSharedGLPresentation(void)
{
    return g_state.shared_capture != NULL;
}

int M11_Render_BeginSharedGL(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    const char *name;
    if (!g_state.initialised || !g_state.renderer || g_state.globalBrightness != 100 ||
        g_state.scaleFilter != M11_SCALE_FILTER_NEAREST ||
        !(name = SDL_GetRendererName(g_state.renderer)) || strcmp(name, "opengl")) return 0;
    /* Flush through SDL to activate its own GL context. This also clears
     * the backbuffer, which the subsequent normal or shared present replaces. */
    if (SDL_GetRenderTarget(g_state.renderer) ||
        !SDL_RenderClear(g_state.renderer) || !SDL_FlushRenderer(g_state.renderer) ||
        SDL_GL_GetCurrentWindow() != g_state.window ||
        !SDL_GL_GetCurrentContext()) return 0;
    /* The preceding frame is no longer available once the producer draws. */
    g_state.shared_capture = NULL;
    g_state.csb_hdr_capture_pixels = NULL;
    g_state.csb_hdr_capture_page = NULL;
    g_state.shared_context = NULL;
    g_state.presentedW = g_state.presentedH = 0;
    return 1;
#else
    return 0;
#endif
}

struct SDL_Renderer *M11_Render_GetSharedSDLRenderer(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    if (g_state.initialised && g_state.renderer &&
        SDL_GL_GetCurrentWindow() == g_state.window && SDL_GL_GetCurrentContext())
        return g_state.renderer;
#endif
    return NULL;
}

int M11_Render_PresentWideSharedGL(int width, int height,
    M11_SharedCapture capture, void *context)
{
    g_state.dm1HdrCanvas=NULL;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    int w, h;
    if (!capture || g_state.nextViewportTexture || !M11_Render_GetSharedSDLRenderer() ||
        !SDL_GetRenderOutputSize(g_state.renderer, &w, &h) ||
        w != width || h != height || !m11_renderer_present()) return 0;
    g_state.contentW = width;
    g_state.contentH = height;
    g_state.presentedW = width;
    g_state.presentedH = height;
    g_state.shared_capture = capture;
    g_state.shared_context = context;
    return 1;
#else
    (void)width; (void)height; (void)capture; (void)context;
    return 0;
#endif
}

int M11_Render_PresentSharedGL(unsigned int texture, int viewport_width,
    int viewport_height, int scale, int origin_x, int origin_y,
    const unsigned char *indices, const unsigned char palette[256][3],
    M11_SharedCapture capture, void *context)
{
    g_state.dm1HdrCanvas=NULL;
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_PropertiesID props;
    SDL_FRect destination, page_destination;
    unsigned char hud[320 * 200 * 4];
    int dx, dy, dw, dh;
    if (!g_state.initialised || !texture || !indices || !palette || !capture ||
        scale < 1 || viewport_width != 224 * scale || viewport_height != 136 * scale ||
        origin_x < 0 || origin_y < 0 || origin_x + 224 > 320 || origin_y + 136 > 200 ||
        g_state.globalBrightness != 100 || g_state.scaleFilter != M11_SCALE_FILTER_NEAREST ||
        SDL_GL_GetCurrentWindow() != g_state.window) return 0;
    g_state.contentW = 320 * scale;
    g_state.contentH = 200 * scale;
    m11_compute_present_rect(&dx, &dy, &dw, &dh);
    /* Compose at the CPU bridge resolution before SDL scales the whole page.
     * Scaling the layers independently changes nearest sampling at fractional
     * display scales and can expose seams at the viewport boundary. */
    if (dw <= 0 || dh <= 0 || SDL_GetRenderTarget(g_state.renderer)) return 0;
    if (g_state.shared_view && g_state.shared_name != texture) {
        SDL_DestroyTexture(g_state.shared_view);
        g_state.shared_view = NULL;
    }
    if (!g_state.shared_view) {
        props = SDL_CreateProperties();
        if (!props) return 0;
        if (SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER, SDL_PIXELFORMAT_RGBA32) &&
            SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_ACCESS_NUMBER, SDL_TEXTUREACCESS_STATIC) &&
            SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER, viewport_width) &&
            SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER, viewport_height) &&
            SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_OPENGL_TEXTURE_NUMBER, texture))
            g_state.shared_view = SDL_CreateTextureWithProperties(g_state.renderer, props);
        SDL_DestroyProperties(props);
        if (!g_state.shared_view ||
            !SDL_SetTextureBlendMode(g_state.shared_view, SDL_BLENDMODE_NONE) ||
            !SDL_SetTextureScaleMode(g_state.shared_view, SDL_SCALEMODE_NEAREST)) {
            if (g_state.shared_view) SDL_DestroyTexture(g_state.shared_view);
            g_state.shared_view = NULL;
            return 0;
        }
        g_state.shared_name = texture;
    }
    if (!g_state.shared_hud) {
        g_state.shared_hud = SDL_CreateTexture(g_state.renderer, SDL_PIXELFORMAT_RGBA32,
                                                 SDL_TEXTUREACCESS_STREAMING, 320, 200);
        if (!g_state.shared_hud ||
            !SDL_SetTextureBlendMode(g_state.shared_hud, SDL_BLENDMODE_NONE) ||
            !SDL_SetTextureScaleMode(g_state.shared_hud, SDL_SCALEMODE_NEAREST)) {
            if (g_state.shared_hud) SDL_DestroyTexture(g_state.shared_hud);
            g_state.shared_hud = NULL;
            return 0;
        }
    }
    for (int i = 0; i < 320 * 200; ++i) {
        unsigned int color = indices[i];
        for (int c = 0; c < 3; ++c) {
            unsigned char v = palette[color][c];
            hud[i*4+c] = (unsigned char)((v << 2) | (v >> 4));
        }
        hud[i*4+3] = 255;
    }
    if (g_state.shared_page &&
        (g_state.shared_page_w != 320 * scale || g_state.shared_page_h != 200 * scale)) {
        SDL_DestroyTexture(g_state.shared_page);
        g_state.shared_page = NULL;
    }
    if (!g_state.shared_page) {
        g_state.shared_page = SDL_CreateTexture(g_state.renderer, SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_TARGET, 320 * scale, 200 * scale);
        if (!g_state.shared_page ||
            !SDL_SetTextureBlendMode(g_state.shared_page, SDL_BLENDMODE_NONE) ||
            !SDL_SetTextureScaleMode(g_state.shared_page, SDL_SCALEMODE_NEAREST)) {
            if (g_state.shared_page) SDL_DestroyTexture(g_state.shared_page);
            g_state.shared_page = NULL;
            return 0;
        }
        g_state.shared_page_w = 320 * scale;
        g_state.shared_page_h = 200 * scale;
    }
    page_destination.x = (float)dx;
    page_destination.y = (float)dy;
    page_destination.w = (float)dw;
    page_destination.h = (float)dh;
    destination.x = (float)(origin_x * scale);
    destination.y = (float)(origin_y * scale);
    destination.w = (float)viewport_width;
    destination.h = (float)viewport_height;
    {
        SDL_FRect page_rect = {0, 0, (float)(320 * scale), (float)(200 * scale)};
        int composed;
        if (!SDL_UpdateTexture(g_state.shared_hud, NULL, hud, 320 * 4) ||
            !SDL_SetRenderTarget(g_state.renderer, g_state.shared_page)) return 0;
        composed = SDL_RenderClear(g_state.renderer) &&
            SDL_RenderTexture(g_state.renderer, g_state.shared_hud, NULL, &page_rect) &&
            SDL_RenderTexture(g_state.renderer, g_state.shared_view, NULL, &destination);
        /* Retry a transient restore failure. The CPU fallback also checks
         * for a stranded shared target before presenting. */
        if ((!SDL_SetRenderTarget(g_state.renderer, NULL) &&
             !SDL_SetRenderTarget(g_state.renderer, NULL)) ||
            SDL_GetRenderTarget(g_state.renderer) || !composed) return 0;
    }
    if (!SDL_RenderClear(g_state.renderer) ||
        !m11_draw_dm1_lateral(dx, dy, dw, dh, 0) ||
        !SDL_RenderTexture(g_state.renderer, g_state.shared_page, NULL, &page_destination)) return 0;
    m11_apply_pixel_grid_overlay(dx, dy, dw, dh, 320 * scale, 200 * scale);
    if (!m11_draw_next_viewport_texture(dx, dy, dw, dh) ||
        !m11_renderer_present()) return 0;
    g_state.presentedW = 320 * scale;
    g_state.presentedH = 200 * scale;
    g_state.shared_capture = capture;
    g_state.shared_context = context;
    return 1;
#else
    return 0;
#endif
}

const unsigned char* M11_Render_GetPresentedRGBA(int* outWidth, int* outHeight) {
    if (outWidth) {
        *outWidth = 0;
    }
    if (outHeight) {
        *outHeight = 0;
    }
    if (!g_state.initialised || !m11_resolve_shared() || !g_state.presentBuffer ||
        g_state.presentedW <= 0 || g_state.presentedH <= 0) {
        return NULL;
    }
    if (outWidth) {
        *outWidth = g_state.presentedW;
    }
    if (outHeight) {
        *outHeight = g_state.presentedH;
    }
    return g_state.presentBuffer;
}

static int m11_render_presented_indexed_special_matches(
    const unsigned char *indexed,
    int width,
    int height,
    int specialPalette)
{
    int x;
    int y;

    if (!g_state.initialised || !g_state.presentBuffer || !indexed ||
        width <= 0 || height <= 0 || g_state.presentedW <= 0 ||
        g_state.presentedH <= 0 || specialPalette < 0 ||
        specialPalette >= VGA_PALETTE_PC34_SPECIAL_PALETTE_COUNT) {
        return 0;
    }
    for (y = 0; y < g_state.presentedH; ++y) {
        const int source_y = (y * height) / g_state.presentedH;
        for (x = 0; x < g_state.presentedW; ++x) {
            const int source_x = (x * width) / g_state.presentedW;
            const unsigned char* rgb = F9011_VGA_GetSpecialColorRgb_Compat(
                indexed[(size_t)source_y * (size_t)width + (size_t)source_x],
                specialPalette);
            const unsigned char* actual = g_state.presentBuffer +
                ((size_t)y * (size_t)g_state.presentedW + (size_t)x) * 4u;

            if (!rgb || actual[0] != rgb[0] || actual[1] != rgb[1] ||
                actual[2] != rgb[2] || actual[3] != 0xffu) {
                return 0;
            }
        }
    }
    return 1;
}

int M11_Render_PresentedIndexedSpecialMatches(const unsigned char* indexed,
                                              int width,
                                              int height,
                                              int specialPalette) {
    return m11_render_presented_indexed_special_matches(indexed, width, height,
                                                        specialPalette);
}

int M11_Render_PresentedEpxIndexedSpecialMatches(const unsigned char* indexed,
                                                 int width,
                                                 int height,
                                                 int specialPalette) {
    if (!m11_epx_expand_indexed(indexed, width, height)) {
        return 0;
    }
    return m11_render_presented_indexed_special_matches(
        g_epx_present_buffer, width * 2, height * 2, specialPalette);
}

int M11_Render_GetSdlMajorVersion(void) {
    return M11_SDL_MAJOR;
}


/* ---------------- DM1 V2.0 filter chain API ---------------- */

int M11_Render_SetV2Filters(int crtEnabled,
                            int crtStrength,
                            int paletteEnabled,
                            int paletteGamma100,
                            int paletteBrightness,
                            int paletteContrast,
                            int paletteInterpEnabled,
                            int paletteInterpStrength,
                            int ditherEnabled,
                            int sharpenEnabled,
                            int sharpenStrength) {
    int needRebuild = 0;

    if (crtStrength < 0) crtStrength = 0;
    if (crtStrength > 100) crtStrength = 100;
    if (paletteInterpStrength < 0) paletteInterpStrength = 0;
    if (paletteInterpStrength > 100) paletteInterpStrength = 100;
    if (sharpenStrength < 0) sharpenStrength = 0;
    if (sharpenStrength > 100) sharpenStrength = 100;
    if (paletteGamma100 < 80) paletteGamma100 = 80;
    if (paletteGamma100 > 260) paletteGamma100 = 260;
    if (paletteBrightness < -50) paletteBrightness = -50;
    if (paletteBrightness > 50) paletteBrightness = 50;
    if (paletteContrast < -50) paletteContrast = -50;
    if (paletteContrast > 50) paletteContrast = 50;

    if (paletteEnabled
            && (!g_state.v2_palette_lut_built
                || paletteGamma100 != g_state.v2_palette_gamma100
                || paletteBrightness != g_state.v2_palette_brightness
                || paletteContrast != g_state.v2_palette_contrast)) {
        needRebuild = 1;
    }

    g_state.v2_crt_enabled = crtEnabled ? 1 : 0;
    g_state.v2_crt_strength = crtStrength;
    g_state.v2_palette_enabled = paletteEnabled ? 1 : 0;
    g_state.v2_palette_gamma100 = paletteGamma100;
    g_state.v2_palette_brightness = paletteBrightness;
    g_state.v2_palette_contrast = paletteContrast;
    g_state.v2_palette_interp_enabled = paletteInterpEnabled ? 1 : 0;
    g_state.v2_palette_interp_strength = paletteInterpStrength;
    g_state.v2_dither_enabled = ditherEnabled ? 1 : 0;
    g_state.v2_sharpen_enabled = sharpenEnabled ? 1 : 0;
    g_state.v2_sharpen_strength = sharpenStrength;

    if (needRebuild) {
        if (dm1_v2_filter_palette_build_lut(paletteGamma100,
                                            paletteBrightness,
                                            paletteContrast,
                                            g_state.v2_palette_corrected) == 0) {
            g_state.v2_palette_lut_built = 1;
        } else {
            g_state.v2_palette_lut_built = 0;
        }
    }
    return M11_RENDER_OK;
}

int M11_Render_GetV2Filters(int* outCrtEnabled,
                            int* outCrtStrength,
                            int* outPaletteEnabled,
                            int* outPaletteGamma100,
                            int* outPaletteBrightness,
                            int* outPaletteContrast,
                            int* outPaletteInterpEnabled,
                            int* outPaletteInterpStrength,
                            int* outDitherEnabled,
                            int* outSharpenEnabled,
                            int* outSharpenStrength) {
    if (outCrtEnabled) *outCrtEnabled = g_state.v2_crt_enabled;
    if (outCrtStrength) *outCrtStrength = g_state.v2_crt_strength;
    if (outPaletteEnabled) *outPaletteEnabled = g_state.v2_palette_enabled;
    if (outPaletteGamma100) *outPaletteGamma100 = g_state.v2_palette_gamma100;
    if (outPaletteBrightness) *outPaletteBrightness = g_state.v2_palette_brightness;
    if (outPaletteContrast) *outPaletteContrast = g_state.v2_palette_contrast;
    if (outPaletteInterpEnabled) *outPaletteInterpEnabled = g_state.v2_palette_interp_enabled;
    if (outPaletteInterpStrength) *outPaletteInterpStrength = g_state.v2_palette_interp_strength;
    if (outDitherEnabled) *outDitherEnabled = g_state.v2_dither_enabled;
    if (outSharpenEnabled) *outSharpenEnabled = g_state.v2_sharpen_enabled;
    if (outSharpenStrength) *outSharpenStrength = g_state.v2_sharpen_strength;
    return M11_RENDER_OK;
}

/* ---------------- DM1 V2.0 visual extras API ---------------- */

static void m11_maybe_release_prev_frame(void) {
    /* Free the prev-frame buffer only when no consumer (phosphor or
     * motion blur) needs it.  Keeps V1 launches at zero memory cost. */
    if ((!g_state.v2_phosphor_enabled || g_state.v2_phosphor_decay == 0) &&
        (!g_state.v2_motion_blur_enabled || g_state.v2_motion_blur_strength == 0)) {
        if (g_state.previousFrameBuffer) {
            free(g_state.previousFrameBuffer);
            g_state.previousFrameBuffer = NULL;
            g_state.previousFrameW = 0;
            g_state.previousFrameH = 0;
        }
    }
}

int M11_Render_SetPhosphor(int enabled, int decay) {
    if (decay < 0) decay = 0;
    if (decay > 100) decay = 100;
    g_state.v2_phosphor_enabled = enabled ? 1 : 0;
    g_state.v2_phosphor_decay = decay;
    m11_maybe_release_prev_frame();
    return M11_RENDER_OK;
}

int M11_Render_GetPhosphor(int* outEnabled, int* outDecay) {
    if (outEnabled) *outEnabled = g_state.v2_phosphor_enabled;
    if (outDecay) *outDecay = g_state.v2_phosphor_decay;
    return M11_RENDER_OK;
}

int M11_Render_SetColorPreset(int preset) {
    if (!M11_ColorPreset_IsValid(preset)) {
        preset = 0;
    }
    g_state.v2_color_preset = preset;
    return M11_RENDER_OK;
}

int M11_Render_GetColorPreset(int* outPreset) {
    if (outPreset) *outPreset = g_state.v2_color_preset;
    return M11_RENDER_OK;
}

int M11_Render_SetPixelGrid(int enabled, int intensity) {
    if (intensity < 0) intensity = 0;
    if (intensity > 100) intensity = 100;
    g_state.v2_pixel_grid_enabled = enabled ? 1 : 0;
    g_state.v2_pixel_grid_intensity = intensity;
    return M11_RENDER_OK;
}

int M11_Render_GetPixelGrid(int* outEnabled, int* outIntensity) {
    if (outEnabled) *outEnabled = g_state.v2_pixel_grid_enabled;
    if (outIntensity) *outIntensity = g_state.v2_pixel_grid_intensity;
    return M11_RENDER_OK;
}

int M11_Render_SetMotionBlur(int enabled, int strength) {
    if (strength < 0) strength = 0;
    if (strength > 100) strength = 100;
    g_state.v2_motion_blur_enabled = enabled ? 1 : 0;
    g_state.v2_motion_blur_strength = strength;
    m11_maybe_release_prev_frame();
    return M11_RENDER_OK;
}

int M11_Render_GetMotionBlur(int* outEnabled, int* outStrength) {
    if (outEnabled) *outEnabled = g_state.v2_motion_blur_enabled;
    if (outStrength) *outStrength = g_state.v2_motion_blur_strength;
    return M11_RENDER_OK;
}

void M11_Render_SetMovementActive(int active) {
    g_state.v2_movement_active = active ? 1 : 0;
}

int M11_Render_GetMovementActive(void) {
    return g_state.v2_movement_active;
}

void M11_Render_SetV2PresentationActive(int active) {
    g_state.v2_presentation_active = active ? 1 : 0;
}

void M11_Render_SetModernPresentationActive(int active) {
    g_state.modern_presentation_active = active ? 1 : 0;
}
