#ifndef NEXUS_V1_SCENE_LIGHT_H
#define NEXUS_V1_SCENE_LIGHT_H

#include "nexus_v1_scene_camera.h"

typedef struct {
    uint16_t angles[3];
    int32_t vector[3];
} Nexus_V1_SceneLight;

/* Initialize the retail gameplay light. The source sets pitch to 0x2000,
 * roll to zero and copies the player heading to the middle angle. */
void nexus_v1_scene_light_gameplay(uint16_t heading, Nexus_V1_SceneLight *light);

/* Execute the title's direct light-angle copy and matrix/vector setup
 * (06089240, 0608a284). The angle source is the live record at 0604be30.
 * The camera-space direction is subsequently produced by the scene renderer.
 * Failure leaves work RAM unchanged. */
int nexus_v1_scene_light_title_apply(const uint8_t *dm, size_t dm_size,
    uint8_t *work_ram, size_t ram_size, int verified);

/* Update the title's second light angle from the live slot and the
 * signed scene offset at 060494E4, then run the light setup. */
int nexus_v1_scene_light_title_update(const uint8_t *dm, size_t dm_size,
    uint8_t *work_ram, size_t ram_size, int verified);

/* Reproduce the two SH-2 vector transforms at 0608a288..0608a2ba.
 * The caller supplies the source light angles and vector, camera and parent
 * matrix from the same scene. Output is the camera-space face-sort direction.
 * Failure leaves output unchanged. */
int nexus_v1_scene_light_direction(const Nexus_V1_SceneLight *light,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], int32_t direction[3]);

/* Evaluate the title light using the current slot angle and the scene
 * offset in work RAM. The remaining light fields come from the scene. */
int nexus_v1_scene_light_title_direction(const Nexus_V1_SceneLight *light,
    uint16_t slot_angle, const uint8_t *work_ram, size_t ram_size,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], int32_t direction[3]);
#endif
