/*
 * UI SCALE (100/150/200) on host-owned in-game text.
 *
 * Data-free: no original game media is read. The frames below exercise only
 * text and panels that Firestaff draws itself. Source-owned pages need
 * original media and are covered by the original-media checks.
 *
 * Usage: test_m11_host_text_ui_scale <po directory>
 * With FIRESTAFF_PRINT_HASHES=1 the 100% frame hashes are printed instead of
 * compared, for regenerating kBaseline from a known-good revision.
 */
#include "config_m12.h"
#include "dm1_v1_combat_log_pc34_compat.h"
#include "firestaff_l10n.h"
#include "firestaff_po_loader.h"
#include "m11_game_view.h"
#include "m11_qol_runtime.h"
#include "ui_scale_m11.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <unistd.h>
#endif

enum { W = 320, H = 200, BG = 0x5a };
/* Palette slots used by m11_game_view.c for the selected row and tab. */
enum { SLOT_LIGHT_GREEN = 7, SLOT_DARK_GRAY = 12 };

typedef enum {
    S_REMINDER, S_PAUSE, S_RETURN, S_PLAQUE, S_PLAQUE_CHOICES, S_REST,
    S_DEATH, S_RA, S_POPUP, S_FPS, S_COMBAT_LOG,
    S_MAP, S_COUNT
} Surface;

static const char* const kName[S_COUNT] = {
    "reminder", "forced-pause", "return-confirm", "plaque", "plaque-choices",
    "rest", "death", "achievement", "f10-panel", "fps", "combat-log",
    "map"
};

/* FNV-1a of the 100% frame, taken from the revision before UI SCALE reached
 * in-game text (6c5eee14). [0] Original, [1] V2.1, or
 * V2.2 for the two plaque rows. The F10 panel was taken anew when its "X"
 * moved inside the frame. */
static const uint32_t kBaseline[S_COUNT][2] = {
#include "test_m11_host_text_ui_scale_baseline.inc"
};

static int failures;
static M11_GameViewState st;
static unsigned char fb[W * H];

static void check(int ok, const char* what, const char* detail, int scale) {
    if (ok) return;
    fprintf(stderr, "FAIL: %s (%s, %d%%)\n", what, detail, scale);
    ++failures;
}

static uint32_t hash_frame(const unsigned char* p) {
    uint32_t h = 2166136261u;
    size_t i;
    for (i = 0; i < (size_t)W * H; ++i) h = (h ^ p[i]) * 16777619u;
    return h;
}

/* DM1 routes draw text only with a bound M653 font. A synthetic bitmap with
 * a different pattern per character stands in for it; it is not game data. */
static void bind_test_font(void) {
    unsigned char bits[M11_FONT_BITMAP_BYTES];
    size_t i;
    for (i = 0; i < sizeof(bits); ++i) {
        const unsigned ch = (unsigned)(i % (M11_FONT_BITMAP_WIDTH / 8));
        const unsigned row = (unsigned)(i / (M11_FONT_BITMAP_WIDTH / 8));
        bits[i] = ch == ' ' ? 0u
            : (unsigned char)(((ch * 37u + row * 11u) & 0x3fu) | 0x21u);
    }
    st.originalFontAvailable = M11_Font_LoadFromRawBitmap(
        &st.originalFont, M11_FONT_GRAPHIC_INDEX_PC34, bits, sizeof(bits));
}

/* The host plaque exists only where V2.2 replaces the original HUD. */
static int modern_mode(Surface s) {
    return s == S_PLAQUE || s == S_PLAQUE_CHOICES
        ? M12_PRESENTATION_V22_MODERN : M12_PRESENTATION_V21_UPSCALED;
}

