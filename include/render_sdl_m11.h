#ifndef FIRESTAFF_RENDER_SDL_M11_H
#define FIRESTAFF_RENDER_SDL_M11_H

/*
 * render_sdl_m11 — M11 Phase A
 *
 * Owns the SDL3 (or SDL2 fallback) window, renderer, and the internal
 * 320x200 framebuffer. All other render modules draw into this
 * framebuffer; render_sdl_m11 scales and presents it.
 *
 * Framebuffer layout: 320 * 200 = 64000 bytes, one byte per pixel, each
 * byte a 4-bit VGA palette index (values 0..15). Palette lookup converts
 * to 32-bit RGBA for the presentation texture.
 *
 * This module is deliberately the only SDL-aware surface in M11. All other
 * M11 modules should operate on raw byte framebuffers and call
 * M11_Render_Present() to flip.
 *
 * Cross-platform: pure C99, no platform ifdefs in the .c file apart from
 * the SDL3/SDL2 version gate which is a library-version check (not a
 * platform check).
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Framebuffer dimensions (DM native). Fixed at compile time. */
#define M11_FB_WIDTH   320
#define M11_FB_HEIGHT  200
#define M11_FB_BYTES   (M11_FB_WIDTH * M11_FB_HEIGHT)

/* A 32:9 display at 2160 pixels high is 7680 pixels wide. */
#define M11_MAX_WINDOW_WIDTH 8192
#define M11_MAX_WINDOW_HEIGHT 4096

/* Palette brightness levels supported by the VGA palette.
   0 = brightest, 5 = darkest. */
#define M11_PALETTE_LEVELS 6

/* Framebuffer pixel encoding for V1-faithful palette-level rendering.
 *
 * Each framebuffer byte encodes both the 4-bit VGA palette index and
 * a per-pixel palette brightness level, matching the original game's
 * use of VGA DAC register switching for depth-based dimming.
 *
 *   Bits 0-3: palette color index (0-15)
 *   Bits 4-7: palette brightness level (0-5, clamped to M11_PALETTE_LEVELS-1)
 *
 * Level 0 = brightest (default), Level 5 = darkest.  Code that writes
 * only a bare 4-bit index gets level 0 automatically (upper bits zero),
 * so existing callers need no changes.
 */
#define M11_FB_INDEX_MASK   0x0F
#define M11_FB_LEVEL_SHIFT  4
#define M11_FB_LEVEL_MASK   0xF0
#define M11_FB_ENCODE(index, level) \
    (unsigned char)(((unsigned)(level) << M11_FB_LEVEL_SHIFT) | ((unsigned)(index) & M11_FB_INDEX_MASK))
#define M11_FB_DECODE_INDEX(px) ((unsigned char)((px) & M11_FB_INDEX_MASK))
#define M11_FB_DECODE_LEVEL(px) ((unsigned char)(((px) & M11_FB_LEVEL_MASK) >> M11_FB_LEVEL_SHIFT))

/* Scale modes. Only 1x and 2x have meaningful behaviour in Phase A; the
   rest are wired in Phase B. Kept here so the ABI does not shift later. */
#define M11_SCALE_1X        0
#define M11_SCALE_2X        1
#define M11_SCALE_3X        2
#define M11_SCALE_4X        3
#define M11_SCALE_FIT       4
#define M11_SCALE_STRETCH   5

/* Return codes from init. Positive == success. */
#define M11_RENDER_OK                 0
#define M11_RENDER_ERR_ALREADY_INIT  -1
#define M11_RENDER_ERR_SDL_INIT      -2
#define M11_RENDER_ERR_WINDOW        -3
#define M11_RENDER_ERR_RENDERER      -4
#define M11_RENDER_ERR_TEXTURE       -5
#define M11_RENDER_ERR_INVALID_ARG   -6
#define M11_RENDER_ERR_NOT_INIT      -7

#define M11_WINDOW_MODE_WINDOWED     0
#define M11_WINDOW_MODE_MAXIMIZED    1
#define M11_WINDOW_MODE_FULLSCREEN   2

