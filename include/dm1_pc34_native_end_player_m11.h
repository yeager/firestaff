#ifndef FIRESTAFF_DM1_PC34_NATIVE_END_PLAYER_M11_H
#define FIRESTAFF_DM1_PC34_NATIVE_END_PLAYER_M11_H

#include "m11_game_view.h"
#include "menu_startup_m12.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Plays the authenticated PC34 END stream through M11's live renderer,
 * audio device, SDL event pump, and source clock. Requires the same preserved
 * game view that has reached F0446 phase 3 and an initialized M11 renderer.
 * Returns 1 only after the complete 900-frame END receipt; 2 means the
 * source-supported user interruption completed, 3 means host quit, and 0
 * means validation or playback failed. Phase 4 is assigned only on return 1.
 * menuState may be NULL for a caller without launcher focus-pause settings. */
int M11_PlayDm1Pc34NativeEnd(M11_GameViewState* view,
                             const M12_StartupMenuState* menuState,
                             int debug);

#ifdef __cplusplus
}
#endif

#endif
