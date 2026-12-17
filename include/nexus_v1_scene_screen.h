#ifndef NEXUS_V1_SCENE_SCREEN_H
#define NEXUS_V1_SCENE_SCREEN_H

#include "nexus_v1_scene_vertex.h"

typedef struct {
    Nexus_V1_SceneVertexResult workspace;
    uint16_t screen[2];
    unsigned screen_written;
} Nexus_V1_SceneScreenVertex;

/* Reproduce the packed screen words and camera workspace writes at
 * SH-2 0x0608ed00. The dividend high words are the values loaded into
 * DVDNTH for X and Y. Return zero for unsupported division overflow or
 * zero depth, leaving output unchanged. Screen words are written only
 * when the SH-2 routine reaches their stores. */
int nexus_v1_scene_screen_vertex(const int32_t matrix[12], const int32_t vertex[3],
                                  int32_t depth_min, int32_t depth_max,
                                  int32_t scale_x, int32_t scale_y,
                                  int32_t dividend_x, int32_t dividend_y,
                                  Nexus_V1_SceneScreenVertex *output);

#endif
