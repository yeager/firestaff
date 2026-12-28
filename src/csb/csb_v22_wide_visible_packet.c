#include "csb_v22_wide_visible_packet.h"

#include <string.h>

int csb_v22_wide_visible_packet_build(
    const CSB_V22_WideCells *cells, const CSB_V22_WideMesh *mesh,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_WideDrawPacket *output)
{
    CSB_V22_WideVisibility visibility;
    CSB_V22_WideDrawPacket next;
    int kept = 0;
    const size_t quad_floats = 6u * CSB_V22_DRAW_VERTEX_FLOATS;
    if (!mesh || !output || !csb_v22_wide_visibility_build(cells, &visibility) ||
        mesh->quad_count < 0 || mesh->quad_count > CSB_V22_WIDE_MAX_QUADS)
        return 0;
    for (int q = 0; q < mesh->quad_count; ++q)
        if (mesh->quads[q].source_square < 0 ||
            mesh->quads[q].source_square >= visibility.count) return 0;
    /* Camera visibility is insufficient for deciding which walls block
     * a nearby point light. Build all shadow segments first. */
    if (!csb_v22_wide_draw_packet_build(mesh, rects, &next)) return 0;
    for (int q = 0; q < mesh->quad_count; ++q) {
        const CSB_V22_MeshQuad *quad = &mesh->quads[q];
        int type = cells->cells[quad->source_square].raw_square >> 5;
        int bounded = quad->surface == CSB_V22_MESH_WALL ||
                      quad->surface == CSB_V22_MESH_FLOOR ||
                      quad->surface == CSB_V22_MESH_CEILING;
        if (visibility.blocker[quad->source_square] >= 0 &&
            bounded && (type == 0 || type == 1 || type == 6)) continue;
        if (kept != q)
            memmove(&next.vertices[(size_t)kept * quad_floats],
                    &next.vertices[(size_t)q * quad_floats],
                    quad_floats * sizeof(float));
        ++kept;
    }
    next.vertex_count = kept * 6;
    *output = next;
    return 1;
}
