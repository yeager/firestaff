#ifndef FIRESTAFF_M11_CSB_V22_PRESENT_H
#define FIRESTAFF_M11_CSB_V22_PRESENT_H

#include "m11_game_view.h"

/* Render-thread ownership. Close before SDL video shutdown. A zero return
 * leaves the source indexed page available to the ordinary presenter. */
int M11_CsbV22Present_Draw(const M11_GameViewState *view,
                           const unsigned char *indexed);
void M11_CsbV22Present_Close(void);
/* Put the corridor of the Modern dungeon behind the opening entrance doors of
 * a page of 1280 x 800 RGBA pixels. Zero leaves the page as it is. Without a
 * page it only draws the corridor for later, and tells whether it did so now.
 * The caller must then present its page again. */
int M11_CsbV22Present_DrawCorridor(const M11_GameViewState *view, uint8_t *rgba);

#endif
