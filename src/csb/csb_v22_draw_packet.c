#include "csb_v22_draw_packet.h"

#include <math.h>
#include <string.h>

static int surface_family(CSB_V22_MeshSurface surface)
{
    switch (surface) {
    case CSB_V22_MESH_FLOOR:
    case CSB_V22_MESH_STAIR_TREAD:
    case CSB_V22_MESH_PIT_RIM:
        /* F31 graphic 55 is the complete projected pit (DUNVIEW.C:7005-7013).
         * The Modern rim is horizontal solid floor around a geometric shaft,
         * so applying that image to each strip repeats the painted hole. */
        return CSB_V22_F31_FLOOR_SET0;
    case CSB_V22_MESH_CEILING:
        return CSB_V22_F31_CEILING_SET0;
    case CSB_V22_MESH_DOOR:
        return CSB_V22_F31_DOOR_D1C_SET0;
    case CSB_V22_MESH_STAIR_TIMBER:
        /* G251 supplies wood colour and grain, without the door's
         * transparent toe notches or the seams between its boards. */
        return CSB_V22_F31_DOOR_D1C_SET1;
    case CSB_V22_MESH_DOOR_DESTROYED:
        /* ReDMCSB DUNVIEW.C F0111:4301-4302 applies the C15 mask. */
        return CSB_V22_F31_DOOR_DESTROYED_D1C_SET0;
    case CSB_V22_MESH_PIT_INVISIBLE_FLOOR:
        /* The same F31 call selects invisible pit item 61. */
        return CSB_V22_F31_PIT_INVISIBLE_D1C;
    case CSB_V22_MESH_TELEPORTER_FIELD:
        /* ReDMCSB DUNVIEW.C F0113:4455-4461 selects F31 item 76. */
        return CSB_V22_F31_TELEPORTER_FIELD;
    case CSB_V22_MESH_WALL:
    case CSB_V22_MESH_STAIR_RISER:
    case CSB_V22_MESH_PIT_SHAFT:
        return CSB_V22_F31_WALL_D1C_SET0;
    default:
        return -1;
    }
}

