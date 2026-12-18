#ifndef M11_CSB_AMIGA_CREDITS_INPUT_H
#define M11_CSB_AMIGA_CREDITS_INPUT_H

#include "m11_game_view.h"
#include "csb_v1_boot.h"
#include "m11_csb_atari_st_fade.h"

/* ReDMCSB INPUT.C F0543:528-542 rejects IEQUALIFIER_REPEAT and
 * preserves the raw key in the high byte. COMMAND.C G2195:557 binds
 * C200 to 0x4400, the main Return key. The keypad Enter is unbound.
 * F0442 credits instead accept any fresh key. */
static inline int m11_csb_amiga_entrance_ignored_keydown(
    const M11_GameViewState *view, int repeat, int keypad_enter)
{
    const CSB_V1_BootProfile *profile;
    if ((!repeat && !keypad_enter) || !view || !view->active ||
        view->sourceKind != M11_GAME_SOURCE_CSB_BOOT ||
        !view->csbState.startup_entrance_active ||
        !(profile = (const CSB_V1_BootProfile *)view->csbBootProfile)) return 0;
    switch (profile->variant_id) {
    case CSB_V1_VARIANT_AMIGA31_EN:
    case CSB_V1_VARIANT_AMIGA31_MULTI:
    case CSB_V1_VARIANT_AMIGA35_EN:
    case CSB_V1_VARIANT_AMIGA35_MULTI:
        return repeat || (keypad_enter &&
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
