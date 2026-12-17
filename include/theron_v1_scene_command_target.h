#ifndef THERON_V1_SCENE_COMMAND_TARGET_H
#define THERON_V1_SCENE_COMMAND_TARGET_H

#include "theron_v1_scene_camera.h"

typedef struct {
    TheronV1SceneCameraSource transform;
    uint8_t forward[4], lateral[4];
    uint32_t tag;
} TheronV1SceneCommandTargetSource;

/* The caller owns the current $40/$41/$3F world-grid pose and the map
 * addressed by $2A/$2C after $4D71. Return false on an unavailable in-bounds
 * tile. Out-of-bounds reads are handled by the projection as zero. */
typedef bool (*TheronV1SceneCommandTileRead)(void *context, uint8_t x,
    uint8_t y, uint8_t *tile);

typedef enum {
    THERON_COMMAND_TARGET_INVALID = -1,
    THERON_COMMAND_TARGET_ORIGIN_RETURN = 0,
    THERON_COMMAND_TARGET_SPECIAL = 1,
    THERON_COMMAND_TARGET_CONTINUE = 2
} TheronV1SceneCommandTargetRoute;

typedef struct {
    uint8_t selector, origin_tile, origin_class;
    uint8_t staged_x, staged_y;
    uint8_t offset_forward, offset_lateral;
    uint8_t target_tile, target_class;
    uint8_t early_return_a;
} TheronV1SceneCommandTargetResult;

bool theron_v1_scene_command_target_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneCommandTargetSource *out);

/* Bounded $CDA0..$CDEC projection after $4D71. command is the live $BB
 * value, not a host key. SPECIAL and CONTINUE are dispatch boundaries after
 * the candidate tile read, and do not authorize a world-position commit.
 * On INVALID the result is unchanged. */
TheronV1SceneCommandTargetRoute theron_v1_scene_command_target(
    const TheronV1SceneCommandTargetSource *source, uint8_t command,
    uint8_t x, uint8_t y, uint8_t facing, uint8_t width, uint8_t height,
    TheronV1SceneCommandTileRead read_tile, void *context,
    TheronV1SceneCommandTargetResult *out);
#endif
