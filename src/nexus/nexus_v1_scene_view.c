#include "nexus_v1_scene_view.h"
#include "nexus_v1_fixed_projection.h"
#include <stdlib.h>
#include <string.h>

int nexus_v1_scene_view_transforms(
    const Nexus_V1_SceneCamera *camera, const int32_t camera_parent[12],
    const uint8_t *memory, size_t memory_size, uint32_t base, uint32_t root,
    const uint8_t *dm_bin, size_t dm_size, const int32_t scene_parent[12],
    Nexus_V1_SceneTransform *output, size_t capacity, size_t *count)
{
    Nexus_V1_SceneTransform *nodes = NULL;
    int32_t view[12], composed[12];
    size_t n = 0, i;
    int ok = 0;
    if (!count) return 0;
    *count = 0;
    if ((!output && capacity) || !scene_parent ||
        !nexus_v1_scene_camera_transform(camera, dm_bin, dm_size, camera_parent, view) ||
        !nexus_v1_scene_node_transforms(memory, memory_size, base, root, dm_bin, dm_size,
                                        scene_parent, NULL, 0, &n)) return 0;
    *count = n;
    if (!output) return 1;
    if (capacity < n) return 0;
    if (!n) return 1;
    nodes = malloc(n * sizeof(*nodes));
    if (!nodes) return 0;
    if (!nexus_v1_scene_node_transforms(memory, memory_size, base, root, dm_bin, dm_size,
                                       scene_parent, nodes, n, &n)) goto done;
    for (i = 0; i < n; ++i) {
        if (!nexus_v1_fixed_compose_sh2(view, nodes[i].matrix, composed)) goto done;
        memcpy(nodes[i].matrix, composed, sizeof(composed));
    }
    memcpy(output, nodes, n * sizeof(*nodes));
    ok = 1;
done:
    free(nodes);
    return ok;
}
