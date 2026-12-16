#ifndef THERON_V1_SCENE_COLD_POSE_H
#define THERON_V1_SCENE_COLD_POSE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* This pose describes the initializer phase, before the startup teleport.
 * It must never be substituted for the current gameplay party pose. */
typedef enum { THERON_COLD_POSE_INITIALIZER=1 } TheronV1SceneColdPosePhase;
typedef struct {
    uint8_t x,y,direction;
    TheronV1SceneColdPosePhase phase;
} TheronV1SceneColdPose;
typedef struct {
    bool ready,jp;
    TheronV1SceneColdPose initializer;
} TheronV1SceneColdPoseSource;

/* Authenticate the regional initializer and retain its immediate values.
 * Projection requires the caller to establish the initializer phase. */
bool theron_v1_scene_cold_pose_source_read(const uint8_t *track,size_t size,
    const char *md5,TheronV1SceneColdPoseSource *out);
bool theron_v1_scene_cold_pose_project(const TheronV1SceneColdPoseSource *source,
    TheronV1SceneColdPose *out);
#endif
