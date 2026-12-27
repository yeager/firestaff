#include "m11_csb_v22_present.h"
#include "csb_v22_gl_frame_bridge.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int attempts, allow_open, presents, last_scale, presented_width;

/* Mock the SDL host and GPU owner to exercise presentation transitions.
 * The original-media GL probe independently checks the real shared texture. */
static int shared_backend, shared_supported = 1, shared_overlay, shared_presents;
static int shared_reads, shared_closes, shared_opens;
static M11_SharedCapture pending_capture;
static void *pending_context;
static int pending_scale;
int M11_Render_BeginSharedGL(void) { return shared_backend; }
int M11_Render_HasSharedGLPresentation(void) { return pending_capture != NULL; }
int M11_Render_PresentSharedGL(unsigned int texture, int w, int h, int scale,
    int x, int y, const unsigned char *indices, const unsigned char palette[256][3],
    M11_SharedCapture capture, void *context)
{
    (void)texture; (void)w; (void)h; (void)x; (void)y; (void)indices; (void)palette;
    pending_capture = capture; pending_context = context; pending_scale = scale;
    ++shared_presents; return 1;
}
static int resolve_capture(void)
{
    if (!pending_capture) return 1;
    int stride = 320 * pending_scale * 4;
    size_t size = (size_t)stride * 200 * pending_scale;
    unsigned char *pixels = malloc(size);
    if (!pixels) return 0;
    int ok = pending_capture(pending_context, pixels, size, stride);
    free(pixels); pending_capture = NULL; return ok;
}
void M11_Render_ReleaseSharedGL(void) { (void)resolve_capture(); }
int csb_v22_gl_session_open_shared(CSB_V22_GLSession *s, int w, int h,
    const CSB_V1_BootProfile *p, const uint8_t palette[16][3])
{ (void)w; (void)h; (void)p; (void)palette; s->state = s; ++shared_opens; return 1; }
void csb_v22_gl_session_close(CSB_V22_GLSession *s)
{ if (s->state) ++shared_closes; s->state = NULL; }
int csb_v22_gl_session_shared_extent_supported(int w, int h)
{ (void)w; (void)h; return shared_supported; }
int csb_v22_gl_session_shared_supported(const CSB_V22_GLSession *s)
{ return s && s->state && shared_supported; }
unsigned int csb_v22_gl_session_draw_shared(CSB_V22_GLSession *s,
    const CSB_V1_BootProfile *p, const CSB_V1_RuntimeProfile *r,
    const uint8_t palette[16][3], const float projection[16], int *quads)
{ (void)s; (void)p; (void)r; (void)palette; (void)projection; *quads=1; return shared_overlay ? 0 : 7; }
int csb_v22_gl_session_read_shared(CSB_V22_GLSession *s, unsigned char *p, size_t n)
{ if (!s || !s->state) return 0; memset(p,42,n); ++shared_reads; return 1; }
int csb_v22_gl_session_set_temporal_aa(CSB_V22_GLSession *s, int e)
{ (void)s; (void)e; return 1; }
int csb_v22_gl_session_reset_temporal_aa(CSB_V22_GLSession *s)
{ (void)s; return 1; }
int csb_v22_gl_session_set_motion_blur(CSB_V22_GLSession *s, float f)
{ (void)s; (void)f; return 1; }
int csb_v22_gl_session_set_fluxcages_suppressed(CSB_V22_GLSession *s, int e)
{ (void)s; (void)e; return 1; }
int csb_v22_gl_frame_bridge_projection(int w, int h, float p[16])
{ (void)w; (void)h; memset(p,0,16*sizeof(float)); return 1; }
void csb_v1_boot_viewport_origin_pc34(const CSB_V1_BootProfile *p, int *x, int *y)
{ (void)p; *x=0; *y=33; }

int M11_Render_CopyIndexedPaletteRgb6(uint8_t out[256][3])
{
    memset(out, 0, 256u * 3u);
    return 1;
}

void M11_Render_SetV2PresentationActive(int active) { (void)active; }
void M11_Render_SetModernPresentationActive(int active) { (void)active; }

