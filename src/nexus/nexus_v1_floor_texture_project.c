#include "nexus_v1_floor_texture_project.h"
#include "nexus_v1_floor_decoration_placement.h"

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
