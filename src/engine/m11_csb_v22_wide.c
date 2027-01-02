#include "m11_csb_v22_wide.h"
#include "csb_v1_f0797_startend_entrance_micro_dungeon_pc34_compat.h"
#include "csb_v22_scene_source.h"
#include "m11_csb_modern_cursor.h"
#include "m11_csb_modern_hud.h"
#include "csb_v22_wide_present.h"
#include "csb_v22_gl_viewport.h"
#include "csb_v22_gl_session.h"
#include "csb_v22_glide.h"
#include "csb_v22_dynamic_scale.h"
#include "csb_v22_gl_api.h"
#include "csb_v22_gpu_timer.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static struct {
    CSB_V22_WidePresenter presenter;
    CSB_V22_GLViewport viewport;
    const CSB_V1_BootProfile *profile;
    const uint8_t *graphics, *executable;
    const CSB_V1_RuntimeProfile *runtime;
    const uint8_t (*palette)[3];
    unsigned texture;
    int width, height, percent, accepted, adaptive_requested;
    CSB_V22_DynamicScale dynamic;
    CSB_V22_GpuTimer timer;
    SDL_GLContext timer_context;
    CSB_V22_GLSession hdr_session;
    CSB_V22_WideFrame hdr_frame;
    float *hdr_pixels;
    uint16_t *hdr_half_pixels;
    int hdr_half_failed;
    int hdr_spans_failed;
    int hdr_gpu_timing;
    size_t hdr_count;
    int hdr_active;
    float hdr_headroom;
} s_wide;

/* The camera on its way after a step or a turn. */
static struct {
    CSB_V22_Glide state;
    uint64_t clock;
    CSB_V22_GlideView view;
    CSB_V22_GlidePose shown;       /* The square of the last drawn view. */
    CSB_V1_F31DoorFrame doors[2];  /* The doors of this pose, and of the one before. */
    CSB_V1_BootProfile left;       /* The game seen from the square left behind. */
    const CSB_V1_BootProfile *profile; /* What this frame draws. */
    const CSB_V1_RuntimeProfile *runtime;
} s_glide;

void M11_CsbV22Wide_SetClock(uint64_t milliseconds) { s_glide.clock=milliseconds; }

int M11_CsbV22Wide_Gliding(void)
{
    return s_glide.state.start!=0 || csb_v22_gl_viewport_things_moving();
}

/* The corridor behind the entrance doors, kept until the game begins. */
static struct {
    uint8_t *rgba;
    const CSB_V1_BootProfile *profile;
    uint8_t palette[16][3];
} s_corridor;

static void forget_corridor(void)
{
    free(s_corridor.rgba);
    memset(&s_corridor,0,sizeof(s_corridor));
}

/* A false wall that lets the party through still looks like a wall from the
 * next square (DUNGEON.C F0172). The camera must not pass it slowly. */
static int false_wall(const CSB_V1_RuntimeProfile *runtime, const CSB_V22_GlidePose *pose)
{
    const int raw=runtime->dungeon_handle ? csb_v1_dungeon_get_raw_square(
        runtime->dungeon_handle,pose->level,pose->x,pose->y) : -1;
    return raw>=0 && (raw>>5)==6 && !(raw&4);
}

/* Choose the camera for this frame, and the game to draw. Returns 1 when the
 * last frame showed another view. */
static int start_frame(const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime)
{
    const char *setting=getenv("FIRESTAFF_CSB_MODERN_GLIDE");
    const CSB_V22_GlidePose now={runtime->current_level,runtime->party_x,runtime->party_y,
        runtime->party_dir&3};
    const int was_gliding=s_glide.view.gliding;
    int changed;
    if (!s_glide.state.known || !csb_v22_glide_same_pose(&s_glide.state.last,&now))
        s_glide.doors[1]=s_glide.doors[0];
    s_glide.doors[0]=profile->f31_doors;
    s_glide.view=csb_v22_glide_frame(&s_glide.state,&now,s_glide.clock,
        (!setting || strcmp(setting,"0")!=0) && runtime==&profile->runtime &&
        !false_wall(runtime,&now) &&
        !(s_glide.state.known && false_wall(runtime,&s_glide.state.last)));
    s_glide.profile=profile;
    s_glide.runtime=runtime;
    if (!csb_v22_glide_same_pose(&s_glide.view.pose,&now)) {
        s_glide.left=*profile;
        s_glide.left.f31_doors=s_glide.doors[1];
        s_glide.left.runtime.party_x=s_glide.view.pose.x;
        s_glide.left.runtime.party_y=s_glide.view.pose.y;
        s_glide.left.runtime.party_dir=s_glide.view.pose.direction;
        s_glide.profile=&s_glide.left;
        s_glide.runtime=&s_glide.left.runtime;
    }
    /* Older frames would smear the stone and dim its light on the way. */
    changed=was_gliding || s_glide.view.gliding ||
        !csb_v22_glide_same_pose(&s_glide.view.pose,&s_glide.shown);
    s_glide.shown=s_glide.view.pose;
    return changed;
}

static const float *glide_camera(const float projection[16], float moved[16])
{
    if (!s_glide.view.gliding) return projection;
    csb_v22_glide_projection(&s_glide.view,projection,moved);
    return moved;
}

