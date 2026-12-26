#ifndef M11_DM1_MODERN_PROGRESSIVE_H
#define M11_DM1_MODERN_PROGRESSIVE_H

#include <stddef.h>
#include <stdint.h>
#include "m11_game_view.h"

/* Compose a partial Modern frame after full scene admission fails. The
 * caller supplies the same indexed frame drawn by the game. The output is
 * 640 x 400 RGBA. Unsupported source-owned pixels and the HUD remain intact.
 * Returns zero without publishing when the source frame cannot be bound. */
int M11_Dm1ModernProgressiveCompose(const M11_GameViewState *view,
    const uint8_t *indexed, uint8_t *rgba, size_t capacity);

#endif