int M11_Render_PresentRGBA(const unsigned char *rgba, int width, int height)
{
    (void)rgba; (void)height;
    presented_width = width;
    ++presents;
    return M11_RENDER_OK;
}

void csb_v22_gl_presenter_close(CSB_V22_GLPresenter *presenter)
{
    memset(presenter, 0, sizeof(*presenter));
}

int csb_v22_gl_presenter_draw_with_endgame_flag(
    CSB_V22_GLPresenter *presenter, int enabled, int scale, int discontinuity,
    int suppress, const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t page_palette[256][3],
    const uint8_t viewport_palette[16][3], const uint8_t *page,
    size_t page_size, int stride, uint8_t *rgba, size_t rgba_size,
    int rgba_stride, int *quads)
{
    (void)enabled; (void)discontinuity; (void)suppress;
    last_scale = scale;
    (void)profile; (void)runtime; (void)page_palette; (void)viewport_palette;
    (void)page; (void)page_size; (void)stride; (void)rgba;
    (void)rgba_size; (void)rgba_stride; (void)quads;
    ++attempts;
    if (!allow_open) return 0;
    presenter->bridge.session.state = presenter;
    static uint8_t page_pixel[4];
    presenter->bridge.page_rgba = page_pixel;
    return allow_open == 1;
}

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "failed line %d: %s\n", __LINE__, #expr); return 1; \
} } while (0)

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    CSB_V1_BootProfile *profile = calloc(1, sizeof(*profile));
    uint8_t page[320 * 200] = {0};
    CHECK(view && profile);
    profile->variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile->runtime.dungeon_handle = (CSB_V1_DungeonData *)profile;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    view->csbBootProfile = profile;
    view->csbFmtownsDungeonPalettesValid = 1;
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 1 && last_scale == 3);
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 1);
    view->presentationWidth = 1280;
    view->presentationHeight = 800;
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 2 && last_scale == 4);
    allow_open = 2;
    M11_CsbV22Present_Close();
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 3);
    CHECK(!M11_CsbV22Present_Draw(view, page) && attempts == 4);
    allow_open = 1;
    CHECK(M11_CsbV22Present_Draw(view, page) && attempts == 5 &&
          presents == 1 && presented_width == 1280);
    view->presentationWidth = 320;
    view->presentationHeight = 200;
    CHECK(M11_CsbV22Present_Draw(view, page) && attempts == 6 && last_scale == 3 &&
          presented_width == 960);
    view->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    CHECK(!M11_CsbV22Present_Draw(view, page));
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    CHECK(M11_CsbV22Present_Draw(view, page) && attempts == 7 && presents == 3);
    M11_CsbV22Present_Close();
    setenv("FIRESTAFF_CSB_SHARED_GL","1",1);
    /* Unsupported backend retains the CPU presenter. */
    CHECK(M11_CsbV22Present_Draw(view,page) && !shared_opens);
    shared_backend=1;
    CHECK(M11_CsbV22Present_Draw(view,page) && shared_presents==1 && !shared_reads);
    CHECK(resolve_capture() && shared_reads==1);
    CHECK(M11_CsbV22Present_Draw(view,page) && shared_presents==2);
    /* A source post overlay falls back to the CPU path. */
    shared_overlay=1;
    CHECK(M11_CsbV22Present_Draw(view,page) && shared_presents==2);
    shared_overlay=0;
    CHECK(M11_CsbV22Present_Draw(view,page) && shared_presents==3);
    /* Close resolves a pending capture while the producer still exists. */
    view->presentationMode=M12_PRESENTATION_V1_ORIGINAL;
    CHECK(!M11_CsbV22Present_Draw(view,page) && shared_reads==2 && shared_closes==1);
    view->presentationMode=M12_PRESENTATION_V22_MODERN;
    shared_supported=0;
    CHECK(M11_CsbV22Present_Draw(view,page) && shared_presents==3);
    M11_CsbV22Present_Close();
    CHECK(shared_closes==1);
    unsetenv("FIRESTAFF_CSB_SHARED_GL");
    free(profile);
    free(view);
    return 0;
}
