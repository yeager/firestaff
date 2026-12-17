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
        /* Flat entries with a nonzero resource-key high byte need
         * a separate resource-cache binding before mesh projection. */
        node->mesh_source = placements[i].family == NEXUS_V1_PLACEMENT_FLAT &&
            placements[i].mesh_index > 255u ? NEXUS_V1_SCENE_UNRESOLVED_RESOURCE :
                                             NEXUS_V1_SCENE_RETAIL_MESH;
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

int nexus_v1_title_scene_build_pool(const Nexus_V1_TitleSceneNode *nodes,
    size_t count, const uint32_t *meshes, uint8_t *pool, size_t pool_size,
    uint32_t base)
{
    const size_t stride = 0x34U;
    uint8_t *pending;
    uint32_t previous = 0, address = 0;
    size_t used = 0, i;
    int ok = 0;
    if (!nodes || !meshes || !pool || count < 2U || count > 256U ||
        count > pool_size / stride || !base || (base & 3U) ||
        count - 1U > (UINT32_MAX - base) / stride ||
        nodes[0].first_child != 1U || nodes[0].next != UINT32_MAX)
        return 0;
    for (i = 0; i < count; ++i) {
        if (!meshes[i] ||
            nodes[i].mesh_source != (uint32_t)((i == 0U || i + 1U == count)
                ? NEXUS_V1_SCENE_BUILTIN_MESH : NEXUS_V1_SCENE_RETAIL_MESH) ||
            (i && (nodes[i].first_child != UINT32_MAX ||
                   nodes[i].next != (i + 1U < count ? (uint32_t)(i + 1U) : UINT32_MAX))))
            return 0;
    }
    pending = (uint8_t *)calloc(count, stride);
    if (!pending) return 0;
    for (i = 0; i < count; ++i) {
        /* In the observed fresh title pool the header word is the
         * consecutive record index. The first child follows the root;
         * subsequent records are siblings. */
        if (!nexus_v1_scene_placement_append(&nodes[i].placement, (uint16_t)i,
                meshes[i], pending, count * stride, base, &used, previous,
                i > 1U, &address)) goto done;
        previous = address;
    }
    memcpy(pool, pending, count * stride);
    ok = 1;
done:
    free(pending);
    return ok;
}

int nexus_v1_title_scene_link_root(const uint8_t *dm, size_t size,
    uint32_t pool_base, uint8_t *root, size_t root_size)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    uint8_t node[36];
    size_t i;
    if (!dm || size != 555144U || !pool_base || (pool_base & 3U) ||
        !root || root_size < sizeof(node)) return 0;
    for (i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    if (hash != UINT64_C(0x91d431c7eae4f9c9)) return 0;
    /* The static root in DM.BIN has an empty child slot. The startup
     * scene construction binds the freshly allocated root to that slot. */
    memcpy(node, dm + 0x39b10U, sizeof(node));
    node[32] = (uint8_t)(pool_base >> 24);
    node[33] = (uint8_t)(pool_base >> 16);
    node[34] = (uint8_t)(pool_base >> 8);
    node[35] = (uint8_t)pool_base;
    memcpy(root, node, sizeof(node));
    return 1;
}
