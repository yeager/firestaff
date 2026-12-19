#include "nexus_v1_scene_light.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_face_visibility.h"

void nexus_v1_scene_light_gameplay(uint16_t heading, Nexus_V1_SceneLight *light)
{
    if (!light) return;
    light->angles[0] = 0x2000;
    light->angles[1] = heading;
    light->angles[2] = 0;
    light->vector[0] = 0;
    light->vector[1] = 0;
    light->vector[2] = -65536;
}

int nexus_v1_scene_light_direction(const Nexus_V1_SceneLight *light,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t size,
    const int32_t parent[12], int32_t direction[3])
{
    static const int32_t identity[12] = {65536,0,0,0, 0,65536,0,0, 0,0,65536,0};
    Nexus_V1_SceneNode node = {0};
    int32_t light_matrix[12], view[12], world[3], result[3];
    if (!light || !camera || !parent || !direction) return 0;
    node.rotation_count = 3;
    /* The CPU applies the third, second and first angle in that order. */
    node.rotations[0] = (Nexus_V1_SceneRotation){light->angles[2], 6};
    node.rotations[1] = (Nexus_V1_SceneRotation){light->angles[1], 5};
    node.rotations[2] = (Nexus_V1_SceneRotation){light->angles[0], 4};
    if (!nexus_v1_scene_node_transform_sh2(&node, dm, size, identity, light_matrix) ||
        !nexus_v1_scene_camera_transform(camera, dm, size, parent, view) ||
        !nexus_v1_face_transform_normal(light_matrix, light->vector, world) ||
        !nexus_v1_face_transform_normal(view, world, result)) return 0;
    direction[0] = result[0];
    direction[1] = result[1];
    direction[2] = result[2];
    return 1;
}
