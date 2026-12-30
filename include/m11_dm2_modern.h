#ifndef FIRESTAFF_M11_DM2_MODERN_H
#define FIRESTAFF_M11_DM2_MODERN_H

#include "dm2_modern_scene.h"
#include "m11_game_view.h"

/* The host installs the OpenGL renderer. Without one, DM2 keeps the smooth
 * enlargement of its own view. */
void M11_Dm2Modern_SetRenderer(DM2_ModernRender render);
/* Without this, creatures and items keep their pictures. */
void M11_Dm2Modern_SetBodies(DM2_ModernBodyKnown known);

/* Draws the 320x200 DM2 game page into 320*scale by 200*scale RGBA8, with
 * the dungeon view in 3D when the frame allows it. The indexed page is the
 * finished Original frame and palette holds six-bit colors. Returns 2 for a
 * 3D view, 1 for an enlarged page and 0 when the page is not ours. */
int M11_Dm2Modern_DrawPage(const M11_GameViewState *view,
    const uint8_t *indexed, const uint8_t palette[256][3], int scale,
    uint8_t *rgba);

/* Creatures, flames and water move by this clock. Zero makes them follow the
 * frames instead, for repeatable captures. */
void M11_Dm2Modern_SetClock(uint64_t milliseconds);
/* The last page showed something that moves between game ticks. */
int M11_Dm2Modern_Moving(void);

/* The scene of the last recorded view, for tests. */
int M11_Dm2Modern_BuildScene(const M11_GameViewState *view,
    const uint8_t palette[256][3], int scale, DM2_ModernScene *scene);

#endif
