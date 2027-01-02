#include "m11_csb_v22_present.h"
#include "csb_v22_scene_source.h"
#include "m11_csb_loss.h"
#include "m11_csb_modern_cursor.h"
#include "m11_csb_v22_wide.h"
#include "m11_csb_modern_hud.h"
#include "csb_v22_gl_frame_bridge.h"
#include "csb_v1_magic_map_presentation_pc34_compat.h"
#include "render_sdl_m11.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>


static CSB_V22_GLPresenter s_csb_v22_presenter;
static float *s_hdr_pixels;
static size_t s_hdr_capacity;
static void *s_hdr_session;
static float s_hdr_headroom;
/* The shared session is separate from the CPU fallback. A wrapped SDL
 * texture is released before its producer is closed. */
static struct {
    CSB_V22_GLSession session;
    const CSB_V1_BootProfile *profile;
    const CSB_V1_RuntimeProfile *runtime;
    const uint8_t *graphics, *executable;
    int scale, origin_x, origin_y;
    uint8_t indices[320 * 200], palette[256][3];
} s_shared;

static int capture_shared(void *context, unsigned char *pixels, size_t size, int stride)
{
    int scale = s_shared.scale, width = 224 * scale, height = 136 * scale;
    uint8_t *viewport;
    (void)context;
    if (!pixels || scale < 1 || stride < 320 * scale * 4 ||
        size < (size_t)stride * 200 * scale) return 0;
    viewport = malloc((size_t)width * height * 4u);
    if (!viewport) return 0;
    if (!csb_v22_gl_session_read_shared(&s_shared.session, viewport,
                                         (size_t)width * height * 4u)) {
        free(viewport);
        return 0;
    }
    for (int y = 0; y < 200 * scale; ++y) {
        uint8_t *row = pixels + (size_t)y * stride;
        for (int x = 0; x < 320 * scale; ++x) {
            unsigned int index = s_shared.indices[(y / scale) * 320 + x / scale];
            for (int c = 0; c < 3; ++c) {
                uint8_t v = s_shared.palette[index][c];
                row[x*4+c] = (uint8_t)((v << 2) | (v >> 4));
            }
            row[x*4+3] = 255;
        }
    }
    for (int y = 0; y < height; ++y)
        memcpy(pixels + (size_t)(s_shared.origin_y * scale + y) * stride +
               s_shared.origin_x * scale * 4, viewport + (size_t)y * width * 4,
               (size_t)width * 4);
    free(viewport);
    return 1;
}

static void close_shared(void)
{
    if (s_shared.session.state) {
        M11_Render_ReleaseSharedGL();
        csb_v22_gl_session_close(&s_shared.session);
    }
    memset(&s_shared, 0, sizeof(s_shared));
}

/* The opt-in path only replaces the aperture. Unsupported backends,
 * source post overlays and non-unit brightness retain the CPU presenter. */
