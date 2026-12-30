#include "render_sdl_m11.h"
#include "dm1_modern_lateral_layout.h"
#include "touch_click_zone_matrix_pc34_compat.h"

#include <SDL3/SDL.h>
#include "../src/engine/m11_dm1_hdr_display.h"
#include "../src/engine/m11_dm1_pq_gpu.h"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); ++failures; } } while (0)

static void check_rect(int windowW,
                       int windowH,
                       int scaleMode,
                       int integerScaling,
                       int aspectMode,
                       int expectedX,
                       int expectedY,
                       int expectedW,
                       int expectedH) {
    int x = -1;
    int y = -1;
    int w = -1;
    int h = -1;
    int rc = M11_Render_ComputePresentationRect(windowW,
                                                windowH,
                                                320,
                                                200,
                                                scaleMode,
                                                integerScaling,
                                                aspectMode,
                                                &x,
                                                &y,
                                                &w,
                                                &h);
    CHECK(rc == M11_RENDER_OK);
    CHECK(x == expectedX);
    CHECK(y == expectedY);
    CHECK(w == expectedW);
    CHECK(h == expectedH);
}

static int scaled_window_coord(int rectStart, int rectSize, int logical, int logicalSize) {
    return rectStart + ((logical * rectSize) + (rectSize / 2)) / logicalSize;
}

static void check_fill_window_mapping(void) {
    int x = -1;
    int y = -1;
    int w = -1;
    int h = -1;
    int fbX = -1;
    int fbY = -1;

    CHECK(M11_Render_ComputeFillWindowPresentationRect(1512, 982,
                                                        &x, &y, &w, &h) ==
          M11_RENDER_OK);
    CHECK(x == 0 && y == 0 && w == 1512 && h == 982);
    CHECK(M11_Render_MapPointToFillWindowFramebuffer(0, 0, 1512, 982,
                                                      1920, 1080,
                                                      &fbX, &fbY) == 1);
    CHECK(fbX == 0 && fbY == 0);
    CHECK(M11_Render_MapPointToFillWindowFramebuffer(1511, 981, 1512, 982,
                                                      1920, 1080,
                                                      &fbX, &fbY) == 1);
    CHECK(fbX == 1918 && fbY == 1078);
    CHECK(M11_Render_MapPointToFillWindowFramebuffer(-1, 0, 1512, 982,
                                                      1920, 1080,
                                                      &fbX, &fbY) == 0);
}

static void check_modern_ultrawide_policy(void)
{
    int aspect, scale, integer, x, y, w, h, fx, fy;
    M11_Render_ResolvePresentationPolicy(1, M11_DISPLAY_ASPECT_32_9,
        M11_SCALE_2X, 1, &aspect, &scale, &integer);
    CHECK(aspect == M11_DISPLAY_ASPECT_CONTENT);
    CHECK(scale == M11_SCALE_FIT && integer == 0);
    /* 4K and 32:9 desktop sizes, including a 2x logical window. */
    CHECK(M11_Render_ComputeDrawablePresentationRect(
        3840, 2160, 3840, 2160, 1280, 800, scale, integer, aspect,
        &x, &y, &w, &h) == M11_RENDER_OK);
    CHECK(x == 192 && y == 0 && w == 3456 && h == 2160);
    CHECK(M11_Render_ComputeDrawablePresentationRect(
        5120, 1440, 5120, 1440, 1280, 800, scale, integer, aspect,
        &x, &y, &w, &h) == M11_RENDER_OK);
    CHECK(x == 1408 && y == 0 && w == 2304 && h == 1440);
    CHECK(M11_Render_ComputeDrawablePresentationRect(
        7680, 2160, 7680, 2160, 1280, 800, scale, integer, aspect,
        &x, &y, &w, &h) == M11_RENDER_OK);
    CHECK(x == 2112 && y == 0 && w == 3456 && h == 2160);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
        2112, 0, 7680, 2160, 7680, 2160, 1280, 800,
        scale, integer, aspect, &fx, &fy) == 1);
    CHECK(fx == 0 && fy == 0);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
        5567, 2159, 7680, 2160, 7680, 2160, 1280, 800,
        scale, integer, aspect, &fx, &fy) == 1);
    CHECK(fx == 1279 && fy == 799);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
        2111, 0, 7680, 2160, 7680, 2160, 1280, 800,
        scale, integer, aspect, &fx, &fy) == 0);
    CHECK(M11_Render_ComputeDrawablePresentationRect(
        3840, 1080, 7680, 2160, 1280, 800, scale, integer, aspect,
        &x, &y, &w, &h) == M11_RENDER_OK);
    CHECK(x == 2112 && y == 0 && w == 3456 && h == 2160);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
        1056, 0, 3840, 1080, 7680, 2160, 1280, 800,
        scale, integer, aspect, &fx, &fy) == 1);
    CHECK(fx == 0 && fy == 0);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
        2783, 1079, 3840, 1080, 7680, 2160, 1280, 800,
        scale, integer, aspect, &fx, &fy) == 1);
    CHECK(fx == 1279 && fy == 799);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
        1055, 0, 3840, 1080, 7680, 2160, 1280, 800,
        scale, integer, aspect, &fx, &fy) == 0);
    /* 21:9 keeps the HUD proportions too. The side views fill the rest. */
    M11_Render_ResolvePresentationPolicy(1, M11_DISPLAY_ASPECT_21_9,
        M11_SCALE_2X, 1, &aspect, &scale, &integer);
    CHECK(aspect == M11_DISPLAY_ASPECT_CONTENT && scale == M11_SCALE_FIT && integer == 0);
    M11_Render_ResolvePresentationPolicy(0, M11_DISPLAY_ASPECT_21_9,
        M11_SCALE_2X, 1, &aspect, &scale, &integer);
    CHECK(aspect == M11_DISPLAY_ASPECT_21_9 && scale == M11_SCALE_2X && integer == 1);
    {
        Dm1LateralLayout side;
        /* A 32:9 drawable with 21:9 selected stops at 2520 pixels. */
        CHECK(dm1_modern_lateral_layout_ratio(3840, 1080, 1056, 0, 1728, 1080,
            712 * 6, 1200, 196 * 6, 516 * 6, 21, 9, &side));
        CHECK(fabsf(side.destination[0].x - 660.0f) < 1.0f);
        CHECK(fabsf(side.destination[1].x + side.destination[1].w - 3180.0f) < 1.0f);
        CHECK(!dm1_modern_lateral_layout_ratio(3840, 1080, 1056, 0, 1728, 1080,
            712 * 6, 1200, 196 * 6, 516 * 6, 33, 9, &side));
    }
    /* Original mode and other user selections retain their existing policy. */
    M11_Render_ResolvePresentationPolicy(0, M11_DISPLAY_ASPECT_32_9,
        M11_SCALE_2X, 1, &aspect, &scale, &integer);
    CHECK(aspect == M11_DISPLAY_ASPECT_32_9 && scale == M11_SCALE_2X && integer == 1);
    M11_Render_ResolvePresentationPolicy(1, M11_DISPLAY_ASPECT_16_9,
        M11_SCALE_FIT, 1, &aspect, &scale, &integer);
    CHECK(aspect == M11_DISPLAY_ASPECT_16_9 && scale == M11_SCALE_FIT && integer == 1);
}

static void check_rgba_canvas_ownership(void)
{
    static unsigned char large[800 * 500 * 4];
    unsigned char external[] = {200, 80, 31, 99};
    const unsigned char bright[] = {255, 120, 46, 99};
    const unsigned char dim[] = {100, 40, 15, 99};
    const unsigned char* last;
    unsigned char* canvas;
    int w, h;

    CHECK(!M11_Render_AcquireRGBA(1, 1));
    CHECK(M11_Render_Init(800, 500, M11_SCALE_FIT) == M11_RENDER_OK);
    if (!M11_Render_GetWindow()) return;
    CHECK(!M11_Render_AcquireRGBA(0, 1));
    CHECK(!M11_Render_AcquireRGBA(INT_MAX, 1));

    /* A smaller acquired buffer can replace the large canvas while SDL
     * reuses the same texture. Grow the CPU buffer for the next upload. */
    CHECK(M11_Render_PresentRGBA(large, 800, 500) == M11_RENDER_OK);
    canvas = M11_Render_AcquireRGBA(1, 1);
    CHECK(canvas != NULL);
    if (!canvas) goto done;
    memcpy(canvas, external, 4);
    CHECK(M11_Render_PresentRGBA(canvas, 1, 1) == M11_RENDER_OK);
    large[sizeof(large) - 1] = 123;
    CHECK(M11_Render_PresentRGBA(large, 800, 500) == M11_RENDER_OK);
    last = M11_Render_GetPresentedRGBA(&w, &h);
    CHECK(last && w == 800 && h == 500 && !memcmp(last, large, sizeof(large)));

    /* A caller-owned frame stays intact. A partially written frame never
     * becomes visible to screenshot readers, even on a failed resize. */
    CHECK(M11_Render_SetGlobalBrightness(150) == M11_RENDER_OK);
    CHECK(M11_Render_PresentRGBA(external, 1, 1) == M11_RENDER_OK);
    last = M11_Render_GetPresentedRGBA(&w, &h);
    CHECK(last && last != external && w == 1 && h == 1);
    CHECK(last && !memcmp(last, bright, 4) && external[0] == 200);
    canvas = M11_Render_AcquireRGBA(800, 500);
    CHECK(canvas && canvas != last);
    if (!canvas) goto done;
    memset(canvas, 34, sizeof(large));
    CHECK(M11_Render_PresentRGBA(canvas, 801, 500) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(last && last == M11_Render_GetPresentedRGBA(&w, &h) && !memcmp(last, bright, 4));
    CHECK(w == 1 && h == 1);
    CHECK(M11_Render_SetGlobalBrightness(100) == M11_RENDER_OK);
    CHECK(M11_Render_PresentRGBA(large, 800, 500) == M11_RENDER_OK);
    CHECK(M11_Render_PresentRGBA(canvas, 800, 500) == M11_RENDER_ERR_INVALID_ARG);

    /* A successful acquisition becomes the screenshot itself. Brightness
     * applies once to RGB, including on an immediate screenshot replay. */
    CHECK(M11_Render_SetGlobalBrightness(50) == M11_RENDER_OK);
    canvas = M11_Render_AcquireRGBA(1, 1);
    CHECK(canvas != NULL);
    if (!canvas) goto done;
    memcpy(canvas, external, 4);
    CHECK(M11_Render_PresentRGBA(canvas, 1, 1) == M11_RENDER_OK);
    last = M11_Render_GetPresentedRGBA(&w, &h);
    CHECK(last && last == canvas && w == 1 && h == 1 && !memcmp(last, dim, 4));
    CHECK(M11_Render_PresentRGBA(last, 2, 1) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_PresentRGBA(last, 1, 1) == M11_RENDER_OK);
    CHECK(last && !memcmp(last, dim, 4));

    CHECK(M11_Render_SetGlobalBrightness(100) == M11_RENDER_OK);
    M11_Render_DiscardPresentationTexture();
    canvas = M11_Render_AcquireRGBA(800, 500);
    CHECK(canvas && canvas != last);
    if (!canvas) goto done;
    memset(canvas, 75, sizeof(large));
    CHECK(M11_Render_PresentRGBA(canvas, 800, 500) == M11_RENDER_OK);
    CHECK(M11_Render_GetPresentedRGBA(&w, &h) == canvas && w == 800 && h == 500);
    CHECK(canvas[sizeof(large) - 1] == 75);
    CHECK(M11_Render_AcquireRGBA(800, 500) == last);
    M11_Render_SetModernPresentationActive(1);
    CHECK(M11_Render_PresentIndexed(M11_Render_GetFramebuffer(), 320, 200) == M11_RENDER_OK);
    CHECK(M11_Render_GetPresentedRGBA(&w, &h) && w == 320 && h == 200);
done:
    M11_Render_Shutdown();
    CHECK(!M11_Render_AcquireRGBA(1, 1));
}

static void check_modern_active_mapping(void)
{
    static unsigned char canvas[1280 * 800 * 4];
    int ww, wh, dw, dh, x, y, w, h, ax, ay, aw, ah, fx, fy;
    CHECK(M11_Render_Init(900, 650, M11_SCALE_FIT) == M11_RENDER_OK);
    if (!M11_Render_HasHostPresentationWindow() && !M11_Render_GetWindow()) return;
    CHECK(M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9) == M11_RENDER_OK);
    M11_Render_SetModernPresentationActive(1);
    M11_Render_SetDm1ModernCanvasFit(1);
    CHECK(M11_Render_PresentRGBA(canvas, 1280, 800) == M11_RENDER_OK);
    CHECK(M11_Render_GetWindowAndDrawableSize(&ww, &wh, &dw, &dh));
    CHECK(M11_Render_GetPresentRect(&x, &y, &w, &h) == M11_RENDER_OK);
    CHECK(M11_Render_ComputeActivePresentationRect(
        ww, wh, dw, dh, 1280, 800, &ax, &ay, &aw, &ah) == M11_RENDER_OK);
    CHECK(x == ax && y == ay && w == aw && h == ah);
    CHECK(M11_Render_GetDisplayAspectMode() == M11_DISPLAY_ASPECT_32_9);
    CHECK(M11_Render_MapWindowToFramebuffer(ww / 2, wh / 2, &fx, &fy));
    CHECK(fx >= 639 && fx <= 640 && fy >= 399 && fy <= 400);
    M11_Render_SetModernPresentationActive(0);
    M11_Render_SetDm1ModernCanvasFit(0);
    CHECK(M11_Render_GetDisplayAspectMode() == M11_DISPLAY_ASPECT_32_9);
    M11_Render_Shutdown();
}

