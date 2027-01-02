/* CSB Modern on every edition that has its pictures bound: start the game
 * from the original media, pass the title and entrance with real clicks and
 * present the first dungeon view through the host.
 *
 * Usage: test MEDIA EDITION [WIDTH HEIGHT [RENDERER]]
 * EDITION only names the output. Returns 77 without the media or OpenGL.
 * FIRESTAFF_CSB_EDITION_CAPTURE names a directory for PPM copies. They hold
 * original graphics, so keep them out of Git. */
#include "main_loop_m11.h"
#include "m11_csb_v22_present.h"
#include "m11_csb_v22_wide.h"
#include "../src/engine/m11_csb_loss.h"
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "csb_v22_scene_source.h"
#include "csb_v22_wide_hud.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STEP(x) do { if (!(x)) { fprintf(stderr, "line %d: %s (%s)\n", \
    __LINE__, #x, SDL_GetError()); goto done; } } while (0)

static M11_GameViewState view;
static const char *edition;

static int left(int x, int y)
{
    return M11_GameView_HandlePointerButton(&view, x, y, M11_DM1_MOUSE_MASK_LEFT) ==
        M11_GAME_INPUT_REDRAW;
}

static void capture(const char *name, const uint8_t *rgba, int w, int h)
{
    const char *directory = getenv("FIRESTAFF_CSB_EDITION_CAPTURE");
    char path[1024];
    if (!directory || !*directory || snprintf(path, sizeof(path), "%s/%s-%s-%dx%d.ppm",
            directory, edition, name, w, h) >= (int)sizeof(path)) return;
    FILE *file = fopen(path, "wb");
    if (!file) return;
    fprintf(file, "P6 %d %d 255\n", w, h);
    for (int i = 0; i < w * h; ++i) fwrite(rgba + (size_t)i * 4u, 1, 3, file);
    fclose(file);
}

/* Present the current page and count the colors in the dungeon aperture. A
 * page of original pixels has at most sixteen there, the 3D view hundreds.
 * Every HUD pixel must keep the color of its original pixel. */
static int present(const char *name, int modern)
{
    static uint8_t source[320 * 200], colors[320 * 200 * 4], seen[1 << 15];
    CSB_V22_WideHud hud;
    const uint8_t *rgba;
    int w, h, ox, oy, shades = 0;
    unsigned wrong = 0, checked = 0;
    csb_v1_boot_viewport_origin_pc34((const CSB_V1_BootProfile *)view.csbBootProfile, &ox, &oy);
    (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    memcpy(source, M11_Render_GetFramebuffer(), sizeof(source));
    (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150);
    rgba = M11_Render_GetPresentedRGBA(&w, &h);
    if (!rgba || !M11_Render_ExpandIndexedRGBA(source, 320, 200, colors, 320 * 4)) return 0;
    capture(name, rgba, w, h);
    const int wide = w * 200 != h * 320;
    if (wide && !csb_v22_wide_hud_layout(w, h, oy, &hud)) return 0;
    memset(seen, 0, sizeof(seen));
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        int sx = x * 320 / w, sy = y * 200 / h;
        const uint8_t *p = rgba + ((size_t)y * w + x) * 4u;
        if ((wide && !csb_v22_wide_hud_hit(&hud, x, y, &sx, &sy)) ||
            (sx >= ox && sx < ox + 224 && sy >= oy && sy < oy + 136)) {
            const int key = (p[0] >> 3) << 10 | (p[1] >> 3) << 5 | p[2] >> 3;
            shades += !seen[key];
            seen[key] = 1;
            continue;
        }
        const uint8_t *q = colors + (sy * 320 + sx) * 4;
        ++checked;
        for (int c = 0; c < 3; ++c) if (abs(p[c] - q[c]) > 4) { ++wrong; break; }
    }
    printf("%s %s: %dx%d, %d shades in the view, %u of %u HUD pixels differ\n",
           edition, name, w, h, shades, wrong, checked);
    return modern ? shades > 40 && !wrong && checked : shades <= 16;
}

