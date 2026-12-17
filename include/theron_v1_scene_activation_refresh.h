#ifndef THERON_V1_SCENE_ACTIVATION_REFRESH_H
#define THERON_V1_SCENE_ACTIVATION_REFRESH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t tag;
} TheronV1SceneActivationRefreshSource;

/* Authenticate the regional SET-to-refresh call and the current-scene gate.
 * The full Track 02 image must match its declared identity. */
bool theron_v1_scene_activation_refresh_read(
    const uint8_t *track, size_t size, const char *md5,
    TheronV1SceneActivationRefreshSource *out);

/* Inputs are the live source register values at the $DC09/$DC03 call.
 * The caller must establish the SET path and the $29 selector.
 * A true result requests the scene refresh. It does not authorize a teleport. */
bool theron_v1_scene_activation_refresh_requested(
    const TheronV1SceneActivationRefreshSource *source,
    uint8_t event_map_29, uint8_t active_map_3e,
    uint8_t target_x, uint8_t target_y, uint8_t active_x, uint8_t active_y);

#endif
