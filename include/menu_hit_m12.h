/*
 * menu_hit_m12.h — bounded M12 slice: mouse hit-testing for the
 * modern high-resolution startup menu.
 *
 * The modern renderer draws the startup menu at a fixed 1920x1080
 * native resolution (see menu_startup_render_modern_m12.h). This
 * module maps a pointer in that same canvas space to a structured
 * hit target, and applies clicks back onto the menu state.
 *
 * Scope boundary (locked):
 *   - Startup menu only. V1 in-game rendering is NOT touched by this
 *     module.
 *   - No SDL dependency; works on pure C99 input.
 */

#ifndef FIRESTAFF_MENU_HIT_M12_H
#define FIRESTAFF_MENU_HIT_M12_H

#include "menu_startup_m12.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    M12_HIT_NONE = 0,
    /* Main view: one of the visible launcher destination cards. */
    M12_HIT_MAIN_CARD,
    /* Main view: quick-resume action in the rail. */
    M12_HIT_QUICK_RESUME,
    /* Museum view: category 0..4 */
    M12_HIT_MUSEUM_CATEGORY,
    /* Museum view: page cycle button/region */
    M12_HIT_MUSEUM_PAGE,
    /* Settings view: row 0..M12_SETTINGS_ROW_COUNT-1 */
    M12_HIT_SETTINGS_ROW,
    /* Settings view: row cycle button (left/right arrow area, delta +1 or -1) */
    M12_HIT_SETTINGS_CYCLE,
    /* Settings view: tab strip click 0..M12_SETTINGS_TAB_COUNT-1. */
    M12_HIT_SETTINGS_TAB,
    /* Settings language popup: language index */
    M12_HIT_LANGUAGE_POPUP_ITEM,
    /* Game-options view: row 0..M12_GAME_OPT_ROW_COUNT (last = launch row) */
    M12_HIT_GAMEOPT_ROW,
    /* Game-options view: row cycle (delta +1 or -1) */
    M12_HIT_GAMEOPT_CYCLE,
    /* Game-options view: launch row */
    M12_HIT_GAMEOPT_LAUNCH,
    /* Message view: anywhere inside the dialog dismisses */
    M12_HIT_MESSAGE_DISMISS,
    /* Redesigned Extras navigation: row 0..M12_EXTRAS_COUNT-1 */
    M12_HIT_EXTRAS_ROW,
    /* Generic navigation for list/document views. `index` is an
     * M12_MenuInput value, so every keyboard-navigable menu has a bounded
     * mouse route as well. */
    M12_HIT_VIEW_INPUT,
    /* Select one visible row in a scrollable extras list. `index` is the
     * source list index, not the visible row number. */
    M12_HIT_LIST_ROW,
    /* Back button (visible in all views except main) */
    M12_HIT_BACK
} M12_HitKind;

typedef struct {
    M12_HitKind kind;
    int index;     /* card index, row index, etc. (kind-specific) */
    int delta;     /* for CYCLE hits: +1 or -1 */
} M12_MouseHit;

/* Pure hit-test. Does not mutate state. x/y are canvas coordinates
 * in [0..1920) x [0..1080). Returns {M12_HIT_NONE,0,0} when the
 * pointer does not land on any interactive region. */
M12_MouseHit M12_ModernMenu_HitTest(const M12_StartupMenuState* state,
                                    int x, int y);

/* Apply a hit result produced by M12_ModernMenu_HitTest. Returns 1
 * when the state changed (caller should redraw), 0 otherwise.
 * The function also updates state->hoverX/hoverY. */
int M12_ModernMenu_ApplyHit(M12_StartupMenuState* state,
                            M12_MouseHit hit);

/* Combined helper used by the SDL runtime: update hover, and on
 * activation (left-click down) hit-test and apply. Returns 1 if
 * the state changed. If `shouldExit` is non-null, it is set to 1
 * when the hit caused a top-level back that should exit. */
int M12_ModernMenu_HandlePointer(M12_StartupMenuState* state,
                                 int x, int y,
                                 int clicked,
                                 int* shouldExit);

/* Compact legacy launcher exposes only the currently focused platform or
 * presentation card. A click on that card accepts the visible choice. */
int M12_LegacyMenu_HandleCompactCardPointer(M12_StartupMenuState* state,
                                            int x, int y,
                                            int clicked);

#ifdef __cplusplus
}
#endif

#endif /* FIRESTAFF_MENU_HIT_M12_H */