/* A carried sword lies above the view and changes nothing else in it. */
static int carried(void)
{
    const int px = 112, py = 100, side = 18;
    uint8_t *kept = NULL;
    int w = 0, h = 0, w2 = 0, h2 = 0, inside = 0, outside = 0;
    view.pointerPositionKnown = 1;
    view.pointerX = px;
    view.pointerY = py;
    for (int carry = 0; carry < 2; ++carry) {
        view.leaderHandObjectPresent = carry;
        view.leaderHandThing = carry ? (unsigned short)(THING_TYPE_WEAPON << 10) : THING_NONE;
        view.leaderHandIconIndex = 39; /* A sword. */
        M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
        if (carry) M11_GameView_DrawLeaderHandCursor(&view, M11_Render_GetFramebuffer(), 320, 200);
        (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, px, py);
        const uint8_t *rgba = M11_Render_GetPresentedRGBA(carry ? &w2 : &w, carry ? &h2 : &h);
        if (!rgba) { free(kept); return 0; }
        if (!carry) {
            kept = malloc((size_t)w * h * 4u);
            if (!kept) return 0;
            memcpy(kept, rgba, (size_t)w * h * 4u);
            continue;
        }
        capture("carried", rgba, w2, h2);
        /* The wide view continues the HUD's opening at the same scale. */
        int ox, oy;
        csb_v1_boot_viewport_origin_pc34((const CSB_V1_BootProfile *)view.csbBootProfile, &ox, &oy);
        const int wide = M11_CsbV22Wide_Requested(), reach = side * h / 200;
        const int cx = wide ? (w - h * 8 / 5) / 2 + px * h / 200 : px * w / 320;
        const int cy = py * h / 200;
        if (w2 == w && h2 == h) for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
            const uint8_t *a = rgba + ((size_t)y * w + x) * 4u, *b = kept + ((size_t)y * w + x) * 4u;
            /* The HUD on the right may print the name of the object. */
            if (abs(x - cx) > h / 4 ||
                abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]) <= 180) continue;
            if (abs(x - cx) <= reach && abs(y - cy) <= reach) ++inside;
            else ++outside;
        }
        printf("%s carried: %d pixels at %d,%d and %d elsewhere\n", edition, inside, cx, cy, outside);
    }
    free(kept);
    view.leaderHandObjectPresent = 0;
    view.leaderHandThing = THING_NONE;
    /* Temporal antialiasing moves a few edge pixels between two frames. */
    return inside > 50 && outside * 20 < inside;
}

/* One dialog of the save menu: it must cover the dungeon and carry its
 * message and labels, gold on brown in every edition. */
static int dialog(const char *name, const uint8_t *before, int choices)
{
    const uint8_t *page = M11_Render_GetFramebuffer();
    int ox, oy, changed = 0, message = 0, labels = 0;
    if (!present(name, 0)) return 0;
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    csb_v1_boot_viewport_origin_pc34((const CSB_V1_BootProfile *)view.csbBootProfile, &ox, &oy);
    for (int y = 0; y < 136; ++y)
        for (int x = 0; x < 224; ++x) {
            const int i = (oy + y) * 320 + ox + x, color = page[i] & 15;
            changed += color != (before[i] & 15);
            /* The label with the keyboard focus is yellow. */
            if (color != 9 && color != 11) continue;
            if (y < 52) message += x > 12 && x < 212;
            else ++labels;
        }
    printf("%s %s: %d pixels changed, message %d, labels %d\n",
           edition, name, changed, message, labels);
    return view.dialogChoiceCount == choices && changed > 224 * 136 / 2 &&
        message > 200 && labels > 100;
}

/* C140 opens the save menu. Going back to the launcher asks first when the last save is old. */
static int dialogs(void)
{
    static uint8_t before[320 * 200];
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
    const uint32_t tick = profile->runtime.game_time;
    int ok;
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    memcpy(before, M11_Render_GetFramebuffer(), sizeof(before));
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_DISK_MENU);
    ok = view.csbDiskMenuActive && dialog("save-menu", before, 4);
    profile->runtime.game_time = view.loadGameTick + view.lastSaveTick + 200u;
    /* Atari ST and Amiga have no plain quit in this menu, so leave it and go
     * back from the game itself. */
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK);
    ok = ok && !view.csbDiskMenuActive;
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK);
    ok = ok && view.quitGuardActive == 2 && dialog("quit-question", before, 2);
    profile->runtime.game_time = tick;
    (void)M11_GameView_HandleInput(&view, M12_MENU_INPUT_BACK);
    return ok && !view.dialogOverlayActive && !view.csbDiskMenuActive;
}

/* ENDGAME.C F0444 in Modern: the last champion of a saved game dies, THE END
 * and the restart box follow as in Original, and a click on the box where the
 * window shows it loads the game again. */
