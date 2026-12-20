#ifndef M11_CSB_AMIGA_CREDITS_INPUT_H
#define M11_CSB_AMIGA_CREDITS_INPUT_H

#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "m11_csb_atari_st_fade.h"

/* USIO2.C:308-325 emits button events for the Amiga's left and
 * right buttons only. Do not reinterpret a host middle click as left
 * during CSB startup. */
static inline int m11_csb_amiga_startup_ignores_middle(
    const M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    if (!view || !view->active || view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        (!view->csbState.startup_title_active &&
         !view->csbState.startup_entrance_active) ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    switch (profile->variant_id) {
    case CSB_V1_VARIANT_AMIGA31_EN:
    case CSB_V1_VARIANT_AMIGA31_MULTI:
    case CSB_V1_VARIANT_AMIGA35_EN:
    case CSB_V1_VARIANT_AMIGA35_MULTI:
        return 1;
    default:
        return 0;
    }
}

/* ENTRANCE.C F0441 shows the pointer after F0439, then hides it
 * after the 20-VBL switch delay and before F0438. F0442 hides it
 * before fading to credits; F0439 shows it again after the return fade. */
static inline int m11_csb_amiga_entrance_pointer_hidden(
    const M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    if (!view || !view->active || view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_active ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    switch (profile->variant_id) {
    case CSB_V1_VARIANT_AMIGA31_EN:
    case CSB_V1_VARIANT_AMIGA31_MULTI:
    case CSB_V1_VARIANT_AMIGA35_EN:
    case CSB_V1_VARIANT_AMIGA35_MULTI:
        return view->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE ||
            view->csbState.startup_entrance_credits_active ||
            (view->csbState.startup_entrance_opening_active &&
             view->csbState.startup_entrance_opening_step > 0);
    default:
        return 0;
    }
}

/* F0442 reads the current Atari mouse status after the credits fade.
 * A press held across the fade is still input, even without another DOWN. */
static inline int m11_csb_atari_st_credits_waiting_for_mouse(
    const M11_GameViewState *view)
{
    const CSB_V1_BootProfile *profile;
    return view && view->active && view->sourceKind == M11_GAME_SOURCE_CSB_BOOT &&
        view->csbState.startup_entrance_active &&
        view->csbState.startup_entrance_credits_active &&
        view->csbEntranceCreditsFadePhase == M11_CSB_ST_FADE_NONE &&
        view->csbAtariStTitleEntranceFadePhase == M11_CSB_ST_FADE_NONE &&
        (profile = (const CSB_V1_BootProfile *)view->csbBootProfile) &&
        (profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
         profile->variant_id == CSB_V1_VARIANT_ST21_EN);
}

static inline M11_GameInputResult m11_csb_atari_st_credits_sample_mouse(
    M11_GameViewState *view, int buttons)
{
    if (!m11_csb_atari_st_credits_waiting_for_mouse(view) ||
        !(buttons & (DM1_V1_MOUSE_MASK_LEFT_PC34 | DM1_V1_MOUSE_MASK_RIGHT_PC34)))
        return M11_GAME_INPUT_IGNORED;
    return M11_GameView_HandlePointerButton(view, 0, 0, buttons);
}

/* ENTRANCE.C F0442:1082-1089 drains the keyboard and waits for
 * F0712 to become false before starting the credits timeout. On Amiga,
 * IO.C F0712 samples the current mouse buttons. A held initiating click
 * must therefore delay the first wait tick until it is released. */
static inline int m11_csb_amiga_credits_initial_mouse_held(
    const M11_GameViewState *view, int buttons)
{
    const CSB_V1_BootProfile *profile;
    if (!view || !view->active || view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_active ||
        !view->csbState.startup_entrance_credits_active ||
        view->csbEntranceCreditsFadePhase != M11_CSB_ST_FADE_NONE ||
        view->csbState.startup_entrance_credits_remaining_ticks != 1800 ||
        !(buttons & (DM1_V1_MOUSE_MASK_LEFT_PC34 | DM1_V1_MOUSE_MASK_RIGHT_PC34)) ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    return profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI;
}

/* COMMAND.C:573-576 binds only the unqualified Towns Return
 * (0x001D) to C200. The Towns tenkey Enter has a separate scan code.
 * F0442 credits samples any key and therefore bypasses this filter. */
static inline int m11_csb_fmtowns_entrance_unbound_return(
    const M11_GameViewState *view, int main_return, int keypad_enter,
    int modified)
{
    const CSB_V1_BootProfile *profile;
    if (!view || !view->active || view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_active ||
        view->csbState.startup_entrance_credits_active ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile) ||
        (profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA)) return 0;
    return keypad_enter || (main_return && modified);
}

/* INPUT.C F0543:540-546 marks Control with RCOMMAND in the
 * normalized keycode. COMMAND.C G2195 binds only 0x4400 to C200.
 * Credits instead samples any keyboard key through F0712. */
static inline int m11_csb_amiga_entrance_qualified_return_ignored(
    const M11_GameViewState *view, int control_return)
{
    const CSB_V1_BootProfile *profile;
    if (!control_return || !view || !view->active ||
        view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_active ||
        view->csbState.startup_entrance_credits_active ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    return profile->variant_id == CSB_V1_VARIANT_AMIGA31_EN ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA31_MULTI ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA35_EN ||
           profile->variant_id == CSB_V1_VARIANT_AMIGA35_MULTI;
}

/* ReDMCSB INPUT.C F0543:528-542 rejects IEQUALIFIER_REPEAT and
 * preserves the raw key in the high byte. COMMAND.C G2195:557 binds
 * C200 to 0x4400, the main Return key. Keypad Enter and Space are unbound.
 * F0442 credits instead accept any fresh key. */
static inline int m11_csb_amiga_entrance_ignored_keydown(
    const M11_GameViewState *view, int repeat, int keypad_enter, int space)
{
    const CSB_V1_BootProfile *profile;
    if ((!repeat && !keypad_enter && !space) || !view || !view->active ||
        view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_active ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    switch (profile->variant_id) {
    case CSB_V1_VARIANT_AMIGA31_EN:
    case CSB_V1_VARIANT_AMIGA31_MULTI:
    case CSB_V1_VARIANT_AMIGA35_EN:
    case CSB_V1_VARIANT_AMIGA35_MULTI:
        return repeat || ((keypad_enter || space) &&
            !view->csbState.startup_entrance_credits_active);
    default:
        return 0;
    }
}

/* ReDMCSB ENTRANCE.C F0442:1076-1090 waits on F0712, which
 * admits any keyboard event while C005 is visible. Consume it before
 * normal game-key mapping, even if the key has no binding. */
static inline int m11_csb_amiga_credits_keydown(
    const M11_GameViewState *view, int repeat, M12_MenuInput *out_input)
{
    const CSB_V1_BootProfile *profile;
    if (!view || !out_input || !view->active ||
        view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_credits_active ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    switch (profile->variant_id) {
    case CSB_V1_VARIANT_AMIGA31_EN:
    case CSB_V1_VARIANT_AMIGA31_MULTI:
    case CSB_V1_VARIANT_AMIGA35_EN:
    case CSB_V1_VARIANT_AMIGA35_MULTI:
        *out_input = repeat ? M12_MENU_INPUT_NONE : M12_MENU_INPUT_ACCEPT;
        return 1;
    default:
        return 0;
    }
}

/* S20/S21 and F31 ENTRANCE.C F0442 test the keyboard
 * buffer without restricting the character to a mapped command.
 * Route even unbound SDL keys before the ordinary menu mapping. */
static inline int m11_csb_startup_credits_keydown(
    const M11_GameViewState *view, int repeat, M12_MenuInput *out_input)
{
    const CSB_V1_BootProfile *profile;
    if (m11_csb_amiga_credits_keydown(view, repeat, out_input)) return 1;
    if (!view || !out_input || !view->active ||
        view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    if ((profile->variant_id == CSB_V1_VARIANT_ST20_EN ||
         profile->variant_id == CSB_V1_VARIANT_ST21_EN) &&
        view->csbState.startup_entrance_active &&
        m11_csb_atari_st_credits_entering(
            view->csbEntranceCreditsFadePhase,
            view->csbState.startup_entrance_credits_active)) {
        *out_input = M12_MENU_INPUT_ACCEPT;
        return 1;
    }
    if (!view->csbState.startup_entrance_credits_active ||
        (profile->variant_id != CSB_V1_VARIANT_ST20_EN &&
         profile->variant_id != CSB_V1_VARIANT_ST21_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA)) return 0;
    *out_input = M12_MENU_INPUT_ACCEPT;
    return 1;
}
/* F0442 drains keyboard input until the initiating mouse button is
 * released. Handle the key here so it cannot fall through to menu input. */
static inline int m11_csb_startup_credits_keydown_with_buttons(
    const M11_GameViewState *view, int repeat, int buttons, M12_MenuInput *out_input)
{
    if (out_input && m11_csb_amiga_credits_initial_mouse_held(view, buttons)) {
        *out_input = M12_MENU_INPUT_NONE;
        return 1;
    }
    return m11_csb_startup_credits_keydown(view, repeat, out_input);
}

/* COMMAND.C:559 and 575 maps A35M's 0x1091 and F31's 0x1011
 * to C216. INPUT.C:540-548 sets the Control qualifier. A31 and
 * A35E have no keyboard quit in their entrance tables. */
static inline int m11_csb_entrance_quit_keydown(
    const M11_GameViewState *view, int is_q, int control, int repeat,
    M12_MenuInput *out_input)
{
    const CSB_V1_BootProfile *profile;
    if (!view || !out_input || !view->active || !is_q || !control ||
        view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_active ||
        view->csbState.startup_entrance_credits_active ||
        view->csbState.startup_entrance_opening_active ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile) ||
        (profile->variant_id != CSB_V1_VARIANT_AMIGA35_MULTI &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_EN &&
         profile->variant_id != CSB_V1_VARIANT_FMTOWNS_JA)) return 0;
    *out_input = repeat ? M12_MENU_INPUT_NONE : M12_MENU_INPUT_CSB_NATIVE_ENTRANCE_QUIT;
    return 1;
}
#endif
