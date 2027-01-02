#ifndef FIRESTAFF_M11_CSB_V22_WIDE_H
#define FIRESTAFF_M11_CSB_V22_WIDE_H
#include "m11_game_view.h"

int M11_CsbV22Wide_Requested(void);
int M11_CsbV22Wide_Draw(const M11_GameViewState *view,
    const CSB_V1_BootProfile *profile, const CSB_V1_RuntimeProfile *runtime,
    const uint8_t palette[256][3], const uint8_t viewport_palette[16][3],
    const uint8_t *indices, int discontinuity);
void M11_CsbV22Wide_Close(void);
/* Stop presenting but keep the GPU scene for the next supported frame. */
void M11_CsbV22Wide_Suspend(void);
/* Steps and quarter turns of the party glide by this clock in milliseconds.
 * Zero gives still views, for repeatable captures. Off with
 * FIRESTAFF_CSB_MODERN_GLIDE=0. */
void M11_CsbV22Wide_SetClock(uint64_t milliseconds);
/* Whether the camera is on its way after a step or a turn. */
int M11_CsbV22Wide_Gliding(void);
/* The cursor for the next draw: 18 x 18 color indices, its corner and the
 * pointer in source coordinates. NULL removes it. The caller owns the icon. */
void M11_CsbV22Wide_SetCursor(const uint8_t icon[18*18], int left, int top,
                              int pointer_x, int pointer_y);
/* -1 means no wide frame is active, 0 means no source target. */
int M11_CsbV22Wide_MapPointer(int x, int y, int *source_x, int *source_y);
#endif