static void setup(Surface s, int mode) {
    M11_GameView_Init(&st);
    if (s != S_COMBAT_LOG) bind_test_font();
    st.active = 1;
    st.sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    st.presentationMode = mode;
    st.fontScale = 1;
    switch (s) {
    case S_REMINDER:
        SessionTimerRuntime_Init(&st.sessionTimerRuntime, 10);
        st.sessionTimerReminderOverlayActive = 1;
        break;
    case S_PAUSE:
        SessionTimerRuntime_Init(&st.sessionTimerRuntime, 10);
        SessionTimerRuntime_Tick(&st.sessionTimerRuntime, 10 * 60);
        st.sessionTimerForcedPauseDialogActive = 1;
        break;
    case S_RETURN:
        M11_GameView_ShowDialogOverlayChoices(
            &st, "RETURN TO START MENU?", "YES", "NO", NULL, NULL);
        st.returnToMenuConfirmActive = 1;
        break;
    case S_PLAQUE:
        M11_GameView_ShowDialogOverlay(&st, "THE KEY IS BENEATH THE STAIRS");
        break;
    case S_PLAQUE_CHOICES:
        M11_GameView_ShowDialogOverlayChoices(
            &st, "THIS GAME HAS NOT BEEN SAVED", "SAVE AND QUIT", "CANCEL",
            NULL, NULL);
        break;
    case S_REST:
        st.resting = 1;
        break;
    case S_DEATH:
        st.partyDead = 1;
        break;
    case S_RA: {
        Firestaff_RA_OverlayNotification note;
        memset(&note, 0, sizeof(note));
        note.type = FIRESTAFF_RA_OVERLAY_ACHIEVEMENT;
        snprintf(note.title, sizeof(note.title), "First Steps");
        snprintf(note.message, sizeof(note.message), "Enter the dungeon");
        firestaff_ra_overlay_push(&st.retroAchievementsOverlay, &note);
        firestaff_ra_overlay_tick(&st.retroAchievementsOverlay, 0);
        break;
    }
    case S_POPUP:
        st.graphicsPopupActive = 1;
        break;
    case S_FPS:
        st.fpsOverlayEnabled = 1;
        st.fpsOverlayValue = 60;
        break;
    case S_COMBAT_LOG:
        st.sourceKind = M11_GAME_SOURCE_NEXUS_DGN;
        M11_QolRuntime_SetCombatLogEnabled(1);
        DM1_CombatLog_Reset();
        DM1_CombatLog_OnChampionHit(12, "HALK", "MUMMY", 7);
        DM1_CombatLog_OnCreatureAttack(13, "MUMMY", "HALK");
        break;
    case S_MAP: {
        /* Structure only: no tiles are loaded, so the grid stays dark. */
        static struct DungeonDatState_Compat dungeon;
        static struct DungeonMapDesc_Compat map;
        memset(&dungeon, 0, sizeof(dungeon));
        memset(&map, 0, sizeof(map));
        map.width = 20;
        map.height = 20;
        dungeon.header.mapCount = 1;
        dungeon.maps = &map;
        st.world.dungeon = &dungeon;
        st.mapOverlayActive = 1;
        break;
    }
    default:
        break;
    }
}

static void draw(Surface s) {
    memset(fb, BG, sizeof(fb));
    if (s == S_POPUP) M11_GameView_DrawGraphicsPopup(&st, fb, W, H);
    else if (s == S_FPS) M11_GameView_DrawFpsOverlay(&st, fb, W, H);
    else if (s == S_COMBAT_LOG) DM1_CombatLog_Render(&st, fb, W, H);
    else M11_GameView_Draw(&st, fb, W, H);
}

static uint32_t frame(Surface s, int mode, int percent) {
    M11_UIScale_SetPercent(percent);
    setup(s, mode);
    draw(s);
    return hash_frame(fb);
}

