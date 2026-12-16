#ifndef M11_CSB_MAGIC_MAP_PRESENTATION_H
#define M11_CSB_MAGIC_MAP_PRESENTATION_H

#include "m11_game_view.h"
#include "csb_v1_magic_map_presentation_pc34_compat.h"

/* Call only at source F0347 or F0292 boundaries. The caller owns the
 * per-session cache, invalidation on panel close/load, and source dirty-bit
 * lifetime. Repaint never advances RNG. F0342 eye-held objects are not
 * bound by this bridge. */
int M11_GameView_CsbPresentMagicMapEvent(M11_GameViewState *state,
    CSB_MagicMapPresentation *presentation, CSB_MagicMapSourceEvent event);
int M11_GameView_CsbRepaintMagicMap(const M11_GameViewState *state,
    const CSB_MagicMapPresentation *presentation, unsigned char *frame,
    int width, int height);
#endif
