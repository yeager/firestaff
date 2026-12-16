#ifndef THERON_V1_SCENE_CAMERA_H
#define THERON_V1_SCENE_CAMERA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t dx[4], dy[4];
    uint32_t tag;
} TheronV1SceneCameraSource;

typedef struct {
    uint8_t x, y, final_direction;
} TheronV1SceneCameraTarget;

/* Authenticate the JP source and retain the $5084/$5088 direction tables. */
bool theron_v1_scene_camera_read(const uint8_t *track, size_t size,
    const char *md5, TheronV1SceneCameraSource *out);

/* $70 reads command bytes 3 and 4 into $2F/$30, then $68:506A
 * transforms party coordinates and facing into the $42/$43 target.
 * The caller supplies the current command in its original byte order.
 * All coordinates and offsets use the source's wrapping byte arithmetic. */
bool theron_v1_scene_camera_target(const TheronV1SceneCameraSource *source,
    uint8_t party_x, uint8_t party_y, uint8_t facing,
    const uint8_t *command, size_t length, TheronV1SceneCameraTarget *out);

/* $68:50AF adds one direction vector to the party coordinates.
 * The $6A:CD8F and $6A:CC1D paths use this adjacent square. */
bool theron_v1_scene_camera_adjacent(const TheronV1SceneCameraSource *source,
    uint8_t party_x, uint8_t party_y, uint8_t facing,
    TheronV1SceneCameraTarget *out);

#endif
