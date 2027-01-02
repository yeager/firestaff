#include "m11_csb_v22_present.h"
#include "m11_csb_modern_hud.h"
#include "csb_v22_gl_frame_bridge.h"
#include "csb_v1_magic_map_presentation_pc34_compat.h"
#include "render_sdl_m11.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Wide presentation is independently tested with the real SDL/GL bridge. */
int M11_CsbV22Wide_Requested(void) { return 0; }
int M11_CsbV22Wide_Draw(const M11_GameViewState *v, const CSB_V1_BootProfile *p,
    const CSB_V1_RuntimeProfile *r, const uint8_t a[256][3],
    const uint8_t b[16][3], const uint8_t *i, int d)
{ (void)v; (void)p; (void)r; (void)a; (void)b; (void)i; (void)d; return 0; }
void M11_CsbV22Wide_Close(void) {}
/* The corridor behind the entrance doors has its test with original media. */
const uint8_t *M11_CsbV22Wide_Corridor(const CSB_V1_BootProfile *p, const uint8_t a[16][3])
{ (void)p; (void)a; return NULL; }
int M11_CsbV22Wide_HoldsCorridor(const CSB_V1_BootProfile *p) { (void)p; return 0; }
int M11_GameView_CsbEntranceGap(const M11_GameViewState *v, M11_CsbEntranceGap *gap,
    uint8_t palette[16][3])
{ (void)v; (void)gap; (void)palette; return 0; }
/* A carried object is lifted off the page and drawn over the 3D view. */
static int suspends, cursor_there, cursors;
void M11_CsbV22Wide_Suspend(void) { ++suspends; }
void M11_CsbV22Wide_SetCursor(const uint8_t icon[18*18], int left, int top, int x, int y)
{ (void)left; (void)top; (void)x; (void)y; cursors += icon != NULL; }
int M11_GameView_CsbModernCursor(const M11_GameViewState *v,
    const uint8_t indexed[320*200], uint8_t restored[320*200], uint8_t icon[18*18],
    int *left, int *top)
{
    (void)v;
    if (!cursor_there) return 0;
    memcpy(restored, indexed, 320*200);
    memset(icon, 0xff, 18*18);
    *left = *top = 100;
    return 1;
}
int M11_CsbModernDrawHud(const uint8_t *indexed, const uint8_t palette[256][3],
    int viewportX, int viewportY, int skipViewport, int scale, uint8_t *rgba)
{
    (void)indexed; (void)palette; (void)viewportX; (void)viewportY;
    (void)skipViewport; (void)scale; (void)rgba;
    return 0;
}

static int attempts, allow_open, presents, last_scale, presented_width, viewport_red;

/* Mock the SDL host and GPU owner to exercise presentation transitions.
 * The original-media GL probe independently checks the real shared texture. */
static int shared_backend, shared_supported = 1, shared_overlay, shared_presents;
static int shared_reads, shared_closes, shared_opens;
static float hdr_headroom, hdr_session_headroom;
static int hdr_presents, hdr_reject, hdr_reads;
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
float M11_Render_CsbHdrHeadroom(void) { return hdr_headroom; }
void M11_Render_ReleaseCsbHdr(void) {}
int csb_v22_gl_session_set_hdr_output(CSB_V22_GLSession *s, float headroom)
{ if (!s || !s->state) return 0; hdr_session_headroom = headroom; return 1; }
int csb_v22_gl_session_read_hdr(CSB_V22_GLSession *s, float *rgba, size_t count)
{
    if (!s || !s->state || !rgba || !count || !hdr_session_headroom) return 0;
    ++hdr_reads;
    return 1;
}
int M11_Render_PresentCsbHdr(const unsigned char *page, int pw, int ph,
    const float *viewport, int vw, int vh, int x, int y)
{
    if (!page || !viewport || pw != 320 * last_scale || ph != 200 * last_scale ||
        vw != 224 * last_scale || vh != 136 * last_scale || x != 0 ||
        y != 33 * last_scale) return 0;
    ++hdr_presents;
    return !hdr_reject;
}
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

