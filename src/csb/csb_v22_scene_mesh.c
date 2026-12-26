#include "csb_v22_scene_mesh.h"

#include <string.h>

static void add_quad(CSB_V22_SceneMesh *mesh, int square,
                     CSB_V22_MeshSurface surface,
                     const float normal[3], const float corners[4][3])
{
    static const float uv[4][2] = {
        {0.0f, 0.0f}, {1.0f, 0.0f},
        {1.0f, 1.0f}, {0.0f, 1.0f}
    };
    CSB_V22_MeshQuad *quad = &mesh->quads[mesh->quad_count++];
    int vertex;
    quad->source_square = square;
    quad->surface = surface;
    memcpy(quad->normal, normal, sizeof(quad->normal));
    for (vertex = 0; vertex < 4; ++vertex) {
        quad->vertices[vertex].x = corners[vertex][0];
        quad->vertices[vertex].y = corners[vertex][1];
        quad->vertices[vertex].z = corners[vertex][2];
        quad->vertices[vertex].u = uv[vertex][0];
        quad->vertices[vertex].v = uv[vertex][1];
    }
}

static void add_split_panel(CSB_V22_SceneMesh *mesh, int square,
                            int side_facing, float center_plane,
                            float first, float second, float u0, float u1)
{
    float a[4][3], b[4][3];
    float n_a[3] = {0, 0, 1};
    float n_b[3] = {0, 0, -1};
    int face;
    if (side_facing) {
        /* Along z, first is farther from the camera than second. */
        const float side_a[4][3] = {
            {center_plane, 0, first}, {center_plane, 0, second},
            {center_plane, 1, second}, {center_plane, 1, first}
        };
        const float side_b[4][3] = {
            {center_plane, 0, second}, {center_plane, 0, first},
            {center_plane, 1, first}, {center_plane, 1, second}
        };
        memcpy(a, side_a, sizeof(a));
        memcpy(b, side_b, sizeof(b));
        n_a[0] = -1; n_a[2] = 0;
        n_b[0] = 1; n_b[2] = 0;
    } else {
        const float front[4][3] = {
            {first, 0, center_plane}, {second, 0, center_plane},
            {second, 1, center_plane}, {first, 1, center_plane}
        };
        const float back[4][3] = {
            {second, 0, center_plane}, {first, 0, center_plane},
            {first, 1, center_plane}, {second, 1, center_plane}
        };
        memcpy(a, front, sizeof(a));
        memcpy(b, back, sizeof(b));
    }
    for (face = 0; face < 2; ++face) {
        CSB_V22_MeshQuad *quad;
        add_quad(mesh, square, CSB_V22_MESH_DOOR,
                 face ? n_b : n_a, face ? b : a);
        quad = &mesh->quads[mesh->quad_count - 1];
        quad->vertices[0].u = quad->vertices[3].u = u0;
        quad->vertices[1].u = quad->vertices[2].u = u1;
    }
}