static void stop_glide(void)
{
    s_glide.state.start=0;
    s_glide.state.known=0;
}

static void close_hdr(void)
{
    if (s_wide.hdr_active) M11_Render_ReleaseCsbHdr();
    csb_v22_gl_session_close(&s_wide.hdr_session);
    free(s_wide.hdr_pixels);
    free(s_wide.hdr_half_pixels);
    s_wide.hdr_half_pixels=NULL;
    s_wide.hdr_half_failed=0;
    s_wide.hdr_spans_failed=0;
    s_wide.hdr_gpu_timing=0;
    s_wide.hdr_pixels=NULL;
    s_wide.hdr_count=0;
    s_wide.hdr_active=0;
    s_wide.hdr_headroom=0;
}

int M11_CsbV22Wide_Requested(void)
{
    const char *v=getenv("FIRESTAFF_CSB_WIDE_MODERN");
    int ww,wh,w,h;
    if (v && *v) return !strcmp(v,"1");
    /* Modern selects the panoramic world automatically on supported
     * drawable aspects. Original mode never calls this presenter. */
    return M11_Render_GetWindowAndDrawableSize(&ww,&wh,&w,&h) &&
        w>0 && h>0 && (int64_t)w*5 >= (int64_t)h*8 &&
        (int64_t)w*9 <= (int64_t)h*32;
}

void M11_CsbV22Wide_Close(void)
{
    close_hdr();
    if (s_wide.viewport.state || s_wide.presenter.active) {
        /* Resolve any pending capture and release SDL's borrowed wrapper
         * while the GL texture still exists. */
        M11_Render_ReleaseSharedGL();
        csb_v22_wide_present_reset(&s_wide.presenter);
        csb_v22_gl_viewport_close(&s_wide.viewport);
    }
    if (s_wide.timer_context && s_wide.timer_context == SDL_GL_GetCurrentContext())
        csb_v22_gpu_timer_destroy(&s_wide.timer);
    memset(&s_wide,0,sizeof(s_wide));
    forget_corridor();
    stop_glide();
}

/* The smoothed page for the current display height. */
static const CSB_V22_HudPage *hud_page(const uint8_t *indices,
    const uint8_t palette[256][3], const CSB_V22_WideHud *hud)
{
    static CSB_V22_HudPage page;
    M11_HudRect strips[3];
    for (int i=0;i<3;++i) strips[i]=(M11_HudRect){hud->source[i].x,hud->source[i].y,
        hud->source[i].width,hud->source[i].height};
    page.scale=csb_v22_wide_hud_page_scale(hud->height);
    page.rgba=M11_CsbModernHudStrips(indices,palette,hud->source[0].height,strips,page.scale);
    return page.rgba ? &page : NULL;
}

/* The cursor above the world and the HUD. */
static const uint8_t *s_icon;
static int s_icon_x, s_icon_y, s_icon_dx, s_icon_dy;
static struct { const uint8_t *image; int side, left, top; } s_cursor;

void M11_CsbV22Wide_SetCursor(const uint8_t icon[18*18], int left, int top,
                              int pointer_x, int pointer_y)
{
    s_icon=icon; s_icon_x=pointer_x; s_icon_y=pointer_y;
    s_icon_dx=pointer_x-left; s_icon_dy=pointer_y-top;
}

/* Place the icon at the host pointer. Without one, use the center of the
 * source pixel the game holds. */
static void place_cursor(const CSB_V22_WideHud *hud, const uint8_t palette[256][3],
                         int window_width, int window_height)
{
    const int w=hud->width, h=hud->height;
    int scale=(h+100)/200;
    scale=scale<1?1:scale>M11_CSB_CURSOR_MAX_SCALE?M11_CSB_CURSOR_MAX_SCALE:scale;
    const int side=18*scale;
    const double x=s_icon_x+0.5, y=s_icon_y+0.5;
    double at_x=(w-320.0*h/200.0)*0.5+x*h/200.0, at_y=y*h/200.0;
    float mouse_x, mouse_y;
    int source_x, source_y;
    s_cursor.image=NULL;
    if (!s_icon || !(s_cursor.image=M11_CsbModernCursorImage(s_icon,palette,scale))) return;
    for (int i=0;i<3;++i) {
        const CSB_V22_HudRect *s=&hud->source[i], *d=&hud->destination[i];
        if (x<s->x || x>=s->x+s->width || y<s->y || y>=s->y+s->height) continue;
        at_x=d->x+(x-s->x)*d->width/s->width;
        at_y=d->y+(y-s->y)*d->height/s->height;
    }
    SDL_GetMouseState(&mouse_x,&mouse_y);
    if (M11_CsbV22Wide_MapPointer((int)mouse_x,(int)mouse_y,&source_x,&source_y)==1 &&
        abs(source_x-s_icon_x)<=1 && abs(source_y-s_icon_y)<=1) {
        at_x=(double)mouse_x*w/window_width;
        at_y=(double)mouse_y*h/window_height;
    }
    s_cursor.side=side;
    s_cursor.left=(int)floor(at_x-(s_icon_dx+0.5)/18.0*side+0.5);
    s_cursor.top=(int)floor(at_y-(s_icon_dy+0.5)/18.0*side+0.5);
}