static void check_ultrawide_startup_progress_fit(void) {
    int x = -1, y = -1, w = -1, h = -1;
    /* The intro (480x270) and modern scan (1920x1080) both have a 16:9
     * source aspect. Their progress bars must not double in width at 32:9. */
    CHECK(M11_Render_ComputeDrawablePresentationRect(
        3840, 1080, 3840, 1080, 480, 270,
        M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT,
        &x, &y, &w, &h) == M11_RENDER_OK);
    CHECK(x == 960 && y == 0 && w == 1920 && h == 1080);
    CHECK(M11_Render_ComputeDrawablePresentationRect(
        3840, 1080, 3840, 1080, 1920, 1080,
        M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT,
        &x, &y, &w, &h) == M11_RENDER_OK);
    CHECK(x == 960 && y == 0 && w == 1920 && h == 1080);
}

static void check_modern_high_resolution_mapping(void)
{
    static const struct { int width, height, x, canvasWidth; } cases[] = {
        {3840, 2160, 192, 3456},
        {3840, 1080, 1056, 1728},
        {5120, 1440, 1408, 2304},
        {7680, 2160, 2112, 3456}
    };
    int aspect, scale, integer;
    M11_Render_ResolvePresentationPolicy(1, M11_DISPLAY_ASPECT_32_9,
        M11_SCALE_FIT, 0, &aspect, &scale, &integer);
    CHECK(aspect == M11_DISPLAY_ASPECT_CONTENT && scale == M11_SCALE_FIT && !integer);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        int x, y, w, h, fx, fy;
        int sw = cases[i].width, sh = cases[i].height;
        CHECK(M11_Render_ComputeDrawablePresentationRect(sw, sh, sw, sh,
            1280, 800, scale, integer, aspect, &x, &y, &w, &h) == M11_RENDER_OK);
        CHECK(x == cases[i].x && y == 0 && w == cases[i].canvasWidth && h == sh);
        CHECK(M11_Render_MapPointToFramebuffer(sw / 2, sh / 2, sw, sh,
            1280, 800, scale, integer, aspect, &fx, &fy));
        CHECK(fx == 640 && fy == 400);
        CHECK(!M11_Render_MapPointToFramebuffer(x - 1, sh / 2, sw, sh,
            1280, 800, scale, integer, aspect, &fx, &fy));
    }
}

static void check_wide_window_limits(void)
{
    /* Avoid resizing a real desktop window in the test. */
    if (M11_Render_Init(640, 400, M11_SCALE_FIT) != M11_RENDER_OK) return;
    const char *driver = SDL_GetCurrentVideoDriver();
    if (driver && strcmp(driver, "dummy") == 0) {
        CHECK(M11_Render_SetWindowSize(7680, 2160) == M11_RENDER_OK);
        CHECK(M11_Render_SetWindowSize(M11_MAX_WINDOW_WIDTH + 1, 2160) == M11_RENDER_ERR_INVALID_ARG);
        CHECK(M11_Render_SetWindowSize(7680, M11_MAX_WINDOW_HEIGHT + 1) == M11_RENDER_ERR_INVALID_ARG);
    }
    M11_Render_Shutdown();
}

static void check_intermediate_modern_lateral(void)
{
#if SDL_VERSION_ATLEAST(3, 0, 0)
    static uint8_t sides[712*200*4],center[1280*800*4];
    SDL_Surface *surface=NULL;
    if(M11_Render_Init(2560,1080,M11_SCALE_FIT)!=M11_RENDER_OK)return;
    const char *driver=SDL_GetCurrentVideoDriver();
    if(!driver || (strcmp(driver,"dummy") && strcmp(driver,"offscreen")))goto done;
    for(int y=0;y<200;y++)for(int x=0;x<712;x++){
        uint8_t *p=sides+(y*712+x)*4;
        p[0]=(uint8_t)(x/3);p[1]=40;p[2]=80;p[3]=255;
    }
    for(size_t i=0;i<sizeof(center);i+=4){
        center[i]=12;center[i+1]=13;center[i+2]=14;center[i+3]=255;
    }
    CHECK(M11_Render_SetDisplayAspectMode(M11_DISPLAY_ASPECT_32_9)==M11_RENDER_OK);
    M11_Render_SetDm1ModernCanvasFit(1);
    CHECK(M11_Render_Dm1LateralRequested());
    CHECK(M11_Render_QueueDm1LateralRGBA(sides,712,200,196,320,1));
    CHECK(M11_Render_PresentRGBA(center,1280,800)==M11_RENDER_OK);
    surface=SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL);
    CHECK(surface!=NULL);
    if(surface){
        static const int samples[][2]={{0,39},{415,65},{416,12},{2143,12},{2144,172},{2559,197}};
        for(unsigned i=0;i<sizeof(samples)/sizeof(samples[0]);i++){
            uint8_t r=0,g=0,b=0,a=0;
            CHECK(SDL_ReadSurfacePixel(surface,samples[i][0],540,&r,&g,&b,&a));
            CHECK(abs((int)r-samples[i][1])<=2 && a==255);
            if(samples[i][1]==12)CHECK(g==13 && b==14);
            else CHECK(g==40 && b==80);
        }
        SDL_DestroySurface(surface);
    }
    /* The GPU may complete after a native window resize. A stale
     * source crop must never expose unverified columns, even when
     * the queued texture revision matches the preceding upload. */
    M11_Dm1LateralTarget checked={2560,1080,416,0,1728,1080};
    CHECK(M11_Render_QueueDm1LateralForTarget(sides,712,200,196,320,1,&checked));
    if(!strcmp(driver,"dummy")){
        CHECK(M11_Render_HandleResize(2880,1080)==M11_RENDER_OK);
    }else{
        CHECK(SDL_SetWindowSize(M11_Render_GetWindow(),2880,1080));
        CHECK(SDL_SyncWindow(M11_Render_GetWindow()));
        SDL_PumpEvents();
    }
    int ww,wh,dw,dh;
    CHECK(M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh) && dw==2880 && dh==1080);
    CHECK(M11_Render_PresentRGBA(center,1280,800)==M11_RENDER_OK);
    surface=SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL);
    CHECK(surface!=NULL);
    if(surface){
        uint8_t r=0,g=0,b=0,a=0;
        CHECK(SDL_ReadSurfacePixel(surface,20,540,&r,&g,&b,&a));
        CHECK(r==0 && g==0 && b==0);
        CHECK(SDL_ReadSurfacePixel(surface,1440,540,&r,&g,&b,&a));
        CHECK(r==12 && g==13 && b==14);
        SDL_DestroySurface(surface);
    }
    checked.dw=2880;checked.x=576;
    CHECK(M11_Render_QueueDm1LateralForTarget(sides,712,200,196,320,1,&checked));
    CHECK(M11_Render_PresentRGBA(center,1280,800)==M11_RENDER_OK);
    surface=SDL_RenderReadPixels(M11_Render_GetRenderer(),NULL);
    CHECK(surface!=NULL);
    if(surface){
        uint8_t r=0,g=0,b=0,a=0;
        CHECK(SDL_ReadSurfacePixel(surface,20,540,&r,&g,&b,&a));
        CHECK(g==40 && b==80 && a==255);
        SDL_DestroySurface(surface);
    }
done:
    M11_Render_SetDm1ModernCanvasFit(0);
    M11_Render_Shutdown();
#endif
}

static void check_map_edges(int windowW,
                            int windowH,
                            int scaleMode,
                            int integerScaling,
                            int aspectMode) {
    int rectX = -1;
    int rectY = -1;
    int rectW = -1;
    int rectH = -1;
    int fbX = -1;
    int fbY = -1;

    CHECK(M11_Render_ComputePresentationRect(windowW,
                                             windowH,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             scaleMode,
                                             integerScaling,
                                             aspectMode,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_OK);
    CHECK(rectW >= M11_FB_WIDTH);
    CHECK(rectH >= M11_FB_HEIGHT);

    CHECK(M11_Render_MapPointToFramebuffer(rectX,
                                           rectY,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           scaleMode,
                                           integerScaling,
                                           aspectMode,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 0);
    CHECK(fbY == 0);

    CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW - 1,
                                           rectY + rectH - 1,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           scaleMode,
                                           integerScaling,
                                           aspectMode,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == M11_FB_WIDTH - 1);
    CHECK(fbY == M11_FB_HEIGHT - 1);

    if (rectX > 0) {
        CHECK(M11_Render_MapPointToFramebuffer(rectX - 1,
                                               rectY + rectH / 2,
                                               windowW,
                                               windowH,
                                               M11_FB_WIDTH,
                                               M11_FB_HEIGHT,
                                               scaleMode,
                                               integerScaling,
                                               aspectMode,
                                               &fbX,
                                               &fbY) == 0);
    }
    if (rectY > 0) {
        CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW / 2,
                                               rectY - 1,
                                               windowW,
                                               windowH,
                                               M11_FB_WIDTH,
                                               M11_FB_HEIGHT,
                                               scaleMode,
                                               integerScaling,
                                               aspectMode,
                                               &fbX,
                                               &fbY) == 0);
    }
    if (rectX + rectW < windowW) {
        CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW,
                                               rectY + rectH / 2,
                                               windowW,
                                               windowH,
                                               M11_FB_WIDTH,
                                               M11_FB_HEIGHT,
                                               scaleMode,
                                               integerScaling,
                                               aspectMode,
                                               &fbX,
                                               &fbY) == 0);
    }
    if (rectY + rectH < windowH) {
        CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW / 2,
                                               rectY + rectH,
                                               windowW,
                                               windowH,
                                               M11_FB_WIDTH,
                                               M11_FB_HEIGHT,
                                               scaleMode,
                                               integerScaling,
                                               aspectMode,
                                               &fbX,
                                               &fbY) == 0);
    }
}