#define M11_SCALE_FILTER_NEAREST     0
#define M11_SCALE_FILTER_LINEAR      1
/* FSR 1 in the DM1 Modern renderer, linear everywhere else. */
#define M11_SCALE_FILTER_FSR         2
/* Real-ESRGAN for the dungeon view of DM1 V2.1, linear everywhere else. */
#define M11_SCALE_FILTER_REALESRGAN  3
#define M11_SCALE_FILTER_COUNT       4

#define M11_VSYNC_OFF                0
#define M11_VSYNC_ON                 1

#define M11_DISPLAY_ASPECT_4_3       0
#define M11_DISPLAY_ASPECT_16_9      1
#define M11_DISPLAY_ASPECT_CONTENT   2
#define M11_DISPLAY_ASPECT_16_10     3
#define M11_DISPLAY_ASPECT_32_9      4
#define M11_DISPLAY_ASPECT_21_9      5

/* Lifecycle */
int  M11_Render_Init(int windowWidth, int windowHeight, int scaleMode);
/* Startup-only variant: create the native window in the requested mode before
 * the first event-loop synchronization. M11_Render_Init retains its legacy
 * maximized default for renderer clients that do not own launcher config. */
int  M11_Render_InitWithWindowMode(int windowWidth, int windowHeight,
                                   int scaleMode, int windowMode);
void M11_Render_Shutdown(void);
int  M11_Render_IsInitialized(void);

/* Framebuffer access.
   Returns NULL if the module is not initialised. */
unsigned char* M11_Render_GetFramebuffer(void);
size_t         M11_Render_GetFramebufferSize(void);

/* Select active brightness level (0..M11_PALETTE_LEVELS-1).
   Returns M11_RENDER_OK or an error code. */
int  M11_Render_SetPaletteLevel(int level);
int  M11_Render_GetPaletteLevel(void);

/* Install a game-owned 256-entry 6-bit RGB palette for raw indexed frames.
 * DM2's GDAT title/menu images use full byte indices, unlike the packed
 * 4-bit/brightness encoding used by the DM1 renderer. */
int  M11_Render_SetIndexedPaletteRgb6(const uint8_t rgb6[256][3]);
/* Install source-owned full-byte RGB channels without VGA-DAC
 * quantisation.  GDAT dtPalIRGB rows are alpha,R,G,B byte tuples; only the
 * DOS driver converts those bytes to six-bit DAC values. */
int  M11_Render_SetIndexedPaletteRgb8(const uint8_t rgb8[256][3]);
/* Install an Amiga-style 4-bit-per-channel palette without routing it
 * through the VGA DAC quantizer.  RGB4 registers expand exactly as
 * (nibble << 4) | nibble, matching the original 12-bit display hardware. */
int  M11_Render_SetIndexedPaletteRgb4(const uint8_t rgb4[256][3]);
void M11_Render_ClearIndexedPaletteRgb6(void);
int  M11_Render_CopyIndexedPaletteRgb6(uint8_t out_rgb6[256][3]);
int  M11_Render_CopyIndexedPaletteRgb8(uint8_t out_rgb8[256][3]);
/* Expand the current indexed game palette without presenting a frame. */
int  M11_Render_ExpandIndexedRGBA(const uint8_t* indexed, int width, int height,
                                  uint8_t* rgba, int strideBytes);
/* Apply the same 2x EPX source expansion used by V2.1 before palette output. */
int  M11_Render_ExpandEpxIndexedRGBA(const uint8_t* indexed, int width, int height,
                                     uint8_t* rgba, int strideBytes);

/* Clear the framebuffer to a single 4-bit palette index value.
   Returns the number of bytes written, or -1 if not initialised. */
long M11_Render_ClearFramebuffer(unsigned char colorIndex);

/* Present: scale framebuffer via the palette to the SDL texture,
   copy to the window, and flip. Returns M11_RENDER_OK on success or
   an error code. Safe to call with an all-zero framebuffer. */