/* The pictures of each edition have their own tests. */
static int scene_ready = 1;
int csb_v22_scene_source_prepare(CSB_V1_BootProfile *p) { (void)p; return scene_ready; }
const uint8_t *csb_v22_scene_graphics(const CSB_V1_BootProfile *p, size_t *size)
{ if (size) *size = 0; return p->fmtowns_graphics_bytes; }
/* Each bank of sixteen colors has its number as red. */
int M11_Render_CopyIndexedPaletteRgb8(uint8_t out[256][3])
{
    for (int i = 0; i < 256; ++i) {
        out[i][0] = (uint8_t)(i / 16 * 4);
        out[i][1] = out[i][2] = 0;
    }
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
    (void)profile; (void)runtime; (void)page_palette;
    viewport_red = viewport_palette[0][0];
    (void)page; (void)page_size; (void)stride; (void)rgba;
    (void)rgba_size; (void)rgba_stride; (void)quads;
    ++attempts;
    if (!allow_open) return 0;
    presenter->bridge.session.state = presenter;
    presenter->bridge.scale = scale;
    presenter->profile = profile;
    presenter->runtime = runtime;
    presenter->graphics = profile->fmtowns_graphics_bytes;
    presenter->executable = profile->fmtowns_executable_bytes;
    static uint8_t page_pixel[1280 * 800 * 4];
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
    /* Source-owned overlays cover C007. Neither the shared nor the
     * source-framed 3D presenter may consume these indexed pages. */
    {
        CSB_MagicMapPresentation map={0};
        view->csbMagicMapPresentation=&map;
        map.valid=1;
        CHECK(!M11_CsbV22Present_Draw(view,page) && attempts==0);
        map.valid=0;
        view->csbMagicMapPresentation=NULL;
    }
#define CHECK_OVERLAY(field) do { \
    view->field=1; \
    CHECK(!M11_CsbV22Present_Draw(view,page) && attempts==0); \
    view->field=0; \
} while (0)
    CHECK_OVERLAY(graphicsPopupActive);
    CHECK_OVERLAY(dialogOverlayActive);
    CHECK_OVERLAY(returnToMenuConfirmActive);
    CHECK_OVERLAY(quitGuardActive);
    CHECK_OVERLAY(csbDiskMenuActive);
    CHECK_OVERLAY(sessionTimerForcedPauseDialogActive);
    CHECK_OVERLAY(sessionTimerReminderOverlayActive);
    CHECK_OVERLAY(pauseReasons);
    CHECK_OVERLAY(resting);
    CHECK_OVERLAY(world.partyIsResting);
    CHECK_OVERLAY(candidateMirrorPanelActive);
    CHECK_OVERLAY(candidateMirrorRenameActive);
    CHECK_OVERLAY(v1InventoryDragActive);
    CHECK_OVERLAY(v1EyePressActive);
    CHECK_OVERLAY(dm1EyeDelayPending);
    CHECK_OVERLAY(dm1PressingMouth);
    CHECK_OVERLAY(dm1PressingClosedWall);
    CHECK_OVERLAY(v1FoodWaterPanelActive);
    CHECK_OVERLAY(v1ObjectDescriptionPanelActive);
    CHECK_OVERLAY(v1ChampionStatsPanelActive);
    CHECK_OVERLAY(dm1HeldChampionIconOrdinal);
#undef CHECK_OVERLAY
    /* The GPU scene waits for the panel to close. */
    CHECK(suspends == 22);
    profile->runtime.csbwin_party_sleeping=1;
    CHECK(!M11_CsbV22Present_Draw(view,page) && attempts==0);
    profile->runtime.csbwin_party_sleeping=0;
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
    view->leaderHandObjectPresent = cursor_there = 1;
    CHECK(M11_CsbV22Present_Draw(view, page) && attempts == 6 &&
          presents == 2 && cursors == 1);
    view->leaderHandObjectPresent = cursor_there = 0;
    attempts = 5;
    presents = 1;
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
    {
        CSB_MagicMapPresentation map={0};
        int before=attempts;
        view->csbMagicMapPresentation=&map;
        /* The inventory covers the dungeon with any panel in it. */
        view->inventoryPanelActive=1;
        CHECK(!M11_CsbV22Present_Draw(view,page) && attempts==before);
        view->inventoryPanelActive=0;
        CHECK(M11_CsbV22Present_Draw(view,page) && attempts==before+1);
        map.valid=1;
        CHECK(!M11_CsbV22Present_Draw(view,page) && attempts==before+1);
        map.valid=0;
        CHECK(M11_CsbV22Present_Draw(view,page) && attempts==before+2);
        view->csbMagicMapPresentation=NULL;
        M11_CsbV22Present_Close();
    }
    unsetenv("FIRESTAFF_CSB_SHARED_GL");
    /* A rejected HDR upload must restore SDR and redraw the same frame. */
    CHECK(M11_CsbV22Present_Draw(view, page));
    hdr_headroom = 4.0f;
    CHECK(M11_CsbV22Present_Draw(view, page) && hdr_presents == 1 &&
          hdr_reads == 1 && hdr_session_headroom == 4.0f);
    int before_sdr = presents, before_draw = attempts;
    hdr_reject = 1;
    CHECK(M11_CsbV22Present_Draw(view, page) && hdr_presents == 2 &&
          hdr_reads == 2 && hdr_session_headroom == 0.0f &&
          presents == before_sdr + 1 && attempts == before_draw + 2);
    hdr_headroom = 0.0f;
    M11_CsbV22Present_Close();
    /* The Atari ST and Amiga take the bank under the middle of the view,
     * and their start pages stay as they are. */
    memset(page, 0x30, sizeof(page));
    view->csbFmtownsDungeonPalettesValid = 0;
    CHECK(!M11_CsbV22Present_Draw(view, page));
    profile->variant_id = CSB_V1_VARIANT_AMIGA31_EN;
    CHECK(M11_CsbV22Present_Draw(view, page) && viewport_red == 3);
    view->csbAmigaAppbSelectionActive = 1;
    CHECK(!M11_CsbV22Present_Draw(view, page));
    view->csbAmigaAppbSelectionActive = 0;
    profile->variant_id = CSB_V1_VARIANT_ST21_EN;
    CHECK(!M11_CsbV22Present_Draw(view, page));
    view->csbAtariStRuntimeHandoffComplete = 1;
    CHECK(M11_CsbV22Present_Draw(view, page));
    scene_ready = 0;
    CHECK(!M11_CsbV22Present_Draw(view, page));
    scene_ready = 1;
    profile->variant_id = CSB_V1_VARIANT_REFERENCE_I34_EN;
    CHECK(!M11_CsbV22Present_Draw(view, page));
    M11_CsbV22Present_Close();
    free(profile);
    free(view);
    return 0;
}
