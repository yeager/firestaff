#ifndef THERON_V1_SCENE_GROUND_SCAN_H
#define THERON_V1_SCENE_GROUND_SCAN_H

#include "theron_v1_scene_tile_setup.h"
#include "theron_v1_scene_ground_chain.h"

typedef struct {
    char track02_md5[33];
    bool jp;
    uint32_t tag;
} TheronV1SceneGroundScanSource;

typedef struct {
    uint16_t handle;
    uint8_t base, mpr3;
    bool active;
} TheronV1SceneGroundScan;

typedef struct {
    uint16_t handle, next_handle, pointer, next_pc;
    uint8_t bank, type, value_4d;
    bool write_4d, resolved;
} TheronV1SceneGroundScanStep;

typedef enum {
    THERON_GROUND_SCAN_INVALID=-1,
    THERON_GROUND_SCAN_DONE=0,
    THERON_GROUND_SCAN_FOLLOW=1
} TheronV1SceneGroundScanResult;

bool theron_v1_scene_ground_scan_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneGroundScanSource *out);

/* Enter at $568D/$568F after a ground-scan tile setup. The caller supplies
 * live $36/$37, $00 and MPR3 after $5034. No bank view is modified. */
bool theron_v1_scene_ground_scan_begin(TheronV1SceneGroundScan *state,
    const TheronV1SceneGroundScanSource *source,
    const TheronV1SceneTileSetup *setup,const Theron_V1_World *world,
    uint16_t handle,uint8_t base,uint8_t mpr3);

/* Execute one iteration. FOLLOW updates the handle and MPR3 shadow and
 * reports the optional $4D store. DONE reaches $5705/$5707. The caller
 * owns the remaining scratch effects and subsequent drawing. Views must
 * remain stable for the duration of this call. Failure leaves state and
 * out unchanged. */
TheronV1SceneGroundScanResult theron_v1_scene_ground_scan_step(
    TheronV1SceneGroundScan *state,const TheronV1SceneGroundScanSource *source,
    TheronV1SceneGroundBankView view,void *context,TheronV1SceneGroundScanStep *out);

#endif