/* The texture lives for one frame. SDL keeps it until the draw is flushed. */
static int draw_cursor(SDL_Renderer *renderer)
{
    const SDL_FRect at={(float)s_cursor.left,(float)s_cursor.top,
                        (float)s_cursor.side,(float)s_cursor.side};
    if (!s_cursor.image) return 1;
    SDL_Texture *texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,
        SDL_TEXTUREACCESS_STATIC,s_cursor.side,s_cursor.side);
    int ok=texture && SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND) &&
        SDL_UpdateTexture(texture,NULL,s_cursor.image,s_cursor.side*4) &&
        SDL_RenderTexture(renderer,texture,NULL,&at) && SDL_FlushRenderer(renderer);
    if (texture) SDL_DestroyTexture(texture);
    return ok;
}

/* Present an SDR picture through SDL's own texture upload. This serves
 * renderers without a shared OpenGL context: Direct3D, Metal and Vulkan. */
static int present_bytes(const CSB_V22_WideFrame *frame, const CSB_V22_HudPage *page,
    const uint8_t *indices, const uint8_t palette[256][3], int w, int h)
{
    static uint8_t source[320*200*4];
    const size_t size=(size_t)w*(size_t)h*4u;
    CSB_V22_HudRect rects[CSB_V22_HUD_MAX_WORLD_RECTS];
    uint8_t *pixels=M11_Render_AcquireRGBA(w,h);
    int n=0;
    if (!pixels || !csb_v22_wide_hud_world_rects(&frame->hud,rects,
            CSB_V22_HUD_MAX_WORLD_RECTS,&n) ||
        !csb_v22_gl_session_read_wide_spans(&s_wide.hdr_session,pixels,size,rects,n))
        return 0;
    if (page) {
        if (!csb_v22_wide_hud_composite_page(&frame->hud,page,pixels,size,w*4)) return 0;
    } else {
        for (int i=0;i<320*200;++i) {
            const uint8_t *rgb=palette[indices[i]];
            for (int c=0;c<3;++c) source[i*4+c]=(uint8_t)((rgb[c]<<2)|(rgb[c]>>4));
            source[i*4+3]=255;
        }
        if (!csb_v22_wide_hud_composite(&frame->hud,source,sizeof(source),320*4,
                pixels,size,w*4)) return 0;
    }
    M11_CsbModernCursorBlend(s_cursor.image,s_cursor.side,s_cursor.left,s_cursor.top,
        pixels,w,h,(size_t)w*4u);
    return M11_Render_PresentRGBA(pixels,w,h)==M11_RENDER_OK;
}

/* Open the scene in a context of its own. */
static int open_private(const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t viewport_palette[16][3], int w, int h, int percent, float headroom, int adaptive)
{
    const size_t count=(size_t)w*(size_t)h*4u;
    csb_v22_dynamic_scale_init(&s_wide.dynamic, adaptive);
    /* Prefer the native RGBA16F render target representation. The
     * float path remains available if readback or SDL rejects it. */
    if (headroom>0.0f) s_wide.hdr_half_pixels=malloc(count*sizeof(uint16_t));
    s_wide.hdr_half_failed=!s_wide.hdr_half_pixels;
    s_wide.hdr_count=count;
    if (adaptive) s_wide.dynamic.level=csb_v22_dynamic_scale_initial_level(w,h);
    for (;;) {
        float scale=adaptive ? csb_v22_dynamic_scale_value(s_wide.dynamic.level) : percent/100.0f;
        if (csb_v22_gl_session_open_scaled(&s_wide.hdr_session,w,h,scale,
                                           profile,viewport_palette)) break;
        if (!adaptive || s_wide.dynamic.level>=3) return 0;
        ++s_wide.dynamic.level;
    }
    if (!csb_v22_gl_session_set_temporal_aa(&s_wide.hdr_session,1) ||
        !csb_v22_gl_session_set_motion_blur(&s_wide.hdr_session,0.15f)) return 0;
    /* Scene scale cannot reduce the full-size HDR readback or SDL upload.
     * Prefer GPU draw time when the context supports timer queries. */
    s_wide.hdr_gpu_timing=adaptive &&
        csb_v22_gl_session_enable_wide_gpu_timer(&s_wide.hdr_session);
    s_wide.width=w; s_wide.height=h; s_wide.percent=percent;
    s_wide.profile=profile; s_wide.runtime=runtime;
    s_wide.graphics=csb_v22_scene_graphics(profile, NULL);
    s_wide.executable=profile->fmtowns_executable_bytes;
    return 1;
}

/* Draw in a private context and hand the pixels to SDL. A zero headroom
 * selects 8-bit SDR, otherwise linear HDR. */
