#ifndef NEXUS_V1_SCENE_CAMERA_H
#define NEXUS_V1_SCENE_CAMERA_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int32_t first_translation[3], origin_translation[3];
    uint16_t angles[3];
    uint32_t order;
} Nexus_V1_SceneCamera;

/* Decode the 36-byte camera block beginning at Saturn address 0x0609707c.
 * The order word is at offset 32. Values remain in source coordinates. */
int nexus_v1_scene_camera_decode(const uint8_t *bytes, size_t size,
                                 Nexus_V1_SceneCamera *camera);

/* Copy the 3x4 fixed-point identity used by the SH-2 camera and scene
 * initialization path. The caller establishes when that path executes. */
void nexus_v1_scene_initial_parent(int32_t output[12]);

/* Reproduce the camera DSP command sequence at 0x0608a09c. The parent
 * matrix is the matrix read by the initial DMA. Output is unchanged on failure.
 * This computes the camera matrix, without deciding its use by a renderer. */
int nexus_v1_scene_camera_transform(const Nexus_V1_SceneCamera *camera,
                                    const uint8_t *dm_bin, size_t dm_size,
                                    const int32_t parent[12], int32_t output[12]);

/* Publish the live camera matrix at 060969D4 for bounds traversal.
 * The caller supplies the initial DMA parent used by the retail camera path.
 * Failure leaves RAM unchanged. */
int nexus_v1_scene_camera_publish_bounds(uint8_t *ram, size_t ram_size, int verified,
    const uint8_t *dm, size_t dm_size, const int32_t parent[12]);
#endif
