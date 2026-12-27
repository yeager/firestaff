#include "nexus_v1_title_scene_graph.h"
#include "nexus_v1_relocated_scene_directory.h"
#include "nexus_v1_flat_grid_geometry.h"
#include "nexus_v1_live_grid_center.h"
#include <stdlib.h>
#include <string.h>

static int graph_range(uint32_t address, size_t bytes);
static uint32_t graph_long(const uint8_t *p);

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

static int title_placements(const uint8_t *dgn, size_t size, const Nexus_V1_SceneWindow *w,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_ScenePlacement *out, size_t capacity, size_t *count)
{
    if (slots) return nexus_v1_scene_placement_list_live(dgn, size, w->x, w->z,
        w->x + w->width - 1, w->z + w->height - 1, slots, rows, grid, out, capacity, count);
    return nexus_v1_scene_placement_list(dgn, size, w->x, w->z,
        w->x + w->width - 1, w->z + w->height - 1, out, capacity, count);
}

static int title_scene_graph(const uint8_t *dgn, size_t size,
    int32_t cx, int32_t cz, uint32_t radius,
    const uint8_t *slots, const uint8_t *rows, const uint8_t *grid,
    Nexus_V1_TitleSceneNode *out, size_t capacity, size_t *count)
{
    Nexus_V1_SceneWindow w;
    Nexus_V1_ScenePlacement *placements = NULL;
    size_t n, i;
    if (!count || (!out && capacity) ||
        !nexus_v1_scene_window(cx, cz, radius, 64, 64, &w) ||
        !title_placements(dgn, size, &w, slots, rows, grid, NULL, 0, &n) ||
        n > UINT32_MAX - 2u || n > SIZE_MAX / sizeof(*placements)) return 0;
    *count = n + 2;
    if (!out) return 1;
    if (capacity < n + 2) return 0;
    if (n) {
        placements = malloc(n * sizeof(*placements));
        if (!placements) return 0;
        if (!title_placements(dgn, size, &w, slots, rows, grid, placements, n, &n)) {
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

int nexus_v1_title_scene_graph(const uint8_t *dgn, size_t size,
    int32_t cx, int32_t cz, uint32_t radius,
    Nexus_V1_TitleSceneNode *out, size_t capacity, size_t *count)
{
    return title_scene_graph(dgn, size, cx, cz, radius, NULL, NULL, NULL, out, capacity, count);
}

int nexus_v1_title_scene_graph_from_work_ram(const uint8_t *dgn, size_t size,
    const uint8_t *ram, size_t ram_size, int verified,
    int32_t cx, int32_t cz, uint32_t radius,
    Nexus_V1_TitleSceneNode *out, size_t capacity, size_t *count)
{
    uint32_t level, rows, grid, slots, floor_offset, slot_count, length;
    const uint8_t *header;
    if (!verified || !dgn || size < 0x38 || !ram || ram_size != 0x100000u) return 0;
    length = graph_long(dgn + 0x10);
    level = graph_long(ram + 0x6457c);
    if (length < 32768u || !graph_range(level, length)) return 0;
    header = ram + (level - UINT32_C(0x06000000));
    rows = graph_long(header + 0x24);
    grid = graph_long(header + 0x14);
    slots = graph_long(header + 0x28);
    if (!nexus_v1_scene_slot_layout(dgn, size, &floor_offset, &slot_count) ||
        !graph_range(slots, (size_t)slot_count * 20u) ||
        !graph_range(rows, 128) || !graph_range(grid, 32768) ||
        rows < level || rows - level > length - 128u ||
        grid < level || grid - level > length - 32768u) return 0;
    return title_scene_graph(dgn, size, cx, cz, radius, ram + (slots - UINT32_C(0x06000000)),
        ram + (rows - UINT32_C(0x06000000)), ram + (grid - UINT32_C(0x06000000)),
        out, capacity, count);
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

static int graph_verified_dm(const uint8_t *dm, size_t size)
{
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!dm || size != 555144U) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dm[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0x91d431c7eae4f9c9);
}

int nexus_v1_title_scene_link_root(const uint8_t *dm, size_t size,
    uint32_t pool_base, uint8_t *root, size_t root_size)
{
    uint8_t node[36];
    if (!graph_verified_dm(dm, size) || !pool_base || (pool_base & 3u) ||
        !root || root_size < sizeof(node)) return 0;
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

static uint32_t graph_word(const uint8_t *p)
{
    return ((uint32_t)p[0] << 8) | p[1];
}

static int graph_range(uint32_t address, size_t bytes)
{
    return address >= UINT32_C(0x06000000) && !(address & 3u) &&
        address - UINT32_C(0x06000000) <= 0x100000u &&
        bytes <= 0x100000u - (address - UINT32_C(0x06000000));
}

static int graph_overlap(uint32_t a, size_t an, uint32_t b, size_t bn)
{
    return a <= b ? b - a < an : a - b < bn;
}

static int graph_verified_level(const uint8_t *dgn, size_t size)
{
    uint64_t hash = UINT64_C(1469598103934665603);
    if (!dgn || size != 147456u) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dgn[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash == UINT64_C(0xe715281f66445610);
}

/* FNV-1a receipts for the SHA-256 authenticated Japanese DGN corpus in
 * firestaff_known_hashes.c. Directory relocation uses the same header layout
 * on each level. Title graph publication remains restricted to LEV00. */
static int graph_verified_directory_level(const uint8_t *dgn, size_t size)
{
    static const struct { size_t size; uint64_t hash; } levels[] = {
        {147456u, UINT64_C(0xe715281f66445610)},
        {280576u, UINT64_C(0xb408ce5cc58f003a)},
        {272384u, UINT64_C(0xb821ceec23676e93)},
        {290816u, UINT64_C(0x2ddba657f971d281)},
        {245760u, UINT64_C(0x545dc9b3c74dde22)},
        {266240u, UINT64_C(0x45cde1de3f25e175)},
        {239616u, UINT64_C(0x0c546b2a836d9c3e)},
        {258048u, UINT64_C(0x73d059b4db40c69e)},
        {303104u, UINT64_C(0x48eb598f0abaa771)},
        {288768u, UINT64_C(0x8d0abf766ddf32a3)},
        {290816u, UINT64_C(0xdc236de6ba6033c6)},
        {278528u, UINT64_C(0x5227b99ec393e857)},
        {321536u, UINT64_C(0x2cbae37292507e91)},
        {256000u, UINT64_C(0xb3e40f98eb1dd717)},
        {253952u, UINT64_C(0x1d01bb3043233d42)},
        {270336u, UINT64_C(0xe1a77484148e8301)}
    };
    uint64_t hash = UINT64_C(1469598103934665603);
    int possible = 0;
    if (!dgn) return 0;
    for (size_t i = 0; i < sizeof(levels) / sizeof(levels[0]); ++i)
        if (levels[i].size == size) possible = 1;
    if (!possible) return 0;
    for (size_t i = 0; i < size; ++i) {
        hash ^= dgn[i];
        hash *= UINT64_C(1099511628211);
    }
    for (size_t i = 0; i < sizeof(levels) / sizeof(levels[0]); ++i)
        if (levels[i].size == size && levels[i].hash == hash) return 1;
    return 0;
}

static void graph_store_word(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)value;
}

static void graph_store_long(uint8_t *p, uint32_t value)
{
    graph_store_word(p, (uint16_t)(value >> 16));
    graph_store_word(p + 2, (uint16_t)value);
}

static uint32_t graph_long(const uint8_t *p)
{
    return ((uint32_t)graph_word(p) << 16) | graph_word(p + 2);
}

static size_t graph_ceiling_count(const uint8_t *header, const uint8_t *grid,
    const Nexus_V1_SceneWindow *w)
{
    size_t count = 0;
    for (size_t z = w->z; z < w->z + w->height; ++z)
        for (size_t x = w->x; x < w->x + w->width; ++x) {
            unsigned choice = (grid[(z * 64u + x) * 8u + 1u] >> 1) & 3u;
            unsigned texture = header[8u + choice];
            count += texture != 0 && texture != 0xffu;
        }
    return count;
}

int nexus_v1_title_scene_directory_base(const uint8_t *dgn, size_t size,
    uint32_t level_address, uint32_t *output)
{
    uint32_t work_size, block, directory_size;
    if (!output || !graph_verified_directory_level(dgn, size) ||
        !graph_range(level_address, 24)) return 0;
    /* DGN header +10 is the size of the first work-RAM section.
     * The relocated Structure3 directory follows that section. */
    work_size = graph_long(dgn + 0x10);
    block = graph_word(dgn + 0x1c) * 2048u;
    directory_size = graph_long(dgn + 0x20);
    if (!work_size || (work_size & 3u) || !block || block > size ||
        !directory_size || directory_size > size - block ||
        work_size > UINT32_C(0x06100000) - level_address ||
        directory_size > UINT32_C(0x06100000) - level_address - work_size)
        return 0;
    *output = level_address + work_size;
    return 1;
}

int nexus_v1_title_grid_mesh_layout(const uint8_t *dm, size_t size,
    Nexus_V1_TitleGridMeshLayout *output)
{
    Nexus_V1_TitleGridMeshLayout layout;
    if (!output || !graph_verified_dm(dm, size)) return 0;
    /* 0601721C..0601722C writes the mesh pointers. The second
     * header follows the first at 0601722E by 40 bytes. */
    layout.floor_header = graph_long(dm + 0x7264);
    layout.ceiling_header = layout.floor_header + 40u;
    layout.vertices = graph_long(dm + 0x7268);
    layout.faces = graph_long(dm + 0x726c);
    layout.normals = graph_long(dm + 0x7270);
    layout.ceiling_faces = graph_long(dm + 0x7274);
    layout.ceiling_normals = graph_long(dm + 0x7278);
    *output = layout;
    return 1;
}

int nexus_v1_title_scene_pool_base(const uint8_t *dm, size_t size, uint32_t *output)
{
    if (!output || !graph_verified_dm(dm, size)) return 0;
    /* 06016928 loads R10 from the literal at 0601697C.
     * The static pool is independent of the work-RAM arena allocator. */
    *output = graph_long(dm + 0x697c);
    return 1;
}

int nexus_v1_title_scene_publish_graph(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, int verified, int32_t cx, int32_t cz,
    uint32_t pool_base, uint32_t directory_base, const uint32_t builtin[2],
    uint8_t *ram, size_t ram_size)
{
    const uint32_t root_base = UINT32_C(0x06049b10);
    uintptr_t r = (uintptr_t)ram, d = (uintptr_t)dgn, m = (uintptr_t)dm;
    Nexus_V1_TitleSceneNode nodes[256];
    uint32_t meshes[256], block, payload_size;
    uint32_t level, rows, grid;
    uint8_t root[36], *directory = NULL, *pool = NULL;
    size_t count, payload_offset, pool_size;
    int ok = 0;
    if (!verified || !dgn || dgn_size != 147456u || !dm || !ram ||
        ram_size != 0x100000u || !builtin ||
        (d <= r && r - d < dgn_size) || (r < d && d - r < ram_size) ||
        (m <= r && r - m < dm_size) || (r < m && m - r < ram_size) ||
        !graph_range(builtin[0], 24) || !graph_range(builtin[1], 24)) return 0;
    level = graph_long(ram + 0x6457c);
    if (!graph_verified_level(dgn, dgn_size) || !graph_range(level, 56) ||
        !graph_range(level, graph_long(dgn + 0x10))) return 0;
    {
        const uint8_t *header = ram + (level - UINT32_C(0x06000000));
        rows = graph_long(header + 0x24);
        grid = graph_long(header + 0x14);
        if (graph_long(header + 0x28) != UINT32_C(0x06064dd4) ||
            !graph_range(rows, 128) || !graph_range(grid, 32768) ||
            rows < level || rows - level > graph_long(dgn + 0x10) - 128u ||
            grid < level || grid - level > graph_long(dgn + 0x10) - 32768u) return 0;
    }
    if (!title_scene_graph(dgn, dgn_size, cx, cz, 5, ram + 0x64dd4,
            ram + (rows - UINT32_C(0x06000000)), ram + (grid - UINT32_C(0x06000000)),
            nodes, 256, &count) ||
        !nexus_v1_title_scene_link_root(dm, dm_size, pool_base, root, sizeof(root))) return 0;
    pool_size = count * 0x34u;
    block = graph_word(dgn + 0x1c);
    payload_size = (graph_word(dgn + 0x20) << 16) | graph_word(dgn + 0x22);
    payload_offset = (size_t)block * 2048u;
    if (!block || !payload_size || payload_offset > dgn_size ||
        payload_size > dgn_size - payload_offset || !graph_range(pool_base, pool_size) ||
        !graph_range(directory_base, payload_size) ||
        graph_overlap(pool_base, pool_size, UINT32_C(0x06064dd4), 34u * 20u) ||
        graph_overlap(directory_base, payload_size, UINT32_C(0x06064dd4), 34u * 20u) ||
        graph_overlap(pool_base, pool_size, directory_base, payload_size) ||
        graph_overlap(root_base, sizeof(root), pool_base, pool_size) ||
        graph_overlap(root_base, sizeof(root), directory_base, payload_size)) return 0;
    for (size_t i = 0; i < 2; ++i)
        if (graph_overlap(builtin[i], 24, pool_base, pool_size) ||
            graph_overlap(builtin[i], 24, directory_base, payload_size) ||
            graph_overlap(builtin[i], 24, root_base, sizeof(root))) return 0;
    directory = malloc(payload_size);
    pool = malloc(pool_size);
    if (!directory || !pool || !nexus_v1_scene_directory_relocate_materials(
            dgn + payload_offset, payload_size, directory_base, 0x2000,
            (uint16_t)graph_word(ram + 0x49b0a), directory, payload_size)) goto done;
    meshes[0] = builtin[0];
    meshes[count - 1] = builtin[1];
    for (size_t i = 1; i + 1 < count; ++i)
        if (!nexus_v1_scene_directory_entry_address(directory, payload_size,
                directory_base, nodes[i].mesh_index, &meshes[i])) goto done;
    if (!nexus_v1_title_scene_build_pool(nodes, count, meshes, pool, pool_size, pool_base)) goto done;
    /* 06012BD0..06012BD6 installs the special first node's callback
     * after allocation. The literal is in the authenticated retail program. */
    if (dm[0x2bd0] != 0xd3 || dm[0x2bd6] != 0x1d || dm[0x2bd7] != 0x3b ||
        memcmp(dm + 0x2cc0, "\x06\x01\x48\x4a", 4)) goto done;
    memcpy(pool + 44, dm + 0x2cc0, 4);
    memcpy(ram + (directory_base - UINT32_C(0x06000000)), directory, payload_size);
    memcpy(ram + (pool_base - UINT32_C(0x06000000)), pool, pool_size);
    memcpy(ram + (root_base - UINT32_C(0x06000000)), root, sizeof(root));
    ok = 1;
done:
    free(pool);
    free(directory);
    return ok;
}

int nexus_v1_title_scene_publish_grid_meshes(const uint8_t *dgn, size_t dgn_size,
    int verified, int32_t cx, int32_t cz, const Nexus_V1_TitleGridMeshLayout *layout,
    uint8_t *ram, size_t ram_size)
{
    Nexus_V1_SceneWindow w;
    Nexus_V1_GridVertex vertices[484];
    Nexus_V1_GridFace faces[121];
    uint16_t flags[32], selector;
    uint32_t addresses[7];
    size_t lengths[7], nf, nv, nc, ci = 0;
    const uint8_t *grid, *header;
    uint32_t level, grid_address, work_size;
    uint8_t headers[2][24], *data = NULL, *face_data, *normal_data, *ceiling_faces, *ceiling_normals;
    uintptr_t d = (uintptr_t)dgn, r = (uintptr_t)ram;
    int ok = 0;
    if (!verified || !ram || ram_size != 0x100000u || !layout || !dgn ||
        (d <= r && r - d < dgn_size) || (r < d && d - r < ram_size) ||
        !graph_verified_level(dgn, dgn_size) ||
        !nexus_v1_scene_window(cx, cz, 5, 64, 64, &w)) return 0;
    nf = (size_t)w.width * w.height;
    nv = nf * 4u;
    level = graph_long(ram + 0x6457c);
    work_size = graph_long(dgn + 0x10);
    if (nf > 121 || work_size < 32768u || !graph_range(level, work_size)) return 0;
    header = ram + (level - UINT32_C(0x06000000));
    grid_address = graph_long(header + 0x14);
    if (header[2] != 64 || header[3] != 64 || grid_address < level ||
        grid_address - level > work_size - 32768u || !graph_range(grid_address, 32768u)) return 0;
    grid = ram + (grid_address - UINT32_C(0x06000000));
    nc = graph_ceiling_count(header, grid, &w);
    addresses[0] = layout->floor_header; addresses[1] = layout->ceiling_header;
    addresses[2] = layout->vertices; addresses[3] = layout->faces; addresses[4] = layout->normals;
    addresses[5] = layout->ceiling_faces; addresses[6] = layout->ceiling_normals;
    lengths[0] = lengths[1] = 24; lengths[2] = nv * 12; lengths[3] = lengths[4] = nf * 12;
    lengths[5] = lengths[6] = nc * 12;
    for (size_t i = 0; i < 7; ++i) {
        if (!graph_range(addresses[i], lengths[i])) return 0;
        if (!lengths[i]) continue;
        for (size_t j = 0; j < i; ++j)
            if (lengths[j] && graph_overlap(addresses[i], lengths[i], addresses[j], lengths[j])) return 0;
    }
    if (!nexus_v1_grid_geometry_live(grid, 32768u, w.x, w.z, w.width, w.height,
            vertices, nv, faces, nf)) return 0;
    data = malloc((nv + nf * 2u + nc * 2u) * 12u);
    if (!data) return 0;
    face_data = data + nv * 12u;
    normal_data = face_data + nf * 12u;
    ceiling_faces = normal_data + nf * 12u;
    ceiling_normals = ceiling_faces + nc * 12u;
    selector = (uint16_t)graph_word(ram + 0x49b0a);
    for (size_t i = 0; i < 32; ++i) flags[i] = (uint16_t)graph_word(ram + 0x64588 + i*2u);
    for (size_t i = 0; i < nv; ++i) {
        graph_store_long(data + i*12, (uint32_t)vertices[i].x);
        graph_store_long(data + i*12 + 4, (uint32_t)vertices[i].y);
        graph_store_long(data + i*12 + 8, (uint32_t)vertices[i].z);
    }
    for (size_t i = 0; i < nf; ++i) {
        size_t cell = (w.z + i / w.width) * 64u + w.x + i % w.width;
        Nexus_V1_GridMaterial material;
        if (!nexus_v1_grid_material(grid + cell*8u, 8, selector, flags, &material)) goto done;
        for (size_t j = 0; j < 4; ++j) graph_store_word(face_data + i*12 + j*2, faces[i].vertex[j]);
        graph_store_word(face_data + i*12 + 8, material.flags);
        graph_store_word(face_data + i*12 + 10, material.selector);
        for (size_t j = 0; j < 3; ++j) graph_store_long(normal_data + i*12 + j*4, (uint32_t)faces[i].normal[j]);
        {
            unsigned texture = header[8u + ((grid[cell * 8u + 1u] >> 1) & 3u)];
            if (texture && texture != 0xffu) {
                if (texture >= 32u || !flags[texture] || selector > 0x7ffu - texture) goto done;
                for (size_t j = 0; j < 4; ++j)
                    graph_store_word(ceiling_faces + ci * 12u + j * 2u,
                        (uint16_t)(4u * i + ((4u - j) & 3u)));
                graph_store_word(ceiling_faces + ci * 12u + 8u, flags[texture]);
                graph_store_word(ceiling_faces + ci * 12u + 10u, (uint16_t)(selector + texture));
                for (size_t j = 0; j < 3; ++j)
                    graph_store_long(ceiling_normals + ci * 12u + j * 4u,
                        0u - (uint32_t)faces[i].normal[j]);
                ++ci;
            }
        }
    }
    memset(headers, 0, sizeof(headers));
    for (size_t i = 0; i < 2; ++i) {
        graph_store_word(headers[i], (uint16_t)(0x32u + i));
        graph_store_word(headers[i] + 2, 0x100);
        graph_store_word(headers[i] + 4, (uint16_t)nv);
        graph_store_word(headers[i] + 6, i ? (uint16_t)nc : (uint16_t)nf);
        graph_store_long(headers[i] + 8, layout->vertices);
        graph_store_long(headers[i] + 16, i ? layout->ceiling_faces : layout->faces);
        graph_store_long(headers[i] + 20, i ? layout->ceiling_normals : layout->normals);
    }
    for (size_t i = 0; i < 2; ++i)
        memcpy(ram + (addresses[i] - UINT32_C(0x06000000)), headers[i], 24);
    memcpy(ram + (layout->vertices - UINT32_C(0x06000000)), data, nv*12u);
    memcpy(ram + (layout->faces - UINT32_C(0x06000000)), face_data, nf*12u);
    memcpy(ram + (layout->normals - UINT32_C(0x06000000)), normal_data, nf*12u);
    if (nc) {
        memcpy(ram + (layout->ceiling_faces - UINT32_C(0x06000000)), ceiling_faces, nc * 12u);
        memcpy(ram + (layout->ceiling_normals - UINT32_C(0x06000000)), ceiling_normals, nc * 12u);
    }
    ok = 1;
done:
    free(data);
    return ok;
}

int nexus_v1_title_scene_grid_face_bind(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, int verified, const uint8_t *ram, size_t ram_size,
    uint32_t scene_node, uint32_t face_address, Nexus_V1_TitleGridFaceOwner *output)
{
    const uint32_t base = UINT32_C(0x06000000);
    Nexus_V1_TitleGridMeshLayout layout;
    Nexus_V1_TitleGridFaceOwner result;
    Nexus_V1_SceneWindow window;
    uint8_t *reference = NULL;
    uint32_t mesh, faces, x, z, cell;
    int32_t xz[2];
    int16_t center[2];
    size_t vertices_size, face_offset;
    int ok = 0;
    if (!verified || !ram || ram_size != 0x100000u || !output ||
        !graph_range(scene_node, 36) || (scene_node & 3u) ||
        !nexus_v1_title_grid_mesh_layout(dm, dm_size, &layout)) return 0;
    mesh = graph_long(ram + (scene_node - base) + 24u);
    if (mesh != layout.floor_header && mesh != layout.ceiling_header) return 0;
    result.ceiling = mesh == layout.ceiling_header;
    faces = result.ceiling ? layout.ceiling_faces : layout.faces;
    if (face_address < faces || (face_address - faces) % 12u ||
        !graph_range(face_address, 12)) return 0;
    x = graph_long(ram + 0x97088); z = graph_long(ram + 0x97090);
    if (x > INT32_MAX || z > INT32_MAX) return 0;
    xz[0] = (int32_t)x; xz[1] = (int32_t)z;
    if (!nexus_v1_live_grid_center(xz, 64, 64, center) ||
        !nexus_v1_scene_window(center[0], center[1], 5, 64, 64, &window)) return 0;
    vertices_size = (size_t)window.width * window.height * 48u;
    if (!graph_range(layout.vertices, vertices_size) || !graph_range(mesh, 24)) return 0;
    reference = malloc(ram_size);
    if (!reference) return 0;
    memcpy(reference, ram, ram_size);
    if (!nexus_v1_title_scene_publish_grid_meshes(dgn, dgn_size, 1, center[0], center[1],
            &layout, reference, ram_size) ||
        memcmp(reference + (mesh - base), ram + (mesh - base), 24) ||
        memcmp(reference + (layout.vertices - base), ram + (layout.vertices - base), vertices_size))
        goto done;
    result.face_index = (face_address - faces) / 12u;
    if (result.face_index >= graph_word(reference + (mesh - base) + 6u)) goto done;
    face_offset = face_address - base;
    if (memcmp(reference + face_offset, ram + face_offset, 12)) goto done;
    /* Each generated cell owns four consecutive vertices, including the
     * compacted ceiling faces. The first index identifies its source cell. */
    cell = graph_word(reference + face_offset) / 4u;
    if (cell >= (uint32_t)window.width * window.height) goto done;
    result.cell_x = window.x + cell % window.width;
    result.cell_z = window.z + cell / window.width;
    result.flags = graph_word(reference + face_offset + 8u);
    result.selector = graph_word(reference + face_offset + 10u);
    *output = result;
    ok = 1;
done:
    free(reference);
    return ok;
}

int nexus_v1_title_scene_publish_live_graph(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, int verified, uint32_t pool_base,
    uint32_t directory_base, const Nexus_V1_TitleGridMeshLayout *layout,
    uint8_t *ram, size_t ram_size)
{
    const uint32_t root = UINT32_C(0x06049b10);
    uint32_t x, z, directory_size, addresses[7], level, work_size, directory_base_expected;
    int32_t xz[2];
    int16_t center[2];
    Nexus_V1_SceneWindow w;
    size_t count, lengths[7], pool_size, ceilings;
    uint8_t *staged;
    uintptr_t r = (uintptr_t)ram, d = (uintptr_t)dgn, m = (uintptr_t)dm;
    int ok;
    if (!verified || !ram || ram_size != 0x100000u || !layout || !dm ||
        (d <= r && r - d < dgn_size) || (r < d && d - r < ram_size) ||
        (m <= r && r - m < dm_size) || (r < m && m - r < ram_size) ||
        !graph_verified_level(dgn, dgn_size)) return 0;
    x = (graph_word(ram + 0x97088) << 16) | graph_word(ram + 0x9708a);
    z = (graph_word(ram + 0x97090) << 16) | graph_word(ram + 0x97092);
    if (x > INT32_MAX || z > INT32_MAX) return 0;
    xz[0] = (int32_t)x; xz[1] = (int32_t)z;
    if (!nexus_v1_live_grid_center(xz, 64, 64, center) ||
        !nexus_v1_scene_window(center[0], center[1], 5, 64, 64, &w)) return 0;
    directory_size = (graph_word(dgn + 0x20) << 16) | graph_word(dgn + 0x22);
    addresses[0] = layout->floor_header; addresses[1] = layout->ceiling_header;
    addresses[2] = layout->vertices; addresses[3] = layout->faces; addresses[4] = layout->normals;
    addresses[5] = layout->ceiling_faces; addresses[6] = layout->ceiling_normals;
    lengths[0] = lengths[1] = 24;
    lengths[2] = (size_t)w.width * w.height * 48u;
    lengths[3] = lengths[4] = (size_t)w.width * w.height * 12u;
    /* The entire level work section remains live during publication. */
    level = graph_long(ram + 0x6457c);
    if (!nexus_v1_title_scene_directory_base(dgn, dgn_size, level,
            &directory_base_expected)) return 0;
    work_size = graph_long(dgn + 0x10);
    if (!graph_range(level, work_size) ||
        graph_overlap(directory_base, directory_size, level, work_size)) return 0;
    {
        const uint8_t *header = ram + (level - UINT32_C(0x06000000));
        uint32_t grid = graph_long(header + 0x14), rows = graph_long(header + 0x24);
        if (work_size < 32768u || grid < level || grid - level > work_size - 32768u ||
            rows < level || rows - level > work_size - 128u ||
            !title_scene_graph(dgn, dgn_size, center[0], center[1], 5,
                ram + 0x64dd4, ram + (rows - UINT32_C(0x06000000)),
                ram + (grid - UINT32_C(0x06000000)), NULL, 0, &count)) return 0;
        ceilings = graph_ceiling_count(header, ram + (grid - UINT32_C(0x06000000)), &w);
    }
    pool_size = count * 0x34u;
    if (graph_overlap(pool_base, pool_size, level, work_size)) return 0;
    lengths[5] = lengths[6] = ceilings * 12u;
    for (size_t i = 0; i < 7; ++i) {
        if (!graph_range(addresses[i], lengths[i])) return 0;
        if (!lengths[i]) continue;
        if (graph_overlap(addresses[i], lengths[i], UINT32_C(0x06064dd4), 34u * 20u) ||
            graph_overlap(addresses[i], lengths[i], pool_base, pool_size) ||
            graph_overlap(addresses[i], lengths[i], directory_base, directory_size) ||
            graph_overlap(addresses[i], lengths[i], level, work_size) ||
            graph_overlap(addresses[i], lengths[i], root, 36)) return 0;
    }
    staged = malloc(ram_size);
    if (!staged) return 0;
    memcpy(staged, ram, ram_size);
    {
        uint32_t builtin[2] = {layout->floor_header, layout->ceiling_header};
        ok = nexus_v1_title_scene_publish_grid_meshes(dgn, dgn_size, 1, center[0], center[1],
                layout, staged, ram_size) &&
            nexus_v1_title_scene_publish_graph(dgn, dgn_size, dm, dm_size, 1,
                center[0], center[1], pool_base, directory_base, builtin, staged, ram_size);
    }
    if (ok) memcpy(ram, staged, ram_size);
    free(staged);
    return ok;
}
