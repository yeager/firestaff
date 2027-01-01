/* Original F31 HUD pages through the real host presenter. Modern mode must
 * smooth the artwork without moving any of it, on the framed pages and on
 * the wide view's HUD strips, and Original mode must keep source colors. Set
 * FIRESTAFF_MODERN_HUD_CAPTURE to a directory to write the pages as PPM. */
#include "main_loop_m11.h"
#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "csb_v1_fmtowns_game.h"
#include "csb_v22_wide_hud.h"
#include "m11_neural_view.h"
#include "render_sdl_m11.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static M11_GameViewState view;
static CSB_V1_BootProfile *profile;
static const char *language = "en";
static int width = 1280, height = 800;

static void capture(const char *name, const uint8_t *rgba, int w, int h)
{
    const char *directory = getenv("FIRESTAFF_MODERN_HUD_CAPTURE");
    char path[1024];
    if (!directory || !*directory || snprintf(path, sizeof(path), "%s/csb-%s-%s-%d.ppm",
            directory, language, name, h) >= (int)sizeof(path)) return;
    FILE *file = fopen(path, "wb");
    if (!file) return;
    fprintf(file, "P6 %d %d 255\n", w, h);
    for (int i = 0; i < w * h; ++i) fwrite(rgba + (size_t)i * 4u, 1, 3, file);
    fclose(file);
}

/* Average the display pixels over each source pixel, using the pointer map
 * of the page. The averages must lead back to the source page. */
static int page(const char *name, int whole, int wide, int smooth)
{
    static uint8_t source[320 * 200], colors[320 * 200 * 4];
    static uint32_t sum[320 * 200][3], count[320 * 200];
    static uint8_t mixed[320 * 200];
    CSB_V22_WideHud hud;
    int w, h, ox, oy;
    (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
    memcpy(source, M11_Render_GetFramebuffer(), sizeof(source));
    Uint64 start = SDL_GetPerformanceCounter();
    /* The wide view has its own pointer map, checked below per pixel. */
    if (!M11_MainLoop_TestPresentDm1ModernGameFrame(&view, 270, 150) && !wide) {
        fprintf(stderr, "%s: presentation or pointer round trip failed\n", name);
        return 0;
    }
    const double ms = 1000.0 * (double)(SDL_GetPerformanceCounter() - start) /
        (double)SDL_GetPerformanceFrequency();
    const uint8_t *rgba = M11_Render_GetPresentedRGBA(&w, &h);
    if (!rgba || !M11_Render_ExpandIndexedRGBA(source, 320, 200, colors, 320 * 4)) return 0;
    capture(name, rgba, w, h);
    csb_v1_boot_viewport_origin_pc34(profile, &ox, &oy);
    if (wide ? w != width || h != height || !csb_v22_wide_hud_layout(w, h, oy, &hud) :
               w % 320 || w / 320 * 200 != h) {
        fprintf(stderr, "%s: unexpected %dx%d presentation\n", name, w, h);
        return 0;
    }
    memset(sum, 0, sizeof(sum));
    memset(count, 0, sizeof(count));
    memset(mixed, 0, sizeof(mixed));
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        int sx = x * 320 / w, sy = y * 200 / h;
        if (wide && !csb_v22_wide_hud_hit(&hud, x, y, &sx, &sy)) continue;
        const uint8_t *p = rgba + ((size_t)y * w + x) * 4u;
        const int cell = sy * 320 + sx;
        for (int c = 0; c < 3; ++c) sum[cell][c] += p[c];
        mixed[cell] |= memcmp(p, colors + cell * 4, 3) != 0;
        ++count[cell];
    }
    double error = 0.0;
    unsigned cells = 0, changed = 0;
    for (int y = 0; y < 200; ++y) for (int x = 0; x < 320; ++x) {
        const int cell = y * 320 + x;
        if (!whole && x >= ox && x < ox + 224 && y >= oy && y < oy + 136) continue;
        if (!count[cell]) {
            fprintf(stderr, "%s: source pixel %d,%d is not shown\n", name, x, y);
            return 0;
        }
        for (int c = 0; c < 3; ++c)
            error += abs((int)(sum[cell][c] / count[cell]) - colors[cell * 4 + c]);
        changed += mixed[cell];
        ++cells;
    }
    error /= 3.0 * cells;
    printf("%s %s: %dx%d, %u cells, %u smoothed, mean cell error %.2f, %.0f ms\n",
           language, name, w, h, cells, changed, error, ms);
    return smooth ? changed > 100 && error < 10.0 : !changed;
}

