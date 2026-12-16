#ifndef THERON_V1_BOOT_SCENE_C807_JP_H
#define THERON_V1_BOOT_SCENE_C807_JP_H
#include "theron_v1_boot_scene_runtime.h"

/* First cold JP draw at $6B:C807, inside the $4200 allocator.
 * selected_bb, mode, direction_2957 and rows_2cfb are live source bytes.
 * Caller owns the intervening scan and IRQ delivery. This writes VDC state
 * only. Display-start publication remains a separate caller-owned event.
 * The previous stage and neighbor flags are live mutable source shadows. */
bool theron_v1_boot_scene_draw_c807_jp(const Theron_V1_BootProfile *profile,
    const Theron_V1_World *world,const TheronV1BootSceneRuntime *runtime,
    Theron_V1_VdcDevice *vdc,uint8_t mode,uint8_t selected_bb,
    uint8_t *previous_stage,uint8_t neighbor_flags[6],uint8_t direction_2957,
    const uint8_t rows_2cfb[16]);
#endif