static int draw_private(const M11_GameViewState *view,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[256][3], const uint8_t viewport_palette[16][3],
    const uint8_t *indices, int w, int h, int ox, int oy, int percent,
    int discontinuity, float headroom, int adaptive)
{
    CSB_V22_WideFrame frame;
    size_t count;
    Uint64 start = 0;
    int quads=0;
    float moved[16];
    if (w <= 0 || h <= 0 || (size_t)w > SIZE_MAX / (size_t)h / 4u) return 0;
    count=(size_t)w*(size_t)h*4u;
    if (count > SIZE_MAX / sizeof(float)) return 0;
    if (!s_wide.hdr_session.state &&
        !open_private(profile,runtime,viewport_palette,w,h,percent,headroom,adaptive)) return 0;
    if (!csb_v22_wide_frame_build(w,h,ox,oy,adaptive ?
            (int)(100.0f*csb_v22_dynamic_scale_value(s_wide.dynamic.level)+0.5f) : percent,
            &frame)) return 0;
    if (s_wide.hdr_headroom!=headroom) {
        if (!csb_v22_gl_session_set_hdr_output(&s_wide.hdr_session,headroom)) return 0;
        s_wide.hdr_headroom=headroom;
        discontinuity=1;
    }
    if (s_wide.dynamic.enabled) start = SDL_GetTicksNS();
    if (((discontinuity || !s_wide.hdr_active) &&
          !csb_v22_gl_session_reset_temporal_aa(&s_wide.hdr_session)) ||
        !csb_v22_gl_session_set_fluxcages_suppressed(&s_wide.hdr_session,
            view->endgameDoNotDrawFluxcages) ||
        !csb_v22_gl_session_draw_wide(&s_wide.hdr_session,s_glide.profile,s_glide.runtime,
            viewport_palette,glide_camera(frame.projection,moved),&quads)) return 0;
    int half_ready=0;
    if (headroom>0.0f && !s_wide.hdr_half_failed) {
        /* At 4K the HUD covers a substantial part of a 16:9 frame.
         * Its pixels are replaced below, so avoid reading them from GL.
         * Wide layouts with a small HUD fraction retain one full read. */
        CSB_V22_HudRect rects[CSB_V22_HUD_MAX_WORLD_RECTS];
        int n=0;
        int64_t world=0, total=(int64_t)w*h;
        if (!s_wide.hdr_spans_failed && total>=1920LL*1080 &&
            csb_v22_wide_hud_world_rects(&frame.hud,rects,
                CSB_V22_HUD_MAX_WORLD_RECTS,&n) && n>0 && n<=4) {
            for (int i=0;i<n;++i) world+=(int64_t)rects[i].width*rects[i].height;
            if (world*100<=total*65) {
                half_ready=csb_v22_gl_session_read_hdr_half_spans(&s_wide.hdr_session,
                    s_wide.hdr_half_pixels,s_wide.hdr_count,rects,n);
                if (!half_ready) s_wide.hdr_spans_failed=1;
            }
        }
        /* A failed span read may have written part of the buffer. Replace
         * the entire buffer before compositing the HUD. */
        if (!half_ready)
            half_ready=csb_v22_gl_session_read_hdr_half(&s_wide.hdr_session,
                s_wide.hdr_half_pixels,s_wide.hdr_count);
    }
    int half_presented=0;
    const CSB_V22_HudPage *page=hud_page(indices,palette,&frame.hud);
    int ww=w,wh=h,dw,dh;
    (void)M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh);
    place_cursor(&frame.hud,palette,ww,wh);
    /* Wall time is the fallback when GPU queries are unavailable. */
    double ms = start ? (double)(SDL_GetTicksNS()-start)/1000000.0 : 0.0;
    if (half_ready) {
        const int drawn=(page ? csb_v22_wide_hud_composite_page_hdr_half(&frame.hud,page,
                s_wide.hdr_half_pixels,s_wide.hdr_count) :
            csb_v22_wide_hud_composite_hdr_half(&frame.hud,indices,palette,
                s_wide.hdr_half_pixels,s_wide.hdr_count));
        if (drawn) M11_CsbModernCursorBlendHdrHalf(s_cursor.image,s_cursor.side,
            s_cursor.left,s_cursor.top,s_wide.hdr_half_pixels,w,h,(size_t)w*4u);
        half_presented=drawn &&
            M11_Render_PresentCsbHdrFullHalf(s_wide.hdr_half_pixels,w,h);
    }
    if (headroom<=0.0f) {
        if (!present_bytes(&frame,page,indices,palette,w,h)) return 0;
    } else if (!half_presented) {
        s_wide.hdr_half_failed=1;
        if (!s_wide.hdr_pixels)
            s_wide.hdr_pixels=malloc(s_wide.hdr_count*sizeof(float));
        if (!s_wide.hdr_pixels ||
            !csb_v22_gl_session_read_hdr(&s_wide.hdr_session,s_wide.hdr_pixels,s_wide.hdr_count))
            return 0;
        if (start) ms=(double)(SDL_GetTicksNS()-start)/1000000.0;
        if (!(page ? csb_v22_wide_hud_composite_page_hdr(&frame.hud,page,
                s_wide.hdr_pixels,s_wide.hdr_count) :
            csb_v22_wide_hud_composite_hdr(&frame.hud,indices,palette,
                s_wide.hdr_pixels,s_wide.hdr_count))) return 0;
        M11_CsbModernCursorBlendHdr(s_cursor.image,s_cursor.side,s_cursor.left,s_cursor.top,
            s_wide.hdr_pixels,w,h,(size_t)w*4u);
        if (!M11_Render_PresentCsbHdrFull(s_wide.hdr_pixels,w,h)) return 0;
    }
    int have_ms=start!=0;
    if (s_wide.hdr_gpu_timing) {
        have_ms=csb_v22_gl_session_take_wide_gpu_ms(&s_wide.hdr_session,&ms);
        if (have_ms<0) {
            /* Fall back to the completed wall-time sample on this frame. */
            s_wide.hdr_gpu_timing=0;
            s_wide.dynamic.samples=0;
            s_wide.dynamic.elapsed_ms=0.0;
            have_ms=start!=0;
        }
    }
    if (have_ms) {
        int level=csb_v22_dynamic_scale_observe(&s_wide.dynamic,ms);
        if (level>=0) {
            int resized=csb_v22_gl_session_set_scene_scale(&s_wide.hdr_session,
                csb_v22_dynamic_scale_value(level));
            csb_v22_dynamic_scale_commit(&s_wide.dynamic,level,resized);
        }
    }
    s_wide.hdr_frame=frame;
    s_wide.hdr_active=1;
    return 1;
}