/* A carried object lies above the picture and changes nothing else in it. */
static int carried(void)
{
    static const int at[2][2] = {{ 112, 90 }, { 60, 12 }};
    /* The recruited champion has empty hands: use the first weapon. */
    const unsigned short thing = (unsigned short)(THING_TYPE_WEAPON << 10);
    int w, h, w2, h2, ok = 1;
    for (int i = 0; i < 2; ++i) {
        view.pointerPositionKnown = 1;
        view.pointerX = at[i][0]; view.pointerY = at[i][1];
        uint8_t *kept = NULL;
        /* Let temporal antialiasing settle on the still view first. */
        for (int n = 0; n < 8; ++n)
            (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, at[i][0], at[i][1]);
        for (int carry = 0; carry < 2; ++carry) {
            view.leaderHandObjectPresent = carry;
            view.leaderHandThing = carry ? thing : THING_NONE;
            view.leaderHandIconIndex = 39; /* A sword. */
            M11_GameView_Draw(&view, M11_Render_GetFramebuffer(), 320, 200);
            if (carry) M11_GameView_DrawLeaderHandCursor(&view,
                M11_Render_GetFramebuffer(), 320, 200);
            Uint64 start = SDL_GetTicks();
            (void)M11_MainLoop_TestPresentDm1ModernGameFrame(&view, at[i][0], at[i][1]);
            const uint8_t *rgba = M11_Render_GetPresentedRGBA(carry ? &w2 : &w, carry ? &h2 : &h);
            if (!rgba) return 0;
            if (!carry) {
                kept = malloc((size_t)w * h * 4u);
                if (!kept) return 0;
                memcpy(kept, rgba, (size_t)w * h * 4u);
                continue;
            }
            capture(i ? "carried-hud" : "carried-world", rgba, w2, h2);
            /* The sword changes a compact area. Temporal antialiasing also
             * moves a few edge pixels between any two frames. */
            double sx = 0, sy = 0;
            int inside = 0, outside = 0, side = 18 * h2 / 200;
            static int column[8192], row[8192];
            memset(column, 0, sizeof(column));
            memset(row, 0, sizeof(row));
            ok &= w == w2 && h == h2;
            for (int pass = 0; pass < 2 && ok; ++pass) {
                for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
                    const uint8_t *a = rgba + ((size_t)y * w + x) * 4u;
                    const uint8_t *b = kept + ((size_t)y * w + x) * 4u;
                    if (abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]) <= 180) continue;
                    if (!pass) { ++column[x]; ++row[y]; ++inside; }
                    else if (fabs(x - sx) > side / 2 || fabs(y - sy) > side / 2) ++outside;
                }
                /* The medians find the sword in spite of scattered pixels. */
                if (!pass) {
                    int half = 0, x = 0, y = 0;
                    while (x < w - 1 && (half += column[x]) * 2 < inside) ++x;
                    half = 0;
                    while (y < h - 1 && (half += row[y]) * 2 < inside) ++y;
                    sx = x; sy = y;
                }
            }
            printf("carried object at %d,%d: %dx%d then %dx%d, %d changed pixels around "
                "%.0f,%.0f and %d elsewhere, %u ms\n", at[i][0], at[i][1], w, h, w2, h2,
                inside - outside, sx, sy, outside, (unsigned)(SDL_GetTicks() - start));
            ok &= inside - outside > side * side / 20 && outside < (inside - outside) / 4;
        }
        free(kept);
    }
    view.leaderHandObjectPresent = 0;
    view.leaderHandThing = THING_NONE;
    view.leaderHandIconIndex = -1;
    return ok;
}

/* V2.1 with the REAL-ESRGAN scaling filter: the smooth stand-in, then the
 * finished view, around the same HUD. Other compilers have no network. */
