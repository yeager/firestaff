#include "csb_v22_wide_mesh.h"
#include "csb_v22_scene_mesh_internal.h"

#include <string.h>

/* The eye lies behind the party's square, so the outer ends of a wide picture
 * see past the near end of the walls beside the party. Their front face would
 * close the view there as a dark slab. Put the next length of the wall in its
 * place, also where a passage opens behind the party, which it cannot see. */
static void continue_wall_behind(CSB_V22_SceneMesh *mesh, int lateral)
{
    CSB_V22_MeshQuad *front = NULL;
    const CSB_V22_MeshQuad *side = NULL;
    for (int q = 0; q < mesh->quad_count; ++q) {
        CSB_V22_MeshQuad *quad = &mesh->quads[q];
        if (quad->surface != CSB_V22_MESH_WALL) continue;
        if (quad->normal[2] > 0.5f) front = quad;
        if (quad->normal[0] * (float)lateral < -0.5f) side = quad;
    }
    if (!front || !side) return;
    *front = *side;
    for (int v = 0; v < 4; ++v) front->vertices[v].z += 1.0f;
}

/* A door beside the party hangs in the middle of its square, so a wide picture
 * saw past the near end of the leaf into the dark. Let the wall that the door
 * is set in go on from there. */
static void wall_beside_door(CSB_V22_SceneMesh *mesh, int lateral)
{
    static const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    const float x = 0.94f * (float)lateral, near_z = 1.48f, far_z = 0.48f;
    CSB_V22_MeshQuad *quad;
    if (mesh->quad_count >= CSB_V22_SCENE_MESH_MAX_QUADS) return;
    quad = &mesh->quads[mesh->quad_count++];
    memset(quad, 0, sizeof(*quad));
    quad->surface = CSB_V22_MESH_WALL;
    quad->door_set = -1;
    quad->normal[0] = -(float)lateral;
    for (int v = 0; v < 4; ++v) {
        /* Counterclockwise from inside the party's column. */
        const int along = v == 1 || v == 2;
        quad->vertices[v].x = x;
        quad->vertices[v].y = v < 2 ? 0.0f : 1.0f;
        quad->vertices[v].z = along == (lateral > 0) ? near_z : far_z;
        quad->vertices[v].u = uv[v][0];
        quad->vertices[v].v = uv[v][1];
    }
}

/* The top corners of a wide picture see a little of the ceiling behind the
 * party's row. Put the next length there. */
static void continue_ceiling_behind(CSB_V22_SceneMesh *mesh)
{
    const int count = mesh->quad_count;
    for (int q = 0; q < count && mesh->quad_count < CSB_V22_SCENE_MESH_MAX_QUADS; ++q) {
        if (mesh->quads[q].surface != CSB_V22_MESH_CEILING) continue;
        CSB_V22_MeshQuad *behind = &mesh->quads[mesh->quad_count++];
        *behind = mesh->quads[q];
        for (int v = 0; v < 4; ++v) behind->vertices[v].z += 1.0f;
        return;
    }
}

/* F0112 shows an open pit of the level above in the ceiling. Replace the
 * ceiling of the square by a rim and a shaft that leads up. */
static void open_ceiling(CSB_V22_SceneMesh *mesh, const CSB_V22_WideCell *cell)
{
    const float inset = CSB_V22_PIT_INSET;
    const float left = (float)cell->lateral - 0.5f, right = left + 1.0f;
    const float front = 0.5f - (float)cell->depth, back = front - 1.0f;
    const float il = left + inset, ir = right - inset;
    const float inner = front - inset, outer = back + inset;
    /* x and z of the four corners, seen from below. */
    const float rim[4][4][2] = {
        {{left, inner}, {right, inner}, {right, front}, {left, front}},
        {{left, back}, {right, back}, {right, outer}, {left, outer}},
        {{left, outer}, {il, outer}, {il, inner}, {left, inner}},
        {{ir, outer}, {right, outer}, {right, inner}, {ir, inner}}
    };
    const float shaft[4][2][2] = {
        {{ir, inner}, {il, inner}}, {{il, outer}, {ir, outer}},
        {{il, inner}, {il, outer}}, {{ir, outer}, {ir, inner}}
    };
    static const float normals[4][3] = {
        {0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}
    };
    int at = -1;
    for (int q = 0; q < mesh->quad_count; ++q)
        if (mesh->quads[q].surface == CSB_V22_MESH_CEILING && at < 0) at = q;
    if (at < 0 || mesh->quad_count + 7 > CSB_V22_SCENE_MESH_MAX_QUADS) return;
    const CSB_V22_MeshQuad whole = mesh->quads[at];
    for (int n = 0; n < 8; ++n) {
        CSB_V22_MeshQuad *quad = n ? &mesh->quads[mesh->quad_count++] : &mesh->quads[at];
        *quad = whole;
        for (int v = 0; v < 4; ++v) {
            CSB_V22_MeshVertex *p = &quad->vertices[v];
            if (n < 4) {
                p->x = rim[n][v][0]; p->z = rim[n][v][1];
                p->u = p->x - left; p->v = p->z - back;
            } else {
                const int side = v == 1 || v == 2;
                p->x = shaft[n - 4][side][0]; p->z = shaft[n - 4][side][1];
                p->y = v < 2 ? 1.0f : 2.0f;
                p->u = side ? 1.0f - inset : inset; p->v = v < 2 ? 0.0f : 1.0f;
            }
        }
        if (n >= 4) {
            quad->surface = CSB_V22_MESH_PIT_SHAFT;
            memcpy(quad->normal, normals[n - 4], sizeof(quad->normal));
        }
    }
}

