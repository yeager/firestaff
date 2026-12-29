#include "csb_v22_wide_draw_packet.h"

#include <string.h>

/* Reuse the source-framed packet builder in groups of at most 19 cells. */
static int append_batch(CSB_V22_WideDrawPacket *next,
                        const CSB_V22_SceneMesh *batch,
                        const CSB_V22_AtlasRect *rects)
{
    CSB_V22_DrawPacket packet;
    if (!csb_v22_draw_packet_build(batch, rects, &packet) ||
        packet.vertex_count > CSB_V22_WIDE_MAX_VERTICES - next->vertex_count)
        return 0;
    memcpy(next->vertices + next->vertex_count * CSB_V22_DRAW_VERTEX_FLOATS,
           packet.vertices, (size_t)packet.vertex_count *
           CSB_V22_DRAW_VERTEX_FLOATS * sizeof(float));
    next->vertex_count += packet.vertex_count;
    for (int i = 0; i < packet.wall_count; ++i) {
        const CSB_V22_DrawWall *wall = &packet.walls[i];
        int duplicate = 0;
        /* Match masked-panel deduplication across batch boundaries too. */
        if (wall->masked) {
            for (int j = 0; j < next->wall_count; ++j) {
                const CSB_V22_DrawWall *old = &next->walls[j];
                if (old->masked && old->bottom == wall->bottom &&
                    old->top == wall->top &&
                    ((old->x0 == wall->x0 && old->z0 == wall->z0 &&
                      old->x1 == wall->x1 && old->z1 == wall->z1) ||
                     (old->x0 == wall->x1 && old->z0 == wall->z1 &&
                      old->x1 == wall->x0 && old->z1 == wall->z0))) {
                    duplicate = 1;
                    break;
                }
            }
        }
        if (duplicate) continue;
        if (next->wall_count >= CSB_V22_WIDE_MAX_WALLS) return 0;
        next->walls[next->wall_count++] = *wall;
    }
    return 1;
}

int csb_v22_wide_draw_packet_build(
    const CSB_V22_WideMesh *mesh,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideDrawPacket *output)
{
    CSB_V22_WideDrawPacket next;
    CSB_V22_SceneMesh batch;
    int previous = -1, cell_quads = 0, batch_index = -1;
    if (!mesh || !rects || !output || mesh->quad_count < 0 ||
        mesh->quad_count > CSB_V22_WIDE_MAX_QUADS) return 0;
    memset(&next, 0, sizeof(next));
    batch.quad_count = 0;
    for (int i = 0; i < mesh->quad_count; ++i) {
        const CSB_V22_MeshQuad *quad = &mesh->quads[i];
        int cell = quad->source_square;
        int index;
        if (cell < 0 || cell >= CSB_V22_WIDE_MAX_CELLS || cell < previous)
            return 0;
        if (cell != previous) cell_quads = 0;
        if (++cell_quads > CSB_V22_CELL_MAX_QUADS) return 0;
        previous = cell;
        index = cell / CSB_V22_SCENE_SNAPSHOT_CELLS;
        if (index != batch_index) {
            if (batch.quad_count && !append_batch(&next, &batch, rects)) return 0;
            batch.quad_count = 0;
            batch_index = index;
        }
        if (batch.quad_count >= CSB_V22_SCENE_MESH_MAX_QUADS) return 0;
        batch.quads[batch.quad_count++] = *quad;
    }
    if (batch.quad_count && !append_batch(&next, &batch, rects)) return 0;
    *output = next;
    return 1;
}
