#include "nexus_v1_floor_texture_project.h"
#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_scene_placement_list.h"
#include "nexus_v1_fixed_projection.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static uint16_t word(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static uint32_t longword(const uint8_t *p)
{
    return ((uint32_t)word(p) << 16) | word(p + 2);
}

int nexus_v1_floor_texture_transform(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, const uint8_t *dm, size_t dm_size,
    const int32_t parent[12], int32_t output[12])
{
    uint8_t bytes[36] = {0};
    Nexus_V1_SceneNode node;
    /* 060169d4..060169d6 initializes the traversal order to zero.
     * The builder then fills bytes 4..23 and marks the texture at +10. */
    if (!nexus_v1_floor_texture_scene_node_fields(temporary, position, bytes + 4) ||
        !nexus_v1_scene_node_decode(bytes, sizeof(bytes), &node)) return 0;
    return nexus_v1_scene_node_transform(&node, dm, dm_size, parent, output);
}

int nexus_v1_structure1f12_transform(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePosition *position, const uint8_t *dm, size_t dm_size,
    const int32_t parent[12], int32_t output[12])
{
    uint8_t bytes[36] = {0};
    Nexus_V1_SceneNode node;
    if (!nexus_v1_structure1f12_scene_node_fields(temporary, position, bytes + 4) ||
        !nexus_v1_scene_node_decode(bytes, sizeof(bytes), &node)) return 0;
    return nexus_v1_scene_node_transform(&node, dm, dm_size, parent, output);
}

static int project_cache(const Nexus_V1_FloorTextureCache *cache,
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    if (!cache || !matrix || !direction || !b || !b->vertices || !b->faces || !b->normals ||
        b->vertex_capacity < 4 || b->face_capacity < 1 || b->normal_capacity < 1 ||
        b->projected_vertex_capacity < 4 || b->projected_face_capacity < 1) return 0;
    for (unsigned i = 0; i < 4; ++i) {
        b->vertices[i].x = cache->geometry.vertices[i][0];
        b->vertices[i].y = cache->geometry.vertices[i][1];
        b->vertices[i].z = cache->geometry.vertices[i][2];
        b->faces[0].vertex_indexes[i] = cache->geometry.face[i];
    }
    b->faces[0].flags = (uint8_t)(cache->geometry.face[4] >> 8);
    b->faces[0].raw_byte_9 = (uint8_t)cache->geometry.face[4];
    b->faces[0].fill_selector = cache->geometry.face[5];
    b->faces[0].triangle = 0;
    b->normals[0].x = cache->auxiliary[0];
    b->normals[0].y = cache->auxiliary[1];
    b->normals[0].z = cache->auxiliary[2];
    return nexus_v1_scene_project_geometry(b->vertices, 4, b->faces, 1, b->normals, 1,
        matrix, direction, depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y,
        b->camera, b->screen, b->masks, b->projected_vertex_capacity,
        b->flags, b->projected_face_capacity);
}

int nexus_v1_floor_texture_project(const uint8_t temporary[24],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    Nexus_V1_FloorTextureCache cache;
    return nexus_v1_floor_texture_cache(temporary, &cache) &&
        project_cache(&cache, matrix, direction, depth_min, depth_max, scale_x,
            scale_y, dividend_x, dividend_y, b);
}

int nexus_v1_structure1f12_project(const uint8_t temporary[24],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    Nexus_V1_FloorTextureCache cache;
    if (!temporary || word(temporary + 4) > 2u) return 0;
    if (!(word(temporary + 4) == 0u ? nexus_v1_structure1f12_ground_cache(temporary, &cache) :
            word(temporary + 4) == 1u ? nexus_v1_structure1f12_vertical_cache(temporary, &cache) :
            nexus_v1_floor_texture_cache(temporary, &cache))) return 0;
    return project_cache(&cache, matrix, direction, depth_min, depth_max, scale_x,
        scale_y, dividend_x, dividend_y, b);
}

