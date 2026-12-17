#include "nexus_v1_scene_face_flags.h"
#include "nexus_v1_face_visibility.h"

static void vector_words(const Nexus_V1_DgnStructure3Vector *v, int32_t out[3])
{
    out[0] = v->x;
    out[1] = v->y;
    out[2] = v->z;
}

int nexus_v1_scene_geometry_face_flags(
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const Nexus_V1_DgnStructure3Vector *camera_vertices, size_t vertex_count,
    const int32_t matrix[12], const int32_t direction[3],
    uint32_t *flags, size_t capacity)
{
    size_t i, n = face_count, v = vertex_count;
    if (!n || !v || normal_count < n || capacity < n || !faces || !normals ||
        !camera_vertices || !matrix || !direction || !flags) return 0;
    /* Check every index before writing any result. */
    for (i = 0; i < n; ++i) {
        unsigned corner;
        for (corner = 0; corner < 4; ++corner)
            if (faces[i].vertex_indexes[corner] >= v) return 0;
    }
    for (i = 0; i < n; ++i) {
        int32_t source[3], normal[3], first[3], second[3];
        vector_words(&normals[i], source);
        vector_words(&camera_vertices[faces[i].vertex_indexes[0]], first);
        vector_words(&camera_vertices[faces[i].vertex_indexes[1]], second);
        nexus_v1_face_transform_normal(matrix, source, normal);
        nexus_v1_face_visibility_flags(normal, direction, first, second, &flags[i]);
    }
    return 1;
}

int nexus_v1_scene_face_flags(
    const Nexus_V1_DgnStructure3MeshEntryReceipt *receipt,
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const Nexus_V1_DgnStructure3Vector *camera_vertices, size_t vertex_count,
    const int32_t matrix[12], const int32_t direction[3],
    uint32_t *flags, size_t capacity)
{
    size_t n, v;
    if (!receipt || !receipt->valid || !receipt->source_identity_valid ||
        receipt->face_count <= 0 || receipt->vertex_count <= 0 ||
        receipt->normal_count != receipt->face_count) return 0;
    n = (size_t)receipt->face_count;
    v = (size_t)receipt->vertex_count;
    if (face_count < n || normal_count < n || vertex_count < v) return 0;
    return nexus_v1_scene_geometry_face_flags(faces, n, normals, n, camera_vertices,
        v, matrix, direction, flags, capacity);
}