typedef struct {
    double framebufferConvertMs;
    double textureUploadMs;
    double rendererSubmitMs;
    double presentCallMs;
    int width;
    int height;
    int cpuNearestUpscale;
    int valid;
} M11_RenderPresentTiming;

/* Optional diagnostic timing for the most recent indexed presentation.
 * Disabled by default; SDL_RenderPresent-call time is host API latency and
 * does not claim GPU execution or physical scanout time. */
void M11_Render_SetPresentTimingEnabled(int enabled);
int  M11_Render_GetLastPresentTiming(M11_RenderPresentTiming* outTiming);
int  M11_Render_Present(void);
int  M11_Render_PresentScaledIndexed(const unsigned char* framebuffer,
                                      int logicalWidth,
                                      int logicalHeight,
                                      int scale);
int  M11_Render_PresentIndexedToResolution(const unsigned char* framebuffer,
                                           int logicalWidth,
                                           int logicalHeight,
                                           int targetWidth,
                                           int targetHeight);
int  M11_Render_PresentIndexed(const unsigned char* framebuffer,
                               int logicalWidth,
                               int logicalHeight);
struct SDL_Texture;
struct DM2_V2_LiveScene;
struct DM2_V2_LiveWallBatch;
/* Borrow one same-renderer texture for the next successful indexed present.
 * Coordinates are in the 320x200 source page; the caller owns the texture.
 * DM2 supplies these coordinates from its mounted RECT_7 receipt. */
int  M11_Render_SetNextViewportTexture(struct SDL_Texture *texture,
                                       int x, int y, int width, int height);
void M11_Render_ClearNextViewportTexture(void);
/* Optional development preview: draw a source-snapshot mesh on the renderer's
 * GPU device, then queue it for one DM2 dungeon present. Returns zero when
 * the build or backend lacks the experimental GPU path. */
int M11_Render_QueueDm2V2GpuScene(const struct DM2_V2_LiveScene *scene);
int M11_Render_QueueDm2V2GpuSceneWithWalls(
    const struct DM2_V2_LiveScene *scene,
    const struct DM2_V2_LiveWallBatch *walls);
/* Queue one source-local RGBA layer for the next indexed presentation.
 * Pixels use RGBA byte order; alpha zero leaves the game pixel unchanged. */
/* Apply the pending pointer overlay to a native RGBA frame and consume it. */
void M11_Render_ApplyPendingRgbaOverlay(unsigned char *rgba, int width, int height);
int  M11_Render_SetNextIndexedRgbaOverlay(const unsigned char* rgba,
                                          int overlayWidth,
                                          int overlayHeight,
                                          int logicalX,
                                          int logicalY);
/* DM1 V2.1: Scale2x/EPX-expand an indexed source before the ordinary
 * palette/presentation route. The source buffer is never modified. */
int  M11_Render_PresentEpxIndexed(const unsigned char* framebuffer,
                                  int logicalWidth,
                                  int logicalHeight);
/* Scale2x first, then present the resulting indexed surface at an explicit
 * target resolution. This preserves the V2.1 EPX stage before the existing
 * target-resolution presentation path samples it. */
int  M11_Render_PresentEpxIndexedToResolution(const unsigned char* framebuffer,
                                              int logicalWidth,
                                              int logicalHeight,
                                              int targetWidth,
                                              int targetHeight);
/* Present an indexed frame after zero, one, or two EPX passes.  V2.1 uses
 * this to make its persisted 1x/2x/4x setting a real render choice while
 * leaving the source 320x200 framebuffer untouched. */
int  M11_Render_PresentEpxIndexedToResolutionAtScale(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int targetWidth,
    int targetHeight,
    int epxScale);
int  M11_Render_PresentIndexedWithSpecialPalette(const unsigned char* framebuffer,
                                                 int logicalWidth,
                                                 int logicalHeight,
                                                 int specialPalette);
int  M11_Render_PresentEpxIndexedWithSpecialPalette(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int specialPalette);
int  M11_Render_PresentEpxIndexedToResolutionWithSpecialPalette(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int targetWidth,
    int targetHeight,
    int specialPalette);
