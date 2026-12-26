/* Focused original-media test. Build with the source dungeon loader and
 * dungeon_decompressor_ftl.c; no archive extractor is needed for a loose DAT. */
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v22_scene_cell.h"
#include "csb_v22_scene_snapshot.h"
#include "csb_v22_scene_mesh.h"
#include "csb_v22_door_source.h"
#include "csb_v22_live_scene_pc34.h"

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The loose-file test does not use the loader's virtual-archive branch. */
int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes,
                                  size_t *size)
{
    (void)path;
    (void)bytes;
    (void)size;
    return 0;
}

static int read_source_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(
        (const CSB_V1_DungeonData *)context, level, x, y);
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
    CSB_V1_DungeonData dungeon;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh mesh;
    int level, px, py, direction, x, y, square, count = 0;
    int wall_count = 0;
    int door_count = 0;
    int found_door = 0;
    if (!path || !*path) {
        puts("SKIP: FIRESTAFF_CSB_DUNGEON_DAT is not configured");
        return 77;
    }
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0) {
        fputs("FAIL: cannot load original dungeon\n", stderr);
        return 1;
    }
    if (!csb_v1_dungeon_initial_party_pose_pc34(&dungeon, &level, &px,
                                                 &py, &direction)) {
        fputs("FAIL: initial party pose is invalid\n", stderr);
        csb_v1_dungeon_free(&dungeon);
        return 1;
    }
    if (!csb_v22_scene_snapshot_build(read_source_square, &dungeon, level,
                                       px, py, direction, &snapshot)) {
        fputs("FAIL: cannot build original source scene snapshot\n", stderr);
        csb_v1_dungeon_free(&dungeon);
        return 1;
    }
    if (!csb_v22_scene_mesh_build(&snapshot, &mesh) ||
        mesh.quad_count != 60) {
        fputs("FAIL: original entrance wall/corridor mesh\n", stderr);
        csb_v1_dungeon_free(&dungeon);
        return 1;
    }
    {
        CSB_V1_RuntimeProfile *runtime =
            (CSB_V1_RuntimeProfile *)calloc(1, sizeof(*runtime));
        CSB_V22_SceneSnapshot live_snapshot;
        CSB_V22_SceneSnapshot previous_snapshot;
        CSB_V22_SceneMesh live_mesh;
        CSB_V22_SceneMesh previous;
        if (!runtime) {
            csb_v1_dungeon_free(&dungeon);
            return 1;
        }
        runtime->dungeon_handle = &dungeon;
        runtime->current_level = level;
        runtime->party_x = px;
        runtime->party_y = py;
        runtime->party_dir = direction;
        if (!csb_v22_live_scene_build_pc34(
                runtime, &live_snapshot, &live_mesh) ||
            live_mesh.quad_count != 60 ||
            live_snapshot.party_x != px || live_snapshot.party_y != py) {
            fputs("FAIL: active runtime source scene\n", stderr);
            free(runtime);
            csb_v1_dungeon_free(&dungeon);
            return 1;
        }
        previous = live_mesh;
        previous_snapshot = live_snapshot;
        runtime->party_dir = 4;
        if (csb_v22_live_scene_build_pc34(
                runtime, &live_snapshot, &live_mesh) ||
            memcmp(&live_snapshot, &previous_snapshot,
                   sizeof(live_snapshot)) != 0 ||
            memcmp(&live_mesh, &previous, sizeof(live_mesh)) != 0) {
            fputs("FAIL: invalid runtime scene changed output\n", stderr);
            free(runtime);
            csb_v1_dungeon_free(&dungeon);
            return 1;
        }
        free(runtime);
    }
    for (square = 0; square < 19; ++square) {
        CSB_V22_SceneCell cell;
        int facing;
        if (!csb_v22_scene_cell_from_pc34_view_square(square, &cell)) {
            fputs("FAIL: source view square lookup failed\n", stderr);
            csb_v1_dungeon_free(&dungeon);
            return 1;
        }
        for (facing = 0; facing < 4; ++facing) {
            int mapped_x, mapped_y, source_x, source_y;
            if (!csb_v22_scene_cell_map_position(square, px, py, facing,
                                                   &mapped_x, &mapped_y) ||
                csb_v1_dungeon_f0150_get_relative_location_pc34(
                    facing, cell.depth, cell.lateral, px, py,
                    &source_x, &source_y) != 0 ||
                mapped_x != source_x || mapped_y != source_y) {
                fputs("FAIL: 3D cell disagrees with source F0150\n", stderr);
                csb_v1_dungeon_free(&dungeon);
                return 1;
            }
        }
        if (!csb_v22_scene_cell_map_position(square, px, py, direction,
                                               &x, &y)) {
            fputs("FAIL: source view square has no map coordinate\n", stderr);
            csb_v1_dungeon_free(&dungeon);
            return 1;
        }
        if (csb_v1_dungeon_get_raw_square(&dungeon, level, x, y) >= 0) {
            ++count;
        }
        if (snapshot.cells[square].map_x != x ||
            snapshot.cells[square].map_y != y ||
            snapshot.cells[square].raw_square !=
                read_source_square(&dungeon, level, x, y)) {
            fputs("FAIL: snapshot differs from original dungeon cell\n", stderr);
            csb_v1_dungeon_free(&dungeon);
            return 1;
        }
        wall_count += snapshot.cells[square].square_type == 0;
        door_count += snapshot.cells[square].square_type == 4;
    }
    printf("original dungeon: level=%d pose=%d,%d,%d in-map=%d/19 F0150=76/76 walls=%d doors=%d\n",
           level, px, py, direction, count, wall_count, door_count);
    for (level = 0; level < dungeon.level_count && !found_door; ++level) {
        int door_x, door_y;
        for (door_x = 0; door_x < dungeon.level_widths[level] && !found_door;
             ++door_x) {
            for (door_y = 0; door_y < dungeon.level_heights[level] &&
                             !found_door; ++door_y) {
                static const int dx[4] = {0, 1, 0, -1};
                static const int dy[4] = {-1, 0, 1, 0};
                int raw = csb_v1_dungeon_get_raw_square(
                    &dungeon, level, door_x, door_y);
                int facing;
                if (raw < 0 || (raw >> 5) != 4 || (raw & 7) == 0) continue;
                for (facing = 0; facing < 4; ++facing) {
                    int ax = door_x - dx[facing];
                    int ay = door_y - dy[facing];
                    int adjacent = csb_v1_dungeon_get_raw_square(
                        &dungeon, level, ax, ay);
                    if (adjacent < 0 || (adjacent >> 5) != 1) continue;
                    if (!csb_v22_scene_snapshot_build_with_doors(
                            read_source_square,
                            csb_v22_door_vertical_from_dungeon,
                            &dungeon, level, ax, ay, facing, &snapshot) ||
                        snapshot.cells[3].map_x != door_x ||
                        snapshot.cells[3].map_y != door_y ||
                        snapshot.cells[3].square_type != 4 ||
                        snapshot.cells[3].door_state != (raw & 7) ||
                        snapshot.cells[3].door_vertical < 0) {
                        fputs("FAIL: original D1C door snapshot\n", stderr);
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    if (!csb_v22_scene_mesh_build(&snapshot, &mesh) ||
                        mesh.quad_count != 79) {
                        fputs("FAIL: original closed-door view mesh\n",
                              stderr);
                        csb_v1_dungeon_free(&dungeon);
                        return 1;
                    }
                    printf("original door-view mesh: quads=%d\n",
                           mesh.quad_count);
                    {
                        CSB_V1_RuntimeProfile *runtime =
                            (CSB_V1_RuntimeProfile *)calloc(1, sizeof(*runtime));
                        CSB_V22_SceneSnapshot live_snapshot;
                        CSB_V22_SceneMesh live_mesh;
                        if (!runtime) {
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        runtime->dungeon_handle = &dungeon;
                        runtime->current_level = level;
                        runtime->party_x = ax;
                        runtime->party_y = ay;
                        runtime->party_dir = facing;
                        if (!csb_v22_live_scene_build_pc34(
                                runtime, &live_snapshot, &live_mesh) ||
                            live_mesh.quad_count != 79 ||
                            live_snapshot.cells[3].door_state != (raw & 7) ||
                            live_snapshot.cells[3].door_vertical != 1) {
                            fputs("FAIL: active runtime door scene\n", stderr);
                            free(runtime);
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        /* Exercise both map selectors against the original
                         * door record, including non-default source sets. */
                        {
                            int thing = csb_v1_dungeon_get_first_thing(
                                &dungeon, level, door_x, door_y);
                            int record_type, record_size;
                            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                                &dungeon, (uint16_t)thing, &record_type, NULL,
                                &record_size);
                            int old0 = dungeon.map_door_set0[level];
                            int old1 = dungeon.map_door_set1[level];
                            if (!record || record_type != 0 || record_size < 4) return 1;
                            for (int set = 0; set < 4; ++set) {
                                int expected = (record[2] & 1) ? (set + 1) % 4 : set;
                                int seen = 0;
                                dungeon.map_door_set0[level] = set;
                                dungeon.map_door_set1[level] = (set + 1) % 4;
                                if (!csb_v22_live_scene_build_pc34(
                                        runtime, &live_snapshot, &live_mesh)) return 1;
                                for (int q = 0; q < live_mesh.quad_count; ++q) {
                                    const CSB_V22_MeshQuad *quad = &live_mesh.quads[q];
                                    if (quad->source_square == 3 &&
                                        (quad->surface == CSB_V22_MESH_DOOR ||
                                         quad->surface == CSB_V22_MESH_DOOR_DESTROYED)) {
                                        if (quad->door_set != expected) return 1;
                                        ++seen;
                                    }
                                }
                                if (!seen) return 1;
                            }
                            dungeon.map_door_set0[level] = old0;
                            dungeon.map_door_set1[level] = old1;
                        }
                        free(runtime);
                    }
                    {
                        CSB_V22_SceneSnapshot isolated = snapshot;
                        CSB_V22_SceneSnapshot fakewall_isolated = snapshot;
                        int types[8] = {0};
                        int i;
                        int fakewall_square = -1;
                        for (i = 0; i < 19; ++i) {
                            ++types[snapshot.cells[i].square_type];
                            if (snapshot.cells[i].square_type == 6) {
                                fakewall_square = i;
                            }
                            if (snapshot.cells[i].square_type == 3) {
                                CSB_V22_SceneSnapshot side = snapshot;
                                int other;
                                if (snapshot.cells[i].raw_square != 96 ||
                                    csb_v1_dungeon_f0155_get_stairs_exit_direction_pc34(
                                        &dungeon, level,
                                        snapshot.cells[i].map_x,
                                        snapshot.cells[i].map_y) != 1) {
                                    fputs("FAIL: original stair source state\n",
                                          stderr);
                                    csb_v1_dungeon_free(&dungeon);
                                    return 1;
                                }
                                printf("door-view stair: square=%d map=%d,%d raw=%d exit=%d\n",
                                       i, snapshot.cells[i].map_x,
                                       snapshot.cells[i].map_y,
                                       snapshot.cells[i].raw_square,
                                       csb_v1_dungeon_f0155_get_stairs_exit_direction_pc34(
                                           &dungeon, level,
                                           snapshot.cells[i].map_x,
                                           snapshot.cells[i].map_y));
                                /* Keep the authentic F31 stair byte and
                                 * turn the source view parity to its side
                                 * classification (DUNGEON.C F0172:2693).
                                 * Other cells are neutral corridor fixtures. */
                                side.party_direction = 0;
                                for (other = 0; other < 19; ++other) {
                                    if (other == i) continue;
                                    side.cells[other].raw_square = 1 << 5;
                                    side.cells[other].square_type = 1;
                                    side.cells[other].door_state = -1;
                                }
                                if (!csb_v22_scene_mesh_build(&side, &mesh) ||
                                    mesh.quad_count != 45 ||
                                    mesh.quads[i * 2].source_square != i ||
                                    mesh.quads[i * 2].surface !=
                                        CSB_V22_MESH_STAIR_TREAD ||
                                    mesh.quads[i * 2 + 1].surface !=
                                        CSB_V22_MESH_STAIR_RISER ||
                                    mesh.quads[i * 2 + 1].normal[0] != 1.0f) {
                                    fputs("FAIL: authentic F31 side-stair mesh\n",
                                          stderr);
                                    csb_v1_dungeon_free(&dungeon);
                                    return 1;
                                }
                            }
                        }
                        printf("door view types: wall=%d corridor=%d pit=%d stairs=%d door=%d teleporter=%d fakewall=%d other=%d\n",
                               types[0], types[1], types[2], types[3],
                               types[4], types[5], types[6], types[7]);
                        if (types[3] != 1 || types[4] != 1 || types[6] != 1) {
                            fputs("FAIL: unexpected original door-view topology\n",
                                  stderr);
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        for (i = 0; i < 19; ++i) {
                            if (i == fakewall_square) continue;
                            fakewall_isolated.cells[i].raw_square = 1 << 5;
                            fakewall_isolated.cells[i].square_type = 1;
                            fakewall_isolated.cells[i].door_state = -1;
                        }
                        if (fakewall_square < 0 ||
                            !csb_v22_scene_mesh_build(&fakewall_isolated,
                                                       &mesh) ||
                            mesh.quad_count != (snapshot.cells[fakewall_square].raw_square & 4
                                                    ? 38 : 40)) {
                            fputs("FAIL: isolated original fake-wall mesh\n",
                                  stderr);
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        /* Isolate the authentic door byte: the complete
                         * source view still needs stairs and fake walls. */
                        for (i = 0; i < 19; ++i) {
                            if (i == 3) continue;
                            isolated.cells[i].raw_square = 1 << 5;
                            isolated.cells[i].square_type = 1;
                            isolated.cells[i].door_state = -1;
                        }
                        if (!csb_v22_scene_mesh_build(&isolated, &mesh) ||
                            mesh.quad_count != 40 ||
                            mesh.quads[8].source_square != 3 ||
                            mesh.quads[8].surface != CSB_V22_MESH_DOOR) {
                            fputs("FAIL: isolated original closed-door mesh\n",
                                  stderr);
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        /* Apply source state 0 to the authentic door cell;
                         * this tests topology, not a captured live event. */
                        isolated.cells[3].raw_square &= ~7;
                        isolated.cells[3].door_state = 0;
                        if (!csb_v22_scene_mesh_build(&isolated, &mesh) ||
                            mesh.quad_count != 38 ||
                            mesh.quads[6].surface != CSB_V22_MESH_FLOOR ||
                            mesh.quads[7].surface != CSB_V22_MESH_CEILING) {
                            fputs("FAIL: opened original door cell mesh\n",
                                  stderr);
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        isolated.cells[3].raw_square =
                            (isolated.cells[3].raw_square & ~7) | 3;
                        isolated.cells[3].door_state = 3;
                        if (isolated.cells[3].door_vertical != 1 ||
                            !csb_v22_scene_mesh_build(&isolated, &mesh) ||
                            mesh.quad_count != 40 ||
                            mesh.quads[8].surface != CSB_V22_MESH_DOOR ||
                            mesh.quads[8].vertices[0].y != 0.25f) {
                            fputs("FAIL: moving original vertical door cell mesh\n",
                                  stderr);
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                        isolated.cells[3].raw_square =
                            (isolated.cells[3].raw_square & ~7) | 5;
                        isolated.cells[3].door_state = 5;
                        if (!csb_v22_scene_mesh_build(&isolated, &mesh) ||
                            mesh.quad_count != 40 ||
                            mesh.quads[8].surface !=
                                CSB_V22_MESH_DOOR_DESTROYED ||
                            mesh.quads[9].surface !=
                                CSB_V22_MESH_DOOR_DESTROYED ||
                            mesh.quads[8].vertices[0].y != 0.0f) {
                            fputs("FAIL: destroyed original door cell mesh\n",
                                  stderr);
                            csb_v1_dungeon_free(&dungeon);
                            return 1;
                        }
                    }
                    printf("original D1C door: level=%d pos=%d,%d state=%d vertical=%d\n",
                           level, door_x, door_y, raw & 7,
                           snapshot.cells[3].door_vertical);
                    found_door = 1;
                    break;
                }
            }
        }
    }
    csb_v1_dungeon_free(&dungeon);
    return count == 19 && found_door ? 0 : 1;
}