static void check_scaled_dm1_command(int logicalX,
                                     int logicalY,
                                     int expectedCommand,
                                     int expectedZone) {
    int rectX = -1;
    int rectY = -1;
    int rectW = -1;
    int rectH = -1;
    int windowX;
    int windowY;
    int fbX = -1;
    int fbY = -1;
    TouchClickZonePc34Compat hit;
    int rc;

    rc = M11_Render_ComputePresentationRect(3600,
                                            2092,
                                            M11_FB_WIDTH,
                                            M11_FB_HEIGHT,
                                            M11_SCALE_FIT,
                                            0,
                                            M11_DISPLAY_ASPECT_CONTENT,
                                            &rectX,
                                            &rectY,
                                            &rectW,
                                            &rectH);
    CHECK(rc == M11_RENDER_OK);

    windowX = scaled_window_coord(rectX, rectW, logicalX, M11_FB_WIDTH);
    windowY = scaled_window_coord(rectY, rectH, logicalY, M11_FB_HEIGHT);

    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY,
                                           3600,
                                           2092,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == logicalX);
    CHECK(fbY == logicalY);

    /* Source route: ReDMCSB COMMAND.C G0448 movement arrow table. */
    CHECK(TOUCHCLICK_Compat_HitTestWithButton(
        fbX,
        fbY,
        TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
        &hit) == 1);
    CHECK(hit.commandId == (unsigned int)expectedCommand);
    CHECK(hit.zoneIndex == (unsigned int)expectedZone);
    CHECK(hit.coordMode == TOUCH_CLICK_COORD_SCREEN_RELATIVE_PC34_COMPAT);
}