int  M11_Render_PresentIndexedToResolutionWithSpecialPalette(
    const unsigned char* framebuffer,
    int logicalWidth,
    int logicalHeight,
    int targetWidth,
    int targetHeight,
    int specialPalette);

/* Borrow a tightly packed RGBA canvas for immediate, full-frame composition.
 * The renderer owns it. Write every pixel and pass the pointer and the same
 * dimensions to PresentRGBA, or abandon it without disturbing the current
 * screenshot. The next acquisition, presentation or shutdown ends the loan.
 * Returns NULL before init or on allocation failure. */
/* Optional SDL OpenGL composition. All calls are on the render thread.
 * Capture is resolved lazily before the borrowed texture is destroyed. */
typedef int (*M11_SharedCapture)(void *context, unsigned char *pixels,
                                  size_t size, int stride);
int M11_Render_BeginSharedGL(void);
int M11_Render_HasSharedGLPresentation(void);
int M11_Render_PresentSharedGL(unsigned int texture, int viewport_width,
    int viewport_height, int scale, int origin_x, int origin_y,
    const unsigned char *indices, const unsigned char palette[256][3],
    M11_SharedCapture capture, void *context);
void M11_Render_ReleaseSharedGL(void);
/* Borrow the SDL renderer only after BeginSharedGL activated its context.
 * Wide composition queues into its backbuffer and publishes a lazy capture. */
struct SDL_Renderer;
struct SDL_Renderer *M11_Render_GetSharedSDLRenderer(void);
int M11_Render_PresentWideSharedGL(int width, int height,
    M11_SharedCapture capture, void *context);


/* Opt-in DM1 Modern scene output. Queue the matching 1280x800 RGBA
 * canvas immediately before PresentRGBA. The 896x544 scene is linear RGB
 * before exposure. In the 224x136 ownership page only 1 selects scene
 * colour. NULL means the entire viewport. The upload is synchronous and
 * the ordinary SDR canvas remains available for capture and fallback. */
int M11_Render_Dm1HDRAvailable(void);
int M11_Render_QueueDm1HDR(const unsigned char *canvas,int scale,
                           const unsigned char *ownership,const float *cpuRgb,float exposure);

/* Progressive GL presentation. The renderer owns the borrowed bottom-up
 * readback page until the next acquire or shutdown. */
struct Dm1ModernHdrPlane;
struct Dm1ModernHdrPlane *M11_Render_AcquireDm1HDRPlane(int scale, int sceneScale);
int M11_Render_QueueDm1HDRPlane(const unsigned char *canvas,int scale,
                               const unsigned char *ownership,struct Dm1ModernHdrPlane *plane);

unsigned char* M11_Render_AcquireRGBA(int logicalWidth, int logicalHeight);

/* Present a caller-owned or acquired 32-bit RGBA framebuffer, skipping the
 * VGA palette lookup. Pixel format is R, G, B, A in memory order
 * (SDL_PIXELFORMAT_RGBA32). Passing the current GetPresentedRGBA result
 * with its original dimensions replays it without applying brightness again. */
int  M11_Render_PresentRGBA(const unsigned char* rgba,
                            int logicalWidth,
                            int logicalHeight);
/* The same for the launcher's pages, always scaled smoothly. */
int  M11_Render_PresentLauncherRGBA(const unsigned char* rgba,
                                    int logicalWidth, int logicalHeight);

/* Zero means SDR. SDL may change the display's headroom at runtime. */
float M11_Render_CsbHdrHeadroom(void);
/* Present an SDR page with a linear Rec.709 Modern viewport overlaid.
 * The viewport and its origin are expressed in page pixels. */
int M11_Render_PresentCsbHdr(const unsigned char *page, int page_width,
    int page_height, const float *viewport, int viewport_width,
    int viewport_height, int origin_x, int origin_y);