static int neural(const char *name, int dungeon)
{
    char label[64];
    const int mode = view.presentationMode, filter = M11_Render_GetScaleFilter();
    int ok;
    view.presentationMode = M12_PRESENTATION_V21_UPSCALED;
    M11_Render_SetScaleFilter(M11_SCALE_FILTER_REALESRGAN);
    snprintf(label, sizeof(label), "%s-v21-first", name);
    ok = page(label, 1, 0, 1);
    if (ok && dungeon && M11_NeuralView_Wait(60000)) {
        int w, h;
        const uint8_t *rgba = M11_Render_GetPresentedRGBA(&w, &h);
        const size_t size = rgba ? (size_t)w * h * 4u : 0u;
        uint8_t *first = size ? malloc(size) : NULL;
        ok = first != NULL;
        if (ok) memcpy(first, rgba, size);
        snprintf(label, sizeof(label), "%s-v21-realesrgan", name);
        ok = ok && page(label, 1, 0, 1) &&
            (rgba = M11_Render_GetPresentedRGBA(&w, &h)) != NULL &&
            (size_t)w * h * 4u == size && memcmp(first, rgba, size);
        free(first);
    }
    M11_NeuralView_Close();
    M11_Render_SetScaleFilter(filter);
    view.presentationMode = mode;
    return ok;
}

/* One object of each kind in the thirty places: every one has its picture. */
static void fill_backpack(void)
{
    static const int kinds[] = { THING_TYPE_WEAPON, THING_TYPE_ARMOUR, THING_TYPE_POTION, THING_TYPE_JUNK };
    unsigned short *slots = profile->runtime.party_state.Champions[0].Slots;
    uint8_t seen[200] = {0};
    int slot = 0;
    for (size_t k = 0; k < sizeof(kinds) / sizeof(kinds[0]); ++k)
        for (int n = 0, kept = 0; n < 256 && kept < 9 && slot < CSB_V1_SLOT_COUNT; ++n) {
            const unsigned short thing = (unsigned short)(kinds[k] << 10 | n);
            const int icon = csb_v1_boot_runtime_object_icon_index_pc34(profile, thing);
            if (slot == CSB_V1_SLOT_ACTION_HAND) ++slot;
            if (icon < 0 || icon >= 200 || seen[icon]) continue;
            seen[icon] = 1;
            ++kept;
            view.world.party.champions[0].inventory[slot] = slots[slot] = thing;
            ++slot;
        }
}

static int left(int x, int y)
{
    return M11_GameView_HandlePointerButton(&view, x, y, 2) == M11_GAME_INPUT_REDRAW;
}