static unsigned produce(void *context, const CSB_V22_WideFrame *frame)
{
    int quads=0;
    int timed=0;
    float moved[16];
    (void)context;
    if (s_wide.dynamic.enabled) timed=csb_v22_gpu_timer_begin(&s_wide.timer);
    s_wide.texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &s_wide.viewport,s_glide.profile,s_glide.runtime,s_wide.palette,
        glide_camera(frame->projection,moved),&quads);
    if (timed) csb_v22_gpu_timer_end(&s_wide.timer);
    return s_wide.texture;
}

static int capture(void *context, uint8_t *pixels, size_t size, int stride)
{
    GLint binding, pack_buffer, alignment, row_length, skip_rows, skip_pixels;
    size_t row=(size_t)s_wide.width*4u, bytes;
    uint8_t *target=pixels;
    (void)context;
    if (!pixels || !s_wide.texture || s_wide.width<=0 || s_wide.height<=0 ||
        stride<=0 || (size_t)stride<row || size<row ||
        (s_wide.height>1 && (size-row)/(size_t)(s_wide.height-1)<(size_t)stride) ||
        !M11_Render_GetSharedSDLRenderer() ||
        !SDL_FlushRenderer(M11_Render_GetSharedSDLRenderer())) return 0;
    bytes=row*(size_t)s_wide.height;
    if ((size_t)stride!=row && !(target=malloc(bytes))) return 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&binding);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING,&pack_buffer);
    glGetIntegerv(GL_PACK_ALIGNMENT,&alignment);
    glGetIntegerv(GL_PACK_ROW_LENGTH,&row_length);
    glGetIntegerv(GL_PACK_SKIP_ROWS,&skip_rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS,&skip_pixels);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glPixelStorei(GL_PACK_ROW_LENGTH,0);
    glPixelStorei(GL_PACK_SKIP_ROWS,0);
    glPixelStorei(GL_PACK_SKIP_PIXELS,0);
    glBindTexture(GL_TEXTURE_2D,s_wide.texture);
    glGetTexImage(GL_TEXTURE_2D,0,GL_RGBA,GL_UNSIGNED_BYTE,target);
    GLenum error=glGetError();
    glBindTexture(GL_TEXTURE_2D,(GLuint)binding);
    glPixelStorei(GL_PACK_ALIGNMENT,alignment);
    glPixelStorei(GL_PACK_ROW_LENGTH,row_length);
    glPixelStorei(GL_PACK_SKIP_ROWS,skip_rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS,skip_pixels);
    glBindBuffer(GL_PIXEL_PACK_BUFFER,(GLuint)pack_buffer);
    if (!error && target!=pixels)
        for (int y=0;y<s_wide.height;++y)
            memcpy(pixels+(size_t)y*stride,target+(size_t)y*row,row);
    if (target!=pixels) free(target);
    return !error;
}

static int capture_page(void *context, uint8_t *pixels, size_t size, int stride)
{
    (void)context;
    if (!csb_v22_wide_present_capture(&s_wide.presenter,pixels,size,stride)) return 0;
    M11_CsbModernCursorBlend(s_cursor.image,s_cursor.side,s_cursor.left,s_cursor.top,
        pixels,s_wide.width,s_wide.height,(size_t)stride);
    return 1;
}

static int render_percent(void)
{
    const char *s=getenv("FIRESTAFF_CSB_WIDE_PERCENT");
    char *end;
    long n;
    if (!s || !*s) return 70;
    n=strtol(s,&end,10);
    return !*end && n>=50 && n<=100 ? (int)n : 70;
}

/* A host GPU query may still be pending for several frames, so only
 * completed results contribute to the hysteresis windows. */
static int adaptive_requested(void)
{
    return csb_v22_dynamic_scale_requested(
        getenv("FIRESTAFF_CSB_WIDE_DYNAMIC_SCALE"),
        getenv("FIRESTAFF_CSB_WIDE_PERCENT"));
}

