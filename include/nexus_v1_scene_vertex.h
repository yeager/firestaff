#ifndef NEXUS_V1_SCENE_VERTEX_H
#define NEXUS_V1_SCENE_VERTEX_H

#include <stdint.h>

enum {
    NEXUS_V1_VERTEX_X_WRITTEN = 1,
    NEXUS_V1_VERTEX_Y_WRITTEN = 2,
    NEXUS_V1_VERTEX_Z_WRITTEN = 4
};

typedef struct {
    int32_t xyz[3];
    unsigned written;
} Nexus_V1_SceneVertexResult;

/* Reproduce the camera-space workspace writes in SH-2 0x0608ed00.
 * Bounds are the signed depth limits and X/Y projection scales passed to
 * that routine. Unwritten coordinates are zero in the result and must
 * leave the caller's existing workspace untouched. This does not produce
 * packed screen coordinates or authorize a draw. */
int nexus_v1_scene_vertex_transform(const int32_t matrix[12],
                                      const int32_t vertex[3],
                                      int32_t depth_min, int32_t depth_max,
                                      int32_t scale_x, int32_t scale_y,
                                      Nexus_V1_SceneVertexResult *output);

#endif
