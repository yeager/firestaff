#ifndef NEXUS_V1_SCENE_SCREEN_H
#define NEXUS_V1_SCENE_SCREEN_H

#include "nexus_v1_scene_vertex.h"
struct Nexus_V1_SceneBoundsBatch;

typedef struct {
    Nexus_V1_SceneVertexResult workspace;
    uint16_t screen[2];
    unsigned screen_written;
} Nexus_V1_SceneScreenVertex;

/* Project the point batch passed by 0608A308 to 0608ED00.
 * The node supplies count and source/camera/screen pointers at +0/+12/+24/+28.
 * The context supplies dividend/scale/depth pointers at +20/+24/+28
 * and the matrix pointer at +68. Unwritten destination words are preserved.
 * Invalid or overlapping spans and unsupported divisions leave RAM unchanged. */
int nexus_v1_scene_bounds_project_vertices(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address);

/* Execute 0608A308 in order: projection, optional normal lighting and
 * optional point transformation. The context is the live 06096880 record.
 * Failure leaves the entire RAM image unchanged. */
int nexus_v1_scene_bounds_project(uint8_t *ram, size_t size, int verified,
    uint32_t node_address, uint32_t context_address);

/* Execute the direct call or the registered callback from a bounds batch.
 * The hardware scheduler chooses when the callback runs. The projection
 * context is the live record at 06096880 in the retail program. */
int nexus_v1_scene_bounds_execute_batch(uint8_t *ram, size_t size, int verified,
    uint32_t projection_context, const struct Nexus_V1_SceneBoundsBatch *batch,
    int callback);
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
