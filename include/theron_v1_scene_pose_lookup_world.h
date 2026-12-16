#ifndef THERON_V1_SCENE_POSE_LOOKUP_WORLD_H
#define THERON_V1_SCENE_POSE_LOOKUP_WORLD_H

#include "theron_v1_scene_pose_lookup.h"
#include "theron_v1_world.h"

typedef struct {
    TheronV1ScenePoseLookupSource lookup;
    char track02_md5[33];
    uint32_t tag;
} TheronV1ScenePoseLookupWorldSource;

bool theron_v1_scene_pose_lookup_world_read(const uint8_t *,size_t,const char *,
    TheronV1ScenePoseLookupWorldSource *);

/* Bind the successful $502F projection to an authenticated runtime world.
 * Coordinates are the caller's live $B4/$B5, supplied explicitly. Runtime
 * tile overlays must preserve directory bit $10. The live reference bank
 * is caller-owned and must match the world's retained initial reference.
 * This intentionally rejects changed reference words. No trigger, bank
 * mapping, or world mutation is performed. Failure leaves out unchanged. */
bool theron_v1_scene_pose_lookup_world(const TheronV1ScenePoseLookupWorldSource *,
    const Theron_V1_World *,const char *world_md5,int dungeon,int level,
    int x,int y,TheronV1SceneGroundBankView view,void *context,
    TheronV1ScenePoseLookup *out);

typedef struct {
    uint8_t tile;
    /* Lookup and descriptor fields are valid only after the open tile path. */
    TheronV1ScenePoseLookup lookup;
    TheronV1ScenePoseLoopResult descriptor;
} TheronV1ScenePoseWorldStep;

/* Project one $C23B iteration using the live world tile and its descriptor.
 * The caller supplies live scratch and bank views. This does not execute
 * either exit path or the subsequent $C27A continuation. Invalid inputs
 * leave out unchanged. */
TheronV1ScenePoseLoopRoute theron_v1_scene_pose_world_step(
    const TheronV1ScenePoseLookupWorldSource *,const Theron_V1_World *,
    const char *world_md5,int dungeon,int level,int x,int y,uint8_t ad,
    uint8_t b3,uint8_t base_0000,uint16_t counter,
    const TheronV1SceneRecordPoseState *before,TheronV1SceneGroundBankView view,
    void *context,TheronV1ScenePoseWorldStep *out);
#endif