static int party_death(void)
{
    CSB_V1_BootProfile *profile = (CSB_V1_BootProfile *)view.csbBootProfile;
    __typeof__(profile->runtime.party_state) *party = &profile->runtime.party_state;
    int end = 0, x = 0, y = 0, w, h, pw, ph;
    memset(&party->Champions[0], 0, sizeof(party->Champions[0]));
    memcpy(party->Champions[0].Name, "TEST", 5);
    party->Champions[0].CurrentHealth = party->Champions[0].MaximumHealth = 80;
    party->Champions[0].CurrentStamina = party->Champions[0].MaximumStamina = 600;
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) party->Champions[0].Slots[i] = THING_NONE;
    party->ChampionCount = 1;
    party->LeaderIndex = 0;
    profile->runtime.party_state_valid = 1;
    for (int i = 0; i < 8; ++i) (void)M11_GameView_AdvanceIdleTick(&view);
    if (!M11_GameView_QuickSave(&view)) return 0;
    profile->runtime.champion_pending_damage[0] = 900;
    for (int i = 0; i < 2000 && view.csbLossPhase != M11_CSB_LOSS_BUTTONS; ++i) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        if (view.csbLossPhase == M11_CSB_LOSS_END && !end++) {
            M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
            (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150);
        }
    }
    if (!end || view.csbLossPhase != M11_CSB_LOSS_BUTTONS) return 0;
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150);
    const uint8_t *rgba = M11_Render_GetPresentedRGBA(&w, &h);
    if (!rgba) return 0;
    capture("restart", rgba, w, h);
    /* The page lies in the middle of the window, and the 3D view is gone. */
    const int ww = M11_Render_GetWindowWidth(), wh = M11_Render_GetWindowHeight();
    const float scale = fminf((float)ww / 320.0f, (float)wh / 200.0f);
    if (M11_CsbV22Wide_MapPointer(1, 1, &x, &y) >= 0 ||
        !M11_Render_MapWindowToFramebuffer(ww / 2,
            (int)((float)wh / 2.0f + (152.0f - 100.0f) * scale), &x, &y) ||
        !M11_Render_GetContentSize(&pw, &ph) || pw * 200 != ph * 320) return 0;
    if (!left(x * 320 / pw, y * 200 / ph)) return 0;
    for (int i = 0; i < 100 && view.csbLossPhase; ++i) (void)M11_GameView_AdvanceIdleTick(&view);
    printf("%s party death: restarted with %d health\n", edition,
           party->Champions[0].CurrentHealth);
    return !view.csbLossPhase && !view.partyDead && party->Champions[0].CurrentHealth == 80;
}

/* The won game ends on whole pages, on Atari ST with the champions. */
static int victory(void)
{
    int w, h, x, y;
    ((CSB_V1_BootProfile *)view.csbBootProfile)->runtime.victory = 1;
    for (int i = 0; i < 60; ++i) {
        (void)M11_GameView_AdvanceIdleTick(&view);
        M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    }
    (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150);
    const uint8_t *rgba = M11_Render_GetPresentedRGBA(&w, &h);
    if (!rgba || !view.gameWon) return 0;
    capture("victory", rgba, w, h);
    if (M11_CsbV22Wide_MapPointer(1, 1, &x, &y) >= 0 || w * 200 != h * 320) return 0;
    /* The main loop asks for this after the 3D view has closed. */
    M11_CsbV22Present_Close();
    if (M11_CsbV22Wide_Gliding()) return 0;
    /* Smoothed, the page has more shades than the 32 colors of its palette,
     * in the same places. */
    (void)SDL_setenv_unsafe("FIRESTAFF_MODERN_HUD_SMOOTH", "1", 1);
    (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150);
    (void)SDL_setenv_unsafe("FIRESTAFF_MODERN_HUD_SMOOTH", "0", 1);
    rgba = M11_Render_GetPresentedRGBA(&w, &h);
    if (!rgba || w != 1280 || h != 800) return 0;
    capture("victory-smooth", rgba, w, h);
    uint8_t seen[4096] = { 0 };
    int shades = 0;
    for (int i = 0; i < w * h; ++i) {
        const int color = (rgba[i * 4] >> 4) << 8 | (rgba[i * 4 + 1] >> 4) << 4 | rgba[i * 4 + 2] >> 4;
        shades += !seen[color];
        seen[color] = 1;
    }
    printf("%s victory: %d shades\n", edition, shades);
    return shades > 32;
}

/* ENTRANCE.C F0438: between the opening doors lies the stone of the Modern
 * dungeon, in the same place as the corridor of Original. */
