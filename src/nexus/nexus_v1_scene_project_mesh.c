#include "nexus_v1_scene_project_mesh.h"
#include <stdlib.h>

static int project(const int32_t matrix[12], const Nexus_V1_DgnStructure3Vector *v,
                   int32_t zmin, int32_t zmax, int32_t sx, int32_t sy,
                   int32_t dx, int32_t dy, Nexus_V1_SceneScreenVertex *result)
{
    const int32_t point[3] = {v->x, v->y, v->z};
    return nexus_v1_scene_screen_vertex(matrix, point, zmin, zmax, sx, sy, dx, dy, result);
}

int nexus_v1_scene_project_geometry(
    const Nexus_V1_DgnStructure3Vector *vertices, size_t vertex_count,
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const int32_t matrix[12], const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_DgnStructure3Vector *camera, uint16_t (*screen)[2],
    unsigned *masks, size_t vertex_capacity, uint32_t *flags, size_t face_capacity)
{
    size_t i, nv, nf;
    Nexus_V1_SceneScreenVertex *projected;
    if (!vertex_count || !face_count || !vertices || !faces || !normals ||
        !matrix || !direction || !camera || !screen || !masks || !flags) return 0;
    nv = vertex_count;
    nf = face_count;
    if (normal_count < nf || vertex_capacity < nv || face_capacity < nf) return 0;
    for (i = 0; i < nf; ++i) {
        unsigned c;
        for (c = 0; c < 4; ++c)
            if (faces[i].vertex_indexes[c] >= nv) return 0;
    }
    /* Stage projection results so a failed divider leaves the workspaces
     * unchanged without executing the fixed-point projection twice. */
    if (nv > SIZE_MAX / sizeof(*projected)) return 0;
    projected = malloc(nv * sizeof(*projected));
    if (!projected) return 0;
    for (i = 0; i < nv; ++i) {
        if (!project(matrix, &vertices[i], zmin, zmax, sx, sy, dx, dy, &projected[i])) {
            free(projected);
            return 0;
        }
    }
    for (i = 0; i < nv; ++i) {
        const Nexus_V1_SceneScreenVertex *result = &projected[i];
        unsigned w = result->workspace.written;
        if (w & 1) camera[i].x = result->workspace.xyz[0];
        if (w & 2) camera[i].y = result->workspace.xyz[1];
        if (w & 4) camera[i].z = result->workspace.xyz[2];
        if (result->screen_written & 1) screen[i][0] = result->screen[0];
        if (result->screen_written & 2) screen[i][1] = result->screen[1];
        masks[i] = w | (result->screen_written << 3);
    }
    free(projected);
    return nexus_v1_scene_geometry_face_flags(faces, nf, normals, normal_count,
        camera, nv, matrix, direction, flags, face_capacity);
}

int nexus_v1_scene_project_mesh(
    const Nexus_V1_DgnStructure3MeshEntryReceipt *r,
    const Nexus_V1_DgnStructure3Vector *vertices, size_t vertex_count,
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const int32_t matrix[12], const int32_t direction[3],
    int32_t zmin, int32_t zmax, int32_t sx, int32_t sy, int32_t dx, int32_t dy,
    Nexus_V1_DgnStructure3Vector *camera, uint16_t (*screen)[2],
    unsigned *masks, size_t vertex_capacity, uint32_t *flags, size_t face_capacity)
{
    size_t nv, nf;
    if (!r || !r->valid || !r->source_identity_valid || r->vertex_count <= 0 ||
        r->face_count <= 0 || r->normal_count != r->face_count) return 0;
    nv = (size_t)r->vertex_count;
    nf = (size_t)r->face_count;
    if (vertex_count < nv || face_count < nf || normal_count < nf) return 0;
    return nexus_v1_scene_project_geometry(vertices, nv, faces, nf, normals, nf,
        matrix, direction, zmin, zmax, sx, sy, dx, dy, camera, screen, masks,
        vertex_capacity, flags, face_capacity);
}
