#ifndef NEXUS_V1_SCENE_PROJECTION_H
#define NEXUS_V1_SCENE_PROJECTION_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    int32_t dividend_x, dividend_y, scale_x, scale_y;
} Nexus_V1_SceneProjectionAxes;

typedef struct {
    uint16_t center_x, center_y, origin_x, origin_y, width, height, root;
    Nexus_V1_SceneProjectionAxes axes;
} Nexus_V1_GameplayProjectionInitial;

typedef struct {
    uint16_t mode;
    int32_t depth_min, depth_max, scale_x, scale_y;
} Nexus_V1_SceneProjectionMode;

/* Reproduce 06089644. The source retains the existing dividends and uses
 * their low words when the new mode is at least two. Failure leaves output
 * unchanged. */
int nexus_v1_scene_projection_mode(const uint8_t *dm, size_t size, uint16_t mode,
    int32_t depth_min, int32_t depth_max, const Nexus_V1_SceneProjectionAxes *axes,
    Nexus_V1_SceneProjectionMode *output);

/* Apply the SH-2 060896a0 projection setup. The caller supplies the
 * runtime mode at 060970e0 and the two unsigned word arguments. Modes below
 * two retain the previous scales. A zero divisor in the scale-writing path
 * is rejected. Failure leaves output unchanged. */
int nexus_v1_scene_projection_axes(const uint8_t *dm, size_t size, int32_t mode,
    uint16_t x, uint16_t y, const Nexus_V1_SceneProjectionAxes *previous,
    Nexus_V1_SceneProjectionAxes *output);

/* Reproduce the gameplay viewport setup at 06025226..06025254.
 * The caller establishes the projection mode and any retained scales. */
int nexus_v1_gameplay_projection_initial(const uint8_t *dm, size_t size,
    int32_t mode, const Nexus_V1_SceneProjectionAxes *previous,
    Nexus_V1_GameplayProjectionInitial *output);

#endif
