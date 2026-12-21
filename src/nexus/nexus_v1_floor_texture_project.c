#include "nexus_v1_floor_texture_project.h"
#include "nexus_v1_floor_decoration_placement.h"
#include "nexus_v1_scene_placement_list.h"
#include "nexus_v1_fixed_projection.h"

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

int nexus_v1_floor_texture_project(const uint8_t temporary[24],
    const int32_t matrix[12], const int32_t direction[3],
    int32_t depth_min, int32_t depth_max, int32_t scale_x, int32_t scale_y,
    int32_t dividend_x, int32_t dividend_y, Nexus_V1_SceneNodeProjectionBuffers *b)
{
    Nexus_V1_FloorTextureCache cache;
    if (!matrix || !direction || !b || !b->vertices || !b->faces || !b->normals ||
        b->vertex_capacity < 4 || b->face_capacity < 1 || b->normal_capacity < 1 ||
        b->projected_vertex_capacity < 4 || b->projected_face_capacity < 1 ||
        !nexus_v1_floor_texture_cache(temporary, &cache)) return 0;
    for (unsigned i = 0; i < 4; ++i) {
        b->vertices[i].x = cache.geometry.vertices[i][0];
        b->vertices[i].y = cache.geometry.vertices[i][1];
        b->vertices[i].z = cache.geometry.vertices[i][2];
        b->faces[0].vertex_indexes[i] = cache.geometry.face[i];
    }
    b->faces[0].flags = (uint8_t)(cache.geometry.face[4] >> 8);
    b->faces[0].raw_byte_9 = (uint8_t)cache.geometry.face[4];
    b->faces[0].fill_selector = cache.geometry.face[5];
    b->faces[0].triangle = 0;
    b->normals[0].x = cache.auxiliary[0];
    b->normals[0].y = cache.auxiliary[1];
    b->normals[0].z = cache.auxiliary[2];
    return nexus_v1_scene_project_geometry(b->vertices, 4, b->faces, 1, b->normals, 1,
        matrix, direction, depth_min, depth_max, scale_x, scale_y, dividend_x, dividend_y,
        b->camera, b->screen, b->masks, b->projected_vertex_capacity,
        b->flags, b->projected_face_capacity);
}

int nexus_v1_floor_texture_candidate(const uint8_t temporary[24],
    const Nexus_V1_FloorTexturePlacement *placement, uint16_t resource_base,
    const Nexus_V1_SceneNodeProjectionBuffers *p,
    const Nexus_V1_SceneBankCandidateState *state, Nexus_V1_FloorTextureCandidate *output)
{
    const Nexus_V1_FlatGridProjection counts = {4, 1};
    Nexus_V1_FloorTextureCandidate result = {0};
    Nexus_V1_FloorTextureCache cache;
    const Nexus_V1_DgnStructure3Face *face;
    size_t count;
    uint16_t selector;
    if (!temporary || !placement || !p || !state || !output || !p->vertices ||
        !p->faces || !p->normals || p->vertex_capacity < 4 || p->face_capacity < 1 ||
        p->normal_capacity < 1 || !nexus_v1_floor_texture_cache(temporary, &cache)) return 0;
    selector = (uint16_t)(resource_base + placement->image_id);
    if (selector >= 0x800u || word(temporary + 6) != selector ||
        word(temporary + 10) != (uint16_t)((uint16_t)placement->rotation << 8) ||
        word(temporary + 12) != placement->width || word(temporary + 14) != placement->height)
        return 0;
    face = p->faces;
    for (unsigned i = 0; i < 4; ++i)
        if (face->vertex_indexes[i] != cache.geometry.face[i] ||
            p->vertices[i].x != cache.geometry.vertices[i][0] ||
            p->vertices[i].y != cache.geometry.vertices[i][1] ||
            p->vertices[i].z != cache.geometry.vertices[i][2]) return 0;
    if ((((uint16_t)face->flags << 8) | face->raw_byte_9) != cache.geometry.face[4] ||
        face->fill_selector != selector || p->normals[0].x != 0 || p->normals[0].y != 0 ||
        p->normals[0].z != cache.auxiliary[2] ||
        !nexus_v1_scene_ground_bank_candidates(&counts, p, state, &result.candidate, 1, &count) ||
        count != 1) return 0;
    if (result.candidate.path == NEXUS_V1_FACE_TEXTURED) {
        if (result.candidate.texture.descriptor_index != selector) return 0;
        result.source_face = *face;
        result.source_face.fill_selector = placement->image_id;
        result.source_face_valid = 1;
    }
    *output = result;
    return 1;
}

int nexus_v1_floor_texture_queue_append(Nexus_V1_SceneDrawQueue *queue, uint32_t node_index,
    const uint8_t temporary[24], const Nexus_V1_FloorTexturePlacement *placement,
    uint16_t resource_base, const Nexus_V1_SceneNodeProjectionBuffers *projection,
    const Nexus_V1_SceneBankCandidateState *state, int backfaces_enabled,
    uint32_t depth_mode, int32_t near_depth, int32_t shift)
{
    Nexus_V1_FloorTextureCandidate candidate;
    size_t first;
    if (!queue || !nexus_v1_floor_texture_candidate(temporary, placement, resource_base,
            projection, state, &candidate)) return 0;
    if (candidate.candidate.path == NEXUS_V1_FACE_FLAT ||
        candidate.candidate.path == NEXUS_V1_FACE_OTHER_PATH ||
        (candidate.candidate.path == NEXUS_V1_FACE_TEXTURED && !candidate.source_face_valid))
        return 0;
    first = queue->count;
    if (!nexus_v1_scene_draw_queue_append(queue, node_index, 4, 1, projection,
            &candidate.candidate, backfaces_enabled, depth_mode, near_depth, shift)) return 0;
    for (size_t i = first; i < queue->count; ++i) {
        /* The queue retains the global command descriptor and the local
         * Structure2 selector used to verify the source image at raster time. */
        queue->faces[i].floor_texture = 1;
        queue->faces[i].face = candidate.source_face;
    }
    return 1;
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
