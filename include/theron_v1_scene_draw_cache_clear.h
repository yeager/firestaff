#ifndef THERON_V1_SCENE_DRAW_CACHE_CLEAR_H
#define THERON_V1_SCENE_DRAW_CACHE_CLEAR_H

#include "theron_v1_rect_vdc.h"

typedef struct {
    uint32_t tag;
    bool jp;
    uint8_t surface_0c[8], rectangle[5];
} TheronV1SceneDrawCacheClearSource;

/* Authenticate the regional $DBFA/$DC0D cache-change branch,
 * $5C73/$5C75, $5CBA/$5CBC and the $B920/$B9A3 rectangle primitive. */
bool theron_v1_scene_draw_cache_clear_read(const uint8_t *,size_t,const char *,
    TheronV1SceneDrawCacheClearSource *);

typedef enum {
    THERON_DRAW_CACHE_INVALID=-1,
    THERON_DRAW_CACHE_UNCHANGED_DC2B,
    THERON_DRAW_CACHE_CLEARED_5C76
} TheronV1SceneDrawCacheClearRoute;

typedef struct {
    uint8_t selector_2df6, redraw_count_2923;
    /* Valid only for CLEARED. */
    uint8_t surface_07, mpr5;
} TheronV1SceneDrawCacheClearResult;

/* Enter after $58FF and $5BE4 have returned to the $DBFA/$DC0D
 * cache comparison. Supply live $BA, returned A, $2DF6 and $2923. Equal
 * selectors bypass the clear. A change stores the selector, increments
 * $2923, and calls $5C73/$5C75. Its first $5CBA/$5CBC call clears
 * surface $0C through $B920/$B9A3. This applies that VDC effect and
 * reports the projected shadows. The rest of $5C73/$5C75, CPU scratch
 * and timing remain caller-owned. $00=$68, binary arithmetic, and
 * one-word VDC increment are required for the clear. The live surface
 * entry must match the authenticated initial entry. Invalid input
 * leaves device and out unchanged. */
TheronV1SceneDrawCacheClearRoute theron_v1_scene_draw_cache_clear_to_vdc(
    const TheronV1SceneDrawCacheClearSource *,Theron_V1_VdcDevice *,
    uint8_t old_ba,uint8_t selector_a,uint8_t cached_2df6,uint8_t redraw_count_2923,
    const uint8_t *live_surface_0c,size_t surface_size,uint8_t base_0000,bool decimal_mode,TheronV1SceneDrawCacheClearResult *out);

#endif