static void check_scaled_letterbox_rejection(void) {
    int fbX = -1;
    int fbY = -1;

    CHECK(M11_Render_MapPointToFramebuffer(30,
                                           100,
                                           3600,
                                           2092,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
}

static void check_integer_scaled_content_input_gate(void) {
    int rectX = -1;
    int rectY = -1;
    int rectW = -1;
    int rectH = -1;
    int cellW = -1;
    int cellH = -1;
    int windowX = -1;
    int windowY = -1;
    int fbX = -1;
    int fbY = -1;
    TouchClickZonePc34Compat hit;

    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             1,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_OK);
    CHECK(rectX == 160);
    CHECK(rectY == 40);
    CHECK(rectW == 1600);
    CHECK(rectH == 1000);
    CHECK((rectW % M11_FB_WIDTH) == 0);
    CHECK((rectH % M11_FB_HEIGHT) == 0);
    cellW = rectW / M11_FB_WIDTH;
    cellH = rectH / M11_FB_HEIGHT;
    CHECK(cellW == 5);
    CHECK(cellH == 5);

    windowX = scaled_window_coord(rectX, rectW, 264, M11_FB_WIDTH);
    windowY = scaled_window_coord(rectY, rectH, 126, M11_FB_HEIGHT);
    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 264);
    CHECK(fbY == 126);
    /* Source route: ReDMCSB COMMAND.C G0448 movement arrow table. */
    CHECK(TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                              fbY,
                                              TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                              &hit) == 1);
    CHECK(hit.commandId == 3u);
    CHECK(hit.zoneIndex == 70u);

    /* Integer scaling must give every physical pixel in a source cell the
     * same source coordinate before the ReDMCSB COMMAND.C G0448 hit-test.
     * This catches off-by-one regressions at movement-arrow boundaries. */
    windowX = rectX + (263 * cellW);
    windowY = rectY + (125 * cellH);
    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 263);
    CHECK(fbY == 125);
    CHECK(TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                              fbY,
                                              TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                              &hit) == 1);
    CHECK(hit.commandId == 3u);
    CHECK(hit.zoneIndex == 70u);

    CHECK(M11_Render_MapPointToFramebuffer(windowX + cellW - 1,
                                           windowY + cellH - 1,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 263);
    CHECK(fbY == 125);

    CHECK(M11_Render_MapPointToFramebuffer(windowX - cellW,
                                           windowY,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 262);
    CHECK(fbY == 125);
    CHECK((TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                               fbY,
                                               TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                               &hit) == 0) ||
          hit.zoneIndex != 70u);

    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY - cellH,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 263);
    CHECK(fbY == 124);
    CHECK((TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                               fbY,
                                               TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                               &hit) == 0) ||
          hit.zoneIndex != 70u);

    windowX = rectX + (289 * cellW);
    windowY = rectY + (145 * cellH);
    CHECK(M11_Render_MapPointToFramebuffer(windowX + cellW - 1,
                                           windowY + cellH - 1,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 289);
    CHECK(fbY == 145);
    CHECK(TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                              fbY,
                                              TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                              &hit) == 1);
    CHECK(hit.commandId == 3u);
    CHECK(hit.zoneIndex == 70u);

    CHECK(M11_Render_MapPointToFramebuffer(windowX + cellW,
                                           windowY,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 290);
    CHECK(fbY == 145);
    CHECK((TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                               fbY,
                                               TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                               &hit) == 0) ||
          hit.zoneIndex != 70u);

    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY + cellH,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 289);
    CHECK(fbY == 146);
    CHECK((TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                               fbY,
                                               TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                               &hit) == 0) ||
          hit.zoneIndex != 70u);

    windowX = scaled_window_coord(rectX, rectW, 319, M11_FB_WIDTH);
    windowY = scaled_window_coord(rectY, rectH, 199, M11_FB_HEIGHT);
    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 319);
    CHECK(fbY == 199);

    CHECK(M11_Render_MapPointToFramebuffer(rectX - 1,
                                           rectY + rectH / 2,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW,
                                           rectY + rectH / 2,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW / 2,
                                           rectY - 1,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW / 2,
                                           rectY + rectH,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
}

/* Forward declare: see below for the helper that round-trips a single
 * movement-arrow click through any window-sized M11_SCALE_FIT + integer
 * scaling + content-aspect presentation path. */
static void check_integer_scaled_movement_arrow(int windowW,
                                                int windowH,
                                                int expectedRectX,
                                                int expectedRectY,
                                                int expectedRectW,
                                                int expectedRectH,
                                                int sourceX,
                                                int sourceY,
                                                int expectedCommand,
                                                int expectedZone);

static void check_integer_scaled_movement_arrows_at_resolution(int windowW,
                                                              int windowH,
                                                              int expectedRectX,
                                                              int expectedRectY,
                                                              int expectedRectW,
                                                              int expectedRectH,
                                                              const char* surfaceName) {
    int rectX = -1;
    int rectY = -1;
    int rectW = -1;
    int rectH = -1;
    int fbX = -1;
    int fbY = -1;
    int windowX;
    int windowY;

    /* The integer-scaling branch in M11_Render_ComputePresentationRect only
     * fires when (contentW * ratioH) == (contentH * ratioW); for
     * M11_DISPLAY_ASPECT_CONTENT with the 320x200 framebuffer, ratioW=320
     * and ratioH=200, so the predicate holds (320*200 == 200*320).  Lock
     * that the integer-scaled rect we expect is exactly what the function
     * returns, so a future regression that swaps to a fractional fit would
     * show up as a CHECK failure here instead of silently changing the
     * input-mapping surface. */
    CHECK(M11_Render_ComputePresentationRect(windowW,
                                             windowH,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             1,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_OK);
    CHECK(rectX == expectedRectX);
    CHECK(rectY == expectedRectY);
    CHECK(rectW == expectedRectW);
    CHECK(rectH == expectedRectH);

    printf("integer_scaled_movement_arrow_surface=%s window=%dx%d rect=(%d,%d,%d,%d)\n",
           surfaceName, windowW, windowH, rectX, rectY, rectW, rectH);

    /* Lock all six ReDMCSB COMMAND.C G0448 movement arrows at this
     * resolution so a future regression that hard-codes one arrow (or
     * accidentally maps the right column to the turn_right zone) cannot
     * pass while the other five silently drift.  Each click is forwarded
     * through the same scaled-window-coord helper used by the existing
     * scaled DM1 command path so the round-trip math stays consistent
     * with check_integer_scaled_content_input_gate above. */
    check_integer_scaled_movement_arrow(windowW,
                                        windowH,
                                        rectX,
                                        rectY,
                                        rectW,
                                        rectH,
                                        248,
                                        135,
                                        1,
                                        70u - 2u); /* turn_left -> C068 */
    check_integer_scaled_movement_arrow(windowW,
                                        windowH,
                                        rectX,
                                        rectY,
                                        rectW,
                                        rectH,
                                        276,
                                        135,
                                        3,
                                        70u); /* forward -> C070 */
    check_integer_scaled_movement_arrow(windowW,
                                        windowH,
                                        rectX,
                                        rectY,
                                        rectW,
                                        rectH,
                                        305,
                                        135,
                                        2,
                                        70u - 1u); /* turn_right -> C069 */
    check_integer_scaled_movement_arrow(windowW,
                                        windowH,
                                        rectX,
                                        rectY,
                                        rectW,
                                        rectH,
                                        248,
                                        157,
                                        6,
                                        70u + 3u); /* left -> C073 */
    check_integer_scaled_movement_arrow(windowW,
                                        windowH,
                                        rectX,
                                        rectY,
                                        rectW,
                                        rectH,
                                        276,
                                        157,
                                        5,
                                        70u + 2u); /* backward -> C072 */
    check_integer_scaled_movement_arrow(windowW,
                                        windowH,
                                        rectX,
                                        rectY,
                                        rectW,
                                        rectH,
                                        305,
                                        157,
                                        4,
                                        70u + 1u); /* right -> C071 */

    /* Letterbox edges must still be rejected at the integer-scaled rect,
     * even when the source framebuffer content (320x200) does not fill
     * the window.  Use the same one-pixel-off-the-edge sample points the
     * existing check_map_edges uses for the 4_3 integer-scaled path. */
    CHECK(M11_Render_MapPointToFramebuffer(rectX - 1,
                                           rectY + rectH / 2,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW,
                                           rectY + rectH / 2,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW / 2,
                                           rectY - 1,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(M11_Render_MapPointToFramebuffer(rectX + rectW / 2,
                                           rectY + rectH,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);

    /* Source corner samples still hit the bottom-right source cell so a
     * regression in the integer-scaled branch cannot silently flip the
     * last visible cell into an out-of-bounds coordinate. */
    windowX = scaled_window_coord(rectX, rectW, M11_FB_WIDTH - 1, M11_FB_WIDTH);
    windowY = scaled_window_coord(rectY, rectH, M11_FB_HEIGHT - 1, M11_FB_HEIGHT);
    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == M11_FB_WIDTH - 1);
    CHECK(fbY == M11_FB_HEIGHT - 1);
}

static void check_integer_scaled_movement_arrow(int windowW,
                                                int windowH,
                                                int expectedRectX,
                                                int expectedRectY,
                                                int expectedRectW,
                                                int expectedRectH,
                                                int sourceX,
                                                int sourceY,
                                                int expectedCommand,
                                                int expectedZone) {
    int rectX = -1;
    int rectY = -1;
    int rectW = -1;
    int rectH = -1;
    int windowX;
    int windowY;
    int fbX = -1;
    int fbY = -1;
    TouchClickZonePc34Compat hit;

    /* Verify the helper is fed the actual integer-scaled rect for this
     * surface, so the source-to-window mapping below uses the same rect
     * a real M11_Render_MapPointToFramebuffer call would observe. */
    CHECK(M11_Render_ComputePresentationRect(windowW,
                                             windowH,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             1,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_OK);
    CHECK(rectX == expectedRectX);
    CHECK(rectY == expectedRectY);
    CHECK(rectW == expectedRectW);
    CHECK(rectH == expectedRectH);

    windowX = scaled_window_coord(rectX, rectW, sourceX, M11_FB_WIDTH);
    windowY = scaled_window_coord(rectY, rectH, sourceY, M11_FB_HEIGHT);

    CHECK(M11_Render_MapPointToFramebuffer(windowX,
                                           windowY,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == sourceX);
    CHECK(fbY == sourceY);

    /* Source route: ReDMCSB COMMAND.C G0448 movement arrow table. */
    CHECK(TOUCHCLICK_Compat_HitTestWithButton(fbX,
                                              fbY,
                                              TOUCH_CLICK_BUTTON_LEFT_PC34_COMPAT,
                                              &hit) == 1);
    CHECK(hit.commandId == (unsigned int)expectedCommand);
    CHECK(hit.zoneIndex == (unsigned int)expectedZone);
    CHECK(hit.coordMode == TOUCH_CLICK_COORD_SCREEN_RELATIVE_PC34_COMPAT);
}

static void check_macbook_retina_drawable_rect_regression(void) {
    int logicalX = -1;
    int logicalY = -1;
    int logicalW = -1;
    int logicalH = -1;
    int drawableX = -1;
    int drawableY = -1;
    int drawableW = -1;
    int drawableH = -1;
    int fbX = -1;
    int fbY = -1;

    /* Regression for the MacBook "tiny view" report: SDL3 mouse events
     * are in logical window coordinates, but SDL_RenderTexture's dest rect
     * is in drawable pixels. A 1512x982 point MacBook window typically has
     * a 3024x1964 render output; presenting with the logical rect would
     * fill only the center quarter of the drawable. */
    CHECK(M11_Render_ComputePresentationRect(1512,
                                             982,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &logicalX,
                                             &logicalY,
                                             &logicalW,
                                             &logicalH) == M11_RENDER_OK);
    CHECK(M11_Render_ComputePresentationRect(3024,
                                             1964,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &drawableX,
                                             &drawableY,
                                             &drawableW,
                                             &drawableH) == M11_RENDER_OK);
    CHECK(logicalX == 0);
    CHECK(logicalY == 18);
    CHECK(logicalW == 1512);
    CHECK(logicalH == 945);
    CHECK(drawableX == 0);
    CHECK(drawableY == 37);
    CHECK(drawableW == 3024);
    CHECK(drawableH == 1890);
    CHECK(drawableW == logicalW * 2);
    CHECK(drawableH == logicalH * 2);
    CHECK(drawableW > 2900);

    CHECK(M11_Render_MapPointToFramebuffer(1511,
                                           981,
                                           1512,
                                           982,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(M11_Render_MapPointToFramebuffer(756,
                                           491,
                                           1512,
                                           982,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 160);
    CHECK(fbY == 100);
}

static int logical_coord_for_drawable_edge(int drawableEdge,
                                           int windowExtent,
                                           int drawableExtent) {
    return (int)(((long long)drawableEdge * windowExtent +
                  drawableExtent - 1) / drawableExtent);
}

static int logical_coord_before_drawable_edge(int drawableEdgeExclusive,
                                              int windowExtent,
                                              int drawableExtent) {
    return (int)(((long long)drawableEdgeExclusive * windowExtent - 1) /
                 drawableExtent);
}

static void check_drawable_input_mapping(int drawableW,
                                        int drawableH,
                                        int scaleMode,
                                        int integerScaling,
                                        const char* label) {
    const int windowW = 1512;
    const int windowH = 982;
    int rectX = -1, rectY = -1, rectW = -1, rectH = -1;
    int fbX = -1, fbY = -1;
    int left, top, right, bottom;
    int centerX, centerY;

    CHECK(M11_Render_ComputeDrawablePresentationRect(
              windowW, windowH, drawableW, drawableH, 320, 200,
              scaleMode, integerScaling, M11_DISPLAY_ASPECT_CONTENT,
              &rectX, &rectY, &rectW, &rectH) == M11_RENDER_OK);
    if (rectW <= 0 || rectH <= 0) return;
    left = logical_coord_for_drawable_edge(rectX, windowW, drawableW);
    top = logical_coord_for_drawable_edge(rectY, windowH, drawableH);
    right = logical_coord_before_drawable_edge(rectX + rectW,
                                               windowW, drawableW);
    bottom = logical_coord_before_drawable_edge(rectY + rectH,
                                                windowH, drawableH);
    centerX = logical_coord_for_drawable_edge(rectX + rectW / 2,
                                              windowW, drawableW);
    centerY = logical_coord_for_drawable_edge(rectY + rectH / 2,
                                              windowH, drawableH);

    CHECK(M11_Render_MapPointToDrawableFramebuffer(
              left, top, windowW, windowH, drawableW, drawableH,
              320, 200, scaleMode, integerScaling,
              M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 1);
    CHECK(fbX >= 0 && fbX <= 2);
    CHECK(fbY >= 0 && fbY <= 2);

    CHECK(M11_Render_MapPointToDrawableFramebuffer(
              centerX, centerY, windowW, windowH, drawableW, drawableH,
              320, 200, scaleMode, integerScaling,
              M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 1);
    CHECK(fbX >= 158 && fbX <= 161);
    CHECK(fbY >= 98 && fbY <= 101);

    CHECK(M11_Render_MapPointToDrawableFramebuffer(
              right, bottom, windowW, windowH, drawableW, drawableH,
              320, 200, scaleMode, integerScaling,
              M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 1);
    CHECK(fbX >= 317 && fbX <= 319);
    CHECK(fbY >= 197 && fbY <= 199);

    /* Fixed-scale rectangles and FIT rectangles both keep their bars
     * noninteractive after converting logical input into drawable pixels. */
    if (left > 0) {
        CHECK(M11_Render_MapPointToDrawableFramebuffer(
                  left - 1, centerY, windowW, windowH, drawableW, drawableH,
                  320, 200, scaleMode, integerScaling,
                  M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 0);
    }
    if (right + 1 < windowW) {
        CHECK(M11_Render_MapPointToDrawableFramebuffer(
                  right + 1, centerY, windowW, windowH, drawableW, drawableH,
                  320, 200, scaleMode, integerScaling,
                  M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 0);
    }
    if (top > 0) {
        CHECK(M11_Render_MapPointToDrawableFramebuffer(
                  centerX, top - 1, windowW, windowH, drawableW, drawableH,
                  320, 200, scaleMode, integerScaling,
                  M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 0);
    }
    if (bottom + 1 < windowH) {
        CHECK(M11_Render_MapPointToDrawableFramebuffer(
                  centerX, bottom + 1, windowW, windowH, drawableW, drawableH,
                  320, 200, scaleMode, integerScaling,
                  M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 0);
    }
    printf("PASS drawable input mapping: %s (scale=%d integer=%d drawable=%dx%d)\n",
           label, scaleMode, integerScaling, drawableW, drawableH);
}

static void check_retina_fixed_scale_input_mapping(void) {
    int scale;
    /* Retina 2x in both axes, then an independent 2x/1.5x density ratio. */
    for (scale = M11_SCALE_1X; scale <= M11_SCALE_4X; ++scale) {
        check_drawable_input_mapping(3024, 1964, scale, 0,
                                     "retina 2x fixed scale");
        check_drawable_input_mapping(3024, 1964, scale, 1,
                                     "retina 2x fixed integer scale");
        check_drawable_input_mapping(3024, 1473, scale, 0,
                                     "independent X/Y density fixed scale");
        check_drawable_input_mapping(3024, 1473, scale, 1,
                                     "independent X/Y fixed integer scale");
    }
    check_drawable_input_mapping(3024, 1964, M11_SCALE_FIT, 0,
                                 "retina 2x FIT smooth");
    check_drawable_input_mapping(3024, 1964, M11_SCALE_FIT, 1,
                                 "retina 2x FIT integer");
    check_drawable_input_mapping(3024, 1473, M11_SCALE_FIT, 0,
                                 "independent X/Y density FIT");
    check_drawable_input_mapping(3024, 1964, M11_SCALE_STRETCH, 0,
                                 "retina 2x legacy stretch/FIT");
}

static void check_resize_before_event_mapping(void) {
    /* Inject a native-size snapshot that changed before SDL delivers its
     * resize event. This same resolver is used by the production refresh; a
     * stale cache pair rejects the edge click as outside its old presentation. */
    const int liveWindowW = 1512;
    const int liveWindowH = 982;
    const int liveDrawableW = 3024;
    const int liveDrawableH = 1964;
    const int staleWindowW = 1000;
    const int staleWindowH = 700;
    const int staleDrawableW = 2000;
    const int staleDrawableH = 1400;
    int rectX = -1, rectY = -1, rectW = -1, rectH = -1;
    int fbX = -1, fbY = -1;
    int resolvedWindowW = -1, resolvedWindowH = -1;
    int resolvedDrawableW = -1, resolvedDrawableH = -1;
    int clickX;
    int clickY;

    CHECK(M11_Render_ResolveSdl3LiveDimensions(
              liveWindowW, liveWindowH, liveDrawableW, liveDrawableH,
              &resolvedWindowW, &resolvedWindowH,
              &resolvedDrawableW, &resolvedDrawableH) == M11_RENDER_OK);
    CHECK(resolvedWindowW == liveWindowW && resolvedWindowH == liveWindowH);
    CHECK(resolvedDrawableW == liveDrawableW &&
          resolvedDrawableH == liveDrawableH);
    CHECK(M11_Render_ResolveSdl3LiveDimensions(
              liveWindowW, liveWindowH, 0, liveDrawableH,
              &resolvedWindowW, &resolvedWindowH,
              &resolvedDrawableW, &resolvedDrawableH) ==
          M11_RENDER_ERR_INVALID_ARG);
    CHECK(resolvedWindowW == liveWindowW && resolvedWindowH == liveWindowH);
    CHECK(resolvedDrawableW == liveDrawableW &&
          resolvedDrawableH == liveDrawableH);
    CHECK(M11_Render_ComputeDrawablePresentationRect(
              resolvedWindowW, resolvedWindowH,
              resolvedDrawableW, resolvedDrawableH,
              320, 200, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT,
              &rectX, &rectY, &rectW, &rectH) == M11_RENDER_OK);
    if (rectW <= 0 || rectH <= 0) return;
    clickX = logical_coord_before_drawable_edge(rectX + rectW,
                                                resolvedWindowW, resolvedDrawableW);
    clickY = logical_coord_before_drawable_edge(rectY + rectH,
                                                resolvedWindowH, resolvedDrawableH);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
              clickX, clickY, resolvedWindowW, resolvedWindowH,
              resolvedDrawableW, resolvedDrawableH, 320, 200, M11_SCALE_FIT, 0,
              M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 1);
    CHECK(fbX >= 317 && fbX <= 319);
    CHECK(fbY >= 197 && fbY <= 199);
    CHECK(M11_Render_MapPointToDrawableFramebuffer(
              clickX, clickY, staleWindowW, staleWindowH,
              staleDrawableW, staleDrawableH, 320, 200, M11_SCALE_FIT, 0,
              M11_DISPLAY_ASPECT_CONTENT, &fbX, &fbY) == 0);
    printf("PASS resize-before-event injected live-dimension mapping\n");
}

#if SDL_VERSION_ATLEAST(3, 2, 0)
static int check_native_resize_snapshot(SDL_Window* window,
                                        int requestW,
                                        int requestH,
                                        const char* label) {
    int cacheW = M11_Render_GetWindowWidth();
    int cacheH = M11_Render_GetWindowHeight();
    int liveW = 0, liveH = 0, drawableW = 0, drawableH = 0;
    int rectX = -1, rectY = -1, rectW = -1, rectH = -1;
    int expectedX = -1, expectedY = -1, expectedW = -1, expectedH = -1;
    int fbX = -1, fbY = -1;
    int clickX, clickY;
    int contentW = 0, contentH = 0;

    if (!SDL_SetWindowSize(window, requestW, requestH) ||
        !SDL_SyncWindow(window) ||
        !SDL_GetWindowSize(window, &liveW, &liveH) ||
        !SDL_GetRenderOutputSize(M11_Render_GetRenderer(),
                                 &drawableW, &drawableH) ||
        liveW <= 0 || liveH <= 0 || drawableW <= 0 || drawableH <= 0) {
        fprintf(stderr, "SKIP native resize probe %s: SDL size change/query failed: %s\n",
                label, SDL_GetError());
        return 0;
    }
    if ((liveW == cacheW && liveH == cacheH) ||
        M11_Render_GetWindowWidth() != liveW ||
        M11_Render_GetWindowHeight() != liveH) {
        fprintf(stderr, "SKIP native resize probe %s: native size did not change "
                        "independently of cached size (%dx%d -> %dx%d)\n",
                label, cacheW, cacheH, liveW, liveH);
        return 0;
    }
    CHECK(M11_Render_GetContentSize(&contentW, &contentH) == 1);
    CHECK(M11_Render_ComputeDrawablePresentationRect(
              liveW, liveH, drawableW, drawableH, contentW, contentH,
              M11_Render_GetScaleMode(), M11_Render_GetIntegerScaling(),
              M11_Render_GetDisplayAspectMode(),
              &expectedX, &expectedY, &expectedW, &expectedH) == M11_RENDER_OK);
    CHECK(M11_Render_GetPresentRect(&rectX, &rectY, &rectW, &rectH) ==
          M11_RENDER_OK);
    CHECK(rectX == expectedX && rectY == expectedY &&
          rectW == expectedW && rectH == expectedH);

    clickX = (int)(((int64_t)(rectX + rectW / 2) * liveW) / drawableW);
    clickY = (int)(((int64_t)(rectY + rectH / 2) * liveH) / drawableH);
    CHECK(M11_Render_MapWindowToFramebuffer(clickX, clickY, &fbX, &fbY) == 1);
    CHECK(fbX >= contentW / 2 - 2 && fbX <= contentW / 2 + 2);
    CHECK(fbY >= contentH / 2 - 2 && fbY <= contentH / 2 + 2);
    printf("PASS native resize before event: %s before=%dx%d live=%dx%d "
           "drawable=%dx%d rect=%d,%d %dx%d\n",
           label, cacheW, cacheH, liveW, liveH, drawableW, drawableH,
           rectX, rectY, rectW, rectH);
    return 1;
}

static void check_native_resize_before_event_optin(void) {
    const char* enabled = getenv("FIRESTAFF_M11_NATIVE_RESIZE_PROBE");
    SDL_Window* m11Window;
    SDL_Window* target = NULL;
    SDL_Window** windows;
    int count = 0;
    int i;
    int baseW = 0, baseH = 0;
    int pass = 1;

    if (!enabled || strcmp(enabled, "1") != 0) return;
    if (M11_Render_Init(900, 650, M11_SCALE_FIT) != M11_RENDER_OK) {
        fprintf(stderr, "SKIP native resize probe: M11_Render_Init failed\n");
        return;
    }
    if (!M11_Render_HasHostPresentationWindow()) {
        printf("SKIP native resize probe: SDL has no host presentation window\n");
        M11_Render_Shutdown();
        return;
    }
    m11Window = M11_Render_GetWindow();
    windows = SDL_GetWindows(&count);
    if (!windows) {
        fprintf(stderr, "SKIP native resize probe: SDL_GetWindows failed: %s\n",
                SDL_GetError());
        M11_Render_Shutdown();
        return;
    }
    for (i = 0; i < count; ++i) {
        const SDL_WindowID id = SDL_GetWindowID(windows[i]);
        if (id == SDL_GetWindowID(m11Window) &&
            SDL_GetWindowFromID(id) == windows[i]) {
            target = windows[i];
            break;
        }
    }
    SDL_free(windows);
    if (!target) {
        fprintf(stderr, "SKIP native resize probe: could not resolve M11 SDL window ID\n");
        M11_Render_Shutdown();
        return;
    }
    if ((SDL_GetWindowFlags(target) & SDL_WINDOW_MAXIMIZED) != 0) {
        if (!SDL_RestoreWindow(target) || !SDL_SyncWindow(target)) {
            fprintf(stderr, "SKIP native resize probe: could not restore window: %s\n",
                    SDL_GetError());
            M11_Render_Shutdown();
            return;
        }
    }
    if (!SDL_GetWindowSize(target, &baseW, &baseH) || baseW <= 0 || baseH <= 0) {
        fprintf(stderr, "SKIP native resize probe: invalid restored window size\n");
        M11_Render_Shutdown();
        return;
    }

    /* Do not pump events or call M11_Render_HandleResize between these
     * native changes and production queries; this is the resize-before-event
     * condition that previously split render and pointer dimensions. */
    if (!check_native_resize_snapshot(target, baseW + 160, baseH + 120, "grow")) {
        pass = 0;
    } else {
        int liveW = 0, liveH = 0;
        SDL_GetWindowSize(target, &liveW, &liveH);
        if (!check_native_resize_snapshot(target,
                                         liveW > 480 ? liveW - 120 : liveW + 120,
                                         liveH > 380 ? liveH - 100 : liveH + 100,
                                         "shrink")) {
            pass = 0;
        }
    }
    if (!pass) ++failures;
    M11_Render_Shutdown();
}
#else
static void check_native_resize_before_event_optin(void) {
    if (getenv("FIRESTAFF_M11_NATIVE_RESIZE_PROBE")) {
        printf("SKIP native resize probe: SDL 3.2+ window enumeration is required\n");
    }
}
#endif

static void check_sdl3_pixel_size_event_keeps_logical_mouse_space(void) {
    int windowW = -1;
    int windowH = -1;
    int renderW = -1;
    int renderH = -1;
    int fbX = -1;
    int fbY = -1;

    /* SDL3 sends mouse clicks in logical window coordinates, while
     * SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED reports the high-DPI drawable.
     * ReDMCSB entrance hit-tests must see the logical 1512x982 space;
     * otherwise a real MacBook click is mapped against 3024x1964 and can
     * miss every source door button. */
    CHECK(M11_Render_ResolveSdl3ResizeEvent(3024,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_OK);
    CHECK(windowW == 1512);
    CHECK(windowH == 982);
    CHECK(renderW == 3024);
    CHECK(renderH == 1964);
    CHECK(M11_Render_MapPointToFramebuffer(756,
                                           491,
                                           windowW,
                                           windowH,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 1);
    CHECK(fbX == 160);
    CHECK(fbY == 100);

    CHECK(M11_Render_ResolveSdl3ResizeEvent(1280,
                                            800,
                                            960,
                                            540,
                                            1920,
                                            1080,
                                            &windowW,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_OK);
    CHECK(windowW == 1280);
    CHECK(windowH == 800);
    CHECK(renderW == 1280);
    CHECK(renderH == 800);
}

static void check_sdl3_stale_pixel_resize_event_preserves_live_retina_pair(void) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_Event event;
    int beforeWindowW = 0, beforeWindowH = 0;
    int beforeDrawableW = 0, beforeDrawableH = 0;
    int resizedWindowW = 0, resizedWindowH = 0;
    int resizedDrawableW = 0, resizedDrawableH = 0;
    int afterWindowW = 0, afterWindowH = 0;
    int afterDrawableW = 0, afterDrawableH = 0;
    int rectX = -1, rectY = -1, rectW = -1, rectH = -1;
    int expectedX = -1, expectedY = -1, expectedW = -1, expectedH = -1;
    SDL_Window *window = NULL;
    int live = 0;

    if (M11_Render_Init(900, 650, M11_SCALE_FIT) != M11_RENDER_OK) {
        fprintf(stderr, "SKIP SDL3 resize-event probe: renderer init failed\n");
        return;
    }
    live = M11_Render_HasHostPresentationWindow();
    window = M11_Render_GetWindow();
    CHECK(M11_Render_GetWindowAndDrawableSize(
              &beforeWindowW, &beforeWindowH,
              &beforeDrawableW, &beforeDrawableH) == 1);
    if (!live) {
        int headlessWindowW = 0, headlessWindowH = 0;
        int headlessDrawableW = 0, headlessDrawableH = 0;
        CHECK(beforeWindowW == 900);
        CHECK(beforeWindowH == 650);
        CHECK(M11_Render_HandleResize(900, 650) == M11_RENDER_OK);
        CHECK(M11_Render_GetWindowAndDrawableSize(
                  &headlessWindowW, &headlessWindowH,
                  &headlessDrawableW, &headlessDrawableH) == 1);
        CHECK(headlessWindowW == 900);
        CHECK(headlessWindowH == 650);
        CHECK(headlessDrawableW == 900);
        CHECK(headlessDrawableH == 650);
        printf("PASS SDL3 dummy resize retains explicit 900x650 test surface\n");
        M11_Render_Shutdown();
        return;
    }

#if SDL_VERSION_ATLEAST(3, 2, 0)
    /* Recreate the native-resize race: the window changes size, then an old
     * pixel notification arrives after SDL already exposes the new pair. */
    CHECK(SDL_RestoreWindow(window));
    CHECK(SDL_SetWindowSize(window, 900, 650));
    CHECK(SDL_SyncWindow(window));
    CHECK(SDL_GetWindowSize(window, &resizedWindowW, &resizedWindowH));
    CHECK(SDL_GetRenderOutputSize(M11_Render_GetRenderer(),
                                  &resizedDrawableW, &resizedDrawableH));
    CHECK(resizedWindowW > 0 && resizedWindowH > 0);
    CHECK(resizedDrawableW > 0 && resizedDrawableH > 0);

    /* Drain native resize notifications first so the injected pixel event is
     * the stale event under test, not another queued current-size event. */
    M11_Render_PumpEvents();
#else
    resizedWindowW = beforeWindowW;
    resizedWindowH = beforeWindowH;
    resizedDrawableW = beforeDrawableW;
    resizedDrawableH = beforeDrawableH;
#endif

    /* Deliver a stale pixel-size notification. The queued event must not
     * replace SDL's current logical window/drawable pair. */
    SDL_zero(event);
    event.type = SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED;
    event.window.windowID = SDL_GetWindowID(window);
    event.window.data1 = beforeDrawableW;
    event.window.data2 = beforeDrawableH;
    CHECK(SDL_PushEvent(&event));
    M11_Render_PumpEvents();
    CHECK(M11_Render_GetWindowAndDrawableSize(
              &afterWindowW, &afterWindowH,
              &afterDrawableW, &afterDrawableH) == 1);
    CHECK(afterWindowW == resizedWindowW);
    CHECK(afterWindowH == resizedWindowH);
    CHECK(afterDrawableW == resizedDrawableW);
    CHECK(afterDrawableH == resizedDrawableH);
    CHECK(M11_Render_GetPresentRect(&rectX, &rectY, &rectW, &rectH) == M11_RENDER_OK);
    CHECK(M11_Render_ComputeDrawablePresentationRect(
              afterWindowW, afterWindowH, afterDrawableW, afterDrawableH,
              320, 200, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT,
              &expectedX, &expectedY, &expectedW, &expectedH) == M11_RENDER_OK);
    CHECK(rectX == expectedX);
    CHECK(rectY == expectedY);
    CHECK(rectW == expectedW);
    CHECK(rectH == expectedH);
    printf("PASS SDL3 stale pixel resize preserves current pair %dx%d -> %dx%d\n",
           afterWindowW, afterWindowH, afterDrawableW, afterDrawableH);
    M11_Render_Shutdown();
#endif
}

static void check_sdl3_window_close_request_quits_renderer(void) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_Event event;
    SDL_Window* window;
    int initResult = M11_Render_Init(320, 200, M11_SCALE_FIT);
    CHECK(initResult == M11_RENDER_OK);
    if (initResult != M11_RENDER_OK) {
        return;
    }
    window = M11_Render_GetWindow();
    CHECK(window != NULL);
    if (!window) {
        M11_Render_Shutdown();
        return;
    }
    SDL_FlushEvent(SDL_EVENT_WINDOW_CLOSE_REQUESTED);
    SDL_zero(event);
    event.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED;
    event.window.windowID = SDL_GetWindowID(window);
    CHECK(SDL_PushEvent(&event));
    CHECK(M11_Render_PumpEvents() == 1);
    puts("PASS SDL3 window-close request quits the renderer");
    M11_Render_Shutdown();
#endif
}

static void check_sdl3_close_request_after_poll_uses_queue_drain(void) {
#if SDL_VERSION_ATLEAST(3, 0, 0)
    SDL_Event pending;
    SDL_Window* window;
    int initResult = M11_Render_Init(320, 200, M11_SCALE_FIT);
    CHECK(initResult == M11_RENDER_OK);
    if (initResult != M11_RENDER_OK) {
        return;
    }
    window = M11_Render_GetWindow();
    CHECK(window != NULL);
    if (!window) {
        M11_Render_Shutdown();
        return;
    }

    SDL_FlushEvent(SDL_EVENT_QUIT);
    SDL_FlushEvent(SDL_EVENT_KEY_DOWN);
    SDL_FlushEvent(SDL_EVENT_WINDOW_CLOSE_REQUESTED);
    CHECK(SDL_setenv_unsafe("FIRESTAFF_AUTOTEST", "1", 1) == 0);
    CHECK(SDL_setenv_unsafe("FIRESTAFF_AUTOTEST_CLOSE_AFTER_POLL", "1", 1) == 0);
    /* The renderer injects the close request only after SDL_PollEvent has
     * returned empty. M11_Render_PumpEvents must then consume it through the
     * SDL_PeepEvents fallback and leave no close request queued. */
    CHECK(M11_Render_PumpEvents() == 1);
    CHECK(SDL_PeepEvents(&pending, 1, SDL_PEEKEVENT,
                         SDL_EVENT_WINDOW_CLOSE_REQUESTED,
                         SDL_EVENT_WINDOW_CLOSE_REQUESTED) == 0);
    CHECK(SDL_setenv_unsafe("FIRESTAFF_AUTOTEST_CLOSE_AFTER_POLL", "0", 1) == 0);
    puts("PASS SDL3 window-close request queued after poll is drained");
    M11_Render_Shutdown();
#endif
}

static void check_ultrawide_indexed_targets(void) {
    static const int sizes[][2] = {{3840, 1080}, {5120, 1440}, {7680, 2160}};
    static const unsigned char frame[M11_FB_BYTES] = {0};
    int w = 0, h = 0;
    if (M11_Render_InitWithWindowMode(640, 400, M11_SCALE_FIT,
                                      M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK) {
        puts("SKIP ultrawide targets: no SDL presentation driver");
        return;
    }
    /* Nearest maps to the drawable for this small window. Exercise the
     * target guards without requiring an 8K texture in headless CI. */
    CHECK(M11_Render_SetScaleFilter(M11_SCALE_FILTER_NEAREST) == M11_RENDER_OK);
    M11_Render_SetModernPresentationActive(0);
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i) {
        const int tw = sizes[i][0], th = sizes[i][1];
        CHECK(M11_Render_PresentIndexedToResolution(frame, 320, 200, tw, th)
              == M11_RENDER_OK);
        CHECK(M11_Render_GetContentSize(&w, &h) && w == tw && h == th);
        CHECK(M11_Render_PresentIndexedToResolutionWithSpecialPalette(
                  frame, 320, 200, tw, th, 0) == M11_RENDER_OK);
        CHECK(M11_Render_GetContentSize(&w, &h) && w == tw && h == th);
    }
    CHECK(M11_Render_PresentIndexedToResolution(frame, 320, 200, 8192, 2049)
          == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_PresentIndexedToResolutionWithSpecialPalette(
              frame, 320, 200, 8193, 1080, 0) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_PresentIndexedToResolution(frame, 320, 200, 7680, 0)
          == M11_RENDER_ERR_INVALID_ARG);
    M11_Render_Shutdown();
}

static void check_renderer_bootstrap_honors_requested_windowed_geometry(void) {
    int initResult = M11_Render_InitWithWindowMode(
        1200, 800, M11_SCALE_FIT, M11_WINDOW_MODE_WINDOWED);
    int windowW = 0;
    int windowH = 0;
    int drawableW = 0;
    int drawableH = 0;

    if (initResult != M11_RENDER_OK) {
        puts("SKIP renderer window-mode bootstrap: no SDL presentation driver");
        return;
    }

    CHECK(M11_Render_GetWindowMode() == M11_WINDOW_MODE_WINDOWED);
    CHECK(M11_Render_GetWindowAndDrawableSize(
              &windowW, &windowH, &drawableW, &drawableH) == 1);
    if (SDL_GetCurrentVideoDriver() &&
        strcmp(SDL_GetCurrentVideoDriver(), "dummy") == 0) {
        CHECK(windowW == 1200);
        CHECK(windowH == 800);
    }
    CHECK(M11_Render_SetWindowMode(M11_WINDOW_MODE_MAXIMIZED) == M11_RENDER_OK);
    CHECK(M11_Render_GetWindowMode() == M11_WINDOW_MODE_MAXIMIZED);
    CHECK(M11_Render_SetWindowMode(M11_WINDOW_MODE_WINDOWED) == M11_RENDER_OK);
    CHECK(M11_Render_GetWindowMode() == M11_WINDOW_MODE_WINDOWED);
    puts("PASS renderer starts windowed at the requested geometry and applies saved modes explicitly");
    M11_Render_Shutdown();
}

static void check_arg_validation_invariants(void) {
    int rectX = -1;
    int rectY = -1;
    int rectW = -1;
    int rectH = -1;
    int windowW = -1;
    int windowH = -1;
    int renderW = -1;
    int renderH = -1;

    /* Guard 1: a zero/negative content size is a hard validation
     * failure for M11_Render_ComputePresentationRect. SDL3 callers
     * fed with an uninitialised content rect (e.g. the V2 modern-
     * asset path before any modern bitmap declares its canvas size)
     * would otherwise compute fitW = (windowW * contentH) / contentW
     * and divide by zero. Source-lock: src/engine/render_sdl_m11.c
     * M11_Render_ComputePresentationRect INVALID_ARG branch for
     * contentW <= 0 || contentH <= 0 (return at the top of the
     * function body, before x/y/w/h are touched). */
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             0,
                                             200,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             320,
                                             0,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             -1,
                                             -1,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);

    /* Guard 2: an unknown scale mode and an unknown display-aspect
     * mode are both hard validation failures. Source-lock:
     * m11_validate_scale + m11_validate_display_aspect in
     * src/engine/render_sdl_m11.c (the second guard at the top of
     * M11_Render_ComputePresentationRect). */
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_STRETCH + 1,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             -7,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_21_9 + 1,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             0,
                                             -1,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);

    /* Guard 3: when the resolver rejects input via the content/scale/
     * aspect guards, the four out slots must remain at their caller-
     * supplied sentinel values (locked here to -1, mirroring the
     * sentinel wiring used throughout the other subtests). The
     * contentW <= 0 path returns before x/y/w/h are populated, so
     * the sentinel value must survive.  The invalid-scale and
     * invalid-aspect paths also return before the out-write block,
     * preserving the caller's sentinel.  A regression that wrote to
     * the out slots before the validation block would silently
     * corrupt the caller-side "did this resolve change anything?"
     * reasoning that the M11 launch handler relies on, so the
     * sentinel preservation is locked down here.  Source-lock: the
     * two early-return INVALID_ARG paths in M11_Render_ComputePresentationRect
     * which both sit above the `if (outX) *outX = x;` write block. */
    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             0,
                                             200,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(rectX == -1);
    CHECK(rectY == -1);
    CHECK(rectW == -1);
    CHECK(rectH == -1);

    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_STRETCH + 1,
                                             0,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(rectX == -1);
    CHECK(rectY == -1);
    CHECK(rectW == -1);
    CHECK(rectH == -1);

    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             0,
                                             M11_DISPLAY_ASPECT_21_9 + 1,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(rectX == -1);
    CHECK(rectY == -1);
    CHECK(rectW == -1);
    CHECK(rectH == -1);

    /* Guard 4: the NULL-pointer rule applies to all four out slots
     * of M11_Render_ResolveSdl3ResizeEvent. SDL3 fires
     * SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED both for legitimate user
     * resizes and during fullscreen transitions where the cached
     * liveRenderW/H is stale; a refactor that flattened the resize
     * resolver into M11_Render_ComputePresentationRect without
     * preserving the explicit NULL out-pointer check would crash on
     * the macOS fullscreen toggle path. Source-lock: the explicit
     * `!outWindowW || !outWindowH || !outRenderW || !outRenderH`
     * guard at the top of M11_Render_ResolveSdl3ResizeEvent in
     * src/engine/render_sdl_m11.c. */
    CHECK(M11_Render_ResolveSdl3ResizeEvent(3024,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            NULL,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ResolveSdl3ResizeEvent(3024,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            NULL,
                                            &renderW,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ResolveSdl3ResizeEvent(3024,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            &windowH,
                                            NULL,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ResolveSdl3ResizeEvent(3024,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            &windowH,
                                            &renderW,
                                            NULL) == M11_RENDER_ERR_INVALID_ARG);

    /* Guard 5: non-positive event dimensions in M11_Render_ResolveSdl3ResizeEvent
     * are also a hard validation failure. A zero or negative
     * SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED pair is documented as
     * "window not yet realised" by SDL3; the resolver must surface
     * INVALID_ARG so the caller can fall back to the cached window
     * size rather than propagating (0,0) into the presentation rect.
     * Source-lock: the `eventW <= 0 || eventH <= 0` guard at the
     * top of M11_Render_ResolveSdl3ResizeEvent. */
    CHECK(M11_Render_ResolveSdl3ResizeEvent(0,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ResolveSdl3ResizeEvent(3024,
                                            0,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(M11_Render_ResolveSdl3ResizeEvent(-1,
                                            -1,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);

    /* Guard 6: when M11_Render_ResolveSdl3ResizeEvent rejects input,
     * the four out slots must remain at their caller-supplied sentinel
     * values (locked here to -1). A regression where the resolver
     * zeroed or partially populated the out slots on the error path
     * would silently break the caller-side "did this resolve change
     * anything?" reasoning that the M11 launch handler relies on.
     * Source-lock: M11_Render_ResolveSdl3ResizeEvent returns the
     * INVALID_ARG code BEFORE any *outX = ... assignment executes,
     * so the caller's sentinel must survive both the NULL out-pointer
     * and the non-positive event-dimension guards. */
    CHECK(M11_Render_ResolveSdl3ResizeEvent(3024,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            NULL,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(windowW == -1);
    CHECK(windowH == -1);
    CHECK(renderW == -1);
    CHECK(renderH == -1);

    CHECK(M11_Render_ResolveSdl3ResizeEvent(0,
                                            1964,
                                            1512,
                                            982,
                                            3024,
                                            1964,
                                            &windowW,
                                            &windowH,
                                            &renderW,
                                            &renderH) == M11_RENDER_ERR_INVALID_ARG);
    CHECK(windowW == -1);
    CHECK(windowH == -1);
    CHECK(renderW == -1);
    CHECK(renderH == -1);
}

static void check_map_point_rejection_invariants(void) {
    int fbX = -123;
    int fbY = -456;
    int rectX = -1;
    int rectY = -1;
    int rectW = -1;
    int rectH = -1;

    /* M11_Render_MapPointToFramebuffer is the public M11 input-scale
     * boundary used before ReDMCSB COMMAND.C F0358/F0359 style hit-tests
     * see a 320x200 source coordinate.  Its reject paths must be pure
     * failures: return 0 and leave the caller's output slots untouched so
     * stale click coordinates cannot leak into a later command dispatch. */
    CHECK(M11_Render_MapPointToFramebuffer(100,
                                           100,
                                           1920,
                                           1080,
                                           0,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(fbX == -123);
    CHECK(fbY == -456);

    CHECK(M11_Render_MapPointToFramebuffer(100,
                                           100,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           -1,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(fbX == -123);
    CHECK(fbY == -456);

    CHECK(M11_Render_MapPointToFramebuffer(100,
                                           100,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_STRETCH + 1,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(fbX == -123);
    CHECK(fbY == -456);

    CHECK(M11_Render_MapPointToFramebuffer(100,
                                           100,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_21_9 + 1,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(fbX == -123);
    CHECK(fbY == -456);

    CHECK(M11_Render_MapPointToFramebuffer(100,
                                           100,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           NULL,
                                           &fbY) == 0);
    CHECK(fbY == -456);
    CHECK(M11_Render_MapPointToFramebuffer(100,
                                           100,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           0,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           NULL) == 0);
    CHECK(fbX == -123);

    CHECK(M11_Render_ComputePresentationRect(1920,
                                             1080,
                                             M11_FB_WIDTH,
                                             M11_FB_HEIGHT,
                                             M11_SCALE_FIT,
                                             1,
                                             M11_DISPLAY_ASPECT_CONTENT,
                                             &rectX,
                                             &rectY,
                                             &rectW,
                                             &rectH) == M11_RENDER_OK);
    CHECK(rectX == 160);
    CHECK(rectY == 40);
    CHECK(rectW == 1600);
    CHECK(rectH == 1000);
    CHECK(M11_Render_MapPointToFramebuffer(rectX - 1,
                                           rectY + rectH / 2,
                                           1920,
                                           1080,
                                           M11_FB_WIDTH,
                                           M11_FB_HEIGHT,
                                           M11_SCALE_FIT,
                                           1,
                                           M11_DISPLAY_ASPECT_CONTENT,
                                           &fbX,
                                           &fbY) == 0);
    CHECK(fbX == -123);
    CHECK(fbY == -456);
}

static void check_dm1_hdr_display(void)
{
    static const SDL_PixelFormat formats[]={SDL_PIXELFORMAT_RGBA32,SDL_PIXELFORMAT_RGBA64_FLOAT,
                                            SDL_PIXELFORMAT_UNKNOWN};
    SDL_PropertiesID props=SDL_CreateProperties(),window=SDL_CreateProperties();
    CHECK(props && window);
    if (!props || !window) {
        SDL_DestroyProperties(props);
        SDL_DestroyProperties(window);
        return;
    }
    CHECK(m11_hdr_request(0,NULL,NULL,window)==M11_HDR_OFF);
    CHECK(m11_hdr_request(0,"pq",NULL,window)==M11_HDR_PQ);
    CHECK(m11_hdr_request(0,"1",NULL,window)==M11_HDR_LINEAR);
    CHECK(m11_hdr_request(1,"pq",NULL,window)==M11_HDR_OFF);
    CHECK(m11_hdr_request(1,"1",NULL,window)==M11_HDR_OFF);
    CHECK(!m11_hdr_native_fp16(props));
    CHECK(SDL_SetPointerProperty(props,SDL_PROP_RENDERER_TEXTURE_FORMATS_POINTER,(void *)formats));
    CHECK(m11_hdr_native_fp16(props));
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT,1));
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,1));
    CHECK(!m11_hdr_linear_range(props));
    CHECK(SDL_SetNumberProperty(props,SDL_PROP_RENDERER_OUTPUT_COLORSPACE_NUMBER,SDL_COLORSPACE_SRGB_LINEAR));
    CHECK(!m11_hdr_keep_renderer(window,props,M11_HDR_LINEAR));
    CHECK(SDL_SetStringProperty(props,SDL_PROP_RENDERER_NAME_STRING,"vulkan"));
    CHECK(!m11_hdr_keep_renderer(window,props,M11_HDR_LINEAR));
    const char *drivers[]={"direct3d11","direct3d12","metal"};
    for (int i=0;i<3;i++) {
        CHECK(SDL_SetStringProperty(props,SDL_PROP_RENDERER_NAME_STRING,drivers[i]));
        CHECK(m11_hdr_keep_renderer(window,props,M11_HDR_LINEAR));
        CHECK(!m11_hdr_keep_renderer(window,props,M11_HDR_AUTO));
    }
    CHECK(SDL_SetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,true));
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,4));
    CHECK(m11_hdr_request(0,NULL,NULL,window)==M11_HDR_OFF);
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT,NAN));
    CHECK(m11_hdr_request(0,NULL,NULL,window)==M11_HDR_OFF);
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT,1));
    CHECK(m11_hdr_request(0,NULL,NULL,window)==M11_HDR_AUTO);
    CHECK(m11_hdr_request(0,"0",NULL,window)==M11_HDR_OFF);
    CHECK(m11_hdr_request(0,"invalid",NULL,window)==M11_HDR_OFF);
    CHECK(m11_hdr_request(0,"1",NULL,window)==M11_HDR_LINEAR);
    CHECK(m11_hdr_request(0,"pq",NULL,window)==M11_HDR_PQ);
    CHECK(m11_hdr_request(0,NULL,"software",window)==M11_HDR_OFF);
    CHECK(m11_hdr_request(1,NULL,NULL,window)==M11_HDR_OFF);
    CHECK(m11_hdr_request(2,NULL,NULL,window)==M11_HDR_OFF);
    CHECK(m11_hdr_request(2,"pq",NULL,window)==M11_HDR_PQ);
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,1));
    CHECK(m11_hdr_request(0,NULL,NULL,window)==M11_HDR_OFF);
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,INFINITY));
    CHECK(m11_hdr_request(0,NULL,NULL,window)==M11_HDR_OFF);
    CHECK(SDL_ClearProperty(window,SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT));
    CHECK(SDL_SetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,false));
#if SDL_VERSION_ATLEAST(3, 4, 0)
    /* The GPU path gets live HDR state from the window. Its associated
     * renderer intentionally keeps an SDR backbuffer for menus. */
    CHECK(!m11_pq_headroom(window));
    CHECK(SDL_SetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,true));
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,4));
    CHECK(!m11_pq_headroom(window));
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_SDR_WHITE_LEVEL_FLOAT,2.5f));
    CHECK(m11_pq_headroom(window)==4);
#ifdef SDL_PLATFORM_WINDOWS
    CHECK(m11_pq_white(window)==200);
#else
    CHECK(m11_pq_white(window)==203);
#endif
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,1000));
    CHECK(fabsf(m11_pq_headroom(window)*m11_pq_white(window)-10000)<0.01f);
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,INFINITY));
    CHECK(!m11_pq_headroom(window));
    CHECK(SDL_SetFloatProperty(window,SDL_PROP_WINDOW_HDR_HEADROOM_FLOAT,4));
    CHECK(SDL_SetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,false));
    CHECK(!m11_pq_headroom(window));
#endif
    /* Launch on SDR, then move to HDR. Neither property alone is enough. */
    CHECK(m11_hdr_linear_range(props)==1 && !m11_hdr_headroom(window,props));
    CHECK(SDL_SetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,true));
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,2.5f));
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT,4));
    CHECK(!m11_hdr_headroom(window,props));
    CHECK(SDL_SetBooleanProperty(props,SDL_PROP_RENDERER_HDR_ENABLED_BOOLEAN,true));
    CHECK(m11_hdr_headroom(window,props)==4);
    for (int i=0;i<3;i++) {
        CHECK(SDL_SetStringProperty(props,SDL_PROP_RENDERER_NAME_STRING,drivers[i]));
        CHECK(m11_hdr_keep_renderer(window,props,M11_HDR_AUTO));
    }
    CHECK(SDL_SetStringProperty(props,SDL_PROP_RENDERER_NAME_STRING,"vulkan"));
    CHECK(!m11_hdr_keep_renderer(window,props,M11_HDR_AUTO));
    CHECK(m11_hdr_keep_renderer(window,props,M11_HDR_PQ));
    CHECK(SDL_SetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,false));
    CHECK(!m11_hdr_headroom(window,props));
    CHECK(SDL_SetBooleanProperty(window,SDL_PROP_WINDOW_HDR_ENABLED_BOOLEAN,true));
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT,1));
    CHECK(!m11_hdr_headroom(window,props));
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT,INFINITY));
    CHECK(!m11_hdr_linear_range(props) && !m11_hdr_headroom(window,props));
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_HDR_HEADROOM_FLOAT,4));
    CHECK(m11_hdr_headroom(window,props)==4);
    CHECK(SDL_SetFloatProperty(props,SDL_PROP_RENDERER_SDR_WHITE_POINT_FLOAT,NAN));
    CHECK(!m11_hdr_linear_range(props) && !m11_hdr_headroom(window,props));
    CHECK(!m11_hdr_keep_renderer(window,props,M11_HDR_LINEAR));
    SDL_DestroyProperties(window);
    SDL_DestroyProperties(props);

    static uint8_t canvas[1280*800*4],owners[224*136];
    static uint16_t half[1280*800*4];
    static float scene[896*544*3];
    /* Use separate owners for the scene, indexed art and a door overlay.
     * Check both corners of the viewport and an exact scene/HUD boundary. */
    memset(canvas,255,sizeof(canvas));
    memset(owners,1,sizeof(owners));
    owners[1]=0;
    owners[2]=2;
    canvas[1]=128;
    scene[0]=4;
    scene[1]=2;
    scene[2]=1;
    scene[(896*544-1)*3]=4;
    CHECK(!m11_hdr_encode(canvas,owners,scene,NAN,4,100,half));
    CHECK(!m11_hdr_encode(canvas,owners,scene,1,1,100,half));
    CHECK(m11_hdr_encode(canvas,owners,scene,1,4,100,half));
    float pixel[4]={0};
    CHECK(SDL_ConvertPixelsAndColorspace(1,1,
        SDL_PIXELFORMAT_RGBA64_FLOAT,SDL_COLORSPACE_SRGB_LINEAR,0,half,8,
        SDL_PIXELFORMAT_RGBA128_FLOAT,SDL_COLORSPACE_SRGB_LINEAR,0,pixel,16));
    CHECK(pixel[0]==1.0f && fabsf(pixel[1]-0.21586f)<0.001f && pixel[3]==1.0f);
    const uint16_t *top=half+132*1280*4;
    const uint16_t *bottom=half+(675*1280+895)*4;
    /* A peak of four maps to 2.5, 1.25, 0.625 in binary16. */
    CHECK(top[0]==0x4100 && top[1]==0x3d00 && top[2]==0x3900 && top[3]==0x3c00);
    CHECK(top[-4*1280]==0x3c00 && !top[3*4] && top[4*4]==0x3c00 && top[8*4]==0x3c00);
    CHECK(bottom[0]==0x4100 && bottom[4]==0x3c00 && bottom[1280*4]==0x3c00);
    CHECK(m11_hdr_encode(canvas,NULL,scene,2,4,50,half));
    CHECK(top[0]==0x4100 && !top[4*4] && half[0]<0x3c00 && half[3]==0x3c00);

    CHECK(!M11_Render_Dm1HDRAvailable());
    CHECK(!M11_Render_QueueDm1HDR(canvas,4,owners,scene,1));
    M11_Render_SetBackendPreference(1);
    CHECK(M11_Render_Init(640,400,M11_SCALE_FIT)==M11_RENDER_OK);
    M11_Render_SetDm1ModernCanvasFit(1);
    CHECK(!M11_Render_Dm1HDRAvailable());
    CHECK(!M11_Render_QueueDm1HDR(canvas,4,owners,scene,1));
    CHECK(M11_Render_PresentRGBA(canvas,1280,800)==M11_RENDER_OK);
    int w,h;
    const unsigned char *shot=M11_Render_GetPresentedRGBA(&w,&h);
    CHECK(shot && w==1280 && h==800 && !memcmp(shot,canvas,sizeof(canvas)));
    M11_Render_Shutdown();
    M11_Render_SetBackendPreference(0);
}

