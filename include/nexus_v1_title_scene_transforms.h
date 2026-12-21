#ifndef NEXUS_V1_TITLE_SCENE_TRANSFORMS_H
#define NEXUS_V1_TITLE_SCENE_TRANSFORMS_H

#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_scene_camera.h"

typedef struct {
    Nexus_V1_TitleSceneNode node;
    int32_t world[12], view[12];
} Nexus_V1_TitleSceneTransform;

/* Build the supported source graph and compose each node with the live camera.
 * Both parent matrices are supplied by the caller. World matrices retain the
 * source traversal's fixed-point rounding before camera composition. Output
 * is unchanged on failure. A NULL output queries the required count.
 * Successful transforms do not establish render admission.
 */
int nexus_v1_title_scene_transforms(const uint8_t *dgn, size_t dgn_size,
    int32_t center_x, int32_t center_z, uint32_t radius,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *output, size_t capacity, size_t *count);
/* Select a source window using the caller's verified radius and update
 * the camera from the same entity pose. The source graph supports only
 * bounded windows with known placement families. Outputs change on success. */
int nexus_v1_scene_live_transforms(const uint8_t *dgn, size_t dgn_size,
    uint32_t radius, const Nexus_V1_SceneCamera *previous,
    const int32_t entity_position[3], const uint16_t entity_angles[3],
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count);

/* Compose the verified work-RAM scene placements with the current camera. */
int nexus_v1_scene_live_transforms_from_work_ram(const uint8_t *dgn, size_t size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t radius,
    const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height, int16_t step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count);
/* Build a cell-centered gameplay scene from the current grid cell.
 * Entity angles and vertical offsets are supplied by their runtime owner.
 * This entry point does not interpolate movement between cells. */
int nexus_v1_scene_grid_transforms(const uint8_t *dgn, size_t dgn_size,
    uint32_t x, uint32_t z, uint32_t radius, int32_t vertical_offset,
    const uint16_t entity_angles[3], const Nexus_V1_SceneCamera *previous,
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count);
/* Select the title window from a normalized entity position, update the
 * camera from that same pose and compose the source graph. The caller owns
 * the entity and configuration. Camera and window outputs change on success. */
int nexus_v1_title_scene_live_transforms(const uint8_t *dgn, size_t dgn_size,
    const Nexus_V1_SceneCamera *previous, const int32_t entity_position[3],
    const uint16_t entity_angles[3], int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count);
#endif