static int cache_candidate(const Nexus_V1_FloorTextureCache *cache, uint16_t selector,
    uint16_t image_id,
    const Nexus_V1_SceneNodeProjectionBuffers *p,
    const Nexus_V1_SceneBankCandidateState *state, Nexus_V1_FloorTextureCandidate *output)
{
    const Nexus_V1_FlatGridProjection counts = {4, 1};
    Nexus_V1_FloorTextureCandidate result = {0};
    const Nexus_V1_DgnStructure3Face *face;
    size_t count;
    if (!cache || !p || !state || !output || !p->vertices ||
        !p->faces || !p->normals || p->vertex_capacity < 4 || p->face_capacity < 1 ||
        p->normal_capacity < 1 || selector >= 0x800u) return 0;
    face = p->faces;
    for (unsigned i = 0; i < 4; ++i)
        if (face->vertex_indexes[i] != cache->geometry.face[i] ||
            p->vertices[i].x != cache->geometry.vertices[i][0] ||
            p->vertices[i].y != cache->geometry.vertices[i][1] ||
            p->vertices[i].z != cache->geometry.vertices[i][2]) return 0;
    if ((((uint16_t)face->flags << 8) | face->raw_byte_9) != cache->geometry.face[4] ||
        face->fill_selector != selector || p->normals[0].x != cache->auxiliary[0] ||
        p->normals[0].y != cache->auxiliary[1] ||
        p->normals[0].z != cache->auxiliary[2] ||
        !nexus_v1_scene_ground_bank_candidates(&counts, p, state, &result.candidate, 1, &count) ||
        count != 1) return 0;
    if (result.candidate.path == NEXUS_V1_FACE_TEXTURED) {
        /* A clipped command uses the clipper's control value to address the
         * global descriptor table. Its source image still belongs to this slot. */
        if (!result.candidate.clipped_submission &&
            result.candidate.texture.descriptor_index != selector) return 0;
        result.source_face = *face;
        result.source_face.fill_selector = image_id;
        result.source_face_valid = 1;
    }
    *output = result;
    return 1;
}

int nexus_v1_floor_texture_candidate(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePlacement *placement, uint16_t resource_base,
    const Nexus_V1_SceneNodeProjectionBuffers *p,
    const Nexus_V1_SceneBankCandidateState *state, Nexus_V1_FloorTextureCandidate *output)
{
    Nexus_V1_FloorTextureCache cache;
    uint16_t selector;
    if (!temporary || !placement || !nexus_v1_floor_texture_cache(temporary, &cache)) return 0;
    selector = (uint16_t)(resource_base + placement->image_id);
    if (word(temporary + 6) != selector ||
        word(temporary + 10) != (uint16_t)((uint16_t)placement->rotation << 8) ||
        word(temporary + 12) != placement->width || word(temporary + 14) != placement->height)
        return 0;
    return cache_candidate(&cache, selector, placement->image_id, p, state, output);
}

static int queue_texture_candidate(Nexus_V1_SceneDrawQueue *queue, uint32_t node_index,
    const Nexus_V1_FloorTextureCandidate *candidate,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    int backfaces_enabled,
    uint32_t depth_mode, int32_t near_depth, int32_t shift)
{
    size_t first;
    if (!queue || !candidate || candidate->candidate.path == NEXUS_V1_FACE_FLAT ||
        candidate->candidate.path == NEXUS_V1_FACE_OTHER_PATH ||
        (candidate->candidate.path == NEXUS_V1_FACE_TEXTURED && !candidate->source_face_valid))
        return 0;
    first = queue->count;
    if (!nexus_v1_scene_draw_queue_append(queue, node_index, 4, 1, projection,
            &candidate->candidate, backfaces_enabled, depth_mode, near_depth, shift)) return 0;
    for (size_t i = first; i < queue->count; ++i) {
        /* The queue retains the global command descriptor and the local
         * Structure2 selector used to verify the source image at raster time. */
        queue->faces[i].floor_texture = 1;
        queue->faces[i].face = candidate->source_face;
    }
    return 1;
}

int nexus_v1_floor_texture_queue_append(Nexus_V1_SceneDrawQueue *queue, uint32_t node_index,
    const uint8_t temporary[24], const Nexus_V1_FloorTexturePlacement *placement,
    uint16_t resource_base, const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state, int backfaces_enabled,
    uint32_t depth_mode, int32_t near_depth, int32_t shift)
{
    Nexus_V1_FloorTextureCandidate candidate;
    return nexus_v1_floor_texture_candidate(temporary, placement, resource_base, projection,
            state, &candidate) && queue_texture_candidate(queue, node_index, &candidate,
            projection, backfaces_enabled, depth_mode, near_depth, shift);
}

