#ifndef THERON_V1_SCENE_LIVE_STAGES_H
#define THERON_V1_SCENE_LIVE_STAGES_H

#include "theron_v1_scene_dispatch.h"
#include "theron_v1_scene_assets.h"
#include "theron_v1_scene_stage_init.h"

/* $C72D..C740 writes four visibility bytes at this point in $C710.
 * These zero-page bytes are subsequently reused by other routines.
 * Invalid input leaves the output unchanged. */
bool theron_v1_scene_stage_visibility(const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t visibility[4]);

/* Apply only when execution reaches $CE55 with X identifying the slot.
 * $5BA3 ORs $5B into the existing stage flag. */
bool theron_v1_scene_stage_mark_ce55(TheronV1SceneStageSlot slots[4],
    uint8_t stage);

/* $DA01..DA27 with the live stage flag, bounds and $DB. $5B97 returns
 * one when X+1 equals $DB. The result stops at the existing dispatcher
 * action and does not execute any draw or modify the stage. */
bool theron_v1_scene_stage_dispatch_start(
    const TheronV1SceneStageSlot slots[4], uint8_t active_count,
    uint8_t stage, uint8_t db, TheronV1SceneDispatch *dispatch);

/* At the $DA01 boundary, draw only the case 1 branch through $4E2C.
 * $DB and $2E1C are separate live bytes. The returned dispatch stops
 * before the subsequent source calls. Other branches leave outputs intact. */
bool theron_v1_scene_live_case1_to_vdc(Theron_V1_VdcDevice *device,
    const TheronV1SceneAssets *assets, const TheronV1SceneStageSlot slots[4],
    uint8_t active_count, uint8_t stage, uint8_t db, uint8_t comparison_byte,
    TheronV1SceneDispatch *dispatch);

#endif