static int draw_shared(const CSB_V1_BootProfile *profile,
    const CSB_V1_RuntimeProfile *runtime, const uint8_t palette[256][3],
    const uint8_t viewport_palette[16][3], const uint8_t *indexed,
    int scale, int discontinuity, int suppress_fluxcages)
{
    const char *enabled = getenv("FIRESTAFF_CSB_SHARED_GL");
    int quads, ox, oy;
    unsigned int texture;
    float projection[16];
    if (!enabled || strcmp(enabled, "1") != 0 ||
        !csb_v22_gl_session_shared_extent_supported(224 * scale, 136 * scale)) return 0;
    for (int i = 0; i < 256; ++i)
        for (int c = 0; c < 3; ++c)
            if (palette[i][c] > 63) return 0;
    if (s_shared.session.state &&
        (s_shared.profile != profile || s_shared.runtime != runtime ||
         s_shared.graphics != csb_v22_scene_graphics(profile, NULL) ||
         s_shared.executable != profile->fmtowns_executable_bytes ||
         s_shared.scale != scale)) close_shared();
    if (s_shared.session.state &&
        !csb_v22_gl_session_shared_supported(&s_shared.session)) return 0;
    if (!M11_Render_BeginSharedGL()) return 0;
    if (!s_shared.session.state) {
        int opened = csb_v22_gl_session_open_shared(&s_shared.session, 224 * scale,
            136 * scale, profile, viewport_palette);
        if (!opened || !csb_v22_gl_session_set_temporal_aa(&s_shared.session, 1) ||
            !csb_v22_gl_session_set_motion_blur(&s_shared.session, 0.15f)) {
            close_shared();
            return 0;
        }
        s_shared.profile = profile;
        s_shared.runtime = runtime;
        s_shared.graphics = csb_v22_scene_graphics(profile, NULL);
        s_shared.executable = profile->fmtowns_executable_bytes;
        s_shared.scale = scale;
    }
    if (!csb_v22_gl_session_shared_supported(&s_shared.session)) return 0;
    if ((discontinuity && !csb_v22_gl_session_reset_temporal_aa(&s_shared.session)) ||
        !csb_v22_gl_session_set_fluxcages_suppressed(&s_shared.session, suppress_fluxcages) ||
        !csb_v22_gl_frame_bridge_projection(224 * scale, 136 * scale, projection))
        return 0;
    texture = csb_v22_gl_session_draw_shared(&s_shared.session, profile, runtime,
                                              viewport_palette, projection, &quads);
    if (!texture) return 0;
    csb_v1_boot_viewport_origin_pc34(profile, &ox, &oy);
    memcpy(s_shared.indices, indexed, sizeof(s_shared.indices));
    memcpy(s_shared.palette, palette, sizeof(s_shared.palette));
    s_shared.origin_x = ox;
    s_shared.origin_y = oy;
    return M11_Render_PresentSharedGL(texture, 224 * scale, 136 * scale, scale,
        ox, oy, indexed, palette, capture_shared, NULL);
}
static int s_csb_v22_last_pose_valid;
static int s_csb_v22_was_shared;
/* A failed GL context creation must not allocate a hidden window every
 * frame. Retry on a new profile, scale or presentation session. */
static const CSB_V1_BootProfile *s_csb_v22_unavailable_profile;
static int s_csb_v22_unavailable_scale;
static int s_csb_v22_level, s_csb_v22_x, s_csb_v22_y, s_csb_v22_dir;

void M11_CsbV22Present_Close(void)
{
    M11_Render_ReleaseCsbHdr();
    M11_CsbV22Wide_Close();
    close_shared();
    csb_v22_gl_presenter_close(&s_csb_v22_presenter);
    free(s_hdr_pixels);
    s_hdr_pixels = NULL;
    s_hdr_capacity = 0;
    s_hdr_session = NULL;
    s_hdr_headroom = 0.0f;
    s_csb_v22_last_pose_valid = 0;
    s_csb_v22_was_shared = 0;
    s_csb_v22_unavailable_profile = NULL;
    s_csb_v22_unavailable_scale = 0;
}

/* These source-owned pages and panels can cover the F31 C007 aperture.
 * Neither 3D presenter composites them. Keep the indexed page intact
 * until their source presentation owner releases the overlay. */
static int source_overlay_active(const M11_GameViewState *view,
                                  const CSB_V1_BootProfile *profile)
{
    const CSB_MagicMapPresentation *map=view->csbMagicMapPresentation;
    return view->graphicsPopupActive || view->dialogOverlayActive ||
        view->returnToMenuConfirmActive || view->quitGuardActive ||
        view->csbDiskMenuActive || view->dm1SaveDiskMenuStage ||
        view->sessionTimerForcedPauseDialogActive ||
        view->sessionTimerReminderOverlayActive || view->pauseReasons ||
        view->resting || view->world.partyIsResting ||
        profile->runtime.csbwin_party_sleeping ||
        /* C017 fills the aperture whatever its panel holds: PANEL.C F0347
         * shows a chest or a scroll there instead of food and water. */
        view->inventoryPanelActive ||
        view->candidateMirrorPanelActive || view->candidateMirrorRenameActive ||
        view->v1InventoryDragActive ||
        view->v1EyePressActive || view->dm1EyeDelayPending ||
        view->dm1PressingMouth || view->dm1PressingClosedWall ||
        view->v1FoodWaterPanelActive || view->v1ObjectDescriptionPanelActive ||
        view->v1ChampionStatsPanelActive ||
        view->dm1HeldChampionIconOrdinal || (map && map->valid);
}

/* Replace the bridge's repeated HUD pixels. The dungeon aperture is kept.
 * A declined page leaves the original pixels in place. */
static void smooth_page_hud(const CSB_V1_BootProfile *profile,
    const uint8_t *indexed, const uint8_t palette[256][3], int scale)
{
    int ox, oy;
    csb_v1_boot_viewport_origin_pc34(profile, &ox, &oy);
    (void)M11_CsbModernDrawHud(indexed, palette, ox, oy, 1, scale,
                               s_csb_v22_presenter.bridge.page_rgba);
}

