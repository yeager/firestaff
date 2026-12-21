#include "nexus_v1_title_scene_transforms.h"
#include "nexus_v1_scene_placement_list.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_fixed_projection.h"
#include "nexus_v1_live_scene_pose.h"
#include "nexus_v1_live_grid_center.h"
#include "nexus_v1_flat_grid_geometry.h"
#include <stdlib.h>
#include <string.h>

static int scene_graph(const uint8_t *dgn, size_t size, const uint8_t *ram,
    size_t ram_size, int verified, int32_t cx, int32_t cz, uint32_t radius,
    Nexus_V1_TitleSceneNode *nodes, size_t capacity, size_t *count)
{
    if (ram || ram_size || verified)
        return nexus_v1_title_scene_graph_from_work_ram(dgn, size, ram, ram_size,
            verified, cx, cz, radius, nodes, capacity, count);
    return nexus_v1_title_scene_graph(dgn, size, cx, cz, radius, nodes, capacity, count);
}

static int scene_transforms(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *ram, size_t ram_size, int verified,
    int32_t cx, int32_t cz, uint32_t radius,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *out, size_t capacity, size_t *count)
{
    Nexus_V1_TitleSceneNode *nodes = NULL;
    Nexus_V1_TitleSceneTransform *result = NULL;
    int32_t view[12], root_parent[12];
    Nexus_V1_SceneNode outer = {0};
    size_t n, i;
    int ok = 0;
    if (!count) return 0;
    *count = 0;
    if ((!out && capacity) || !scene_parent ||
        !nexus_v1_scene_camera_transform(camera, dm, dm_size, camera_parent, view) ||
        !scene_graph(dgn, dgn_size, ram, ram_size, verified, cx, cz, radius, NULL, 0, &n))
        return 0;
    *count = n;
    if (!out) return 1;
    if (capacity < n || n > SIZE_MAX / sizeof(*nodes) ||
        n > SIZE_MAX / sizeof(*result)) return 0;
    nodes = malloc(n * sizeof(*nodes));
    result = malloc(n * sizeof(*result));
    if (!nodes || !result ||
        !scene_graph(dgn, dgn_size, ram, ram_size, verified, cx, cz, radius, nodes, n, &n))
        goto done;
    /* The source graph is attached below a zero-rotation traversal node.
     * Its fixed-point rotations still round each matrix coefficient. */
    outer.rotation_count = 3;
    outer.rotations[0].operation = 4;
    outer.rotations[1].operation = 5;
    outer.rotations[2].operation = 6;
    if (!nexus_v1_scene_node_transform(&outer, dm, dm_size, scene_parent, root_parent))
        goto done;
    for (i = 0; i < n; ++i) {
        const int32_t *parent = i ? result[0].world : root_parent;
        result[i].node = nodes[i];
        if (!nexus_v1_scene_placement_transform(&nodes[i].placement, dm, dm_size,
                                                  parent, result[i].world) ||
            !nexus_v1_fixed_compose_sh2(view, result[i].world, result[i].view))
            goto done;
    }
    memcpy(out, result, n * sizeof(*out));
    ok = 1;
done:
    free(result);
    free(nodes);
    return ok;
}

int nexus_v1_title_scene_transforms(const uint8_t *dgn, size_t size,
    int32_t cx, int32_t cz, uint32_t radius,
    const Nexus_V1_SceneCamera *camera, const uint8_t *dm, size_t dm_size,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_TitleSceneTransform *out, size_t capacity, size_t *count)
{
    return scene_transforms(dgn, size, NULL, 0, 0, cx, cz, radius, camera, dm,
        dm_size, camera_parent, scene_parent, out, capacity, count);
}

static int live_transforms(const uint8_t *dgn, size_t size,
    const uint8_t *ram, size_t ram_size, int verified,
    uint32_t radius, const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height, int16_t step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count)
{
    Nexus_V1_SceneCamera next;
    Nexus_V1_SceneWindow selected;
    int32_t xz[2];
    int16_t center[2];
    if (!position || !camera || !window || !count) return 0;
    xz[0] = position[0];
    xz[1] = position[2];
    if (!nexus_v1_live_grid_center(xz, 64, 64, center) ||
        !nexus_v1_scene_window(center[0], center[1], radius, 64, 64, &selected) ||
        !nexus_v1_live_scene_pose(previous, position, angles, height, step, &next) ||
        !scene_transforms(dgn, size, ram, ram_size, verified, center[0], center[1], radius,
            &next, dm, dm_size, camera_parent, scene_parent, output, capacity, count))
        return 0;
    *camera = next;
    *window = selected;
    return 1;
}

int nexus_v1_scene_live_transforms(const uint8_t *dgn, size_t size,
    uint32_t radius, const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height, int16_t step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count)
{
    return live_transforms(dgn, size, NULL, 0, 0, radius, previous, position,
        angles, height, step, dm, dm_size, camera_parent, scene_parent, camera,
        window, output, capacity, count);
}

int nexus_v1_scene_live_transforms_from_work_ram(const uint8_t *dgn, size_t size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t radius,
    const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height, int16_t step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count)
{
    if (!ram || ram_size != 0x100000u || !verified) return 0;
    return live_transforms(dgn, size, ram, ram_size, verified, radius, previous,
        position, angles, height, step, dm, dm_size, camera_parent, scene_parent,
        camera, window, output, capacity, count);
}

int nexus_v1_title_scene_live_transforms(const uint8_t *dgn, size_t size,
    const Nexus_V1_SceneCamera *previous, const int32_t position[3],
    const uint16_t angles[3], int32_t height, int16_t step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count)
{
    /* The authenticated title call sites supply radius five. */
    return nexus_v1_scene_live_transforms(dgn, size, 5, previous, position,
        angles, height, step, dm, dm_size, camera_parent, scene_parent,
        camera, window, output, capacity, count);
}

int nexus_v1_scene_grid_transforms(const uint8_t *dgn, size_t size,
    uint32_t x, uint32_t z, uint32_t radius, int32_t vertical_offset,
    const uint16_t angles[3], const Nexus_V1_SceneCamera *previous,
    int32_t height_offset, int16_t vertical_step,
    const uint8_t *dm, size_t dm_size, const int32_t camera_parent[12],
    const int32_t scene_parent[12], Nexus_V1_SceneCamera *camera,
    Nexus_V1_SceneWindow *window, Nexus_V1_TitleSceneTransform *output,
    size_t capacity, size_t *count)
{
    int32_t position[3];
    if (!nexus_v1_grid_center_position(dgn, size, x, z, vertical_offset, position))
        return 0;
    return nexus_v1_scene_live_transforms(dgn, size, radius, previous, position,
        angles, height_offset, vertical_step, dm, dm_size, camera_parent,
        scene_parent, camera, window, output, capacity, count);
}