static void test_scaling(int print) {
    int s;
    for (s = 0; s < S_COUNT; ++s) {
        const uint32_t o1 = frame((Surface)s, M12_PRESENTATION_V1_ORIGINAL, 100);
        const uint32_t o2 = frame((Surface)s, M12_PRESENTATION_V1_ORIGINAL, 150);
        const uint32_t o3 = frame((Surface)s, M12_PRESENTATION_V1_ORIGINAL, 200);
        const uint32_t m1 = frame((Surface)s, modern_mode((Surface)s), 100);
        const uint32_t m2 = frame((Surface)s, modern_mode((Surface)s), 150);
        const uint32_t m3 = frame((Surface)s, modern_mode((Surface)s), 200);
        if (print) {
            printf("    {0x%08xu, 0x%08xu}, /* %s */\n", (unsigned)o1,
                   (unsigned)m1, kName[s]);
            continue;
        }
        check(o1 == kBaseline[s][0], "Original frame differs from baseline",
              kName[s], 100);
        check(o2 == o1, "Original frame changed", kName[s], 150);
        check(o3 == o1, "Original frame changed", kName[s], 200);
        check(m1 == kBaseline[s][1], "Modern frame differs from baseline",
              kName[s], 100);
        check(m2 != m1, "text did not change", kName[s], 150);
        check(m3 != m2 && m3 != m1, "text did not change", kName[s], 200);
    }
}

/* A V2.1 game frame without host text must not depend on UI SCALE. */
static void test_plain_frame(void) {
    uint32_t h[3];
    int i;
    for (i = 0; i < 3; ++i) {
        M11_UIScale_SetPercent(100 + 50 * i);
        setup(S_COUNT, M12_PRESENTATION_V21_UPSCALED);
        memset(fb, BG, sizeof(fb));
        M11_GameView_Draw(&st, fb, W, H);
        h[i] = hash_frame(fb);
    }
    check(h[1] == h[0], "frame without host text changed", "plain", 150);
    check(h[2] == h[0], "frame without host text changed", "plain", 200);
}

static int click(int x, int y) {
    return M11_GameView_HandlePointerButton(&st, x, y,
                                            DM1_V1_MOUSE_MASK_LEFT_PC34);
}

/* First pixel column/row at which two otherwise equal frames differ. */
static int diff_point(const unsigned char* a, const unsigned char* b,
                      int* x, int* y) {
    size_t i;
    for (i = 0; i < (size_t)W * H; ++i) {
        if (a[i] != b[i]) {
            *x = (int)(i % W);
            *y = (int)(i / W);
            return 1;
        }
    }
    return 0;
}

/* Change one glyph of a choice and click where the change shows. */
static void test_dialog_clicks(void) {
    static unsigned char first[W * H];
    int percent, choice, x, y;
    for (percent = 100; percent <= 200; percent += 50) {
        M11_UIScale_SetPercent(percent);
        for (choice = 0; choice < 2; ++choice) {
            char* label;
            setup(S_PLAQUE_CHOICES, modern_mode(S_PLAQUE_CHOICES));
            draw(S_PLAQUE_CHOICES);
            memcpy(first, fb, sizeof(first));
            label = st.dialogChoices[choice];
            label[strlen(label) - 1] = 'B';
            draw(S_PLAQUE_CHOICES);
            if (!diff_point(first, fb, &x, &y)) {
                check(0, "choice is not visible", kName[S_PLAQUE_CHOICES],
                      percent);
                continue;
            }
            (void)click(x, y);
            check(st.dialogSelectedChoice == choice + 1,
                  "click on drawn choice selects another",
                  kName[S_PLAQUE_CHOICES], percent);

            setup(S_RETURN, M12_PRESENTATION_V21_UPSCALED);
            draw(S_RETURN);
            memcpy(first, fb, sizeof(first));
            label = st.dialogChoices[choice];
            label[strlen(label) - 1] = 'B';
            draw(S_RETURN);
            if (!diff_point(first, fb, &x, &y)) {
                check(0, "choice is not visible", kName[S_RETURN], percent);
                continue;
            }
            check((click(x, y) == M11_GAME_INPUT_RETURN_TO_MENU) ==
                      (choice == 0),
                  "click on drawn choice selects another", kName[S_RETURN],
                  percent);
        }
    }
}