int nexus_v1_structure1f12_queue_append(Nexus_V1_SceneDrawQueue *queue, uint32_t node_index,
    const uint8_t temporary[24], uint16_t resource_base, uint16_t image_id,
    const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state, int backfaces_enabled,
    uint32_t depth_mode, int32_t near_depth, int32_t shift)
{
    Nexus_V1_FloorTextureCache cache;
    Nexus_V1_FloorTextureCandidate candidate;
    uint16_t selector = (uint16_t)(resource_base + image_id);
    if (!temporary || word(temporary + 6) != selector || word(temporary + 4) > 2u ||
        !(word(temporary + 4) == 0u ? nexus_v1_structure1f12_ground_cache(temporary, &cache) :
            word(temporary + 4) == 1u ? nexus_v1_structure1f12_vertical_cache(temporary, &cache) :
            nexus_v1_floor_texture_cache(temporary, &cache)) ||
        !cache_candidate(&cache, selector, image_id, projection, state, &candidate)) return 0;
    return queue_texture_candidate(queue, node_index, &candidate, projection,
        backfaces_enabled, depth_mode, near_depth, shift);
}

int nexus_v1_floor_texture_enqueue_live(const Nexus_V1_FloorTextureLiveInput *in,
    Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *bank, Nexus_V1_SceneDrawQueue *queue)
{
    const uint32_t base = UINT32_C(0x06000000);
    uint32_t context, slots, first, total;
    uint64_t address;
    uint8_t temporary[24] = {0};
    Nexus_V1_FloorTexturePlacement placement;
    Nexus_V1_FloorTexturePosition position;
    int32_t world[12], view[12];
    uint16_t resource_base;
    if (!in || !in->verified || !in->ram || in->ram_size != 0x100000u ||
        !in->parent_world || !in->camera_view || !in->direction || !projection || !bank || !queue ||
        !nexus_v1_scene_slot_layout(in->dgn, in->dgn_size, &first, &total)) return 0;
    context = longword(in->ram + 0x6457c);
    if ((context & 3u) || context < base || context - base > in->ram_size - 0x2cu ||
        in->record_index >= total - first) return 0;
    slots = longword(in->ram + (context - base) + 0x28u);
    address = (uint64_t)slots + ((uint64_t)first + in->record_index) * 20u;
    if (address > UINT32_MAX || (address & 3u) || address < base ||
        address - base > in->ram_size - 20u ||
        !nexus_v1_floor_texture_live(in->dgn, in->dgn_size, in->record_index,
            in->ram + (size_t)(address - base), &placement) ||
        !nexus_v1_floor_texture_node_from_work_ram(in->ram, in->ram_size, 1,
            (uint32_t)address, temporary) ||
        !nexus_v1_floor_texture_position_from_work_ram(in->dm, in->dm_size,
            in->ram, in->ram_size, 1, in->parent_address, temporary,
            placement.grid_x, placement.grid_z, &position) ||
        !nexus_v1_floor_texture_transform(temporary, &position, in->dm, in->dm_size,
            in->parent_world, world) || !nexus_v1_fixed_compose(in->camera_view, world, view) ||
        !nexus_v1_floor_texture_project(temporary, view, in->direction,
            in->depth_min, in->depth_max, in->scale_x, in->scale_y,
            in->dividend_x, in->dividend_y, projection)) return 0;
    resource_base = (uint16_t)(word(temporary + 6) - placement.image_id);
    return nexus_v1_floor_texture_queue_append(queue, in->node_index, temporary,
        &placement, resource_base, projection, bank, in->backfaces_enabled,
        in->depth_mode, in->near_depth, in->shift);
}