int csb_v22_scene_mesh_build(const CSB_V22_SceneSnapshot *snapshot,
                              CSB_V22_SceneMesh *output)
{
    CSB_V22_SceneMesh next;
    int square;
    if (!snapshot || !output) return 0;
    memset(&next, 0, sizeof(next));
    for (square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        const CSB_V22_SnapshotCell *cell = &snapshot->cells[square];
        CSB_V22_SceneCell expected;
        int geometry_type = cell->square_type;
        float left = (float)cell->local.lateral - 0.5f;
        float right = left + 1.0f;
        float near_z = -(float)cell->local.depth + 0.5f;
        float far_z = near_z - 1.0f;
        if (!csb_v22_scene_cell_from_pc34_view_square(square, &expected) ||
            cell->local.depth != expected.depth ||
            cell->local.lateral != expected.lateral ||
            cell->raw_square < 0 || cell->raw_square > 255 ||
            cell->square_type != (cell->raw_square >> 5)) {
            return 0;
        }
        /* ReDMCSB DUNGEON.C F0172:2651-2670 resolves a fake wall to a
         * wall until MASK0x0004_FAKEWALL_OPEN is set, then a corridor. */
        if (geometry_type == 6) {
            geometry_type = (cell->raw_square & 4) ? 1 : 0;
        }
        /* ReDMCSB DUNGEON.C F0172:2683-2692 presents closed or invisible
         * F31 teleporters as ordinary corridors. */
        if (geometry_type == 5 && (cell->raw_square & 12) != 12)
            geometry_type = 1;
        if (geometry_type == 0) {
            const float front[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 1, near_z}, {left, 1, near_z}};
            const float back[4][3] = {{right, 0, far_z}, {left, 0, far_z},
                                      {left, 1, far_z}, {right, 1, far_z}};
            const float side_left[4][3] = {{left, 0, far_z}, {left, 0, near_z},
                                           {left, 1, near_z}, {left, 1, far_z}};
            const float side_right[4][3] = {{right, 0, near_z}, {right, 0, far_z},
                                            {right, 1, far_z}, {right, 1, near_z}};
            const float n_front[3] = {0, 0, 1};
            const float n_back[3] = {0, 0, -1};
            const float n_left[3] = {-1, 0, 0};
            const float n_right[3] = {1, 0, 0};
            add_quad(&next, square, CSB_V22_MESH_WALL, n_front, front);
            add_quad(&next, square, CSB_V22_MESH_WALL, n_back, back);
            add_quad(&next, square, CSB_V22_MESH_WALL, n_left, side_left);
            add_quad(&next, square, CSB_V22_MESH_WALL, n_right, side_right);
        } else if (geometry_type == 2 && !(cell->raw_square & 8)) {
            /* ReDMCSB DUNGEON.C F0172:2628-2646 presents a closed pit as
             * a corridor. Its raw square still remains type 2. */
            const float floor[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 0, far_z}, {left, 0, far_z}};
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float up[3] = {0, 1, 0};
            const float down[3] = {0, -1, 0};
            add_quad(&next, square, CSB_V22_MESH_FLOOR, up, floor);
            add_quad(&next, square, CSB_V22_MESH_CEILING, down, ceiling);
        } else if (geometry_type == 2 && (cell->raw_square & 8) &&
                   (cell->raw_square & 4)) {
            /* ReDMCSB DUNGEON.C F0172:2628-2634 keeps the pit open but
             * flags it invisible; DUNVIEW.C:7005-7013 selects its distinct
             * floor bitmap. The separate surface preserves that material
             * identity until the original image is admitted. */
            const float floor[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 0, far_z}, {left, 0, far_z}};
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float up[3] = {0, 1, 0};
            const float down[3] = {0, -1, 0};
            add_quad(&next, square, CSB_V22_MESH_PIT_INVISIBLE_FLOOR,
                     up, floor);
            add_quad(&next, square, CSB_V22_MESH_CEILING, down, ceiling);
        } else if (geometry_type == 2 && (cell->raw_square & 8) &&
                   !(cell->raw_square & 4)) {
            /* ReDMCSB DUNGEON.C F0172:2628-2634 keeps open visible pits;
             * DUNVIEW.C:7005-7013 draws their floor-hole bitmap. The
             * one-fifth-width rim and unit-depth shaft are V2.2 geometry. */
            float il = left + 0.2f, ir = right - 0.2f;
            float izn = near_z - 0.2f, izf = far_z + 0.2f;
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float rim[4][4][3] = {
                {{left, 0, near_z}, {right, 0, near_z},
                 {right, 0, izn}, {left, 0, izn}},
                {{left, 0, izf}, {right, 0, izf},
                 {right, 0, far_z}, {left, 0, far_z}},
                {{left, 0, izn}, {il, 0, izn},
                 {il, 0, izf}, {left, 0, izf}},
                {{ir, 0, izn}, {right, 0, izn},
                 {right, 0, izf}, {ir, 0, izf}}
            };
            const float shaft[4][4][3] = {
                {{il, 0, izn}, {ir, 0, izn},
                 {ir, -1, izn}, {il, -1, izn}},
                {{ir, 0, izf}, {il, 0, izf},
                 {il, -1, izf}, {ir, -1, izf}},
                {{il, 0, izf}, {il, 0, izn},
                 {il, -1, izn}, {il, -1, izf}},
                {{ir, 0, izn}, {ir, 0, izf},
                 {ir, -1, izf}, {ir, -1, izn}}
            };
            const float n_shaft[4][3] = {
                {0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}
            };
            const float up[3] = {0, 1, 0};
            const float down[3] = {0, -1, 0};
            int side;
            add_quad(&next, square, CSB_V22_MESH_CEILING, down, ceiling);
            for (side = 0; side < 4; ++side) {
                add_quad(&next, square, CSB_V22_MESH_PIT_RIM, up,
                         rim[side]);
                add_quad(&next, square, CSB_V22_MESH_PIT_SHAFT,
                         n_shaft[side], shaft[side]);
            }
        } else if (geometry_type == 1 || geometry_type == 5 ||
                   (geometry_type == 4 &&
                    (cell->door_state == 0 || cell->door_state == 4 ||
                     cell->door_state == 5 ||
                     (cell->door_state >= 1 && cell->door_state <= 3 &&
                      (cell->door_vertical == 0 ||
                       cell->door_vertical == 1))))) {
            const float floor[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 0, far_z}, {left, 0, far_z}};
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float n_floor[3] = {0, 1, 0};
            const float n_ceiling[3] = {0, -1, 0};
            add_quad(&next, square, CSB_V22_MESH_FLOOR, n_floor, floor);
            add_quad(&next, square, CSB_V22_MESH_CEILING, n_ceiling, ceiling);
            if (geometry_type == 5) {
                /* ReDMCSB DUNVIEW.C F0113:4455-4461 selects the field
                 * image. A centered double-sided plane is V2.2 geometry. */
                float center = (near_z + far_z) * 0.5f;
                const float front[4][3] = {
                    {left, 0, center}, {right, 0, center},
                    {right, 1, center}, {left, 1, center}
                };
                const float back[4][3] = {
                    {right, 0, center}, {left, 0, center},
                    {left, 1, center}, {right, 1, center}
                };
                const float n_front[3] = {0, 0, 1};
                const float n_back[3] = {0, 0, -1};
                add_quad(&next, square, CSB_V22_MESH_TELEPORTER_FIELD,
                         n_front, front);
                add_quad(&next, square, CSB_V22_MESH_TELEPORTER_FIELD,
                         n_back, back);
            }
            /* ReDMCSB DUNVIEW.C F0111:4247-4249 skips state 0 entirely;
             * DUNGEON.C F0172:2698-2715 still classifies its square as a
             * door, with traversable floor and ceiling in the 3D view. */
            if (geometry_type == 4 && cell->door_state > 0) {
                int side_facing = ((cell->raw_square >> 3) & 1) ==
                    (snapshot->party_direction & 1);
                if (cell->door_state < 4 && cell->door_vertical == 0) {
                    /* ReDMCSB DUNVIEW.C F0111:4307-4336 uses two lateral
                     * zones for split doors. Each half slides by a quarter
                     * of its span per state in this V2.2 interpretation. */
                    float shift = (float)(4 - cell->door_state) * 0.125f;
                    if (side_facing) {
                        float center_x = (left + right) * 0.5f;
                        float center_z = (near_z + far_z) * 0.5f;
                        add_split_panel(&next, square, 1, center_x,
                                        far_z - shift, center_z - shift,
                                        0.0f, 0.5f);
                        add_split_panel(&next, square, 1, center_x,
                                        center_z + shift, near_z + shift,
                                        0.5f, 1.0f);
                    } else {
                        float center_x = (left + right) * 0.5f;
                        float center_z = (near_z + far_z) * 0.5f;
                        add_split_panel(&next, square, 0, center_z,
                                        left - shift, center_x - shift,
                                        0.0f, 0.5f);
                        add_split_panel(&next, square, 0, center_z,
                                        center_x + shift, right + shift,
                                        0.5f, 1.0f);
                    }
                } else {
                /* F31 F0111:4307-4336 shifts the vertical door zone by
                 * state. Quarter-height motion is a V2.2 interpretation;
                 * retain the lower bitmap portion when clipping at y=1. */
                float bottom = cell->door_state >= 4 ? 0.0f :
                    (float)(4 - cell->door_state) * 0.25f;
                float top_uv = 1.0f - bottom;
                /* ReDMCSB DUNVIEW.C F0111 draws state 4 as the closed
                 * panel. F0172 classifies the door as side-facing when
                 * the square's orientation bit equals direction parity. */
                if (side_facing) {
                    float center = (left + right) * 0.5f;
                    const float side_a[4][3] = {
                        {center, bottom, far_z}, {center, bottom, near_z},
                        {center, 1, near_z}, {center, 1, far_z}
                    };
                    const float side_b[4][3] = {
                        {center, bottom, near_z}, {center, bottom, far_z},
                        {center, 1, far_z}, {center, 1, near_z}
                    };
                    const float n_a[3] = {-1, 0, 0};
                    const float n_b[3] = {1, 0, 0};
                    add_quad(&next, square, CSB_V22_MESH_DOOR, n_a, side_a);
                    if (cell->door_state == 5)
                        next.quads[next.quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next.quads[next.quad_count - 1].vertices[2].v = top_uv;
                    next.quads[next.quad_count - 1].vertices[3].v = top_uv;
                    add_quad(&next, square, CSB_V22_MESH_DOOR, n_b, side_b);
                    if (cell->door_state == 5)
                        next.quads[next.quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next.quads[next.quad_count - 1].vertices[2].v = top_uv;
                    next.quads[next.quad_count - 1].vertices[3].v = top_uv;
                } else {
                    float center = (near_z + far_z) * 0.5f;
                    const float front[4][3] = {
                        {left, bottom, center}, {right, bottom, center},
                        {right, 1, center}, {left, 1, center}
                    };
                    const float back[4][3] = {
                        {right, bottom, center}, {left, bottom, center},
                        {left, 1, center}, {right, 1, center}
                    };
                    const float n_front[3] = {0, 0, 1};
                    const float n_back[3] = {0, 0, -1};
                    add_quad(&next, square, CSB_V22_MESH_DOOR, n_front, front);
                    if (cell->door_state == 5)
                        next.quads[next.quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next.quads[next.quad_count - 1].vertices[2].v = top_uv;
                    next.quads[next.quad_count - 1].vertices[3].v = top_uv;
                    add_quad(&next, square, CSB_V22_MESH_DOOR, n_back, back);
                    if (cell->door_state == 5)
                        next.quads[next.quad_count - 1].surface =
                            CSB_V22_MESH_DOOR_DESTROYED;
                    next.quads[next.quad_count - 1].vertices[2].v = top_uv;
                    next.quads[next.quad_count - 1].vertices[3].v = top_uv;
                }
                }
            }
        } else if (geometry_type == 3) {
            /* ReDMCSB DUNGEON.C F0172:2693-2696 chooses side or front
             * stairs from the orientation bit and reads the up bit (0x04).
             * The four treads and their slope are V2.2 geometry. */
            int step;
            int side = ((cell->raw_square >> 3) & 1) ==
                (snapshot->party_direction & 1);
            float previous = 0.0f;
            float sign = (cell->raw_square & 4) ? 1.0f : -1.0f;
            for (step = 0; step < 4; ++step) {
                float z0 = near_z - (float)step * 0.25f;
                float z1 = z0 - 0.25f;
                float height = sign * (float)(step + 1) * 0.25f;
                if (side) {
                    float x0 = left + (float)step * 0.25f;
                    float x1 = x0 + 0.25f;
                    const float tread[4][3] = {
                        {x0, height, near_z}, {x1, height, near_z},
                        {x1, height, far_z}, {x0, height, far_z}
                    };
                    const float n_tread[3] = {0, 1, 0};
                    add_quad(&next, square, CSB_V22_MESH_STAIR_TREAD,
                             n_tread, tread);
                    if (sign > 0) {
                        const float riser[4][3] = {
                            {x0, previous, far_z}, {x0, previous, near_z},
                            {x0, height, near_z}, {x0, height, far_z}
                        };
                        const float n_riser[3] = {-1, 0, 0};
                        add_quad(&next, square, CSB_V22_MESH_STAIR_RISER,
                                 n_riser, riser);
                    } else {
                        const float riser[4][3] = {
                            {x0, height, near_z}, {x0, height, far_z},
                            {x0, previous, far_z}, {x0, previous, near_z}
                        };
                        const float n_riser[3] = {1, 0, 0};
                        add_quad(&next, square, CSB_V22_MESH_STAIR_RISER,
                                 n_riser, riser);
                    }
                    previous = height;
                    continue;
                }
                const float tread[4][3] = {
                    {left, height, z0}, {right, height, z0},
                    {right, height, z1}, {left, height, z1}
                };
                const float n_tread[3] = {0, 1, 0};
                add_quad(&next, square, CSB_V22_MESH_STAIR_TREAD,
                         n_tread, tread);
                if (sign > 0) {
                    const float riser[4][3] = {
                        {left, previous, z0}, {right, previous, z0},
                        {right, height, z0}, {left, height, z0}
                    };
                    const float n_riser[3] = {0, 0, 1};
                    add_quad(&next, square, CSB_V22_MESH_STAIR_RISER,
                             n_riser, riser);
                } else {
                    const float riser[4][3] = {
                        {right, height, z0}, {left, height, z0},
                        {left, previous, z0}, {right, previous, z0}
                    };
                    const float n_riser[3] = {0, 0, -1};
                    add_quad(&next, square, CSB_V22_MESH_STAIR_RISER,
                             n_riser, riser);
                }
                previous = height;
            }
            /* ReDMCSB DUNVIEW.C F0098:2962-3017 draws the ceiling
             * before stair bitmaps. Keep a downward-facing ceiling in
             * stair cells as well as the interpreted stepped geometry. */
            {
                const float ceiling[4][3] = {
                    {left, 1, far_z}, {right, 1, far_z},
                    {right, 1, near_z}, {left, 1, near_z}
                };
                const float down[3] = {0, -1, 0};
                add_quad(&next, square, CSB_V22_MESH_CEILING, down, ceiling);
            }
        } else {
            return 0;
        }
    }
    *output = next;
    return 1;
}