static void check_dm1_hdr_side_display(void)
{
    /* The CPU fallback starts top-down. GL and the side texture store
     * the bottom row first. Distinct corner colours pin both axes. */
    float rgb[3*2*3]={4,2,1, 0,0,0, 0,1,0, 0,0,1, 0,0,0, 1,0,0};
    uint16_t half[3*2*4];
    Dm1ModernHdrPlane plane={half,6,3,2,4,50,0};
    CHECK(m11_hdr_lateral_encode(&plane,rgb,2));
    CHECK(!half[0] && !half[1] && half[2]==0x3c00 && half[3]==0x3c00);
    CHECK(half[8]==0x3c00 && !half[9] && !half[10]);
    CHECK(half[12]==0x4100 && half[13]==0x3d00 && half[14]==0x3900);
    CHECK(!half[20] && half[21]==0x3c00 && !half[22]);
    CHECK(!m11_hdr_lateral_encode(&plane,rgb,NAN));
    plane.capacity--;
    CHECK(!m11_hdr_lateral_encode(&plane,rgb,2));
    plane.width=712*DM1_LATERAL_CPU_MAX_SCALE+1;
    CHECK(!m11_hdr_lateral_encode(&plane,rgb,2));
    CHECK(!M11_Render_AcquireDm1LateralHDR(2));
    CHECK(!M11_Render_QueueDm1LateralHDR(&plane,1,rgb,2));
}