/* Put the cursor back above the 3D view and the HUD. */
static void draw_held_page(const uint8_t *icon, int left, int top,
    uint8_t palette[256][3], int scale)
{
    const int side = 18 * scale;
    if (icon) M11_CsbModernCursorBlend(
        M11_CsbModernCursorImage(icon, (const uint8_t (*)[3])palette, scale), side,
        left * scale, top * scale,
        s_csb_v22_presenter.bridge.page_rgba, 320 * scale, 200 * scale,
        (size_t)320 * scale * 4u);
}

static int draw_held_hdr(const uint8_t *icon, int left, int top,
    uint8_t palette[256][3], int scale)
{
    const int side = 18 * scale;
    if (icon) M11_CsbModernCursorBlendHdr(
        M11_CsbModernCursorImage(icon, (const uint8_t (*)[3])palette, scale), side,
        left * scale, top * scale,
        s_hdr_pixels, 224 * scale, 136 * scale, (size_t)224 * scale * 4u);
    return 1;
}

/* The colors of the page and of the dungeon aperture in it. FM Towns keeps
 * the dungeon registers apart. The Amiga (EXEC.C F0508) and the Atari ST
 * (BASE.C, timer B) change registers part way down the screen, which the
 * page stores as a bank number in the high nibble of each pixel. */
static int page_palettes(const M11_GameViewState *view, const CSB_V1_BootProfile *profile,
    const uint8_t *indexed, uint8_t page[256][3], uint8_t viewport[16][3])
{
    int ox, oy, bank;
    if (csb_v22_scene_variant_fmtowns((int)profile->variant_id)) {
        memcpy(viewport, view->csbFmtownsDungeonRegistersRgb6, 16 * 3);
        return M11_Render_CopyIndexedPaletteRgb6(page);
    }
    /* The displayed RGB8 is exact for 3-bit and 4-bit registers. */
    if (!M11_Render_CopyIndexedPaletteRgb8(page)) return 0;
    for (int i = 0; i < 256; ++i) for (int c = 0; c < 3; ++c) page[i][c] >>= 2;
    csb_v1_boot_viewport_origin_pc34(profile, &ox, &oy);
    bank = indexed[(oy + 68) * M11_FB_WIDTH + ox + 112] >> 4;
    memcpy(viewport, page[bank * 16], 16 * 3);
    return 1;
}

/* ENDGAME.C F0444 darkens the last dungeon page in 8 VBlanks on Atari ST and
 * 15 on Amiga. Returns how far that is, 0 to 1, or -1 outside that fade. */
static float page_fade(const M11_GameViewState *view, const CSB_V1_BootProfile *profile)
{
    const int atari = csb_v22_scene_variant_atari((int)profile->variant_id);
    if (view->csbLossPhase == M11_CSB_LOSS_FADE_OUT)
        return fminf(1.0f, (float)view->csbLossTicks / (atari ? 8.0f : 15.0f));
    if (atari && view->gameWon && view->csbStVictoryStep < M11_CSB_ST_FADE_VBLANKS)
        return (float)view->csbStVictoryStep / (float)M11_CSB_ST_FADE_VBLANKS;
    return -1.0f;
}