/* Full drawable, top-down linear Rec.709 RGBA. Used by panoramic Modern. */
int M11_Render_PresentCsbHdrFull(const float *pixels, int width, int height);
/* Packed binary16 version of the same top-down linear output. */
int M11_Render_PresentCsbHdrFullHalf(const uint16_t *pixels, int width, int height);
/* HDR input buffers are borrowed until the next present. Resolve the last
 * screenshot before resizing or freeing those buffers. */
void M11_Render_ReleaseCsbHdr(void);

/* Drop the current SDL streaming texture while keeping renderer/window state.
 * The next Present* call recreates it. Used at rare intro handoff boundaries
 * where true-colour RGBA presentation is followed by source-indexed VGA
 * palette presentation. */
void M11_Render_DiscardPresentationTexture(void);

/* Event pump — drains the SDL event queue once and returns whether a
   quit request (window close / ESC) was observed. Safe to call when
   not initialised (returns 0). */
int  M11_Render_PumpEvents(void);

/* Window resize notification. Phase B will act on this; Phase A stores
   the new logical size so INV_A10 can verify the plumbing. */
int  M11_Render_HandleResize(int newWidth, int newHeight);
int  M11_Render_GetWindowWidth(void);
int  M11_Render_GetWindowHeight(void);

/* Direct SDL handle accessors for probes + test harnesses that need to
   read back rendered pixels (e.g. firestaff_v1_dm_title_palette_silicon_probe
   uses SDL_RenderReadPixels on the active renderer to verify the Apple
   Silicon Metal path matches the CPU-side F9011_VGA_GetSpecialColorRgb_Compat
   lookup). Returns NULL when the module is not initialised. */
struct SDL_Window;
struct SDL_Renderer;
struct SDL_Window*   M11_Render_GetWindow(void);
struct SDL_Renderer* M11_Render_GetRenderer(void);
/* True only when SDL owns a real presentation window.  A non-NULL dummy
 * driver window supports deterministic tests but is not a host-app capture. */
int  M11_Render_HasHostPresentationWindow(void);
int  M11_Render_SetWindowSize(int width, int height);
int  M11_Render_SetScaleMode(int scaleMode);
int  M11_Render_GetScaleMode(void);
int  M11_Render_CycleScaleMode(void);
/* Launcher surfaces are application UI, not a source-resolution game frame.
 * When enabled they occupy the complete host window; game presentation keeps
 * its selected aspect ratio.  Window-to-framebuffer pointer mapping consumes
 * the same state. */
int  M11_Render_SetPresentationFillWindow(int enabled);
int  M11_Render_GetPresentationFillWindow(void);
/* Fit the selected aspect within the drawable, independent of fixed scale. */
void M11_Render_SetPresentationFitAspect(int enabled);
/* Present startup progress at the content's native aspect, independent of
 * the saved game scale and display-aspect settings. The next fill-window or
 * normal presentation selection clears this temporary mode. */
int  M11_Render_SetPresentationFitWindow(int enabled);
int  M11_Render_ComputeFillWindowPresentationRect(int windowW,
                                                   int windowH,
                                                   int* outX,
                                                   int* outY,
                                                   int* outW,
                                                   int* outH);
int  M11_Render_MapPointToFillWindowFramebuffer(int windowX,
                                                 int windowY,
                                                 int windowW,
                                                 int windowH,
                                                 int contentW,
                                                 int contentH,
                                                 int* outFbX,
                                                 int* outFbY);
int  M11_Render_SetDisplayAspectMode(int aspectMode);
int  M11_Render_GetDisplayAspectMode(void);
/* Resolve the presentation transform without changing the saved display
 * preference. Modern retains the authored canvas proportions on ultrawide
 * displays until a wider scene composition is available. */
void M11_Render_SetDm1ModernCanvasFit(int enabled);
/* Optional world-only bands behind the fitted central DM1 canvas. */
int M11_Render_Dm1LateralRequested(void);
/* The centre and sides use independent linear pages. Upload the validated
 * SDR fallback first, then attach GPU data or the corresponding CPU RGB. */
struct Dm1ModernHdrPlane *M11_Render_AcquireDm1LateralHDR(int scale);
int M11_Render_QueueDm1LateralHDR(struct Dm1ModernHdrPlane *plane,uint64_t revision,
                                  const float *cpuRgb,float exposure);