static void check_dm1_hdr_adaptive_display(void)
{
    /* A 6x scene on the 8x canvas exercises non-integer image expansion.
     * Each source row and column has a unique, exactly testable marker. */
    enum { S=8, R=6, W=320*S, H=200*S, SW=224*R, SH=136*R };
    static uint8_t owners[224*136];
    uint8_t *canvas=malloc(W*H*4u);
    uint16_t *half=malloc(W*H*8u);
    uint16_t *scene=malloc(SW*SH*8u);
    CHECK(canvas && half && scene);
    if (!canvas || !half || !scene) goto done;
    memset(canvas,255,W*H*4u);
    memset(owners,1,sizeof(owners));
    owners[1]=0;
    owners[2]=2;
    for (int y=0;y<SH;y++) for (int x=0;x<SW;x++) {
        uint16_t *pixel=scene+4*(y*SW+x);
        pixel[0]=(uint16_t)(0x4000+x);
        pixel[1]=(uint16_t)(0x4000+y);
        pixel[2]=0;
        pixel[3]=0x3c00;
    }
    scene[4*(SH-1)*SW+3]=0; /* Resolved wall edge */
    Dm1ModernHdrPlane plane={scene,SW*SH,SW,SH,4,100,1};
    CHECK(m11_hdr_overlay(canvas,S,owners,&plane,half));
    for (int y=0;y<H;y++) for (int x=0;x<W;x++) {
        int v=y-33*S;
        int sx=(int)((x+0.5)*R/S),sy=(int)((v+0.5)*R/S);
        int owned=v>=0 && v<136*S && x<224*S && (sx || sy) &&
                  owners[(v/S)*224+x/S]==1;
        const uint16_t *p=half+4*(y*W+x);
        if (p[0]!=(owned?0x4000+sx:0x3c00) ||
            p[1]!=(owned?0x4000+SH-1-sy:0x3c00) ||
            p[2]!=(owned?0:0x3c00) || p[3]!=0x3c00) {
            CHECK(0 && "HDR display sample or ownership mismatch");
            goto done;
        }
    }
    plane.capacity--;
    CHECK(!m11_hdr_overlay(canvas,S,owners,&plane,half));
    plane.capacity++;
    plane.valid=0;
    CHECK(!m11_hdr_overlay(canvas,S,owners,&plane,half));
done:
    free(scene);
    free(canvas);
    free(half);
}