int csb_v22_draw_packet_build(
    const CSB_V22_SceneMesh *mesh,
    const CSB_V22_AtlasRect rects[CSB_V22_F31_SURFACE_COUNT],
    CSB_V22_DrawPacket *output)
{
    static const int triangles[6] = {0, 1, 2, 0, 2, 3};
    CSB_V22_DrawPacket next;
    int quad;
    if (!mesh || !rects || !output || mesh->quad_count < 0 ||
        mesh->quad_count > CSB_V22_SCENE_MESH_MAX_QUADS) return 0;
    memset(&next, 0, sizeof(next));
    for (quad = 0; quad < mesh->quad_count; ++quad) {
        const CSB_V22_MeshQuad *source = &mesh->quads[quad];
        int family = surface_family(source->surface);
        const CSB_V22_AtlasRect *rect;
        if (source->surface == CSB_V22_MESH_DOOR ||
            source->surface == CSB_V22_MESH_DOOR_DESTROYED) {
            static const int intact[] = {CSB_V22_F31_DOOR_D1C_SET0,
                CSB_V22_F31_DOOR_D1C_SET1, CSB_V22_F31_DOOR_D1C_SET2,
                CSB_V22_F31_DOOR_D1C_SET3};
            static const int destroyed[] = {CSB_V22_F31_DOOR_DESTROYED_D1C_SET0,
                CSB_V22_F31_DOOR_DESTROYED_D1C_SET1,
                CSB_V22_F31_DOOR_DESTROYED_D1C_SET2,
                CSB_V22_F31_DOOR_DESTROYED_D1C_SET3};
            if (source->door_set < 0 || source->door_set > 3) return 0;
            family = source->surface == CSB_V22_MESH_DOOR
                ? intact[source->door_set] : destroyed[source->door_set];
        }
        int triangle_vertex;
        if (family < 0) return 0;
        rect = &rects[family];
        if (rect->width < 1 || rect->height < 1 ||
            !isfinite(rect->u0) || !isfinite(rect->u1) ||
            !isfinite(rect->v0) || !isfinite(rect->v1) ||
            rect->u0 < 0.0f || rect->v0 < 0.0f ||
            rect->u1 > 1.0f || rect->v1 > 1.0f ||
            rect->u0 >= rect->u1 || rect->v0 >= rect->v1) return 0;
        for (triangle_vertex = 0; triangle_vertex < 6; ++triangle_vertex) {
            const CSB_V22_MeshVertex *v =
                &source->vertices[triangles[triangle_vertex]];
            float *target = &next.vertices[
                next.vertex_count * CSB_V22_DRAW_VERTEX_FLOATS];
            if (!isfinite(v->x) || !isfinite(v->y) || !isfinite(v->z) ||
                !isfinite(v->u) || !isfinite(v->v) ||
                !isfinite(source->normal[0]) ||
                !isfinite(source->normal[1]) ||
                !isfinite(source->normal[2]) ||
                v->u < 0.0f || v->u > 1.0f ||
                v->v < 0.0f || v->v > 1.0f) return 0;
            target[0] = v->x;
            target[1] = v->y;
            target[2] = v->z;
            if (source->surface == CSB_V22_MESH_STAIR_TIMBER) {
                /* An opaque interior of G251. Keep the grain along the
                 * length of each beam and away from the door's joints.
                 * Atlas V increases from the bottom. */
                if (rect->width != 96 || rect->height != 88) return 0;
                target[3] = rect->u0 + (rect->u1 - rect->u0) *
                    ((32.0f + 12.0f * v->u) / 95.0f);
                target[4] = rect->v0 + (rect->v1 - rect->v0) *
                    ((10.0f + 64.0f * v->v) / 87.0f);
            } else {
                target[3] = rect->u0 + (rect->u1 - rect->u0) * v->u;
                target[4] = rect->v0 + (rect->v1 - rect->v0) * v->v;
            }
            target[5] = source->normal[0];
            target[6] = source->normal[1];
            target[7] = source->normal[2];
            ++next.vertex_count;
        }
        if (!source->door_shadow_skip &&
            (source->surface == CSB_V22_MESH_WALL ||
             source->surface == CSB_V22_MESH_DOOR ||
             source->surface == CSB_V22_MESH_DOOR_DESTROYED)) {
            unsigned a = 0, b = 0;
            float longest = 0.0f;
            CSB_V22_DrawWall wall = {0};
            wall.bottom = wall.top = source->vertices[0].y;
            for (unsigned j = 0; j < 4; ++j) {
                const CSB_V22_MeshVertex *v = &source->vertices[j];
                wall.bottom = fminf(wall.bottom, v->y);
                wall.top = fmaxf(wall.top, v->y);
                for (unsigned k = j + 1; k < 4; ++k) {
                    float dx = v->x - source->vertices[k].x;
                    float dz = v->z - source->vertices[k].z;
                    float distance = dx*dx + dz*dz;
                    if (distance > longest) { longest = distance; a = j; b = k; }
                }
            }
            if (longest > 0.0f && wall.top > wall.bottom) {
                wall.x0 = source->vertices[a].x;
                wall.z0 = source->vertices[a].z;
                wall.x1 = source->vertices[b].x;
                wall.z1 = source->vertices[b].z;
                if (source->surface != CSB_V22_MESH_WALL) {
                    int duplicate = 0;
                    /* ReDMCSB DUNVIEW.C F0111:4301-4336 applies the
                     * destroyed mask and shifts the panel zones. Keep one
                     * source mask per panel half. */
                    for (int j = 0; j < next.wall_count; ++j) {
                        const CSB_V22_DrawWall *old = &next.walls[j];
                        if (old->masked && old->bottom == wall.bottom &&
                            old->top == wall.top &&
                            ((old->x0 == wall.x0 && old->z0 == wall.z0 &&
                              old->x1 == wall.x1 && old->z1 == wall.z1) ||
                             (old->x0 == wall.x1 && old->z0 == wall.z1 &&
                              old->x1 == wall.x0 && old->z1 == wall.z0))) {
                            duplicate = 1;
                            break;
                        }
                    }
                    if (duplicate) continue;
                    wall.masked = 1;
                    wall.u0 = rect->u0 + (rect->u1 - rect->u0) * source->vertices[0].u;
                    wall.v0 = rect->v0 + (rect->v1 - rect->v0) * source->vertices[0].v;
                    wall.u1 = rect->u0 + (rect->u1 - rect->u0) * source->vertices[2].u;
                    wall.v1 = rect->v0 + (rect->v1 - rect->v0) * source->vertices[2].v;
                    /* Panel corners 0 and 1 are the horizontal edge. The
                     * longest diagonal above may have the opposite U order. */
                    wall.x0 = source->vertices[0].x;
                    wall.z0 = source->vertices[0].z;
                    wall.x1 = source->vertices[1].x;
                    wall.z1 = source->vertices[1].z;
                }
                if (next.wall_count >= CSB_V22_DRAW_MAX_WALLS) return 0;
                next.walls[next.wall_count++] = wall;
            }
        }
    }
    *output = next;
    return 1;
}