static int present_dungeon(const M11_GameViewState *view, const unsigned char *indexed)
{
    uint8_t page_palette[256][3], viewport_palette[16][3];
    const CSB_V1_BootProfile *profile;
    const CSB_V1_RuntimeProfile *runtime;
    int discontinuity, quads, scale;
    float hdr_headroom;

    /* F31 owns the source page and palette. Startup, utility and ending
     * pages keep their native presentation. The bridge replaces only C007. */
    if (!view || !view->active || !indexed || view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        view->presentationMode != M12_PRESENTATION_V22_MODERN ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile) ||
        !csb_v22_scene_variant_supported((int)profile->variant_id) ||
        (csb_v22_scene_variant_fmtowns((int)profile->variant_id) &&
         !view->csbFmtownsDungeonPalettesValid) ||
        !csb_v22_scene_source_prepare((CSB_V1_BootProfile *)view->csbBootProfile) ||
        view->csbState.startup_title_active || view->csbState.startup_entrance_active ||
        view->csbState.startup_entrance_opening_active ||
        view->csbState.startup_entrance_credits_active ||
        view->csbState.startup_import_utility_state ||
        view->csbFmtownsStoryActive || view->csbFmtownsSwooshActive ||
        view->csbFmtownsEndingActive || view->csbFmtownsResumeDialogActive ||
        /* The pages after the last dungeon page fill the window, also the
         * champions of a won game on Atari ST. */
        ((view->csbLossPhase > M11_CSB_LOSS_SCREAM || view->gameWon) &&
         page_fade(view, profile) < 0.0f) ||
        view->csbAmigaEndaActive || view->csbAmigaAppbSelectionActive ||
        view->csbEntranceCreditsFadePhase || view->csbAtariStTitleEntranceFadePhase ||
        (csb_v22_scene_variant_atari((int)profile->variant_id) &&
         !view->csbAtariStRuntimeHandoffComplete) ||
        view->csbFmtownsUtilityJapaneseActive) {
        /* The scene of the entrance corridor goes on into the game. */
        if (!M11_CsbV22Wide_HoldsCorridor(view ?
                (const CSB_V1_BootProfile *)view->csbBootProfile : NULL) ||
            view->csbState.startup_title_active || view->csbFmtownsStoryActive ||
            view->csbFmtownsSwooshActive || view->gameWon || view->csbLossPhase ||
            view->presentationMode != M12_PRESENTATION_V22_MODERN)
            M11_CsbV22Present_Close();
        return 0;
    }
    /* A panel or an open menu covers the dungeon for a moment. Keep the GPU
     * scene, because opening it again compiles shaders and carves stone. */
    if (source_overlay_active(view,profile)) {
        M11_CsbV22Wide_Suspend();
        s_csb_v22_last_pose_valid = 0;
        return 0;
    }
    static uint8_t restored[320 * 200], icon[18 * 18];
    const uint8_t *held = NULL;
    int held_x = 0, held_y = 0;
    if (M11_GameView_CsbModernCursor(view, indexed, restored, icon, &held_x, &held_y)) {
        indexed = restored;
        held = icon;
    }
    M11_CsbV22Wide_SetCursor(held, held_x, held_y, view->pointerX, view->pointerY);
    runtime = &profile->runtime;
    if (!runtime->dungeon_handle || !page_palettes(view, profile, indexed,
            page_palette, viewport_palette)) {
        M11_CsbV22Present_Close();
        return 0;
    }
    /* Select the scene resolution from the configured output size.
     * The bounded multiplier retains the original HUD and camera framing
     * on ultrawide displays. */
    scale = csb_v22_modern_scale_for_output(view->presentationWidth,
                                            view->presentationHeight);
    if (s_csb_v22_unavailable_profile == profile &&
        s_csb_v22_unavailable_scale == scale)
        return 0;
    s_csb_v22_unavailable_profile = NULL;
    s_csb_v22_unavailable_scale = 0;
    discontinuity = !s_csb_v22_last_pose_valid ||
        s_csb_v22_level != runtime->current_level ||
        s_csb_v22_x != runtime->party_x || s_csb_v22_y != runtime->party_y ||
        s_csb_v22_dir != runtime->party_dir;
    M11_Render_SetV2PresentationActive(0);
    M11_Render_SetModernPresentationActive(0);
    hdr_headroom = M11_Render_CsbHdrHeadroom();
    /* Wide output owns its HDR session; use SDR for a source-framed fallback. */
    if (M11_CsbV22Wide_Requested()) hdr_headroom = 0.0f;
    if (s_csb_v22_presenter.bridge.session.state &&
        (s_csb_v22_presenter.profile != profile ||
         s_csb_v22_presenter.runtime != runtime ||
         s_csb_v22_presenter.graphics != csb_v22_scene_graphics(profile, NULL) ||
         s_csb_v22_presenter.executable != profile->fmtowns_executable_bytes ||
         s_csb_v22_presenter.bridge.scale != scale))
        M11_Render_ReleaseCsbHdr();
    if (s_hdr_session != s_csb_v22_presenter.bridge.session.state) {
        s_hdr_session = NULL;
        s_hdr_headroom = 0.0f;
    }
    if (s_csb_v22_presenter.bridge.session.state &&
        s_csb_v22_presenter.profile == profile &&
        s_csb_v22_presenter.runtime == runtime &&
        s_csb_v22_presenter.graphics == csb_v22_scene_graphics(profile, NULL) &&
        s_csb_v22_presenter.executable == profile->fmtowns_executable_bytes &&
        s_csb_v22_presenter.bridge.scale == scale && hdr_headroom != s_hdr_headroom) {
        if (csb_v22_gl_session_set_hdr_output(&s_csb_v22_presenter.bridge.session, hdr_headroom)) {
            s_hdr_session = s_csb_v22_presenter.bridge.session.state;
            s_hdr_headroom = hdr_headroom;
            discontinuity = 1;
        }
    }
    if (M11_CsbV22Wide_Requested()) {
        close_shared();
        if (M11_CsbV22Wide_Draw(view,profile,runtime,
                (const uint8_t (*)[3])page_palette,viewport_palette,
                indexed,discontinuity || !s_csb_v22_was_shared)) {
            s_csb_v22_was_shared = 1;
            goto presented;
        }
        /* Unsupported scenes and backends use the existing source-framed
         * presenter. Avoid reopening a second shared session each frame. */
    } else {
        M11_CsbV22Wide_Close();
        if (!s_hdr_headroom && !held && draw_shared(profile, runtime, page_palette, viewport_palette,
                        indexed, scale, discontinuity || !s_csb_v22_was_shared,
                        view->endgameDoNotDrawFluxcages)) {
            s_csb_v22_was_shared = 1;
            goto presented;
        }
    }
    discontinuity |= s_csb_v22_was_shared;
    s_csb_v22_was_shared = 0;
    if (!csb_v22_gl_presenter_draw_with_endgame_flag(
            &s_csb_v22_presenter, 1, scale, discontinuity,
            view->endgameDoNotDrawFluxcages, profile, runtime,
            (const uint8_t (*)[3])page_palette, viewport_palette,
            indexed, M11_FB_BYTES, M11_FB_WIDTH, NULL, 0, 0,
            &quads) &&
        !(s_hdr_headroom && s_hdr_session == s_csb_v22_presenter.bridge.session.state &&
          csb_v22_gl_session_set_hdr_output(&s_csb_v22_presenter.bridge.session, 0.0f) &&
          (s_hdr_headroom = 0.0f, 1) &&
          csb_v22_gl_presenter_draw_with_endgame_flag(
            &s_csb_v22_presenter, 1, scale, 1,
            view->endgameDoNotDrawFluxcages, profile, runtime,
            (const uint8_t (*)[3])page_palette, viewport_palette,
            indexed, M11_FB_BYTES, M11_FB_WIDTH, NULL, 0, 0, &quads))) {
        /* A rejected scene with an open session can be retried on the next
         * source frame. Only suppress repeated context creation failures. */
        if (!s_csb_v22_presenter.bridge.session.state) {
            s_csb_v22_unavailable_profile = profile;
            s_csb_v22_unavailable_scale = scale;
        }
        s_csb_v22_last_pose_valid = 0;
        return 0;
    }
    smooth_page_hud(profile, indexed, (const uint8_t (*)[3])page_palette, scale);
    draw_held_page(held, held_x, held_y, page_palette, scale);
    M11_Render_SetV2PresentationActive(0);
    M11_Render_SetModernPresentationActive(0);
    if (s_hdr_headroom && s_hdr_session == s_csb_v22_presenter.bridge.session.state) {
        size_t count = (size_t)224 * scale * 136 * scale * 4;
        int ox, oy;
        if (count > s_hdr_capacity) {
            M11_Render_ReleaseCsbHdr();
            float *pixels = realloc(s_hdr_pixels, count * sizeof(*pixels));
            if (pixels) {
                s_hdr_pixels = pixels;
                s_hdr_capacity = count;
            }
        }
        csb_v1_boot_viewport_origin_pc34(profile, &ox, &oy);
        if (count <= s_hdr_capacity && ox >= 0 && oy >= 0 &&
            csb_v22_gl_session_read_hdr(&s_csb_v22_presenter.bridge.session, s_hdr_pixels, count) &&
            draw_held_hdr(held, held_x - ox, held_y - oy, page_palette, scale) &&
            M11_Render_PresentCsbHdr(s_csb_v22_presenter.bridge.page_rgba,
                320 * scale, 200 * scale, s_hdr_pixels, 224 * scale, 136 * scale,
                ox * scale, oy * scale)) goto presented;
        /* Restore the byte readback and redraw this frame before SDR fallback. */
        if (!csb_v22_gl_session_set_hdr_output(&s_csb_v22_presenter.bridge.session, 0.0f))
            return 0;
        s_hdr_headroom = 0.0f;
        if (!csb_v22_gl_presenter_draw_with_endgame_flag(
                &s_csb_v22_presenter, 1, scale, 1,
                view->endgameDoNotDrawFluxcages, profile, runtime,
                (const uint8_t (*)[3])page_palette, viewport_palette,
                indexed, M11_FB_BYTES, M11_FB_WIDTH, NULL, 0, 0, &quads)) return 0;
        smooth_page_hud(profile, indexed, (const uint8_t (*)[3])page_palette, scale);
        draw_held_page(held, held_x, held_y, page_palette, scale);
    }
    if (M11_Render_PresentRGBA(s_csb_v22_presenter.bridge.page_rgba, 320 * scale, 200 * scale) != M11_RENDER_OK) {
        s_csb_v22_last_pose_valid = 0;
        return 0;
    }