static int structure_slot(const Nexus_V1_FloorTextureLiveInput *in,
    const uint8_t **slot, uint32_t *slot_address)
{
    const uint32_t base = UINT32_C(0x06000000);
    uint32_t context, slots, first, total, index;
    uint64_t address;
    if (!in || !slot || !slot_address || !in->verified || !in->ram || in->ram_size != 0x100000u ||
        !nexus_v1_scene_slot_layout(in->dgn, in->dgn_size, &first, &total)) return 0;
    context = longword(in->ram + 0x6457c);
    if ((context & 3u) || context < base || context - base > in->ram_size - 0x2cu) return 0;
    slots = longword(in->ram + (context - base) + 0x28u);
    if ((slots & 3u) || slots < base || slots - base > in->ram_size ||
        (uint64_t)total * 20u > in->ram_size - (slots - base)) return 0;
    /* The third group follows the floor group in the live slot array. */
    index = first;
    while (index < total && in->ram[(slots - base) + (size_t)index * 20u] == 0x11u) ++index;
    if (in->record_index >= total - index) return 0;
    address = (uint64_t)slots + ((uint64_t)index + in->record_index) * 20u;
    if (address > UINT32_MAX) return 0;
    *slot = in->ram + (size_t)(address - base);
    if ((*slot)[0] != 0x12u || (*slot)[2] >= 64u || (*slot)[3] >= 64u) return 0;
    *slot_address = (uint32_t)address;
    return 1;
}

int nexus_v1_structure1f12_enqueue_live(const Nexus_V1_FloorTextureLiveInput *in,
    Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *bank, Nexus_V1_SceneDrawQueue *queue)
{
    const uint32_t base = UINT32_C(0x06000000);
    uint32_t address, texture_pointer;
    const uint8_t *slot;
    uint8_t temporary[24] = {0}, selector;
    Nexus_V1_FloorTexturePosition position;
    int32_t world[12], view[12];
    uint16_t resource_base, image;
    int32_t texture_offset, source_index;
    if (!in || !in->parent_world || !in->camera_view || !in->direction || !projection || !bank || !queue ||
        !structure_slot(in, &slot, &address) ||
        ((slot[9] >> 5) & 3u) > 2u) return 0;
    selector = slot[(slot[9] & 8u) ? 7u : 6u];
    texture_pointer = longword(in->ram + 0x64630u);
    if ((texture_pointer & 1u) || texture_pointer < base || texture_pointer - base > in->ram_size - 2u)
        return 0;
    texture_offset = word(in->ram + (texture_pointer - base));
    if (texture_offset & 0x8000) texture_offset -= 0x10000;
    /* Selector 255 bypasses the texture offset and selects the first source
     * descriptor. Other selectors index the texture group within the bank. */
    source_index = selector == 255u ? 0 : texture_offset + selector;
    if (source_index < 0 || source_index > UINT16_MAX) return 0;
    image = (uint16_t)source_index;
    resource_base = word(in->ram + 0x49b0au);
    if (!nexus_v1_structure1f12_from_work_ram(in->ram, in->ram_size,
            1, address, temporary) ||
        word(temporary + 6) != (uint16_t)(resource_base + image) ||
        !nexus_v1_structure1f12_position_from_work_ram(in->dm, in->dm_size,
            in->ram, in->ram_size, 1, in->parent_address, temporary, slot[2], slot[3], &position) ||
        !nexus_v1_structure1f12_transform(temporary, &position, in->dm, in->dm_size,
            in->parent_world, world) || !nexus_v1_fixed_compose(in->camera_view, world, view) ||
        !nexus_v1_structure1f12_project(temporary, view, in->direction, in->depth_min,
            in->depth_max, in->scale_x, in->scale_y, in->dividend_x, in->dividend_y, projection))
        return 0;
    return nexus_v1_structure1f12_queue_append(queue, in->node_index, temporary,
        resource_base, image, projection, bank, in->backfaces_enabled, in->depth_mode,
        in->near_depth, in->shift);
}