static int doorway(void)
{
    const int width = view.presentationWidth, height = view.presentationHeight;
    M11_CsbEntranceGap gap;
    uint8_t palette[16][3], seen[4096] = { 0 };
    int w, h, warm = 0, all = 0, shades = 0;
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    if (!M11_GameView_CsbEntranceGap(&view, &gap, palette) || gap.right - gap.left < 40) return 0;
    view.presentationMode = M12_PRESENTATION_V22_MODERN;
    view.presentationWidth = M11_Render_GetWindowWidth();
    view.presentationHeight = M11_Render_GetWindowHeight();
    (void)SDL_setenv_unsafe("FIRESTAFF_MODERN_HUD_SMOOTH", "1", 1);
    (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150);
    (void)SDL_setenv_unsafe("FIRESTAFF_MODERN_HUD_SMOOTH", "0", 1);
    const uint8_t *rgba = M11_Render_GetPresentedRGBA(&w, &h);
    view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    view.presentationWidth = width;
    view.presentationHeight = height;
    if (!rgba || w != 1280 || h != 800) return 0;
    capture("doorway", rgba, w, h);
    /* The floor is gray in Original and lit by the torch here. */
    for (int y = (gap.view_y + 100) * 4; y < (gap.view_y + 136) * 4; ++y)
        for (int x = gap.left * 4 + 8; x < gap.right * 4 - 8; ++x) {
            const uint8_t *p = rgba + ((size_t)y * w + x) * 4u;
            const int color = (p[0] >> 4) << 8 | (p[1] >> 4) << 4 | p[2] >> 4;
            ++all;
            warm += p[0] > p[2] + 12;
            shades += !seen[color];
            seen[color] = 1;
        }
    printf("%s doorway %d to %d: %d of %d pixels warm, %d shades\n",
           edition, gap.left, gap.right, warm, all, shades);
    M11_CsbV22Present_Close();
    return warm * 10 > all * 9 && shades > 40;
}

int main(int argc, char **argv)
{
    M11_GameLaunchSpec spec = {0};
    const CSB_V1_BootProfile *profile;
    int width = argc > 4 ? atoi(argv[3]) : 1280, height = argc > 4 ? atoi(argv[4]) : 800;
    int result = 1, clicked = 0, doors = 0;
    SDL_PathInfo info;
    if (argc < 3) return 2;
    if (!SDL_GetPathInfo(argv[1], &info)) return 77;
    edition = argv[2];
    /* Compare exact HUD colors. The smoothed page has its own test. */
    (void)SDL_setenv_unsafe("FIRESTAFF_MODERN_HUD_SMOOTH", "0", 1);
    (void)SDL_SetHint(SDL_HINT_RENDER_DRIVER, argc > 5 ? argv[5] : "opengl");
    if (M11_Render_InitWithWindowMode(width, height, M11_SCALE_FIT,
            M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK) return 77;
    spec.gameId = spec.sourceId = "csb";
    spec.title = "CHAOS STRIKES BACK";
    spec.dataDir = argv[1];
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    M11_GameView_Init(&view);
    STEP(M11_GameView_Start(&view, &spec));
    profile = (const CSB_V1_BootProfile *)view.csbBootProfile;
    STEP(profile);
    const int st = csb_v22_scene_variant_atari((int)profile->variant_id);
    const int a35 = profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
        profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI;
    M11_GameView_SetBootProbeMode(&view, 1);
    for (int i = 0; i < 20000; ++i) {
        const int entrance = view.csbState.startup_entrance_active;
        if (st ? view.csbAtariStRuntimeHandoffComplete :
            clicked && !entrance && !view.csbState.startup_title_active &&
            !view.csbState.startup_entrance_opening_active) break;
        if (i % 50 == 49) {
            if (view.csbAmigaAppbSelectionActive) (void)left(a35 ? 135 : 100, a35 ? 70 : 100);
            else if (entrance) clicked |= left(250, 50);
        }
        (void)M11_GameView_AdvanceIdleTick(&view);
        /* The Amiga leaves its language page after it has been drawn once. */
        M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
        if (!doors && view.csbState.startup_entrance_opening_active &&
            view.csbState.startup_entrance_opening_step >= (st ? 12 : 24)) {
            doors = 1;
            STEP(doorway());
        }
    }
    M11_GameView_SetBootProbeMode(&view, 0);
    STEP(doors);
    printf("%s: variant %d level %d at %d,%d facing %d\n", edition, (int)profile->variant_id,
           profile->runtime.current_level, profile->runtime.party_x,
           profile->runtime.party_y, profile->runtime.party_dir);
    STEP(!view.csbState.startup_entrance_active && !view.csbState.startup_title_active);
    STEP(present("original", 0));
    STEP(dialogs());
    view.presentationMode = M12_PRESENTATION_V22_MODERN;
    view.presentationWidth = width;
    view.presentationHeight = height;
    STEP(present("start", 1));
    STEP(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_RIGHT) == M11_GAME_INPUT_REDRAW);
    STEP(present("right", 1));
    STEP(carried());
    STEP(party_death());
    STEP(present("restarted", 1));
    STEP(victory());
    result = 0;
done:
    M11_CsbV22Present_Close();
    M11_GameView_Shutdown(&view);
    M11_Render_Shutdown();
    return result;
}
