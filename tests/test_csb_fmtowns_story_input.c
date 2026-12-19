#include "m11_csb_fmtowns_story_input.h"
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    int failures = 0;
    if (!view) return 2;
    view->active = 1;
    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbFmtownsTitleBound = 1;
    /* A TITLE or ENDING stream must never return to SWITCH on a key. */
    if (!m11_csb_fmtowns_animation_owns_keydown(view) ||
        m11_csb_fmtowns_story_keydown_allowed(view)) ++failures;
    view->csbFmtownsStoryActive = 1;
    if (!m11_csb_fmtowns_animation_owns_keydown(view) ||
        m11_csb_fmtowns_story_keydown_allowed(view)) ++failures;
    view->csbFmtownsFrameTimerARemaining = 3u;
    m11_csb_fmtowns_story_queue_key(view);
    if (!view->csbFmtownsTitlePlayback.key_pending ||
        m11_csb_fmtowns_story_key_due(view)) ++failures;
    view->csbFmtownsTitlePlayback.break_allowed = 1;
    if (!m11_csb_fmtowns_story_keydown_allowed(view) ||
        m11_csb_fmtowns_story_key_due(view)) ++failures;
    view->csbFmtownsFrameTimerARemaining = 0u;
    if (!m11_csb_fmtowns_story_key_due(view)) ++failures;
    view->csbFmtownsEndingActive = 1;
    if (m11_csb_fmtowns_story_keydown_allowed(view)) ++failures;
    view->csbFmtownsEndingActive = 0;
    view->csbFmtownsTitleFinished = 1;
    if (m11_csb_fmtowns_story_keydown_allowed(view)) ++failures;
    view->csbFmtownsTitleFinished = 0;
    view->csbFmtownsTitleBound = 0;
    if (m11_csb_fmtowns_animation_owns_keydown(view) ||
        m11_csb_fmtowns_story_keydown_allowed(view)) ++failures;
    printf("CSB F31 story input failures %d\n", failures);
    free(view);
    return failures != 0;
}