int csb_v22_wide_mesh_build(const CSB_V22_WideCells *cells, int level,
                            int direction, CSB_V22_ReadDoorVertical read_vertical,
                            CSB_V22_ReadDoorSet read_door_set, void *context,
                            CSB_V22_WideMesh *output)
{
    CSB_V22_WideMesh next;
    CSB_V22_SceneMesh cell_mesh;
    if (!cells || !output || cells->count < 1 ||
        cells->count > CSB_V22_WIDE_MAX_CELLS || level < 0 || level > 255 ||
        direction < 0 || direction > 3) return 0;
    memset(&next, 0, sizeof(next));
    for (int i = 0; i < cells->count; ++i) {
        const CSB_V22_WideCell *wide = &cells->cells[i];
        CSB_V22_SnapshotCell cell;
        int door_set = -1;
        memset(&cell, 0, sizeof(cell));
        cell.local.depth = wide->depth;
        cell.local.lateral = wide->lateral;
        cell.map_x = wide->map_x;
        cell.map_y = wide->map_y;
        cell.raw_square = wide->raw_square;
        if (cell.raw_square < 0 || cell.raw_square > 255) return 0;
        /* CLIKMENU.C F0366:287-290 permits entering an imaginary
         * fake wall while DUNGEON.C F0172 still presents it as a wall
         * to other squares. The camera occupies this square, so its
         * enclosing faces must not be drawn in front of the virtual eye.
         * Keep the original WideCell for aspect and ornament selection. */
        if (wide->depth == 0 && wide->lateral == 0 &&
            (cell.raw_square & 0xe5) == 0xc1) {
            cell.raw_square = 0x20;
        }
        /* F31 DUNVIEW.C:8468-8477 draws D4 objects only. Preserve
         * the wide floor/ceiling extension without projecting D4 pit,
         * stair or door geometry into the source horizon. The original
         * square remains available to object and interaction owners. */
        if (wide->depth == 4 && ((cell.raw_square >> 5) == 2 ||
            (cell.raw_square >> 5) == 3 || (cell.raw_square >> 5) == 4))
            cell.raw_square = 0x20;
        cell.square_type = cell.raw_square >> 5;
        cell.door_state = cell.square_type == 4 ? cell.raw_square & 7 : -1;
        cell.door_vertical = -1;
        if (cell.square_type == 4 && cell.door_state >= 1 && cell.door_state <= 3) {
            if (!read_vertical || (cell.door_vertical = read_vertical(
                    context, level, cell.map_x, cell.map_y)) < 0 ||
                cell.door_vertical > 1) return 0;
        }
        if (!csb_v22_scene_mesh_build_cell(&cell, direction, &cell_mesh)) return 0;
        if (wide->depth == 0 && (wide->lateral == -1 || wide->lateral == 1) &&
            (cell.square_type == 0 ||
             (cell.square_type == 6 && !(cell.raw_square & 4))))
            continue_wall_behind(&cell_mesh, wide->lateral);
        /* The party cannot pass a door that is more than a quarter closed. */
        if (wide->depth == 0 && (wide->lateral == -1 || wide->lateral == 1) &&
            cell.square_type == 4 && cell.door_state >= 2 && cell.door_state <= 4 &&
            ((cell.raw_square >> 3) & 1) == (direction & 1))
            wall_beside_door(&cell_mesh, wide->lateral);
        if (wide->depth == 0) continue_ceiling_behind(&cell_mesh);
        if (wide->ceiling_pit) open_ceiling(&cell_mesh, wide);
        for (int q = 0; q < cell_mesh.quad_count; ++q) {
            CSB_V22_MeshQuad quad = cell_mesh.quads[q];
            /* F31 DUNVIEW.C:8490-8522 draws geometry only through
             * D3. Keep the wide floor/ceiling extension at D4, but do
             * not draw distant wall faces that fill the source horizon. */
            if (wide->depth == 4 && quad.surface == CSB_V22_MESH_WALL) continue;
            if (quad.surface == CSB_V22_MESH_TELEPORTER_FIELD) continue;
            /* Stair timber uses the wood atlas directly. Only actual door
             * panels inherit the map's door set. */
            if (cell.square_type == 4 &&
                (quad.surface == CSB_V22_MESH_DOOR ||
                 quad.surface == CSB_V22_MESH_DOOR_DESTROYED)) {
                if (door_set < 0) {
                    if (!read_door_set || (door_set = read_door_set(
                            context, level, cell.map_x, cell.map_y)) < 0 ||
                        door_set > 3) return 0;
                }
                quad.door_set = door_set;
            }
            if (next.quad_count >= CSB_V22_WIDE_MAX_QUADS) return 0;
            quad.source_square = i;
            next.quads[next.quad_count++] = quad;
        }
    }
    *output = next;
    return 1;
}
