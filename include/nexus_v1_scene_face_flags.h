#ifndef NEXUS_V1_SCENE_FACE_FLAGS_H
#define NEXUS_V1_SCENE_FACE_FLAGS_H

#include <stddef.h>
#include <stdint.h>
#include "nexus_v1_dungeon.h"

/* Evaluate face flags for bounded source-generated geometry. The caller
 * supplies matching face and normal rows and camera-space vertex workspaces. */
int nexus_v1_scene_geometry_face_flags(
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const Nexus_V1_DgnStructure3Vector *camera_vertices, size_t vertex_count,
    const int32_t matrix[12], const int32_t direction[3],
    uint32_t *flags, size_t capacity);

/* Evaluate the SH-2 face flags for one extracted Structure3 mesh.
 * The caller supplies camera-space vertices from the same scene instance,
 * including the SH-2 depth handling. Source normals and faces come from the
 * bounded DGN extraction. No draw or material ownership is implied.
 * On failure the output is unchanged. Output must not overlap inputs. */
int nexus_v1_scene_face_flags(
    const Nexus_V1_DgnStructure3MeshEntryReceipt *receipt,
    const Nexus_V1_DgnStructure3Face *faces, size_t face_count,
    const Nexus_V1_DgnStructure3Vector *normals, size_t normal_count,
    const Nexus_V1_DgnStructure3Vector *camera_vertices, size_t vertex_count,
    const int32_t matrix[12], const int32_t direction[3],
    uint32_t *flags, size_t capacity);

#endif
