#ifndef FIRESTAFF_CSB_V22_WIDE_POINTER_H
#define FIRESTAFF_CSB_V22_WIDE_POINTER_H

#include "csb_v22_wide_hud.h"
#include "csb_v22_world_pick.h"

typedef enum CSB_V22_PointerRoute {
    CSB_V22_POINTER_INVALID = -1,
    CSB_V22_POINTER_OUTSIDE = 0,
    CSB_V22_POINTER_HUD = 1,
    CSB_V22_POINTER_WORLD = 2
} CSB_V22_PointerRoute;

typedef struct CSB_V22_PointerHit {
    int pixel_x, pixel_y; /* Drawable pixels, top-left origin. */
    int source_x, source_y; /* Valid for HUD only. */
    CSB_V22_PickRay ray; /* Valid for WORLD only. */
} CSB_V22_PointerHit;

/* Route a drawable pixel against the same HUD layout and world viewport
 * used by the presenter. The projection must be the exact column-major
 * matrix used to draw that viewport. HUD takes precedence over the world.
 * INVALID denotes bad arguments/layout or an unusable world projection.
 * OUTSIDE denotes a pixel outside the drawable or world viewport.
 * Output is unchanged on INVALID and OUTSIDE. No game state is accessed. */
CSB_V22_PointerRoute csb_v22_wide_pointer_route(
    const CSB_V22_WideHud *layout, const CSB_V22_PickViewport *world,
    int pixel_x, int pixel_y, const float view_projection[16],
    CSB_V22_PointerHit *output);

/* Route integer window coordinates on HiDPI displays. Map the center of
 * each window pixel to its containing drawable pixel before routing.
 * Window and drawable dimensions must describe the same unletterboxed
 * surface. For other transforms use the drawable-pixel entry point. */
CSB_V22_PointerRoute csb_v22_wide_pointer_route_window(
    const CSB_V22_WideHud *layout, const CSB_V22_PickViewport *world,
    int window_width, int window_height, int window_x, int window_y,
    const float view_projection[16], CSB_V22_PointerHit *output);

#endif