int nexus_v1_structure1f12_mesh_project_live(const Nexus_V1_FloorTextureLiveInput *in,
    const Nexus_V1_Level *level, Nexus_V1_SceneNodeProjectionBuffers *projection,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt)
{
    const uint8_t *slot;
    uint32_t address, index;
    uint8_t temporary[24];
    Nexus_V1_FloorTexturePosition position;
    int32_t world[12], view[12];
    if (!in || !level || !level->structure3_directory.valid ||
        level->structure3_directory.entry_count <= 0 || !receipt || !projection ||
        !in->parent_world || !in->camera_view || !in->direction || in->dgn_size > INT_MAX ||
        !structure_slot(in, &slot, &address) ||
        !nexus_v1_structure1f12_mesh_fields(slot,
            (uint32_t)level->structure3_directory.entry_count, temporary, &index) ||
        !nexus_v1_structure1f12_position_from_work_ram(in->dm, in->dm_size,
            in->ram, in->ram_size, 1, in->parent_address, temporary, slot[2], slot[3], &position) ||
        !nexus_v1_structure1f12_transform(temporary, &position, in->dm, in->dm_size,
            in->parent_world, world) || !nexus_v1_fixed_compose(in->camera_view, world, view)) return 0;
    return nexus_v1_scene_project_entry((int)index, view, level, in->dgn, (int)in->dgn_size,
        in->direction, in->depth_min, in->depth_max, in->scale_x, in->scale_y,
        in->dividend_x, in->dividend_y, projection, receipt);
}

int nexus_v1_floor_texture_schedule(const Nexus_V1_ScenePlacement *placements,
    size_t placement_count, const Nexus_V1_TitleSceneTransform *nodes, size_t node_count,
    Nexus_V1_FloorTextureOrder *output, size_t capacity, size_t *count)
{
    size_t needed = 0;
    if ((!placements && placement_count) || !nodes || node_count < 2u ||
        node_count > UINT32_MAX || !count || (!output && capacity) ||
        nodes[0].node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
        nodes[0].node.mesh_index != 1u ||
        nodes[node_count-1u].node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
        nodes[node_count-1u].node.mesh_index != 2u) return 0;
    for (unsigned pass = 0; pass < (output ? 2u : 1u); ++pass) {
        size_t node = 1u, written = 0;
        for (size_t i = 0; i < placement_count; ++i) {
            const Nexus_V1_ScenePlacement *p = &placements[i];
            if (p->family == NEXUS_V1_PLACEMENT_FLOOR_TEXTURE) {
                if (pass) output[written] = (Nexus_V1_FloorTextureOrder){p->source_index, (uint32_t)node};
                ++written;
            } else {
                const Nexus_V1_TitleSceneNode *n;
                if (p->family > NEXUS_V1_PLACEMENT_FLOOR_DECORATION || node >= node_count-1u)
                    return 0;
                n = &nodes[node].node;
                if (n->mesh_source != NEXUS_V1_SCENE_RETAIL_MESH || n->mesh_index != p->mesh_index ||
                    n->placement.family != p->family || n->placement.source_index != p->source_index ||
                    n->placement.grid_x != p->grid_x || n->placement.grid_z != p->grid_z) return 0;
                ++node;
            }
        }
        if (node != node_count-1u) return 0;
        if (!pass) {
            needed = written;
            *count = needed;
            if (output && capacity < needed) return 0;
        }
    }
    return 1;
}

static const uint8_t *floor_ram_span(const uint8_t *ram, uint32_t address, size_t length)
{
    const uint32_t base = UINT32_C(0x06000000);
    if (!ram || (address & 3u) || address < base || length > 0x100000u ||
        address - base > 0x100000u - length) return NULL;
    return ram + (address - base);
}