static int adaptive_percent(void)
{
    double ms;
    static const int percentages[]={100,85,70,55};
    if (!s_wide.dynamic.enabled)
        return s_wide.adaptive_requested ? percentages[s_wide.dynamic.level] : s_wide.percent;
    if (s_wide.timer_context!=SDL_GL_GetCurrentContext()) {
        s_wide.dynamic.enabled=0;
        return percentages[s_wide.dynamic.level];
    }
    while (csb_v22_gpu_timer_poll(&s_wide.timer,&ms)) {
        if (!csb_v22_gpu_timer_sample_usable(ms)) {
            /* Some drivers return absolute timestamps for elapsed queries.
             * Keep a conservative fixed scale instead of using those values. */
            csb_v22_gpu_timer_destroy(&s_wide.timer);
            csb_v22_dynamic_scale_fallback(&s_wide.dynamic,
                csb_v22_gl_viewport_set_scene_scale(&s_wide.viewport,0.70f));
            return percentages[s_wide.dynamic.level];
        }
        int level=csb_v22_dynamic_scale_observe(&s_wide.dynamic,ms);
        if (level>=0) {
            int ok=csb_v22_gl_viewport_set_scene_scale(&s_wide.viewport,
                csb_v22_dynamic_scale_value(level));
            csb_v22_dynamic_scale_commit(&s_wide.dynamic,level,ok);
            break;
        }
    }
    return percentages[s_wide.dynamic.level];
}

/* SDL's renderer when it draws with OpenGL 3.3 or later. SDL uses a 2.1
 * context on macOS, which cannot run the scene shaders. */
static SDL_Renderer *shared_renderer(void)
{
    SDL_Renderer *renderer;
    const char *version;
    int major=0,minor=0;
    if (!M11_Render_BeginSharedGL() ||
        !(renderer=M11_Render_GetSharedSDLRenderer()) || !csb_v22_gl_api_load() ||
        !(version=(const char *)glGetString(GL_VERSION)) ||
        sscanf(version,"%d.%d",&major,&minor)!=2 ||
        major<3 || (major==3 && minor<3)) return NULL;
    return renderer;
}

/* Open the scene in the current context, that of SDL's renderer. */
static int open_shared(const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t viewport_palette[16][3], int w, int h, int percent, int adaptive)
{
    float initial_scale=percent/100.0f;
    csb_v22_dynamic_scale_init(&s_wide.dynamic,adaptive);
    if (adaptive) {
        s_wide.timer_context=SDL_GL_GetCurrentContext();
        if (csb_v22_gpu_timer_init(&s_wide.timer)) {
            s_wide.dynamic.level=csb_v22_dynamic_scale_initial_level(w,h);
        } else {
            s_wide.dynamic.enabled=0;
            s_wide.dynamic.level=csb_v22_dynamic_scale_initial_level(w,h);
            if (s_wide.dynamic.level<2) s_wide.dynamic.level=2;
        }
        initial_scale=csb_v22_dynamic_scale_value(s_wide.dynamic.level);
    }
    while (!csb_v22_gl_viewport_open_scaled(&s_wide.viewport,w,h,initial_scale,
                                            profile,viewport_palette)) {
        if (!adaptive || s_wide.dynamic.level>=3) return 0;
        /* Retry at a smaller scale when the GPU cannot allocate the buffers. */
        initial_scale=csb_v22_dynamic_scale_value(++s_wide.dynamic.level);
    }
    if (!csb_v22_gl_viewport_set_temporal_aa(&s_wide.viewport,1) ||
        !csb_v22_gl_viewport_set_motion_blur(&s_wide.viewport,0.15f)) return 0;
    s_wide.width=w; s_wide.height=h; s_wide.percent=percent;
    s_wide.profile=profile; s_wide.runtime=runtime;
    s_wide.graphics=csb_v22_scene_graphics(profile, NULL);
    s_wide.executable=profile->fmtowns_executable_bytes;
    s_wide.adaptive_requested=adaptive;
    return 1;
}

/* ENTRANCE.C F0797: five squares in a row with an opening on the right side,
 * seen from the first one. It is no part of the player's dungeon. The original
 * draws three squares ahead and leaves the rest black. This view sees further,
 * so the row goes on into the dark here instead of ending at a wall. */
static const CSB_V1_BootProfile *corridor_game(const CSB_V1_BootProfile *profile)
{
    enum { LENGTH=16 };
    static uint8_t squares[CSB_V1_F0797_MICRO_DUNGEON_WIDTH_PC34*LENGTH];
    static CSB_V1_DungeonData dungeon;
    static CSB_V1_BootProfile game;
    const int height=LENGTH, open=1<<5;
    memset(squares,0,sizeof(squares));
    memset(&dungeon,0,sizeof(dungeon));
    for (int y=0;y<height;++y) squares[CSB_V1_F0797_CORRIDOR_COLUMN_X_PC34*height+y]=open;
    squares[CSB_V1_F0797_CORRIDOR_SPUR_X_PC34*height+CSB_V1_F0797_CORRIDOR_SPUR_Y_PC34]=open;
    dungeon.level_count=1;
    dungeon.level_widths[0]=CSB_V1_F0797_MICRO_DUNGEON_WIDTH_PC34;
    dungeon.level_heights[0]=height;
    dungeon.square_bytes=1;
    dungeon.raw_data=squares;
    dungeon.raw_size=(int)sizeof(squares);
    game=*profile;
    memset(&game.f31_doors,0,sizeof(game.f31_doors));
    game.runtime.dungeon_handle=&dungeon;
    game.runtime.current_level=0;
    game.runtime.party_x=CSB_V1_F0797_VIEW_X_PC34;
    game.runtime.party_y=CSB_V1_F0797_VIEW_Y_PC34;
    game.runtime.party_dir=CSB_V1_F0797_VIEW_DIRECTION_SOUTH_PC34;
    game.runtime.dungeon_view_palette_index=0;
    return &game;
}