void M11_Render_ClearDm1Lateral(void);
/* Draw that much black, in percent, over the whole next picture. */
void M11_Render_FadeNextPage(int percent);
/* Draw the next side pictures with that much less light, in percent. */
void M11_Render_DimNextSides(int percent);
/* Show the next page as it stands in memory, not from its HDR plane. */
void M11_Render_DropDm1HDR(void);
/* Glides of DM1 Modern, see m11_dm1_modern_glide.h. Keep sets the page and the
 * side picture on show aside as those of the square that the party leaves.
 * WantSide lets a side picture be queued for it though the display has no
 * room for one. SideQueued says that the queued side picture also covers what the page
 * hides. Show hands over the mesh for the next page, or NULL for a still
 * view, and Present draws the same page again with a new mesh. */
struct M11_Dm1GlideMesh;
int M11_Render_Dm1GlideKeep(void);
void M11_Render_Dm1GlideForget(void);
int M11_Render_Dm1GlideSideFresh(void);
void M11_Render_Dm1GlideWantSide(void);
void M11_Render_Dm1GlideSideQueued(void);
/* The creatures and objects of a side picture, where `cover` is not 0. */
int M11_Render_Dm1GlideThings(const uint8_t *rgba,const uint8_t *cover,int width,int height);
int M11_Render_Dm1GlideSides(int *newSide,int *bands);
void M11_Render_Dm1GlideShow(const struct M11_Dm1GlideMesh *mesh);
int M11_Render_Dm1GlidePresent(void);
int M11_Render_QueueDm1LateralRGBA(const uint8_t *rgba,int width,int height,
                                   int centerX,int centerWidth,uint64_t revision);
/* A cropped side pass is valid only for the drawable and central
 * rectangle used when checking visible source rays. */
typedef struct M11_Dm1LateralTarget {
    int dw,dh,x,y,w,h;
} M11_Dm1LateralTarget;
int M11_Render_QueueDm1LateralForTarget(const uint8_t *rgba,int width,int height,
    int centerX,int centerWidth,uint64_t revision,const M11_Dm1LateralTarget *target);
void M11_Render_ResolvePresentationPolicy(int modern, int selectedAspect,
                                        int selectedScale, int integerScaling,
                                        int *aspect, int *scale, int *integer);
int M11_Render_ComputeActivePresentationRect(
    int windowW, int windowH, int drawableW, int drawableH,
    int contentW, int contentH, int *x, int *y, int *w, int *h);
int  M11_Render_ComputePresentationRect(int windowW,
                                        int windowH,
                                        int contentW,
                                        int contentH,
                                        int scaleMode,
                                        int integerScaling,
                                        int displayAspectMode,
                                        int* outX,
                                        int* outY,
                                        int* outW,
                                        int* outH);
/* Compute a drawable-pixel rectangle from a logical SDL window.  SDL3
 * mouse input is logical while rendering can target a HiDPI drawable. */
int  M11_Render_ComputeDrawablePresentationRect(int windowW,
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
                                                int* outH);
/* Map SDL logical-window coordinates through the same drawable-pixel
 * presentation rectangle used by SDL_RenderTexture.  The window and
 * drawable dimensions may have independent X/Y density ratios. */
int  M11_Render_MapPointToDrawableFramebuffer(int windowX,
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
                                              int* outFbY);
int  M11_Render_ResolveSdl3ResizeEvent(int eventW,
                                      int eventH,
                                      int liveWindowW,
                                      int liveWindowH,
                                      int liveRenderW,
                                      int liveRenderH,
                                      int* outWindowW,
                                      int* outWindowH,
                                      int* outRenderW,
                                      int* outRenderH);
/* Pure seam used by native SDL3 presentation/input to publish one complete
 * logical-window + drawable-size snapshot; rejects partial/invalid queries. */