int main(void) {
    check_dm1_hdr_display();
    check_dm1_hdr_adaptive_display();
    check_dm1_hdr_side_display();
    check_rect(1920, 1080, M11_SCALE_STRETCH, 0, M11_DISPLAY_ASPECT_16_9,
               0, 0, 1920, 1080);
    check_rect(1920, 1080, M11_SCALE_STRETCH, 0, M11_DISPLAY_ASPECT_4_3,
               240, 0, 1440, 1080);
    check_rect(1280, 1024, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_16_9,
               0, 152, 1280, 720);
    check_rect(1280, 1024, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_4_3,
               0, 32, 1280, 960);
    check_rect(1920, 1080, M11_SCALE_FIT, 1, M11_DISPLAY_ASPECT_16_9,
               0, 0, 1920, 1080);
    check_rect(1920, 1080, M11_SCALE_FIT, 1, M11_DISPLAY_ASPECT_4_3,
               240, 0, 1440, 1080);
    check_rect(3600, 2092, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT,
               126, 0, 3347, 2092);
    check_rect(1920, 1080, M11_SCALE_FIT, 1, M11_DISPLAY_ASPECT_CONTENT,
               160, 40, 1600, 1000);
    check_scaled_dm1_command(264, 126, 3, 70);
    check_scaled_letterbox_rejection();
    check_fill_window_mapping();
    check_ultrawide_startup_progress_fit();
    check_modern_high_resolution_mapping();
    check_wide_window_limits();
    check_intermediate_modern_lateral();
    check_modern_ultrawide_policy();
    check_rgba_canvas_ownership();
    check_modern_active_mapping();
    /* Per-game 16:10 and ultrawide preferences fit inside the output rather
     * than deforming the 320x200 source frame. */
    check_rect(1920, 1080, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_16_10,
               96, 0, 1728, 1080);
    check_rect(1920, 1080, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_21_9,
               0, 129, 1920, 822);
    check_rect(1920, 1080, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_32_9,
               0, 270, 1920, 540);
    check_rect(1920, 1080, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_21_9,
               0, 129, 1920, 822);
    check_map_edges(2520, 1080, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_21_9);
    check_map_edges(1512, 982, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT);
    check_map_edges(3024, 1964, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT);
    check_map_edges(3600, 2092, M11_SCALE_FIT, 0, M11_DISPLAY_ASPECT_CONTENT);
    check_map_edges(1920, 1080, M11_SCALE_FIT, 1, M11_DISPLAY_ASPECT_4_3);
    check_integer_scaled_content_input_gate();
    check_integer_scaled_movement_arrows_at_resolution(1280,
                                                       720,
                                                       160,
                                                       60,
                                                       960,
                                                       600,
                                                       "hd-720p");
    check_integer_scaled_movement_arrows_at_resolution(1920,
                                                       1080,
                                                       160,
                                                       40,
                                                       1600,
                                                       1000,
                                                       "full-hd-1080p");
    check_integer_scaled_movement_arrows_at_resolution(2560,
                                                       1440,
                                                       160,
                                                       20,
                                                       2240,
                                                       1400,
                                                       "qhd-1440p");
    check_arg_validation_invariants();
    check_map_point_rejection_invariants();
    check_macbook_retina_drawable_rect_regression();
    check_retina_fixed_scale_input_mapping();
    check_resize_before_event_mapping();
    check_native_resize_before_event_optin();
    check_sdl3_pixel_size_event_keeps_logical_mouse_space();
    check_sdl3_stale_pixel_resize_event_preserves_live_retina_pair();
    check_sdl3_window_close_request_quits_renderer();
    check_sdl3_close_request_after_poll_uses_queue_drain();
    check_ultrawide_indexed_targets();
    check_renderer_bootstrap_honors_requested_windowed_geometry();

    /* Wire the dead-code check_integer_scaled_movement_arrows_at_resolution
     * helper into main() so the M11_SCALE_FIT + integerScaling +
     * M11_DISPLAY_ASPECT_CONTENT movement-arrow round-trip is locked at
     * every common 16:9 + ultrawide + MacBook Retina surface. The helper
     * asserts the integer-scaled rect, then round-trips all six ReDMCSB
     * COMMAND.C G0448 movement arrows (C068 turn_left / C069 turn_right /
     * C070 forward / C071 right / C072 backward / C073 left), then the
     * four letterbox-edge rejection points, then the source corner sample
     * for that surface. The expected rect math is sourced from the
     * integer-scaling branch in M11_Render_ComputePresentationRect
     * (src/engine/render_sdl_m11.c:340-360): ratioW=320 / ratioH=200
     * (content-aspect), factor = min(windowW/320, windowH/200), fitW =
     * 320*factor, fitH = 200*factor, x = (windowW-fitW)/2, y =
     * (windowH-fitH)/2. 1920x1080 -> (160,40,1600,1000) is already
     * covered by check_integer_scaled_content_input_gate above; the four
     * resolutions here pin additional surfaces (1024p 5:4 monitor,
     * ultrawide 3600x2092, MacBook logical 1512x982, MacBook drawable
     * 3024x1964) without duplicating prior coverage. */
    check_integer_scaled_movement_arrows_at_resolution(1280,
                                                       1024,
                                                       0,
                                                       112,
                                                       1280,
                                                       800,
                                                       "desktop_5x4_1024p");
    check_integer_scaled_movement_arrows_at_resolution(1920,
                                                       1080,
                                                       160,
                                                       40,
                                                       1600,
                                                       1000,
                                                       "desktop_16x9_1080p");
    check_integer_scaled_movement_arrows_at_resolution(3600,
                                                       2092,
                                                       200,
                                                       46,
                                                       3200,
                                                       2000,
                                                       "ultrawide_3600x2092");
    check_integer_scaled_movement_arrows_at_resolution(1512,
                                                       982,
                                                       116,
                                                       91,
                                                       1280,
                                                       800,
                                                       "macbook_logical_1512x982");
    check_integer_scaled_movement_arrows_at_resolution(3024,
                                                       1964,
                                                       72,
                                                       82,
                                                       2880,
                                                       1800,
                                                       "macbook_drawable_3024x1964");

    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("m11_display_aspect_present_rect: ok");
    return 0;
}
