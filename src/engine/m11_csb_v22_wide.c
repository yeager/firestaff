#include "m11_csb_v22_wide.h"
#include "csb_v22_wide_present.h"
#include "csb_v22_gl_viewport.h"
#include "csb_v22_wide_cells.h"
#include "render_sdl_m11.h"

#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <string.h>

static struct {
    CSB_V22_WidePresenter presenter;
    CSB_V22_GLViewport viewport;
    const CSB_V1_BootProfile *profile;
    const uint8_t *graphics, *executable;
    const CSB_V1_RuntimeProfile *runtime;
    const uint8_t (*palette)[3];
    uint8_t palette_copy[16][3];
    unsigned texture;
    int width, height, percent, accepted;
} s_wide;

int M11_CsbV22Wide_Requested(void)
{
    const char *v=getenv("FIRESTAFF_CSB_WIDE_MODERN");
    return v && !strcmp(v,"1");
}

void M11_CsbV22Wide_Close(void)
{
    if (s_wide.viewport.state || s_wide.presenter.active) {
        /* Resolve any pending capture and release SDL's borrowed wrapper
         * while the GL texture still exists. */
        M11_Render_ReleaseSharedGL();
        csb_v22_wide_present_reset(&s_wide.presenter);
        csb_v22_gl_viewport_close(&s_wide.viewport);
    }
    memset(&s_wide,0,sizeof(s_wide));
}

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context,level,x,y);
}

static int fields_supported(const CSB_V1_RuntimeProfile *runtime, int w, int h)
{
    CSB_V22_WideCells cells;
    if (!runtime->dungeon_handle || !csb_v22_wide_cells_build(read_square,
            runtime->dungeon_handle,runtime->current_level,runtime->party_x,
            runtime->party_y,runtime->party_dir,w,h,&cells)) return 0;
    /* The wide mesh omits the original screen-space teleporter field.
     * Preserve it through the source-framed presenter until a wide field
     * compositor exists. Fluxcage Things are rejected by the viewport. */
    for (int i=0;i<cells.count;++i) {
        int raw=cells.cells[i].raw_square;
        if ((raw>>5)==5 && (raw&12)==12) return 0;
    }
    return 1;
}

static unsigned produce(void *context, const CSB_V22_WideFrame *frame)
{
    int quads=0;
    (void)context;
    s_wide.texture=csb_v22_gl_viewport_draw_wide_contents_shared(
        &s_wide.viewport,s_wide.profile,s_wide.runtime,s_wide.palette,
        frame->projection,&quads);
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
    return csb_v22_wide_present_capture(&s_wide.presenter,pixels,size,stride);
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

int M11_CsbV22Wide_Draw(const M11_GameViewState *view,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[256][3], const uint8_t viewport_palette[16][3],
    const uint8_t *indices, int discontinuity)
{
    int ww,wh,w,h,ox,oy,percent=render_percent();
    CSB_V22_WideFrame frame;
    SDL_Renderer *renderer;
    if (!M11_CsbV22Wide_Requested() || !view || !profile || !runtime ||
        !palette || !viewport_palette || !indices || view->graphicsPopupActive ||
        view->dialogOverlayActive || view->inventoryPanelActive ||
        view->leaderHandObjectPresent || !M11_Render_GetWindowAndDrawableSize(&ww,&wh,&w,&h))
        goto fail;
    csb_v1_boot_viewport_origin_pc34(profile,&ox,&oy);
    if (!csb_v22_wide_frame_build(w,h,ox,oy,percent,&frame) ||
        !fields_supported(runtime,w,h)) goto fail;
    if (s_wide.viewport.state && (s_wide.width!=w || s_wide.height!=h ||
        s_wide.profile!=profile || s_wide.runtime!=runtime ||
        s_wide.graphics!=profile->fmtowns_graphics_bytes ||
        s_wide.executable!=profile->fmtowns_executable_bytes ||
        s_wide.percent!=percent ||
        memcmp(s_wide.palette_copy,viewport_palette,sizeof(s_wide.palette_copy))))
        M11_CsbV22Wide_Close();
    if (!M11_Render_BeginSharedGL() ||
        !(renderer=M11_Render_GetSharedSDLRenderer())) goto fail;
    if (!s_wide.viewport.state) {
        if (!csb_v22_gl_viewport_open(&s_wide.viewport,w,h,profile,viewport_palette) ||
            !csb_v22_gl_viewport_set_scene_scale(&s_wide.viewport,percent/100.0f) ||
            !csb_v22_gl_viewport_set_temporal_aa(&s_wide.viewport,1) ||
            !csb_v22_gl_viewport_set_motion_blur(&s_wide.viewport,0.15f)) goto fail;
        s_wide.width=w; s_wide.height=h; s_wide.percent=percent;
        s_wide.profile=profile; s_wide.runtime=runtime;
        s_wide.graphics=profile->fmtowns_graphics_bytes;
        s_wide.executable=profile->fmtowns_executable_bytes;
        memcpy(s_wide.palette_copy,viewport_palette,sizeof(s_wide.palette_copy));
    }
    if (((discontinuity || !s_wide.accepted) &&
         !csb_v22_gl_viewport_reset_temporal_aa(&s_wide.viewport)) ||
        !csb_v22_gl_viewport_set_fluxcages_suppressed(&s_wide.viewport,
            view->endgameDoNotDrawFluxcages)) goto fail;
    s_wide.palette=viewport_palette;
    if (!csb_v22_wide_present(&s_wide.presenter,renderer,&frame,indices,palette,
                               produce,capture,&s_wide) ||
        !M11_Render_PresentWideSharedGL(w,h,capture_page,&s_wide)) goto fail;
    s_wide.accepted=1;
    return 1;
fail:
    if (!s_wide.width) {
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
    return 0;
}

int M11_CsbV22Wide_MapPointer(int x, int y, int *source_x, int *source_y)
{
    int ww,wh,dw,dh;
    if (!s_wide.presenter.active) return -1;
    if (!M11_Render_GetWindowAndDrawableSize(&ww,&wh,&dw,&dh) ||
        dw!=s_wide.width || dh!=s_wide.height) return 0;
    return csb_v22_wide_present_map_source(&s_wide.presenter,ww,wh,x,y,source_x,source_y);
}
