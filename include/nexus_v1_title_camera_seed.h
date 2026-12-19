#ifndef NEXUS_V1_TITLE_CAMERA_SEED_H
#define NEXUS_V1_TITLE_CAMERA_SEED_H

#include "nexus_v1_scene_camera.h"

/* Reproduce the replacement path at 06010cce..06010d46 and
 * 060892ce..060893b6. The caller establishes the active pose pointers.
 * The first translation is retained from previous. The two pose destination
 * pointers must alias and the angle source must be separate. Failure leaves
 * output unchanged. */
int nexus_v1_title_camera_seed(const uint8_t *work_ram_high, size_t ram_size,
    int scene_verified, const Nexus_V1_SceneCamera *previous,
    Nexus_V1_SceneCamera *output);

#endif