/* Draw that corridor. The scene stays open for the game that follows, so its
 * first view does not wait for shaders and stone. */
static int draw_corridor(const CSB_V1_BootProfile *profile, const uint8_t palette[16][3],
                         int w, int h, int ox, int oy, uint8_t *pixels)
{
    enum { FRAMES=8 }; /* The edges settle over some frames. */
    const CSB_V1_BootProfile *game=corridor_game(profile);
    const int percent=render_percent(),adaptive=adaptive_requested();
    const size_t size=(size_t)w*(size_t)h*4u;
    const float headroom=M11_Render_CsbHdrHeadroom();
    const CSB_V22_HudRect all={0,0,w,h};
    CSB_V22_WideFrame frame;
    int quads;
    if (!csb_v22_wide_frame_build(w,h,ox,oy,percent,&frame)) return 0;
    if (headroom<=1.0f && shared_renderer()) {
        if (!open_shared(profile,&profile->runtime,palette,w,h,percent,adaptive)) return 0;
        for (int i=0;i<FRAMES;++i)
            if (!(s_wide.texture=csb_v22_gl_viewport_draw_wide_contents_shared(&s_wide.viewport,
                    game,&game->runtime,palette,frame.projection,&quads))) return 0;
        return capture(NULL,pixels,size,w*4);
    }
    if (!open_private(profile,&profile->runtime,palette,w,h,percent,
                      headroom>1.0f?headroom:0.0f,adaptive)) return 0;
    s_wide.adaptive_requested=adaptive;
    for (int i=0;i<FRAMES;++i)
        if (!csb_v22_gl_session_draw_wide(&s_wide.hdr_session,game,&game->runtime,
                palette,frame.projection,&quads)) return 0;
    return csb_v22_gl_session_read_wide_spans(&s_wide.hdr_session,pixels,size,&all,1);
}

const uint8_t *M11_CsbV22Wide_Corridor(const CSB_V1_BootProfile *profile,
                                       const uint8_t palette[16][3])
{
    const int scale=M11_CSB_CORRIDOR_SCALE;
    int ww,wh,w,h,ox,oy;
    uint8_t *pixels,*page=NULL;
    CSB_V22_WideHud hud;
    if (!profile || !palette) return NULL;
    if (s_corridor.profile==profile && !memcmp(s_corridor.palette,palette,sizeof(s_corridor.palette)))
        return s_corridor.rgba; /* NULL when this game could not be drawn. */
    M11_CsbV22Wide_Close();
    int drawn=0;
    csb_v1_boot_viewport_origin_pc34(profile,&ox,&oy);
    if (!M11_Render_GetWindowAndDrawableSize(&ww,&wh,&w,&h) || w<1 || h<1) return NULL;
    /* The game's own view can go on with this scene, except in a window that
     * the wide view does not cover, such as 4:3. */
    const int goes_on=M11_CsbV22Wide_Requested() && csb_v22_wide_hud_layout(w,h,oy,&hud);
    if (!goes_on) { w=320*scale; h=200*scale; }
    if ((pixels=malloc((size_t)w*(size_t)h*4u)) &&
        (page=malloc((size_t)M11_CSB_CORRIDOR_WIDTH*200*scale*scale*4u)))
        drawn=draw_corridor(profile,palette,w,h,ox,oy,pixels);
    if (!drawn || !goes_on) M11_CsbV22Wide_Close();
    s_corridor.profile=profile;
    memcpy(s_corridor.palette,palette,sizeof(s_corridor.palette));
    if (!drawn) {
        free(pixels);
        free(page);
        return NULL;
    }
    s_corridor.rgba=page;
    /* Average the drawn pixels under each pixel of the page. */
    const double zoom=h/200.0, left=(w-320.0*zoom)*0.5;
    for (int y=0;y<200*scale;++y) for (int x=0;x<M11_CSB_CORRIDOR_WIDTH*scale;++x) {
        const double step=zoom/scale;
        int x0=(int)(left+x*step), x1=(int)(left+(x+1)*step);
        int y0=(int)((oy+(double)y/scale)*zoom), y1=(int)((oy+(double)(y+1)/scale)*zoom);
        unsigned sum[3]={0}, n=0;
        if (x1<=x0) x1=x0+1;
        if (y1<=y0) y1=y0+1;
        for (int v=y0;v<y1;++v) for (int u=x0;u<x1;++u) {
            const uint8_t *from=pixels+((size_t)(v<h?v:h-1)*w+(size_t)(u<w?u:w-1))*4u;
            for (int c=0;c<3;++c) sum[c]+=from[c];
            ++n;
        }
        uint8_t *to=s_corridor.rgba+((size_t)y*M11_CSB_CORRIDOR_WIDTH*scale+x)*4u;
        for (int c=0;c<3;++c) to[c]=(uint8_t)((sum[c]+n/2)/n);
        to[3]=255;
    }
    free(pixels);
    return s_corridor.rgba;
}