int nexus_v1_structure1f12_schedule_from_work_ram(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *ram, size_t ram_size, int verified, const Nexus_V1_SceneWindow *window,
    const Nexus_V1_TitleSceneTransform *nodes, size_t node_count,
    Nexus_V1_Structure1F12Order *output, size_t capacity, size_t *count)
{
    const uint8_t *context, *slots, *rows, *grid;
    Nexus_V1_ScenePlacement *placements = NULL;
    uint32_t first, total;
    size_t n;
    int ok = 0;
    if (!verified || !ram || ram_size != 0x100000u || !window || !nodes || node_count < 2u ||
        node_count > UINT32_MAX || !count || (!output && capacity) ||
        !window->width || !window->height || window->x >= 64u || window->z >= 64u ||
        window->width > 64u-window->x || window->height > 64u-window->z ||
        nodes[0].node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH || nodes[0].node.mesh_index != 1u ||
        nodes[node_count-1].node.mesh_source != NEXUS_V1_SCENE_BUILTIN_MESH ||
        nodes[node_count-1].node.mesh_index != 2u ||
        !(context = floor_ram_span(ram, longword(ram + 0x6457c), 0x2c)) ||
        !nexus_v1_scene_slot_layout(dgn, dgn_size, &first, &total) ||
        !(slots = floor_ram_span(ram, longword(context + 0x28), (size_t)total * 20u)) ||
        !(rows = floor_ram_span(ram, longword(context + 0x24), 128u)) ||
        !(grid = floor_ram_span(ram, longword(context + 0x14), 32768u))) return 0;
    if (!nexus_v1_scene_placement_list_live_with_procedural(dgn, dgn_size, window->x, window->z,
            window->x + window->width - 1u, window->z + window->height - 1u,
            slots, rows, grid, NULL, 0, &n) || n > SIZE_MAX / sizeof(*placements)) return 0;
    if (n && !(placements = malloc(n * sizeof(*placements)))) return 0;
    if (n && !nexus_v1_scene_placement_list_live_with_procedural(dgn, dgn_size, window->x, window->z,
            window->x + window->width - 1u, window->z + window->height - 1u,
            slots, rows, grid, placements, n, &n)) goto done;
    for (unsigned pass = 0; pass < (output ? 2u : 1u); ++pass) {
        size_t node = 1u, written = 0, textures = 0;
        for (size_t i = 0; i < n; ++i) {
            const Nexus_V1_ScenePlacement *p = &placements[i];
            if (p->family == NEXUS_V1_PLACEMENT_STRUCTURE1F12) {
                if (textures > UINT32_MAX) goto done;
                if (pass) output[written] = (Nexus_V1_Structure1F12Order){p->source_index, (uint32_t)node, p->mesh_index, (uint32_t)textures};
                ++written;
            } else if (p->family == NEXUS_V1_PLACEMENT_FLOOR_TEXTURE) {
                ++textures;
            } else {
                const Nexus_V1_TitleSceneNode *model;
                if (p->family > NEXUS_V1_PLACEMENT_FLOOR_DECORATION || node >= node_count-1u) goto done;
                model = &nodes[node++].node;
                if (model->mesh_source != NEXUS_V1_SCENE_RETAIL_MESH || model->mesh_index != p->mesh_index ||
                    model->placement.family != p->family || model->placement.source_index != p->source_index ||
                    model->placement.grid_x != p->grid_x || model->placement.grid_z != p->grid_z) goto done;
            }
        }
        if (node != node_count-1u) goto done;
        if (!pass) {
            *count = written;
            if (output && capacity < written) goto done;
        }
    }
    ok = 1;
done:
    free(placements);
    return ok;
}

int nexus_v1_floor_texture_schedule_from_work_ram(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *ram, size_t ram_size, int verified, const Nexus_V1_SceneWindow *window,
    const Nexus_V1_TitleSceneTransform *nodes, size_t node_count,
    Nexus_V1_FloorTextureOrder *output, size_t capacity, size_t *count)
{
    const uint8_t *context, *slots, *rows, *grid;
    Nexus_V1_ScenePlacement *placements = NULL;
    uint32_t first, total;
    size_t n;
    int ok = 0;
    if (!verified || !ram || ram_size != 0x100000u || !window ||
        !window->width || !window->height || window->x >= 64u || window->z >= 64u ||
        window->width > 64u-window->x || window->height > 64u-window->z ||
        !(context = floor_ram_span(ram, longword(ram + 0x6457c), 0x2c)) ||
        !nexus_v1_scene_slot_layout(dgn, dgn_size, &first, &total) ||
        !(slots = floor_ram_span(ram, longword(context + 0x28), (size_t)total * 20u)) ||
        !(rows = floor_ram_span(ram, longword(context + 0x24), 128u)) ||
        !(grid = floor_ram_span(ram, longword(context + 0x14), 32768u))) return 0;
    if (!nexus_v1_scene_placement_list_live_with_textures(dgn, dgn_size, window->x, window->z,
            window->x + window->width - 1u, window->z + window->height - 1u,
            slots, rows, grid, NULL, 0, &n) || n > SIZE_MAX / sizeof(*placements)) return 0;
    if (n && !(placements = malloc(n * sizeof(*placements)))) return 0;
    if ((!n || nexus_v1_scene_placement_list_live_with_textures(dgn, dgn_size,
            window->x, window->z, window->x + window->width - 1u,
            window->z + window->height - 1u, slots, rows, grid, placements, n, &n)) &&
        nexus_v1_floor_texture_schedule(placements, n, nodes, node_count, output, capacity, count))
        ok = 1;
    free(placements);
    return ok;
}