/* Selected rows are green and the active tab is dark gray. */
static int green_row(int percent, int* top, int* bottom) {
    int x, y;
    *top = -1;
    /* Start below the tab row, whose active label is green too. */
    for (y = percent == 200 ? 52 : 46; y < H; ++y) {
        for (x = 0; x < W; ++x) {
            if (fb[y * W + x] == SLOT_LIGHT_GREEN) {
                if (*top < 0) *top = y;
                *bottom = y;
                break;
            }
        }
    }
    return *top >= 0;
}

static void test_popup_clicks(void) {
    int percent, y, x, top, bottom;
    for (percent = 100; percent <= 200; percent += 50) {
        int seen[16] = {0};
        int page, row;
        M11_UIScale_SetPercent(percent);
        for (y = 62; y < H - 6; ++y) {
            setup(S_POPUP, M12_PRESENTATION_V21_UPSCALED);
            /* Start away from row 0 so that a hit always selects. */
            st.graphicsPopupSelectedRow = 1;
            (void)click(200, y);
            if (st.graphicsPopupSelectedRow == 1) continue;
            seen[st.graphicsPopupSelectedRow] = 1;
            draw(S_POPUP);
            check(green_row(percent, &top, &bottom), "no selected row", "f10", percent);
            check(y >= top - 3 && y <= bottom + 4,
                  "click selected a row drawn elsewhere", "f10", percent);
        }
        check(seen[2] && seen[4], "rows cannot be clicked", "f10", percent);

        for (x = 0; x < W; ++x) {
            int tabY = percent == 100 ? 36 : percent == 150 ? 36 : 43;
            setup(S_POPUP, M12_PRESENTATION_V21_UPSCALED);
            st.graphicsPopupPage = 3;
            (void)click(x, tabY);
            if (st.graphicsPopupPage == 3 || !st.graphicsPopupActive) continue;
            draw(S_POPUP);
            {
                int found = 0, dx;
                /* The tab fill, its text or its frame is at the pointer. */
                for (dx = -8; dx <= 8 && !found; ++dx) {
                    if (x + dx >= 0 && x + dx < W &&
                        fb[tabY * W + x + dx] == SLOT_DARK_GRAY) found = 1;
                }
                check(found, "click opened a tab drawn elsewhere", "f10",
                      percent);
            }
        }

        /* Every row of every page stays reachable and visible. */
        for (page = 0; page < 4; ++page) {
            const int rows = page == 0 ? 9 : page == 1 ? 11 : page == 2 ? 8 : 5;
            for (row = 0; row < rows; ++row) {
                setup(S_POPUP, M12_PRESENTATION_V21_UPSCALED);
                st.graphicsPopupPage = page;
                st.graphicsPopupSelectedRow = row;
                draw(S_POPUP);
                check(green_row(percent, &top, &bottom) && bottom < H - 5,
                      "selected row is not visible", "f10", percent);
            }
        }
    }
    /* 200%: nine rows need two pages, and the pager is a mouse target. */
    M11_UIScale_SetPercent(200);
    setup(S_POPUP, M12_PRESENTATION_V21_UPSCALED);
    for (x = 100; x < 214 && st.graphicsPopupSelectedRow == 0; ++x) {
        (void)click(x, 16);
    }
    check(st.graphicsPopupSelectedRow == 6, "pager does not advance", "f10",
          200);
    setup(S_POPUP, M12_PRESENTATION_V21_UPSCALED);
    (void)click(290, 16);
    check(!st.graphicsPopupActive, "close button does not close", "f10", 200);
}

