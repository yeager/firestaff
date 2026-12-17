#include "nexus_v1_scene_project_node.h"
#include "nexus_v1_scene_mesh_bind.h"
#include <limits.h>

static uint32_t word32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | p[3];
}

static const uint8_t *span(const uint8_t *p, size_t size, uint32_t base,
                           uint32_t address, size_t length)
{
    size_t offset;
    if (address < base) return NULL;
    offset = address - base;
    if (offset > size || length > size - offset) return NULL;
    return p + offset;
}

int nexus_v1_scene_project_entry(
    int entry_index, const int32_t matrix[12], const Nexus_V1_Level *level,
    const uint8_t *dgn, int dgn_size, const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *b,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt)
{
    Nexus_V1_DgnStructure3MeshEntryReceipt extracted;
    if (!matrix || !level || !dgn || dgn_size <= 0 || !direction || !b || !receipt ||
        !b->vertices || !b->faces || !b->normals ||
        b->vertex_capacity < 0 || b->face_capacity < 0 || b->normal_capacity < 0)
        return 0;
    if (nexus_v1_level_extract_structure3_mesh_entry(level, dgn, dgn_size,
            entry_index, b->vertices, b->vertex_capacity, b->faces, b->face_capacity,
            b->normals, b->normal_capacity, &extracted) != 0 || !extracted.valid)
        return 0;
    if (!nexus_v1_scene_project_mesh(&extracted, b->vertices, (size_t)b->vertex_capacity,
            b->faces, (size_t)b->face_capacity, b->normals, (size_t)b->normal_capacity,
            matrix, direction, zmin, zmax, sx, sy, dx, dy, b->camera, b->screen,
            b->masks, b->projected_vertex_capacity, b->flags, b->projected_face_capacity))
        return 0;
    *receipt = extracted;
    return 1;
}

int nexus_v1_scene_project_node(
    const Nexus_V1_SceneTransform *node, const uint8_t *memory, size_t size,
    uint32_t base, const Nexus_V1_Level *level, const uint8_t *dgn, int dgn_size,
    const int32_t direction[3], int32_t zmin, int32_t zmax,
    int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_SceneNodeProjectionBuffers *b,
    Nexus_V1_DgnStructure3MeshEntryReceipt *receipt)
{
    Nexus_V1_DgnStructure3MeshEntryReceipt extracted;
    Nexus_V1_SceneMeshMatch match;
    const uint8_t *node_bytes, *mesh, *normals, *payload;
    const Nexus_V1_DgnStructure3PayloadReceipt *p;
    size_t i;
    if (!node || !memory || !level || !dgn || dgn_size <= 0 || !direction ||
        !b || !receipt || !b->vertices || !b->faces || !b->normals ||
        b->vertex_capacity < 0 || b->face_capacity < 0 || b->normal_capacity < 0)
        return 0;
    node_bytes = span(memory, size, base, node->address, 36);
    mesh = span(memory, size, base, node->mesh_address, 24);
    if (!node_bytes || !mesh || word32(node_bytes + 24) != node->mesh_address) return 0;
    p = &level->structure3_payload;
    if (!p->valid || p->byte_offset < 0 || p->byte_size < 4 ||
        p->byte_offset > dgn_size || p->byte_size > dgn_size - p->byte_offset) return 0;
    payload = dgn + p->byte_offset;
    if (!nexus_v1_scene_mesh_match(memory, size, base, node->mesh_address,
                                    payload, (size_t)p->byte_size, &match) ||
        match.match_count != 1 || match.unique_entry > INT_MAX) return 0;
    if (nexus_v1_level_extract_structure3_mesh_entry(level, dgn, dgn_size,
            (int)match.unique_entry, b->vertices, b->vertex_capacity,
            b->faces, b->face_capacity, b->normals, b->normal_capacity, &extracted) != 0 ||
        !extracted.valid) return 0;
    normals = span(memory, size, base, word32(mesh + 20), (size_t)extracted.normal_count * 12);
    if (!normals) return 0;
    for (i = 0; i < (size_t)extracted.normal_count; ++i) {
        const uint8_t *n = normals + i * 12;
        if (word32(n) != (uint32_t)b->normals[i].x ||
            word32(n + 4) != (uint32_t)b->normals[i].y ||
            word32(n + 8) != (uint32_t)b->normals[i].z) return 0;
    }
    if (!nexus_v1_scene_project_mesh(&extracted, b->vertices, (size_t)b->vertex_capacity,
            b->faces, (size_t)b->face_capacity, b->normals, (size_t)b->normal_capacity,
            node->matrix, direction, zmin, zmax, sx, sy, dx, dy, b->camera, b->screen,
            b->masks, b->projected_vertex_capacity, b->flags, b->projected_face_capacity))
        return 0;
    *receipt = extracted;
    return 1;
}