int nexus_v1_floor_texture_root_from_work_ram(const uint8_t *dm, size_t dm_size,
    const uint8_t *ram, size_t ram_size, int verified, uint32_t *output)
{
    uint8_t linked[36];
    uint32_t address;
    if (!output || !ram || ram_size != 0x100000u ||
        !nexus_v1_floor_texture_default_parent(dm, dm_size, ram, ram_size, verified, &address) ||
        !nexus_v1_title_scene_link_root(dm, dm_size, address, linked, sizeof(linked)) ||
        memcmp(ram + 0x49b10u, linked, sizeof(linked))) return 0;
    *output = address;
    return 1;
}

int nexus_v1_floor_texture_bind(const uint8_t *dgn, size_t dgn_size,
    const uint8_t *dm, size_t dm_size, const uint8_t *ram, size_t ram_size, int verified,
    const Nexus_V1_SceneWindow *window, const Nexus_V1_TitleSceneTransform *nodes,
    size_t node_count, const Nexus_V1_SceneCamera *camera,
    const int32_t camera_parent[12], const int32_t scene_parent[12],
    Nexus_V1_FloorTextureOrder *order, size_t capacity, Nexus_V1_FloorTextureBinding *binding)
{
    Nexus_V1_FloorTextureBinding result = {0};
    Nexus_V1_SceneNode root, parent;
    uint32_t address;
    int32_t root_world[12], parent_world[12], view[12];
    size_t count;
    if (!verified || !ram || ram_size != 0x100000u || !nodes || node_count < 2u ||
        !camera || !camera_parent || !scene_parent || !binding || (!order && capacity) ||
        !nexus_v1_floor_texture_root_from_work_ram(dm, dm_size, ram, ram_size, verified, &address) ||
        !nexus_v1_scene_node_decode(ram + 0x49b10u, 36, &root) ||
        !nexus_v1_scene_node_decode(ram + (address - 0x06000000u), 36, &parent) ||
        !nexus_v1_scene_node_transform(&root, dm, dm_size, scene_parent, root_world) ||
        !nexus_v1_scene_node_transform(&parent, dm, dm_size, root_world, parent_world) ||
        memcmp(parent_world, nodes[0].world, sizeof(parent_world)) ||
        !nexus_v1_scene_camera_transform(camera, dm, dm_size, camera_parent, view) ||
        !nexus_v1_fixed_compose(view, parent_world, root_world) ||
        memcmp(root_world, nodes[0].view, sizeof(root_world)) ||
        !nexus_v1_floor_texture_schedule_from_work_ram(dgn, dgn_size, ram, ram_size,
            verified, window, nodes, node_count, order, capacity, &count) || !order ||
        !nexus_v1_structure1f12_schedule_from_work_ram(dgn, dgn_size, ram, ram_size,
            verified, window, nodes, node_count, result.procedural_order,
            NEXUS_V1_STRUCTURE1F12_ORDER_CAPACITY, &result.render.procedural_count)) return 0;
    result.render.order = order;
    result.render.count = count;
    result.render.window = *window;
    result.render.node_count = node_count;
    result.render.live.dgn = dgn;
    result.render.live.dgn_size = dgn_size;
    result.render.live.dm = dm;
    result.render.live.dm_size = dm_size;
    result.render.live.ram = ram;
    result.render.live.ram_size = ram_size;
    result.render.live.verified = verified;
    result.render.live.parent_address = address;
    memcpy(result.parent_world, parent_world, sizeof(parent_world));
    memcpy(result.camera_view, view, sizeof(view));
    *binding = result;
    binding->render.live.parent_world = binding->parent_world;
    binding->render.live.camera_view = binding->camera_view;
    binding->render.procedural_order = binding->procedural_order;
    return 1;
}