presented:
    s_csb_v22_level = runtime->current_level;
    s_csb_v22_x = runtime->party_x;
    s_csb_v22_y = runtime->party_y;
    s_csb_v22_dir = runtime->party_dir;
    s_csb_v22_last_pose_valid = 1;
    return 1;
}

int M11_CsbV22Present_Draw(const M11_GameViewState *view,
                           const unsigned char *indexed)
{
    CSB_V1_BootProfile *profile = view && view->sourceKind == M11_GAME_SOURCE_CSB_BOOT
        ? (CSB_V1_BootProfile *)view->csbBootProfile : NULL;
    const float fade = profile ? page_fade(view, profile) : -1.0f;
    if (!(fade > 0.0f)) return present_dungeon(view, indexed);
    /* The walls follow the light rows, not the palette. */
    const int row = profile->runtime.dungeon_view_palette_index;
    const int dark = (int)(fade * 5.0f + 0.5f);
    if (dark > row) profile->runtime.dungeon_view_palette_index = dark;
    const int drawn = present_dungeon(view, indexed);
    profile->runtime.dungeon_view_palette_index = row;
    return drawn;
}

#define MAX3(a, b, c) ((a) > (b) ? ((a) > (c) ? (a) : (c)) : ((b) > (c) ? (b) : (c)))
#define MIN3(a, b, c) ((a) < (b) ? ((a) < (c) ? (a) : (c)) : ((b) < (c) ? (b) : (c)))

