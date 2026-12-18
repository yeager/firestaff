#ifndef M11_CSB_FMTOWNS_STORY_INPUT_H
#define M11_CSB_FMTOWNS_STORY_INPUT_H

#include "m11_game_view.h"

/* ANIM.C F2275:2205-2209,2321-2326 checks the keyboard buffer
 * after each chunk once BR1 has enabled breaking. Only the standalone
 * STORY owner may return to SWITCHTW. */
static inline int m11_csb_fmtowns_animation_owns_keydown(
    const M11_GameViewState *state)
{
    return state && state->active &&
        state->sourceKind == M11_GAME_SOURCE_CSB_BOOT &&
        state->csbFmtownsTitleBound && !state->csbFmtownsTitleFinished;
}

static inline int m11_csb_fmtowns_story_keydown_allowed(
    const M11_GameViewState *state)
{
    return m11_csb_fmtowns_animation_owns_keydown(state) &&
        state->csbFmtownsStoryActive &&
        !state->csbFmtownsEndingActive && !state->csbFmtownsTitleFinished &&
        state->csbFmtownsTitlePlayback.break_allowed;
}

#endif