/* No translation may leave its dialog or the canvas. */
static void test_translations(const char* poDir) {
    static const char* const domains[] = {"dm1", "firestaff"};
    static const char* const langs[] = {
        "sv", "de", "fr", "es", "it", "pt", "nl", "da", "no", "fi", "pl",
        "cs", "hu", "tr", "id", "ru", "ja", "ko", "zh"
    };
    static const Surface surfaces[] = {
        S_REMINDER, S_PAUSE, S_RETURN, S_PLAQUE, S_PLAQUE_CHOICES, S_REST,
        S_DEATH, S_POPUP
    };
    size_t l, d, s;
    for (l = 0; l < sizeof(langs) / sizeof(langs[0]); ++l) {
        for (d = 0; d < sizeof(domains) / sizeof(domains[0]); ++d) {
            char path[1024];
            snprintf(path, sizeof(path), "%s/%s.%s.po", poDir, domains[d],
                     langs[l]);
            check(fs_po_load(path), "catalog was not loaded", path, 0);
            for (s = 0; s < sizeof(surfaces) / sizeof(surfaces[0]); ++s) {
                int percent;
                for (percent = 150; percent <= 200; percent += 50) {
                    M11_ForcedPauseDialogLayout pause;
                    M11_ReturnConfirmDialogLayout back;
                    static unsigned char plain[W * H];
                    int y, x, spill = 0;
                    M11_UIScale_SetPercent(percent);
                    setup(S_COUNT, modern_mode(surfaces[s]));
                    draw(S_COUNT);
                    memcpy(plain, fb, sizeof(plain));
                    setup(surfaces[s], modern_mode(surfaces[s]));
                    draw(surfaces[s]);
                    /* Panels keep a margin; text that overran would not.
                     * The two modal dialogs dim the frame behind them and
                     * are checked through their layouts. */
                    if (surfaces[s] == S_PAUSE) {
                        M11_GameView_GetForcedPauseDialogLayout(&st, W, H,
                                                                &pause);
                        check(pause.scale == 1 ||
                              M11_GameView_ForcedPauseDialogLayoutMaxTextPixelWidth(
                                  &pause) <= pause.boxW - 8 * pause.scale,
                              "timer text overflows", path, percent);
                    } else if (surfaces[s] == S_RETURN) {
                        M11_GameView_GetReturnConfirmDialogLayout(&st, W, H,
                                                                  &back);
                        check(back.scale == 1 ||
                              M11_GameView_ReturnConfirmDialogLayoutMaxTextPixelWidth(
                                  &back) <= back.boxW - 12 * back.scale,
                              "return text overflows", path, percent);
                    } else {
                        for (y = 0; y < H; ++y) {
                            for (x = 0; x < W; ++x) {
                                const size_t i = (size_t)y * W + x;
                                const unsigned char base =
                                    surfaces[s] == S_POPUP ? BG : plain[i];
                                if ((x < 4 || x >= W - 4 || y < 4 ||
                                     y >= H - 4) && fb[i] != base) spill = 1;
                            }
                        }
                        check(!spill, "text left its panel",
                              kName[surfaces[s]], percent);
                    }
                }
            }
        }
    }
}

int main(int argc, char** argv) {
    const char* env = getenv("FIRESTAFF_PRINT_HASHES");
    const int print = env && strcmp(env, "1") == 0;
    M12_Config config;
    if (argc != 2) {
        fprintf(stderr, "usage: %s <po directory>\n", argv[0]);
        return 2;
    }
#if defined(_WIN32)
    (void)_putenv("APPDATA=.firestaff-host-text-ui-scale-test");
#else
    {
        static char home[] = ".firestaff-host-text-ui-scale-XXXXXX";
        if (!mkdtemp(home)) return 2;
        setenv("HOME", home, 1);
        unsetenv("XDG_CONFIG_HOME");
        unsetenv("XDG_DATA_HOME");
        unsetenv("FIRESTAFF_V1_CHROME");
    }
#endif
    M12_Config_SetDefaults(&config);
    if (!M12_Config_Save(&config)) return 2;
    test_scaling(print);
    if (print) return 0;
    test_plain_frame();
    test_dialog_clicks();
    test_popup_clicks();
    test_translations(argv[1]);
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    puts("PASS: UI SCALE changes host text only, and only outside Original mode");
    return 0;
}
