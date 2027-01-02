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
/* The corridor behind the entrance doors (ENTRANCE.C F0797) in the stone and
 * light of Modern: 232 x 200 source pixels at M11_CSB_CORRIDOR_SCALE, RGBA. Its
 * corner is the corner of the original 224 x 136 view. Drawn
 * once. NULL leaves the original's drawing. */
enum { M11_CSB_CORRIDOR_SCALE=4, M11_CSB_CORRIDOR_WIDTH=232 };
const uint8_t *M11_CsbV22Wide_Corridor(const CSB_V1_BootProfile *profile,
                                       const uint8_t palette[16][3]);
int M11_CsbV22Wide_HoldsCorridor(const CSB_V1_BootProfile *profile);
/* -1 means no wide frame is active, 0 means no source target. */
int M11_CsbV22Wide_MapPointer(int x, int y, int *source_x, int *source_y);
#endif
