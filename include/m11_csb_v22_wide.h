#ifndef FIRESTAFF_M11_CSB_V22_WIDE_H
#define FIRESTAFF_M11_CSB_V22_WIDE_H
#include "m11_game_view.h"

int M11_CsbV22Wide_Requested(void);
int M11_CsbV22Wide_Draw(const M11_GameViewState *view,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[256][3], const uint8_t viewport_palette[16][3],
    const uint8_t *indices, int discontinuity);
void M11_CsbV22Wide_Close(void);
/* -1 means no wide frame is active, 0 means no source target. */
int M11_CsbV22Wide_MapPointer(int x, int y, int *source_x, int *source_y);
#endif