int M11_CsbV22Present_DrawCorridor(const M11_GameViewState *view, uint8_t *rgba)
{
    enum { S = M11_CSB_CORRIDOR_SCALE };
    M11_CsbEntranceGap gap;
    uint8_t palette[16][3];
    const uint8_t *corridor;
    CSB_V1_BootProfile *profile;
    if (!M11_GameView_CsbEntranceGap(view, &gap, palette) ||
        !(profile = (CSB_V1_BootProfile *)view->csbBootProfile) ||
        !csb_v22_scene_variant_supported((int)profile->variant_id) ||
        !csb_v22_scene_source_prepare(profile) ||
        (!rgba && M11_CsbV22Wide_HoldsCorridor(profile)) ||
        !(corridor = M11_CsbV22Wide_Corridor(profile, (const uint8_t (*)[3])palette))) return 0;
    if (!rgba) return 1;
    if (gap.right <= gap.left) return 1;
    for (int y = gap.view_y * S; y < gap.bottom * S && y < 200 * S; ++y) {
        const uint8_t *from = corridor +
            ((size_t)(y - gap.view_y * S) * M11_CSB_CORRIDOR_WIDTH * S) * 4u;
        uint8_t *to = rgba + ((size_t)y * 320 * S) * 4u;
        memcpy(to + (size_t)gap.left * S * 4u, from + (size_t)gap.left * S * 4u,
               (size_t)(gap.right - gap.left) * S * 4u);
        /* C004 draws the gray wall on between the brown teeth of the jamb,
         * beside the 224 columns of the view. */
        for (int x = 224 * S; x < M11_CSB_CORRIDOR_WIDTH * S; ++x) {
            uint8_t *page = to + (size_t)x * 4u;
            const int high = MAX3(page[0], page[1], page[2]);
            const int low = MIN3(page[0], page[1], page[2]);
            int part = (high - 40) * 8;          /* Black stays, */
            if (part > 256) part = 256;
            part -= (high - low - 8) * 8 > 0 ? (high - low - 8) * 8 : 0; /* and brown. */
            if (part <= 0) continue;
            for (int c = 0; c < 3; ++c)
                page[c] = (uint8_t)((page[c] * (256 - part) + from[x * 4 + c] * part) >> 8);
        }
    }
    return 1;
}
