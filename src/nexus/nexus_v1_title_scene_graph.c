#include "nexus_v1_title_scene_graph.h"
#include <stdlib.h>
#include <string.h>

int nexus_v1_scene_window(int32_t cx, int32_t cz, uint32_t radius,
    uint32_t width, uint32_t height, Nexus_V1_SceneWindow *output)
{
    int64_t x0, z0, x1, z1;
    Nexus_V1_SceneWindow w;
    if (!output || !width || !height || cx < 0 || cz < 0 ||
        (uint32_t)cx >= width || (uint32_t)cz >= height) return 0;
    x0 = (int64_t)cx - radius;
    z0 = (int64_t)cz - radius;
    x1 = (int64_t)cx + radius + 1;
    z1 = (int64_t)cz + radius + 1;
    if (x0 < 0) x0 = 0;
    if (z0 < 0) z0 = 0;
    if (x1 > width) x1 = width;
    if (z1 > height) z1 = height;
    w.x = (uint32_t)x0;
    w.z = (uint32_t)z0;
    w.width = (uint32_t)(x1 - x0);
    w.height = (uint32_t)(z1 - z0);
    *output = w;
    return 1;
}

int nexus_v1_title_scene_graph(const uint8_t *dgn, size_t size,
    int32_t cx, int32_t cz, uint32_t radius,
    Nexus_V1_TitleSceneNode *out, size_t capacity, size_t *count)
{
    Nexus_V1_SceneWindow w;
    Nexus_V1_ScenePlacement *placements = NULL;
    size_t n, i;
    if (!count || (!out && capacity) ||
        !nexus_v1_scene_window(cx, cz, radius, 64, 64, &w) ||
        w.x + w.width > 63 || w.z + w.height > 63 ||
        !nexus_v1_scene_placement_list(dgn, size, w.x, w.z,
            w.x + w.width - 1, w.z + w.height - 1, NULL, 0, &n) ||
        n > UINT32_MAX - 2u || n > SIZE_MAX / sizeof(*placements)) return 0;
    *count = n + 2;
    if (!out) return 1;
    if (capacity < n + 2) return 0;
    if (n) {
        placements = malloc(n * sizeof(*placements));
        if (!placements) return 0;
        if (!nexus_v1_scene_placement_list(dgn, size, w.x, w.z,
                w.x + w.width - 1, w.z + w.height - 1, placements, n, &n)) {
            free(placements);
            return 0;
        }
    }
    memset(out, 0, (n + 2) * sizeof(*out));
    out[0].mesh_source = NEXUS_V1_SCENE_BUILTIN_MESH;
    out[0].mesh_index = 1;
    out[0].first_child = 1;
    out[0].next = UINT32_MAX;
    for (i = 0; i < n; ++i) {
        Nexus_V1_TitleSceneNode *node = &out[i + 1];
        node->mesh_source = NEXUS_V1_SCENE_RETAIL_MESH;
        node->mesh_index = placements[i].mesh_index;
        node->first_child = UINT32_MAX;
        node->next = (uint32_t)(i + 2);
        node->placement = placements[i];
    }
    out[n + 1].mesh_source = NEXUS_V1_SCENE_BUILTIN_MESH;
    out[n + 1].mesh_index = 2;
    out[n + 1].first_child = out[n + 1].next = UINT32_MAX;
    out[n + 1].placement.position[1] = 0x1c000;
    free(placements);
    return 1;
}
