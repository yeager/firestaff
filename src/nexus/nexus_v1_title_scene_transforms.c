#include "nexus_v1_title_scene_transforms.h"
#include "nexus_v1_scene_placement_list.h"
#include "nexus_v1_scene_node.h"
#include "nexus_v1_fixed_projection.h"
#include <stdlib.h>
#include <string.h>

int nexus_v1_title_scene_transforms(const uint8_t *dgn, size_t dgn_size,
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
        !nexus_v1_title_scene_graph(dgn, dgn_size, cx, cz, radius, NULL, 0, &n))
        return 0;
    *count = n;
    if (!out) return 1;
    if (capacity < n || n > SIZE_MAX / sizeof(*nodes) ||
        n > SIZE_MAX / sizeof(*result)) return 0;
    nodes = malloc(n * sizeof(*nodes));
    result = malloc(n * sizeof(*result));
    if (!nodes || !result ||
        !nexus_v1_title_scene_graph(dgn, dgn_size, cx, cz, radius, nodes, n, &n))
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
            !nexus_v1_fixed_compose(view, result[i].world, result[i].view))
            goto done;
    }
    memcpy(out, result, n * sizeof(*out));
    ok = 1;
done:
    free(result);
    free(nodes);
    return ok;
}