int  M11_Render_ResolveSdl3LiveDimensions(int liveWindowW,
                                          int liveWindowH,
                                          int liveRenderW,
                                          int liveRenderH,
                                          int* outWindowW,
                                          int* outWindowH,
                                          int* outRenderW,
                                          int* outRenderH);
int  M11_Render_ToggleFullscreen(void);
int  M11_Render_GetPresentRect(int* outX, int* outY, int* outW, int* outH);
int  M11_Render_MapPointToFramebuffer(int windowX,
                                      int windowY,
                                      int windowW,
                                      int windowH,
                                      int contentW,
                                      int contentH,
                                      int scaleMode,
                                      int integerScaling,
                                      int displayAspectMode,
                                      int* outFbX,
                                      int* outFbY);
int  M11_Render_MapWindowToFramebuffer(int windowX,
                                       int windowY,
                                       int* outFbX,
                                       int* outFbY);
/* Dimensions of the current source/presentation target used by
 * M11_Render_MapWindowToFramebuffer. */
int  M11_Render_GetContentSize(int* outWidth, int* outHeight);
/* Dimensions of the actual uploaded image sampled by the renderer. These may
 * differ from the content target when nearest presentation resamples to the
 * drawable size before uploading. */
int  M11_Render_GetPresentedSize(int* outWidth, int* outHeight);
/* Current SDL logical window and physical renderer-output dimensions. The
 * latter differs on HiDPI displays and is useful to diagnose the final
 * presentation transform without changing the source framebuffer. */
int  M11_Render_GetWindowAndDrawableSize(int* outWindowWidth,
                                         int* outWindowHeight,
                                         int* outDrawableWidth,
                                         int* outDrawableHeight);
int  M11_Render_SetWindowMode(int windowModeIndex);
int  M11_Render_GetWindowMode(void);
int  M11_Render_SyncWindowModeFromWindow(void);
int  M11_Render_SetIntegerScaling(int enabled);
int  M11_Render_GetIntegerScaling(void);
int  M11_Render_SetScaleFilter(int filterIndex);
int  M11_Render_GetScaleFilter(void);
void M11_Render_SetV2PresentationActive(int active);
/* Modern target presentation is independent of V2.0 post-processing.
 * It keeps V2.1/V2.2 target resolution from being CPU-expanded to a HiDPI
 * drawable while leaving source palette correction owned by V2.0 only. */
void M11_Render_SetModernPresentationActive(int active);
int  M11_Render_SetVSync(int vsyncIndex);
int  M11_Render_GetVSync(void);
/* Host-wide presentation brightness.  It affects launcher and every game
 * after source pixels/palettes have been decoded, never the source data. */
int  M11_Render_SetGlobalBrightness(int percent);
int  M11_Render_GetGlobalBrightness(void);
/* Before M11_Render_Init, 0 selects AUTO with Modern DM1 HDR detection,
 * 1 forces software SDR and 2 keeps the ordinary SDL renderer by default. */
void M11_Render_SetBackendPreference(int backend);
void M11_Render_RaiseWindow(void);

/* Return the most recent RGBA presentation buffer written by one of the
 * Present* calls. The pointer is owned by the renderer and remains valid only
 * until the next present, resize, or shutdown. */
const unsigned char* M11_Render_GetPresentedRGBA(int* outWidth, int* outHeight);

/* Proves that the current renderer-owned RGBA buffer is the nearest-scaled
 * result of one indexed source page under a source-owned special palette.
 * Used by CSB's C001--C005 app-capture boundary after SDL presentation. */
int M11_Render_PresentedIndexedSpecialMatches(const unsigned char* indexed,
                                              int width,
                                              int height,
                                              int specialPalette);

/* As above, but validate the current presentation against the renderer's
 * Scale2x/EPX expansion of the indexed source page.  CSB V2.1 uses this
 * route for C001-C005, so treating it as a nearest-neighbour page would
 * reject a correct host frame after it has already been presented. */
int M11_Render_PresentedEpxIndexedSpecialMatches(const unsigned char* indexed,
                                                 int width,
                                                 int height,
                                                 int specialPalette);

