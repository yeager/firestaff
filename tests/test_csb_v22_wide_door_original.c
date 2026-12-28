/* Compare the standalone panel adapter against the existing source-framed
 * and wide meshes using original F31 dungeon door records. */
#include "csb_v22_wide_door.h"
#include "csb_v22_door_source.h"

#include <stdio.h>
#include <string.h>

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int read_set(void *context, int level, int x, int y)
{
    return csb_v22_door_set_from_dungeon(context, level, x, y);
}

/* Meshes may order extrusion edges differently. Compare as multisets. */
static int matches(const CSB_V22_WideDoor *door, const CSB_V22_MeshQuad *quads,
                   int count, int source_index)
{
    int used[CSB_V22_WIDE_DOOR_MAX_QUADS] = {0}, found = 0;
    for (int q = 0; q < count; ++q) {
        CSB_V22_MeshQuad a = quads[q];
        if (a.source_square != source_index ||
            (a.surface != CSB_V22_MESH_DOOR &&
             a.surface != CSB_V22_MESH_DOOR_DESTROYED)) continue;
        a.source_square = door->cell_index;
        a.door_set = door->door_set;
        int match = -1;
        for (int j = 0; j < door->quad_count; ++j)
            if (!used[j] && !memcmp(&a, &door->quads[j], sizeof(a))) {
                match = j; break;
            }
        if (match < 0) return 0;
        used[match] = 1; ++found;
    }
    return found == door->quad_count;
}

int main(int argc, char **argv)
{
    static CSB_V1_DungeonData dungeon;
    static CSB_V22_WideMesh wide_mesh;
    CSB_V22_WideCells cells, off_center;
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneMesh central;
    int checked = 0, states = 0;
    if (argc != 2) return 1;
    FILE *f = fopen(argv[1], "rb");
    if (!f) return 77;
    fclose(f);
    if (csb_v1_dungeon_load_from_file(&dungeon, argv[1])) return 1;
    for (int level = 0; level < dungeon.level_count && checked < 20; ++level)
        for (int y = 0; y < 32 && checked < 20; ++y)
            for (int x = 0; x < 32 && checked < 20; ++x) {
                int raw = read_square(&dungeon, level, x, y);
                if (raw < 0 || raw >> 5 != 4 || !(raw & 7) || (raw & 7) > 5 ||
                    read_set(&dungeon, level, x, y) < 0 ||
                    csb_v22_door_vertical_from_dungeon(&dungeon, level, x, y) < 0)
                    continue;
                static const int fx[4] = {0, 1, 0, -1}, fy[4] = {-1, 0, 1, 0};
                for (int dir = 0; dir < 4; ++dir) {
                /* D2R3 is outside the 19 source view IDs. */
                int px = x - 2*fx[dir] - 3*fx[(dir+1)&3];
                int py = y - 2*fy[dir] - 3*fy[(dir+1)&3], index = -1;
                if (px < 0 || px > 31 || py < 0 || py > 31) continue;
                if (!csb_v22_wide_cells_build(read_square, &dungeon, level,
                        px, py, dir, 32, 9, &cells)) continue;
                for (int i = 0; i < cells.count; ++i)
                    if (cells.cells[i].depth == 2 && cells.cells[i].lateral == 3)
                        index = i;
                if (index < 0 || cells.cells[index].map_x != x ||
                    cells.cells[index].map_y != y) return 1;
                CSB_V22_WideDoor door;
                if (!csb_v22_wide_door_build(&cells, index, level, dir,
                        csb_v22_door_vertical_from_dungeon, read_set, &dungeon, &door) ||
                    !csb_v22_wide_mesh_build(&cells, level, dir,
                        csb_v22_door_vertical_from_dungeon, read_set, &dungeon, &wide_mesh) ||
                    !matches(&door, wide_mesh.quads, wide_mesh.quad_count, index)) return 1;
                off_center = cells;
                int off_index = index;
                /* Move the camera so the same actual door is D2R. */
                if (!csb_v22_wide_cells_build(read_square, &dungeon, level,
                        px + 2*fx[(dir+1)&3], py + 2*fy[(dir+1)&3], dir, 32, 9, &cells) ||
                    !csb_v22_scene_snapshot_build_with_doors(read_square,
                        csb_v22_door_vertical_from_dungeon, &dungeon,
                        level, px + 2*fx[(dir+1)&3], py + 2*fy[(dir+1)&3], dir, &snapshot) ||
                    !csb_v22_scene_mesh_build(&snapshot, &central)) return 1;
                index = -1;
                for (int i = 0; i < cells.count; ++i)
                    if (cells.cells[i].depth == 2 && cells.cells[i].lateral == 1)
                        index = i;
                if (index < 0 || snapshot.cells[8].map_x != x ||
                    snapshot.cells[8].map_y != y) return 1;
                /* Exercise each live state on a copy of the original door
                 * record. No dungeon data is changed. */
                for (int state = 0; state <= 5; ++state) {
                    off_center.cells[off_index].raw_square = (raw & ~7) | state;
                    if (!csb_v22_wide_door_build(&off_center, off_index, level, dir,
                            csb_v22_door_vertical_from_dungeon, read_set, &dungeon, &door) ||
                        !csb_v22_wide_mesh_build(&off_center, level, dir,
                            csb_v22_door_vertical_from_dungeon, read_set, &dungeon, &wide_mesh) ||
                        !matches(&door, wide_mesh.quads, wide_mesh.quad_count, off_index)) return 1;
                    cells.cells[index].raw_square = (raw & ~7) | state;
                    snapshot.cells[8].raw_square = (raw & ~7) | state;
                    snapshot.cells[8].door_state = state;
                    if (!csb_v22_scene_mesh_build(&snapshot, &central) ||
                        !csb_v22_wide_door_build(&cells, index, level, dir,
                            csb_v22_door_vertical_from_dungeon, read_set, &dungeon, &door) ||
                        !matches(&door, central.quads, central.quad_count, 8)) return 1;
                    ++states;
                }
                ++checked;
                }
            }
    printf("F31: %d original door poses, %d state comparisons match wide and central meshes\n", checked, states);
    return checked >= 2 && states == checked*6 ? 0 : 1;
}