int M11_CsbV22Wide_HoldsCorridor(const CSB_V1_BootProfile *profile)
{
    return profile && s_corridor.profile==profile && s_corridor.rgba;
}

int M11_CsbV22Wide_Draw(const M11_GameViewState *view,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[256][3], const uint8_t viewport_palette[16][3],
    const uint8_t *indices, int discontinuity)
{
    int ww,wh,w,h,ox,oy,percent=render_percent(),adaptive=adaptive_requested();
    CSB_V22_WideFrame frame;
    SDL_Renderer *renderer;
    if (!M11_CsbV22Wide_Requested() || !view || !profile || !runtime ||
        !palette || !viewport_palette || !indices || view->graphicsPopupActive ||
        view->dialogOverlayActive || view->inventoryPanelActive ||
        !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&w,&h))
        goto fail;
    csb_v1_boot_viewport_origin_pc34(profile,&ox,&oy);
    if ((s_wide.viewport.state || s_wide.hdr_session.state) && (s_wide.width!=w || s_wide.height!=h ||
        s_wide.profile!=profile || s_wide.runtime!=runtime ||
        s_wide.graphics!=csb_v22_scene_graphics(profile, NULL) ||
        s_wide.executable!=profile->fmtowns_executable_bytes ||
        s_wide.percent!=percent || s_wide.adaptive_requested!=adaptive))
        M11_CsbV22Wide_Close();
    discontinuity|=start_frame(profile,runtime);
    float headroom=M11_Render_CsbHdrHeadroom();
    if (headroom>1.0f) {
        if (s_wide.viewport.state) M11_CsbV22Wide_Close();
        if (draw_private(view,profile,runtime,palette,viewport_palette,indices,w,h,ox,oy,
                percent,discontinuity,headroom,adaptive)) {
            s_wide.adaptive_requested=adaptive;
            return 1;
        }
        M11_CsbV22Wide_Close();
        return 0;
    }
    if (!(renderer=shared_renderer())) {
        if (s_wide.viewport.state) M11_CsbV22Wide_Close();
        if (draw_private(view,profile,runtime,palette,viewport_palette,indices,w,h,ox,oy,
                percent,discontinuity,0.0f,adaptive)) {
            s_wide.adaptive_requested=adaptive;
            return 1;
        }
        M11_CsbV22Wide_Close();
        return 0;
    }
    if (s_wide.hdr_session.state || s_wide.hdr_pixels) M11_CsbV22Wide_Close();
    if (!s_wide.viewport.state &&
        !open_shared(profile,runtime,viewport_palette,w,h,percent,adaptive)) goto fail;
    int actual_percent=adaptive_percent();
    if (!csb_v22_wide_frame_build(w,h,ox,oy,actual_percent,&frame)) goto fail;
    if (((discontinuity || !s_wide.accepted) &&
         !csb_v22_gl_viewport_reset_temporal_aa(&s_wide.viewport)) ||
        !csb_v22_gl_viewport_set_fluxcages_suppressed(&s_wide.viewport,
            view->endgameDoNotDrawFluxcages)) goto fail;
    s_wide.palette=viewport_palette;
    place_cursor(&frame.hud,palette,ww,wh);
    if (!csb_v22_wide_present_page(&s_wide.presenter,renderer,&frame,indices,palette,
                               hud_page(indices,palette,&frame.hud),produce,capture,&s_wide) ||
        !draw_cursor(renderer) ||
        !M11_Render_PresentWideSharedGL(w,h,capture_page,&s_wide)) goto fail;
    s_wide.accepted=1;
    forget_corridor();
    return 1;
fail:
    M11_CsbV22Wide_Suspend();
    return 0;
}

void M11_CsbV22Wide_Suspend(void)
{
    stop_glide();
    if (s_wide.hdr_session.state) {
        if (s_wide.hdr_active) M11_Render_ReleaseCsbHdr();
        s_wide.hdr_active=0;
    } else if (!s_wide.width) {
        M11_CsbV22Wide_Close();
    } else {
        /* Retain the sized GPU owner for a later supported scene. Drop
         * only the SDL wrapper and stale input/capture contract. */
        if (s_wide.presenter.active || s_wide.presenter.compositor.renderer)
            M11_Render_ReleaseSharedGL();
        csb_v22_wide_present_reset(&s_wide.presenter);
        s_wide.texture=0;
        s_wide.accepted=0;
    }
}

int M11_CsbV22Wide_MapPointer(int x, int y, int *source_x, int *source_y)
{
    int ww,wh,dw,dh;
    if (!s_wide.presenter.active && !s_wide.hdr_active) return -1;
    if (!M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh) ||
        dw!=s_wide.width || dh!=s_wide.height) return 0;
    if (s_wide.hdr_active) {
        CSB_V22_WidePresenter mapping={0};
        mapping.frame=s_wide.hdr_frame;
        mapping.active=1;
        return csb_v22_wide_present_map_source(&mapping,ww,wh,x,y,source_x,source_y);
    }
    return csb_v22_wide_present_map_source(&s_wide.presenter,ww,wh,x,y,source_x,source_y);
}
