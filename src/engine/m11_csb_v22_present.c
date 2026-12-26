#include "m11_csb_v22_present.h"
#include "csb_v22_gl_frame_bridge.h"
#include "render_sdl_m11.h"

static CSB_V22_GLPresenter s_csb_v22_presenter;
static int s_csb_v22_last_pose_valid;
/* A failed GL context creation must not allocate a hidden window every
 * frame. Retry on a new profile, scale or presentation session. */
static const CSB_V1_BootProfile *s_csb_v22_unavailable_profile;
static int s_csb_v22_unavailable_scale;
static int s_csb_v22_level, s_csb_v22_x, s_csb_v22_y, s_csb_v22_dir;

void M11_CsbV22Present_Close(void)
{
    csb_v22_gl_presenter_close(&s_csb_v22_presenter);
    s_csb_v22_last_pose_valid = 0;
    s_csb_v22_unavailable_profile = NULL;
    s_csb_v22_unavailable_scale = 0;
}

int M11_CsbV22Present_Draw(const M11_GameViewState *view,
                           const unsigned char *indexed)
{
    static uint8_t rgba[320 * 4 * 200 * 4 * 4];
    uint8_t page_palette[256][3];
    const CSB_V1_BootProfile *profile;
    const CSB_V1_RuntimeProfile *runtime;
    int discontinuity, quads, scale = 2;

    /* F31 owns the source page and palette. Startup, utility and ending
     * pages keep their native presentation. The bridge replaces only C007. */
    if (!view || !view->active || !indexed || view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        view->presentationMode != M12_PRESENTATION_V22_MODERN ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile) ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA) ||
        !view->csbFmtownsDungeonPalettesValid ||
        view->csbState.startup_title_active || view->csbState.startup_entrance_active ||
        view->csbState.startup_entrance_opening_active ||
        view->csbState.startup_entrance_credits_active ||
        view->csbState.startup_import_utility_state ||
        view->csbFmtownsStoryActive || view->csbFmtownsSwooshActive ||
        view->csbFmtownsEndingActive || view->csbFmtownsResumeDialogActive ||
        view->csbFmtownsUtilityJapaneseActive || view->csbDiskMenuActive) {
        M11_CsbV22Present_Close();
        return 0;
    }
    runtime = &profile->runtime;
    if (!runtime->dungeon_handle || !M11_Render_CopyIndexedPaletteRgb6(page_palette)) {
        M11_CsbV22Present_Close();
        return 0;
    }
    /* Preserve the selected integer source-page scale. An unspecified or
     * nonintegral output size uses the normal two-times render target. */
    for (int candidate = 1; candidate <= 4; ++candidate)
        if (view->presentationWidth == 320 * candidate &&
            view->presentationHeight == 200 * candidate)
            scale = candidate;
    if (s_csb_v22_unavailable_profile == profile &&
        s_csb_v22_unavailable_scale == scale)
        return 0;
    s_csb_v22_unavailable_profile = NULL;
    s_csb_v22_unavailable_scale = 0;
    discontinuity = !s_csb_v22_last_pose_valid ||
        s_csb_v22_level != runtime->current_level ||
        s_csb_v22_x != runtime->party_x || s_csb_v22_y != runtime->party_y ||
        s_csb_v22_dir != runtime->party_dir;
    if (!csb_v22_gl_presenter_draw_with_endgame_flag(
            &s_csb_v22_presenter, 1, scale, discontinuity,
            view->endgameDoNotDrawFluxcages, profile, runtime,
            (const uint8_t (*)[3])page_palette, view->csbFmtownsDungeonRegistersRgb6,
            indexed, M11_FB_BYTES, M11_FB_WIDTH, rgba, sizeof(rgba), 320 * scale * 4,
            &quads)) {
        /* A rejected scene with an open session can be retried on the next
         * source frame. Only suppress repeated context creation failures. */
        if (!s_csb_v22_presenter.bridge.session.state) {
            s_csb_v22_unavailable_profile = profile;
            s_csb_v22_unavailable_scale = scale;
        }
        s_csb_v22_last_pose_valid = 0;
        return 0;
    }
    M11_Render_SetV2PresentationActive(0);
    M11_Render_SetModernPresentationActive(0);
    if (M11_Render_PresentRGBA(rgba, 320 * scale, 200 * scale) != M11_RENDER_OK) {
        s_csb_v22_last_pose_valid = 0;
        return 0;
    }
    s_csb_v22_level = runtime->current_level;
    s_csb_v22_x = runtime->party_x;
    s_csb_v22_y = runtime->party_y;
    s_csb_v22_dir = runtime->party_dir;
    s_csb_v22_last_pose_valid = 1;
    return 1;
}
