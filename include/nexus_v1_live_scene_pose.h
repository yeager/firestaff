#ifndef NEXUS_V1_LIVE_SCENE_POSE_H
#define NEXUS_V1_LIVE_SCENE_POSE_H

#include "nexus_v1_scene_camera.h"

/* Bind the player/entity pose to the camera update at 0x06010D00.
 * The caller supplies the live entity position and angle words, the
 * configuration's vertical offset and the signed vertical adjustment word.
 * The previous camera supplies its separately retained first translation.
 * The scene root remains in world coordinates. Output may alias previous.
 */
int nexus_v1_live_scene_pose(const Nexus_V1_SceneCamera *previous,
                             const int32_t entity_position[3],
                             const uint16_t entity_angles[3],
                             int32_t height_offset, int16_t vertical_step,
                             Nexus_V1_SceneCamera *output);
#endif
