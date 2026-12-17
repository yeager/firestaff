#ifndef THERON_V1_SCENE_GROUND_DISPATCH_H
#define THERON_V1_SCENE_GROUND_DISPATCH_H

#include "theron_v1_scene_ground_projection.h"

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneGroundDispatchSource;

typedef struct {
    uint16_t handler[6];
    uint8_t count, descriptor[4], mpr3_at_lookup;
    bool descriptor_written;
} TheronV1SceneGroundDispatch;

bool theron_v1_scene_ground_dispatch_read(const uint8_t *,size_t,const char *,
    TheronV1SceneGroundDispatchSource *);

/* Project the $B09E/$B121 nonzero-$47 branch through $AC24/$AC32
 * and the inline $B02D/$B0B0 command filter. The caller owns $C1DF,
 * the actual handler calls, and all VDC writes. index_29 is the live
 * $29 selector at $AC24, independent of party facing. value_4d is the live
 * result after the ground scan. A zero value leaves the descriptor
 * unwritten. live_47/live_48 are the values at $B02D after $C1DF.
 * The callback provides the stable live $00+$0C bank.
 * Invalid input leaves out unchanged. */
bool theron_v1_scene_ground_dispatch(const TheronV1SceneGroundDispatchSource *,
    const TheronV1SceneTileSetup *,const Theron_V1_World *,uint8_t base,uint8_t index_29,
    uint8_t value_4d,uint8_t live_47,uint8_t live_48,TheronV1SceneGroundBankView,void *,
    TheronV1SceneGroundDispatch *);
#endif