/* Query which SDL major version the build is linked against (2 or 3). */
int  M11_Render_GetSdlMajorVersion(void);

/* DM1 V2.0 filter chain controls. All filters default off (V2.0
 * starts identical to V1). Palette interpolation uses the 4-bit
 * per-pixel brightness field to blend smoothly between canonical
 * palette levels. Strength values clamped [0,100]; gamma [80,260];
 * brightness/contrast [-50,50]. */
int  M11_Render_SetV2Filters(int crtEnabled,
                             int crtStrength,
                             int paletteEnabled,
                             int paletteGamma100,
                             int paletteBrightness,
                             int paletteContrast,
                             int paletteInterpEnabled,
                             int paletteInterpStrength,
                             int ditherEnabled,
                             int sharpenEnabled,
                             int sharpenStrength);
int  M11_Render_GetV2Filters(int* outCrtEnabled,
                             int* outCrtStrength,
                             int* outPaletteEnabled,
                             int* outPaletteGamma100,
                             int* outPaletteBrightness,
                             int* outPaletteContrast,
                             int* outPaletteInterpEnabled,
                             int* outPaletteInterpStrength,
                             int* outDitherEnabled,
                             int* outSharpenEnabled,
                             int* outSharpenStrength);

/* DM1 V2.0 visual extras.  All extras default off so V1 paths stay
 * bit-identical to the original. */

/* Phosphor persistence: CRT-style afterglow on bright pixels.  Decay
 * is the percent of previous-frame intensity that bleeds through
 * (0..100, default 60). */
int  M11_Render_SetPhosphor(int enabled, int decay);
int  M11_Render_GetPhosphor(int* outEnabled, int* outDecay);

/* Color preset: 0 = Original (identity), 1..6 = named LUTs.  See
 * color_presets_m11.h for the index map. */
int  M11_Render_SetColorPreset(int preset);
int  M11_Render_GetColorPreset(int* outPreset);

/* Pixel grid overlay: thin darkening lines at every scaled-pixel
 * boundary on the output texture.  Intensity is percent darken
 * (0..100, default 20).  Auto-disables when the upscale factor is
 * below 3x to keep the grid from swamping the image. */
int  M11_Render_SetPixelGrid(int enabled, int intensity);
int  M11_Render_GetPixelGrid(int* outEnabled, int* outIntensity);

/* Motion blur during active movement: previous-frame mix-in while the
 * game reports active movement.  Strength is percent of the previous
 * frame (0..100, default 30). */
int  M11_Render_SetMotionBlur(int enabled, int strength);
int  M11_Render_GetMotionBlur(int* outEnabled, int* outStrength);

/* Movement signal used by the motion-blur path.  Set non-zero on
 * frames where the party position or facing has changed; cleared
 * automatically after the next present. */
void M11_Render_SetMovementActive(int active);
int  M11_Render_GetMovementActive(void);

/* DM1 V2 Phase 5 smooth movement: set the camera interpolation offset
 * and interpolated facing direction for the current render frame.
 *
 * offsetX/offsetY: pixel-space sub-grid camera nudge (0 = no offset).
 *   In 320x200 logical space; applied as a presentation nudge only.
 *   Source-lock: DUNGEON.C:1371-1391 direction-step movement is
 *   discrete; DUNVIEW.C:8606-8612 draws from G0306/G0307/G0308 without
 *   offset — this function is purely a V2 presentation layer.
 *
 * facingDir: interpolated 8-way facing direction (0..7) used by
 *   m11_draw_viewport to shift creature animation frames during turns.
 *   Source-lock: GAMELOOP.C:90 redraws from G0308_i_PartyDirection;
 *   interpolation is V2-only, does not change creature AI timing.
 *
 * These fields are set by the camera controller tick (dm1_v2_camera_*)
 * in the V2 presentation lane, consumed by m11_draw_viewport in
 * m11_game_view.c to offset the view cone during interpolation.
 * V1 paths leave them zero. */
int  M11_Render_SetCameraOffset(int offsetX, int offsetY, int16_t facingDir);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_RENDER_SDL_M11_H */