int main(int argc, char **argv)
{
    static const M12_MenuInput route[] = {
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_UP,
        M12_MENU_INPUT_UP, M12_MENU_INPUT_UP, M12_MENU_INPUT_STRAFE_LEFT,
        M12_MENU_INPUT_TURN_RIGHT, M12_MENU_INPUT_TURN_RIGHT
    };
    M11_GameLaunchSpec spec = {0};
    CSB_V1_F31InventorySlotRectangle boxes[3];
    char path[4096];
    int vx, vy, result = 1;
    if (argc < 3 || snprintf(path, sizeof(path), "%s/CHTWE.EXP", argv[1]) >= (int)sizeof(path))
        return 1;
    FILE *media = fopen(path, "rb");
    if (!media) return 77;
    fclose(media);
    language = argv[2];
    if (argc > 4) { width = atoi(argv[3]); height = atoi(argv[4]); }
    const int japanese = !strcmp(language, "ja");
    spec.gameId = spec.sourceId = "csb";
    spec.title = "CHAOS STRIKES BACK";
    spec.dataDir = argv[1];
    spec.verifiedAssetMd5 = japanese ? "761d6fc588b31aeaaa9caf3725e111b9" :
                                       "405b757038eea3c263e60f240854d6de";
    spec.csbFmtownsJapanese = japanese;
    spec.rendererBackend = M12_RENDERER_BACKEND_SOFTWARE;
    spec.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    spec.presentationWidth = 320;
    spec.presentationHeight = 200;
    (void)SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");
    if (M11_Render_InitWithWindowMode(width, height, M11_SCALE_FIT, M11_WINDOW_MODE_WINDOWED) != M11_RENDER_OK)
        return 77;
    M11_GameView_Init(&view);
#define STEP(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); goto done; } } while (0)
    STEP(M11_GameView_Start(&view, &spec));
    M11_GameView_SetBootProbeMode(&view, 1);
    for (int i = 0; i < 12000 && (!view.csbFmtownsSwitchBound ||
            view.csbFmtownsSwitchVblanksRemaining); ++i) (void)M11_GameView_AdvanceIdleTick(&view);
    M11_GameView_SetBootProbeMode(&view, 0);
    STEP(left(52, 110) && left(250, 50));
    for (int i = 0; i < 500 && view.csbState.startup_entrance_active; ++i)
        (void)M11_GameView_AdvanceIdleTick(&view);
    profile = (CSB_V1_BootProfile *)view.csbBootProfile;
    STEP(profile && !view.csbState.startup_entrance_active);
    for (size_t i = 0; i < sizeof(route) / sizeof(route[0]); ++i) {
        for (int wait = 0; view.world.disabledMovementTicks > 0 && wait < 32; ++wait)
            (void)M11_GameView_AdvanceIdleTick(&view);
        STEP(M11_GameView_HandleInput(&view, route[i]) == M11_GAME_INPUT_REDRAW);
    }
    view.presentationMode = M12_PRESENTATION_V22_MODERN;
    view.presentationWidth = width;
    view.presentationHeight = height;
    STEP(left(112, japanese ? 80 : 82) && view.candidateMirrorPanelActive);
    STEP(page("candidate", 1, 0, 1));
    csb_v1_boot_viewport_origin_pc34(profile, &vx, &vy);
    STEP(csb_v1_fmtowns_f0346_candidate_rectangles(profile->fmtowns_layout696_bytes,
        profile->fmtowns_layout696_size, boxes));
    STEP(left(vx + boxes[0].x + boxes[0].width / 2, vy + boxes[0].y + boxes[0].height / 2) &&
         profile->runtime.party_state.ChampionCount == 1);
    /* The 3D view needs OpenGL. Without it the indexed page is presented. */
    STEP(page("party", 0, getenv("FIRESTAFF_CSB_WIDE_MODERN") != NULL, 1));
    STEP(carried());
    STEP(neural("party", 1));
    /* Draw C017 as after F0435. The F0807 receipt that the entrance route
     * needs for this page is not complete in this harness. */
    ((CSB_V1_StartupRuntimeAssetSession_PC34 *)
        view.csbStartupRuntimeAssetSession)->direct_resume_loaded = 1;
    view.presentationMode = M12_PRESENTATION_V22_MODERN;
    STEP(left(50, 10) && view.inventoryPanelActive);
    STEP(page("inventory", 1, 0, 1));
    STEP(neural("inventory", 0));
    /* A scroll in the action hand replaces the food and water panel (PANEL.C
     * F0347). The 3D view once covered the inventory then. */
    STEP(left(50, 10) && !view.inventoryPanelActive);
    view.world.party.champions[0].inventory[CHAMPION_SLOT_ACTION_HAND] =
        ((CSB_V1_BootProfile *)view.csbBootProfile)->runtime.party_state.Champions[0]
            .Slots[CSB_V1_SLOT_ACTION_HAND] = (unsigned short)(THING_TYPE_SCROLL << 10);
    STEP(left(50, 10) && view.inventoryPanelActive && !view.v1FoodWaterPanelActive);
    STEP(page("scroll", 1, 0, 1));
    fill_backpack();
    STEP(page("filled", 1, 0, 1));
    view.presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    view.presentationWidth = 1280;
    view.presentationHeight = 800;
    /* Only an integer enlargement keeps source pixels apart. */
    STEP(width != 1280 || height != 800 || page("original", 1, 0, 0));
    printf("F31%s Modern HUD keeps the original arrangement\n", language);
    result = 0;
done:
    M11_GameView_Shutdown(&view);
    M11_Render_Shutdown();
    return result;
}
