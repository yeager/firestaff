#ifndef FIRESTAFF_M11_CSB_V22_PRESENT_H
#define FIRESTAFF_M11_CSB_V22_PRESENT_H

#include "m11_game_view.h"

/* Render-thread ownership. Close before SDL video shutdown. A zero return
 * leaves the source indexed page available to the ordinary presenter. */
int M11_CsbV22Present_Draw(const M11_GameViewState *view,
                           const unsigned char *indexed);
void M11_CsbV22Present_Close(void);

#endif
