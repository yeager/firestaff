#include "csb_v22_scene_mesh.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void check_winding(const CSB_V22_SceneMesh *mesh)
{
    int q;
    for (q = 0; q < mesh->quad_count; ++q) {
        const CSB_V22_MeshQuad *quad = &mesh->quads[q];
        const CSB_V22_MeshVertex *a = &quad->vertices[0];
        const CSB_V22_MeshVertex *b = &quad->vertices[1];
        const CSB_V22_MeshVertex *c = &quad->vertices[2];
        float ab[3] = {b->x - a->x, b->y - a->y, b->z - a->z};
        float ac[3] = {c->x - a->x, c->y - a->y, c->z - a->z};
        float cross[3] = {ab[1] * ac[2] - ab[2] * ac[1],
                          ab[2] * ac[0] - ab[0] * ac[2],
                          ab[0] * ac[1] - ab[1] * ac[0]};
        int axis;
        for (axis = 0; axis < 3; ++axis) {
            if (quad->normal[axis] == 0.0f) {
                assert(cross[axis] == 0.0f);
            } else {
                assert(cross[axis] * quad->normal[axis] > 0.0f);
            }
        }
    }
}

int main(void)
{
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    CSB_V22_SceneMesh before;
    int square;
    memset(&snapshot, 0, sizeof(snapshot));
    for (square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        assert(csb_v22_scene_cell_from_pc34_view_square(
            square, &snapshot.cells[square].local));
        snapshot.cells[square].square_type = 1;
        snapshot.cells[square].raw_square = 1 << 5;
    }
    snapshot.cells[14].square_type = 0;
    snapshot.cells[14].raw_square = 0;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 40);
    check_winding(&mesh);
    assert(mesh.quads[28].source_square == 14);
    assert(mesh.quads[28].vertices[0].x == -2.5f);
    assert(mesh.quads[28].vertices[0].z == -2.5f);
    before = mesh;
    snapshot.cells[14].square_type = 4;
    snapshot.cells[14].raw_square = (4 << 5) | 4;
    snapshot.cells[14].door_state = 4;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 44);
    assert(mesh.quads[30].surface == CSB_V22_MESH_DOOR);
    assert(mesh.quads[30].normal[0] == -1.0f);
    assert(mesh.quads[30].vertices[0].x < mesh.quads[31].vertices[1].x);
    assert(!mesh.quads[30].door_shadow_skip);
    assert(mesh.quads[31].door_shadow_skip);
    assert(csb_v22_scene_mesh_source_quad_count(&mesh) == 40);
    for (square = 40; square < 44; ++square) {
        assert(mesh.quads[square].surface == CSB_V22_MESH_DOOR);
        assert(mesh.quads[square].source_square == 14);
        assert(mesh.quads[square].door_shadow_skip == 2);
    }
    check_winding(&mesh);
    snapshot.cells[14].raw_square |= 8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quads[30].normal[2] == 1.0f);
    check_winding(&mesh);
    snapshot.cells[14].door_state = 5;
    snapshot.cells[14].raw_square = (4 << 5) | 8 | 5;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 44);
    assert(mesh.quads[30].surface == CSB_V22_MESH_DOOR_DESTROYED);
    assert(mesh.quads[31].surface == CSB_V22_MESH_DOOR_DESTROYED);
    assert(mesh.quads[30].vertices[0].y == 0.0f);
    /* A destroyed mask must cut the same world-space holes on both faces. */
    for (int i = 0; i < 4; ++i) {
        static const int opposite[4] = {1, 0, 3, 2};
        assert(mesh.quads[30].vertices[i].u ==
               mesh.quads[31].vertices[opposite[i]].u);
        assert(mesh.quads[30].vertices[i].v ==
               mesh.quads[31].vertices[opposite[i]].v);
    }
    check_winding(&mesh);
    snapshot.cells[14].raw_square &= ~8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quads[30].normal[0] == -1.0f);
    assert(mesh.quads[30].surface == CSB_V22_MESH_DOOR_DESTROYED);
    for (int i = 0; i < 4; ++i) {
        static const int opposite[4] = {1, 0, 3, 2};
        assert(mesh.quads[30].vertices[i].u ==
               mesh.quads[31].vertices[opposite[i]].u);
        assert(mesh.quads[30].vertices[i].v ==
               mesh.quads[31].vertices[opposite[i]].v);
    }
    check_winding(&mesh);
    snapshot.cells[14].door_state = 0;
    snapshot.cells[14].raw_square = (4 << 5) | 8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 38);
    assert(mesh.quads[28].surface == CSB_V22_MESH_FLOOR);
    assert(mesh.quads[29].surface == CSB_V22_MESH_CEILING);
    check_winding(&mesh);
    before = mesh;
    snapshot.cells[14].door_state = 3;
    snapshot.cells[14].raw_square = (4 << 5) | 8 | 3;
    snapshot.cells[14].door_vertical = -1;
    assert(!csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(memcmp(&mesh, &before, sizeof(mesh)) == 0);
    snapshot.cells[14].door_vertical = 1;
    {
        int state;
        for (state = 1; state <= 3; ++state) {
            snapshot.cells[14].door_state = state;
            snapshot.cells[14].raw_square = (4 << 5) | 8 | state;
            assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
            assert(mesh.quad_count == 44);
            assert(mesh.quads[30].vertices[0].y ==
                   (float)(4 - state) * 0.25f);
            assert(mesh.quads[30].vertices[2].v ==
                   (float)state * 0.25f);
            check_winding(&mesh);
        }
    }
    snapshot.cells[14].raw_square &= ~8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quads[30].normal[0] == -1.0f);
    check_winding(&mesh);
    snapshot.cells[14].door_vertical = 0;
    {
        int state;
        for (state = 1; state <= 3; ++state) {
            snapshot.cells[14].door_state = state;
            snapshot.cells[14].raw_square = (4 << 5) | 8 | state;
            assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
            assert(mesh.quad_count == 50);
            assert(mesh.quads[30].vertices[1].x <
                   mesh.quads[32].vertices[0].x);
            assert(mesh.quads[30].vertices[1].u == 0.5f);
            assert(mesh.quads[32].vertices[0].u == 0.5f);
            assert(mesh.quads[31].vertices[0].u == 0.5f);
            assert(mesh.quads[31].vertices[1].u == 1.0f);
            assert(mesh.quads[33].vertices[0].u == 0.0f);
            assert(mesh.quads[33].vertices[1].u == 0.5f);
            check_winding(&mesh);
        }
    }
    snapshot.cells[14].raw_square &= ~8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 50);
    assert(mesh.quads[30].normal[0] == -1.0f);
    assert(mesh.quads[31].vertices[0].u == 0.5f);
    assert(mesh.quads[31].vertices[1].u == 1.0f);
    assert(mesh.quads[33].vertices[0].u == 0.0f);
    assert(mesh.quads[33].vertices[1].u == 0.5f);
    check_winding(&mesh);
    snapshot.cells[14].square_type = 6;
    snapshot.cells[14].raw_square = 6 << 5;
    snapshot.cells[14].door_state = -1;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 40);
    assert(mesh.quads[28].surface == CSB_V22_MESH_WALL);
    snapshot.cells[14].raw_square |= 4;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 38);
    assert(mesh.quads[28].surface == CSB_V22_MESH_FLOOR);
    snapshot.cells[14].square_type = 2;
    snapshot.cells[14].raw_square = 2 << 5;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 38);
    snapshot.cells[14].raw_square |= 8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 45);
    assert(mesh.quads[29].surface == CSB_V22_MESH_PIT_RIM);
    assert(mesh.quads[30].surface == CSB_V22_MESH_PIT_SHAFT);
    /* All rim vertices retain the intact tile's floor UVs. */
    for (int side = 0; side < 4; ++side) {
        const CSB_V22_MeshQuad *rim = &mesh.quads[29 + side * 2];
        const CSB_V22_MeshQuad *wall = &mesh.quads[30 + side * 2];
        float left = (float)snapshot.cells[14].local.lateral - 0.5f;
        float near_z = -(float)snapshot.cells[14].local.depth + 0.5f;
        assert(rim->surface == CSB_V22_MESH_PIT_RIM);
        assert(wall->surface == CSB_V22_MESH_PIT_SHAFT);
        assert(wall->vertices[0].u == CSB_V22_PIT_INSET &&
               wall->vertices[3].u == CSB_V22_PIT_INSET);
        assert(wall->vertices[1].u == 1.0f - CSB_V22_PIT_INSET &&
               wall->vertices[2].u == 1.0f - CSB_V22_PIT_INSET);
        assert(wall->vertices[0].v == 0.0f && wall->vertices[1].v == 0.0f);
        assert(wall->vertices[2].v == 1.0f && wall->vertices[3].v == 1.0f);
        for (int vertex = 0; vertex < 4; ++vertex) {
            assert(fabsf(rim->vertices[vertex].u -
                         (rim->vertices[vertex].x - left)) < 0.0001f);
            assert(fabsf(rim->vertices[vertex].v -
                         (near_z - rim->vertices[vertex].z)) < 0.0001f);
        }
    }
    check_winding(&mesh);
    snapshot.cells[14].raw_square |= 4;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 38);
    assert(mesh.quads[28].surface == CSB_V22_MESH_PIT_INVISIBLE_FLOOR);
    check_winding(&mesh);
    snapshot.cells[14].square_type = 5;
    snapshot.cells[14].raw_square = 5 << 5;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 38);
    snapshot.cells[14].raw_square |= 8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 38);
    snapshot.cells[14].raw_square &= ~8;
    snapshot.cells[14].raw_square |= 4;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 38);
    snapshot.cells[14].raw_square |= 8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 40);
    assert(mesh.quads[30].surface == CSB_V22_MESH_TELEPORTER_FIELD);
    assert(mesh.quads[31].normal[2] == -1.0f);
    check_winding(&mesh);
    snapshot.cells[14].square_type = 3;
    snapshot.cells[14].raw_square = (3 << 5) | 8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 45);
    assert(mesh.quads[28].surface == CSB_V22_MESH_STAIR_TREAD);
    assert(mesh.quads[28].vertices[0].y == -0.25f);
    assert(mesh.quads[34].vertices[0].y == -1.0f);
    assert(mesh.quads[36].surface == CSB_V22_MESH_CEILING);
    assert(mesh.quads[36].source_square == 14);
    assert(mesh.quads[36].normal[1] == -1.0f);
    assert(mesh.quads[36].vertices[0].y == 1.0f);
    check_winding(&mesh);
    snapshot.cells[14].raw_square |= 4;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quads[34].vertices[0].y == 1.0f);
    check_winding(&mesh);
    before = mesh;
    snapshot.cells[14].raw_square &= ~8;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quad_count == 45);
    assert(mesh.quads[28].surface == CSB_V22_MESH_STAIR_TREAD);
    assert(mesh.quads[29].surface == CSB_V22_MESH_STAIR_RISER);
    assert(mesh.quads[28].vertices[0].x == -2.5f);
    assert(mesh.quads[29].normal[0] == -1.0f);
    check_winding(&mesh);
    snapshot.cells[14].raw_square &= ~4;
    assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
    assert(mesh.quads[29].normal[0] == 1.0f);
    assert(mesh.quads[34].vertices[0].y == -1.0f);
    check_winding(&mesh);
    /* Each tread samples its own part of the floor tile in either view. */
    for (int direction = 0; direction < 4; ++direction) {
        for (int bits = 0; bits < 4; ++bits) {
            float left = (float)snapshot.cells[14].local.lateral - 0.5f;
            float near_z = -(float)snapshot.cells[14].local.depth + 0.5f;
            snapshot.party_direction = direction;
            snapshot.cells[14].raw_square = (3 << 5) |
                ((bits & 1) ? 8 : 0) | ((bits & 2) ? 4 : 0);
            assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
            for (int step = 0; step < 4; ++step) {
                const CSB_V22_MeshQuad *tread = &mesh.quads[28 + step * 2];
                assert(tread->surface == CSB_V22_MESH_STAIR_TREAD);
                for (int vertex = 0; vertex < 4; ++vertex) {
                    const CSB_V22_MeshVertex *v = &tread->vertices[vertex];
                    assert(fabsf(v->u - (v->x - left)) < 0.0001f);
                    assert(fabsf(v->v - (near_z - v->z)) < 0.0001f);
                    /* Each riser samples its height within one wall tile. */
                    const CSB_V22_MeshQuad *riser = &mesh.quads[29 + step * 2];
                    float expected_v = (bits & 2) ? riser->vertices[vertex].y
                        : 1.0f + riser->vertices[vertex].y;
                    assert(riser->surface == CSB_V22_MESH_STAIR_RISER);
                    assert(fabsf(riser->vertices[vertex].v - expected_v) < 0.0001f);
                }
            }
        }
    }
    /* D0C exposes the landing, near rails or the unchanged side floor. */
    snapshot.cells[0].square_type = 3;
    for (int dir = 0; dir < 4; ++dir) {
        snapshot.party_direction = dir;
        for (int bits = 0; bits < 4; ++bits) {
            int landing = (bits & 1) && ((bits >> 1) != (dir & 1));
            int down = !(bits & 1) && ((bits >> 1) != (dir & 1));
            int floors = 0, ceilings = 0, steps = 0, risers = 0, rails = 0;
            snapshot.cells[0].raw_square = 0x60 | (bits << 2);
            assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
            check_winding(&mesh);
            for (int q = 0; q < mesh.quad_count; ++q) {
                const CSB_V22_MeshQuad *quad = &mesh.quads[q];
                if (quad->source_square != 0) continue;
                floors += quad->surface == CSB_V22_MESH_FLOOR;
                ceilings += quad->surface == CSB_V22_MESH_CEILING;
                steps += quad->surface == CSB_V22_MESH_STAIR_TREAD;
                risers += quad->surface == CSB_V22_MESH_STAIR_RISER;
                rails += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
            }
            assert(floors == 1 && ceilings == 1);
            assert(steps == (landing ? 6 : 0) && risers == steps);
            assert(rails == (down ? 24 : 0));
        }
    }
    /* The carved dungeon has a level and a sloping beam on each side. The
     * sloping one climbs or drops behind the party, and nothing else of the
     * flight is in the picture. */
    for (int dir = 0; dir < 4; ++dir) {
        snapshot.party_direction = dir;
        for (int up = 0; up < 2; ++up) {
            int rails = 0, steps = 0, floors = 0;
            float level = 0, behind = 0, near_z = -9;
            snapshot.cells[0].raw_square = 0x60 | ((dir & 1) ? 0 : 8) |
                (up ? 4 : 0) | CSB_V22_CARVED_STAIR;
            assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
            check_winding(&mesh);
            for (int q = 0; q < mesh.quad_count; ++q) {
                const CSB_V22_MeshQuad *quad = &mesh.quads[q];
                if (quad->source_square != 0) continue;
                floors += quad->surface == CSB_V22_MESH_FLOOR;
                steps += quad->surface == CSB_V22_MESH_STAIR_TREAD ||
                    quad->surface == CSB_V22_MESH_STAIR_RISER;
                if (quad->surface != CSB_V22_MESH_STAIR_TIMBER) continue;
                rails++;
                for (int v = 0; v < 4; ++v) {
                    const CSB_V22_MeshVertex *p = &quad->vertices[v];
                    if (p->z < -0.3f && p->y > level) level = p->y;
                    if (p->z > near_z) { near_z = p->z; behind = p->y; }
                }
            }
            assert(rails == 24 && steps == 0 && floors == 1);
            assert(near_z > 0.9f && level > 0.4f && level < 0.5f);
            assert(up ? behind > level + 0.5f : behind < level - 0.5f);
        }
    }
    /* F0125/F0126 mirror G125 at the near side edges. */
    {
        snapshot.party_direction = 1;
        for (int side = 1; side <= 2; ++side) {
            snapshot.cells[side].square_type = 3;
            snapshot.cells[side].raw_square = 0x68;
        }
        for (int up = 0; up <= 1; ++up) {
            for (int side = 1; side <= 2; ++side)
                snapshot.cells[side].raw_square = 0x68 | (up ? 4 : 0);
            assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
            check_winding(&mesh);
            for (int side = 1; side <= 2; ++side) {
                int floor = 0, ceiling = 0, timber = 0, steps = 0;
                for (int q = 0; q < mesh.quad_count; ++q) {
                    const CSB_V22_MeshQuad *quad = &mesh.quads[q];
                    if (quad->source_square != side) continue;
                    floor += quad->surface == CSB_V22_MESH_FLOOR;
                    ceiling += quad->surface == CSB_V22_MESH_CEILING;
                    timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
                    steps += quad->surface == CSB_V22_MESH_STAIR_TREAD;
                }
                assert(floor == 1 && ceiling == 1 && timber == 6 && steps == 0);
            }
        }
        snapshot.cells[1].square_type = snapshot.cells[2].square_type = 1;
        snapshot.cells[1].raw_square = snapshot.cells[2].raw_square = 0x20;
    }
    /* F31 C809/G113 fits six front D1C risers and two wall rails. */
    {
        int stair = -1, farther = -1, distant = -1;
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
            snapshot.cells[i].square_type = 1;
            snapshot.cells[i].raw_square = 0x20;
            if (snapshot.cells[i].local.lateral == 0) {
                if (snapshot.cells[i].local.depth == 1) stair = i;
                if (snapshot.cells[i].local.depth == 2) farther = i;
                if (snapshot.cells[i].local.depth == 3) distant = i;
            }
        }
        assert(stair >= 0 && farther >= 0 && distant >= 0);
        snapshot.party_direction = 2;
        snapshot.cells[stair].square_type = 3;
        snapshot.cells[stair].raw_square = 0x6c;
        snapshot.cells[farther].square_type = 3;
        snapshot.cells[farther].raw_square = 0x6c;
        snapshot.cells[distant].square_type = 3;
        snapshot.cells[distant].raw_square = 0x6c;
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        int treads = 0, risers = 0, rails = 0, ceilings = 0;
        int far_steps[2] = {0}, far_risers[2] = {0}, far_rails[2] = {0};
        for (int q = 0; q < mesh.quad_count; ++q) {
            const CSB_V22_MeshQuad *quad = &mesh.quads[q];
            if (quad->source_square == farther || quad->source_square == distant) {
                int view = quad->source_square == distant;
                far_steps[view] += quad->surface == CSB_V22_MESH_STAIR_TREAD;
                far_risers[view] += quad->surface == CSB_V22_MESH_STAIR_RISER;
                far_rails[view] += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
            }
            if (quad->source_square != stair) continue;
            treads += quad->surface == CSB_V22_MESH_STAIR_TREAD;
            risers += quad->surface == CSB_V22_MESH_STAIR_RISER;
            ceilings += quad->surface == CSB_V22_MESH_CEILING;
            if (quad->surface == CSB_V22_MESH_STAIR_TIMBER) {
                ++rails;
                assert(quad->door_shadow_skip == 2);
            }
            for (int v = 0; v < 4; ++v) {
                assert(quad->vertices[v].u >= 0 && quad->vertices[v].u <= 1);
                assert(quad->vertices[v].v >= 0 && quad->vertices[v].v <= 1);
                if (quad->surface == CSB_V22_MESH_CEILING)
                    assert(quad->vertices[v].x <= -0.4f ||
                           quad->vertices[v].x >= 0.4f);
            }
        }
        assert(treads == 7 && risers == 7 && rails == 12 && ceilings == 2);
        for (int view = 0; view < 2; ++view)
            assert(far_steps[view] == 7 && far_risers[view] == 6 && far_rails[view] == 12);
    }
    /* F31 C822/G120 is a painted front D1C down stair with timber rails.
     * Only that view gets the projection fit; other stair views stay intact. */
    {
        int stair = -1;
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
            snapshot.cells[i].square_type = 1;
            snapshot.cells[i].raw_square = 0x20;
            if (snapshot.cells[i].local.depth == 1 &&
                snapshot.cells[i].local.lateral == 0) stair = i;
        }
        assert(stair >= 0);
        snapshot.party_direction = 2;
        snapshot.cells[stair].square_type = 3;
        snapshot.cells[stair].raw_square = 0x68;
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        int treads = 0, risers = 0, timber = 0, ceilings = 0;
        for (int q = 0; q < mesh.quad_count; ++q) {
            const CSB_V22_MeshQuad *quad = &mesh.quads[q];
            if (quad->source_square != stair) continue;
            treads += quad->surface == CSB_V22_MESH_STAIR_TREAD;
            risers += quad->surface == CSB_V22_MESH_STAIR_RISER;
            ceilings += quad->surface == CSB_V22_MESH_CEILING;
            if (quad->surface == CSB_V22_MESH_STAIR_TIMBER) {
                ++timber;
                assert(quad->door_shadow_skip == 2);
            }
            for (int v = 0; v < 4; ++v) {
                assert(quad->vertices[v].u >= 0 && quad->vertices[v].u <= 1);
                assert(quad->vertices[v].v >= 0 && quad->vertices[v].v <= 1);
            }
        }
        assert(treads == 7 && risers == 6 && timber == 24 && ceilings == 1);
        /* G118 supplies the D2C view. Both detailed cells can coexist. */
        int farther = -1;
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i)
            if (snapshot.cells[i].local.depth == 2 &&
                snapshot.cells[i].local.lateral == 0) farther = i;
        assert(farther >= 0);
        snapshot.cells[farther].square_type = 3;
        snapshot.cells[farther].raw_square = 0x68;
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        treads = risers = timber = ceilings = 0;
        for (int q = 0; q < mesh.quad_count; ++q) {
            const CSB_V22_MeshQuad *quad = &mesh.quads[q];
            if (quad->source_square != farther) continue;
            treads += quad->surface == CSB_V22_MESH_STAIR_TREAD;
            risers += quad->surface == CSB_V22_MESH_STAIR_RISER;
            timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
            ceilings += quad->surface == CSB_V22_MESH_CEILING;
            for (int v = 0; v < 4; ++v) {
                assert(quad->vertices[v].u >= 0 && quad->vertices[v].u <= 1);
                assert(quad->vertices[v].v >= 0 && quad->vertices[v].v <= 1);
            }
        }
        assert(treads == 7 && risers == 6 && timber == 24 && ceilings == 1);
        /* G116 supplies D3C. All three fitted cells may coexist. */
        int distant = -1;
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i)
            if (snapshot.cells[i].local.depth == 3 &&
                snapshot.cells[i].local.lateral == 0) distant = i;
        assert(distant >= 0);
        snapshot.cells[distant].square_type = 3;
        snapshot.cells[distant].raw_square = 0x68;
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        treads = risers = timber = ceilings = 0;
        for (int q = 0; q < mesh.quad_count; ++q) {
            const CSB_V22_MeshQuad *quad = &mesh.quads[q];
            if (quad->source_square != distant) continue;
            treads += quad->surface == CSB_V22_MESH_STAIR_TREAD;
            risers += quad->surface == CSB_V22_MESH_STAIR_RISER;
            timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
            ceilings += quad->surface == CSB_V22_MESH_CEILING;
            for (int v = 0; v < 4; ++v) {
                assert(quad->vertices[v].u >= 0 && quad->vertices[v].u <= 1);
                assert(quad->vertices[v].v >= 0 && quad->vertices[v].v <= 1);
            }
        }
        assert(treads == 7 && risers == 6 && timber == 24 && ceilings == 1);
        snapshot.party_direction = 1; /* side-facing */
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        int side_steps = 0, side_timber = 0;
        for (int q = 0; q < mesh.quad_count; ++q) {
            const CSB_V22_MeshQuad *quad = &mesh.quads[q];
            if (quad->source_square != stair) continue;
            side_steps += quad->surface == CSB_V22_MESH_STAIR_TREAD;
            side_timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
        }
        assert(side_steps == 4 && side_timber == 0);
    }
    /* F31 G124 is the D1 side-down rail, mirrored for D1R. */
    {
        int sides[2] = {-1, -1};
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
            snapshot.cells[i].square_type = 1;
            snapshot.cells[i].raw_square = 0x20;
            if (snapshot.cells[i].local.depth == 1) {
                if (snapshot.cells[i].local.lateral == -1) sides[0] = i;
                if (snapshot.cells[i].local.lateral == 1) sides[1] = i;
            }
        }
        snapshot.party_direction = 2;
        assert(sides[0] >= 0 && sides[1] >= 0);
        for (int side = 0; side < 2; ++side) {
            snapshot.cells[sides[side]].square_type = 3;
            snapshot.cells[sides[side]].raw_square = 0x60;
        }
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        for (int side = 0; side < 2; ++side) {
            int floor = 0, timber = 0, ceiling = 0, treads = 0;
            for (int q = 0; q < mesh.quad_count; ++q) {
                const CSB_V22_MeshQuad *quad = &mesh.quads[q];
                if (quad->source_square != sides[side]) continue;
                floor += quad->surface == CSB_V22_MESH_FLOOR;
                timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
                ceiling += quad->surface == CSB_V22_MESH_CEILING;
                treads += quad->surface == CSB_V22_MESH_STAIR_TREAD;
            }
            assert(floor == 1 && timber == 6 && ceiling == 1 && treads == 0);
        }
        snapshot.cells[sides[0]].raw_square = 0x64; /* G123 side up */
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        int up_stone = 0, up_timber = 0, up_floor = 0;
        for (int q = 0; q < mesh.quad_count; ++q) {
            if (mesh.quads[q].source_square != sides[0]) continue;
            up_stone += mesh.quads[q].surface == CSB_V22_MESH_STAIR_RISER;
            up_timber += mesh.quads[q].surface == CSB_V22_MESH_STAIR_TIMBER;
            up_floor += mesh.quads[q].surface == CSB_V22_MESH_FLOOR;
        }
        assert(up_stone == 6 && up_timber == 6 && up_floor == 1);
        /* G122 is shared by the D2 side-up and side-down source views. */
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
            snapshot.cells[i].square_type = 1;
            snapshot.cells[i].raw_square = 0x20;
            if (snapshot.cells[i].local.depth == 2 &&
                (snapshot.cells[i].local.lateral == -1 ||
                 snapshot.cells[i].local.lateral == 1)) {
                int side = snapshot.cells[i].local.lateral > 0;
                sides[side] = i;
                snapshot.cells[i].square_type = 3;
                snapshot.cells[i].raw_square = side ? 0x60 : 0x64;
            }
        }
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        for (int side = 0; side < 2; ++side) {
            int floor = 0, timber = 0, ceiling = 0;
            for (int q = 0; q < mesh.quad_count; ++q) {
                const CSB_V22_MeshQuad *quad = &mesh.quads[q];
                if (quad->source_square != sides[side]) continue;
                floor += quad->surface == CSB_V22_MESH_FLOOR;
                timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
                ceiling += quad->surface == CSB_V22_MESH_CEILING;
            }
            assert(floor == 1 && timber == 6 && ceiling == 1);
        }
    }
    /* G119's D1L/R outer slices contain stone and the continuing floor,
     * without the timber visible in the central G120 view. */
    {
        int sides[2] = {-1, -1};
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
            snapshot.cells[i].square_type = 1;
            snapshot.cells[i].raw_square = 0x20;
            if (snapshot.cells[i].local.depth == 1 &&
                (snapshot.cells[i].local.lateral == -1 ||
                 snapshot.cells[i].local.lateral == 1)) {
                int side = snapshot.cells[i].local.lateral > 0;
                sides[side] = i;
                snapshot.cells[i].square_type = 3;
                snapshot.cells[i].raw_square = 0x70;
            }
        }
        snapshot.party_direction = 1;
        assert(sides[0] >= 0 && sides[1] >= 0);
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        for (int side = 0; side < 2; ++side) {
            int tread = 0, riser = 0, timber = 0, ceiling = 0;
            for (int q = 0; q < mesh.quad_count; ++q) {
                const CSB_V22_MeshQuad *quad = &mesh.quads[q];
                if (quad->source_square != sides[side]) continue;
                tread += quad->surface == CSB_V22_MESH_STAIR_TREAD;
                riser += quad->surface == CSB_V22_MESH_STAIR_RISER;
                timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
                ceiling += quad->surface == CSB_V22_MESH_CEILING;
            }
            assert(tread == 7 && riser == 6 && timber == 0 && ceiling == 1);
        }
    }
    /* The G112 outer D1 up slice has stone bands without the central
     * G113 timber. Both sides retain the ceiling and the near threshold. */
    {
        int sides[2] = {-1, -1};
        for (int i = 0; i < CSB_V22_SCENE_SNAPSHOT_CELLS; ++i) {
            snapshot.cells[i].square_type = 1;
            snapshot.cells[i].raw_square = 0x20;
            if (snapshot.cells[i].local.depth == 1 &&
                (snapshot.cells[i].local.lateral == -1 ||
                 snapshot.cells[i].local.lateral == 1)) {
                int side = snapshot.cells[i].local.lateral > 0;
                sides[side] = i;
                snapshot.cells[i].square_type = 3;
                snapshot.cells[i].raw_square = 0x64;
            }
        }
        snapshot.party_direction = 1;
        assert(sides[0] >= 0 && sides[1] >= 0);
        assert(csb_v22_scene_mesh_build(&snapshot, &mesh));
        check_winding(&mesh);
        for (int side = 0; side < 2; ++side) {
            int tread = 0, riser = 0, timber = 0, ceiling = 0;
            for (int q = 0; q < mesh.quad_count; ++q) {
                const CSB_V22_MeshQuad *quad = &mesh.quads[q];
                if (quad->source_square != sides[side]) continue;
                tread += quad->surface == CSB_V22_MESH_STAIR_TREAD;
                riser += quad->surface == CSB_V22_MESH_STAIR_RISER;
                timber += quad->surface == CSB_V22_MESH_STAIR_TIMBER;
                ceiling += quad->surface == CSB_V22_MESH_CEILING;
            }
            assert(tread == 7 && riser == 7 && timber == 0 && ceiling == 1);
        }
    }
    puts("csb_v22_scene_mesh: quads, normals and admission passed");
    return 0;
}
