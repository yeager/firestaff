#ifndef THERON_V1_SCENE_OPEN_SCAN_H
#define THERON_V1_SCENE_OPEN_SCAN_H
#include "theron_v1_scene_square_dispatch.h"

typedef struct { bool jp; uint32_t tag; } TheronV1SceneOpenScanSource;
typedef struct {
    uint8_t saved_direction,saved_y,stack_x,phase;
    bool pending;
} TheronV1SceneOpenScan;

typedef enum {
    THERON_OPEN_SCAN_INVALID=-1,
    THERON_OPEN_SCAN_CALL_5803,
    THERON_OPEN_SCAN_DRAW_ITEM, /* $55CB / US $55CD, A is the item class */
    THERON_OPEN_SCAN_STOP_ITEM  /* $560D / US $560F */
} TheronV1SceneOpenScanRoute;

bool theron_v1_scene_open_scan_read(const uint8_t *,size_t,const char *,
    TheronV1SceneOpenScanSource *);

/* Begin at the $55B1 continuation returned by square dispatch. Execute
 * the $57CB setup and stop before each required $5803 call, or at the
 * first item continuation. map_mpr owns TAM. RAM aliases MPR1.
 * The caller owns $5803 and all its effects, including live RAM and MPRs.
 * State must initially be zero. CPU stack, flags and timing remain external.
 * next_pc is the source call target or continuation. a and x are the
 * source inputs at $5803, or A at $55CB/$560D. */
typedef struct { uint16_t next_pc; uint8_t a,x; } TheronV1SceneOpenScanCall;
TheronV1SceneOpenScanRoute theron_v1_scene_open_scan_begin(
    const TheronV1SceneOpenScanSource *,uint16_t entry_pc,uint8_t *ram,size_t,
    const TheronV1BitmapBlockBus *,TheronV1SceneMapMpr,bool decimal,
    TheronV1SceneOpenScan *,TheronV1SceneOpenScanCall *);

/* Resume after the caller has executed $5803 and applied its live effects.
 * returned_a is the actual A at the source return. */
TheronV1SceneOpenScanRoute theron_v1_scene_open_scan_resume(
    const TheronV1SceneOpenScanSource *,uint8_t *ram,size_t,
    uint8_t returned_a,bool decimal,TheronV1SceneOpenScan *,
    TheronV1SceneOpenScanCall *);
#endif
