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
        if (cell->square_type == 0) {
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
        } else if (cell->square_type == 1) {
            const float floor[4][3] = {{left, 0, near_z}, {right, 0, near_z},
                                       {right, 0, far_z}, {left, 0, far_z}};
            const float ceiling[4][3] = {{left, 1, far_z}, {right, 1, far_z},
                                         {right, 1, near_z}, {left, 1, near_z}};
            const float n_floor[3] = {0, 1, 0};
            const float n_ceiling[3] = {0, -1, 0};
            add_quad(&next, square, CSB_V22_MESH_FLOOR, n_floor, floor);
            add_quad(&next, square, CSB_V22_MESH_CEILING, n_ceiling, ceiling);
        } else {
            return 0;
        }
    }
    *output = next;
    return 1;
}
