#include "csb_v22_scene_things_pc34.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_square(void *context, int level, int x, int y)
{
    return csb_v1_dungeon_f0151_get_square_pc34(context, level, x, y);
}

static int check_position(CSB_V1_DungeonData *dungeon, int level, int x, int y,
                          int direction, int *extras, int *central_count)
{
    CSB_V22_SceneSnapshot snapshot;
    CSB_V22_SceneThings central;
    CSB_V22_WideCells cells, invalid;
    CSB_V22_WideThings wide, before;
    int index = 0;
    uint16_t first_handle;
    if (!csb_v22_scene_snapshot_build(read_square, dungeon, level, x, y,
                                      direction, &snapshot) ||
        !csb_v22_wide_cells_build(read_square, dungeon, level, x, y,
                                  direction, 32, 9, &cells) ||
        !csb_v22_scene_things_collect_pc34(dungeon, &snapshot, &central) ||
        !csb_v22_wide_things_collect_pc34(dungeon, &cells, &snapshot, &wide))
        return 0;
    for (int i = 0; i < wide.count; ++i) {
        const CSB_V22_SceneThing *thing = &wide.items[i];
        int cell_index = wide.cell_indices[i];
        if (cell_index < 0 || cell_index >= cells.count ||
            cells.cells[cell_index].map_x != thing->map_x ||
            cells.cells[cell_index].map_y != thing->map_y ||
            cells.cells[cell_index].depth != thing->depth ||
            cells.cells[cell_index].lateral != thing->lateral) return 0;
        if (thing->view_square == CSB_V22_NO_SOURCE_VIEW_SQUARE) {
            ++*extras;
        } else {
            if (index >= central.count ||
                memcmp(thing, &central.items[index], sizeof(*thing))) return 0;
            ++index;
            ++*central_count;
        }
    }
    if (index != central.count) return 0;
    first_handle = wide.count ? wide.items[0].handle : 0xffffu;
    /* Invalid cell lists and cyclic source chains must leave output intact. */
    memset(&before, 0x5a, sizeof(before));
    wide = before;
    invalid = cells;
    invalid.cells[1] = invalid.cells[0];
    if (csb_v22_wide_things_collect_pc34(dungeon, &invalid, &snapshot, &wide) ||
        memcmp(&wide, &before, sizeof(wide))) return 0;
    /* Exercise a cycle in either a central or a Modern-only chain. */
    if (first_handle != 0xffffu) {
        uint16_t handle = first_handle;
        uint8_t *record = (uint8_t *)csb_v1_dungeon_get_thing_record(
            dungeon, handle, NULL, NULL, NULL);
        uint8_t saved[2];
        if (!record) return 0;
        memcpy(saved, record, 2);
        record[0] = (uint8_t)handle;
        record[1] = (uint8_t)(handle >> 8);
        int accepted = csb_v22_wide_things_collect_pc34(
            dungeon, &cells, &snapshot, &wide);
        memcpy(record, saved, 2);
        if (accepted || memcmp(&wide, &before, sizeof(wide))) return 0;
    }
    return 1;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
    CSB_V1_DungeonData dungeon = {0};
    int extras = 0, central = 0, positions = 0, ok = 0;
    if (!path || !*path) return 77;
    FILE *file = fopen(path, "rb");
    if (!file) return 77;
    fclose(file);
    if (csb_v1_dungeon_load_from_file(&dungeon, path)) return 1;
    for (int level = 0; level < dungeon.level_count && (extras < 30 || central < 30); ++level) {
        for (int x = 0; x < dungeon.level_widths[level] && (extras < 30 || central < 30); ++x) {
            for (int y = 0; y < dungeon.level_heights[level] && (extras < 30 || central < 30); ++y) {
                for (int dir = 0; dir < 4 && (extras < 30 || central < 30); ++dir) {
                    if (!check_position(&dungeon, level, x, y, dir,
                                        &extras, &central)) goto cleanup;
                    ++positions;
                }
            }
        }
    }
    ok = extras >= 30 && central >= 30;
cleanup:
    csb_v1_dungeon_free(&dungeon);
    printf("F31 wide Things: %d positions, %d byte-exact central candidates, "
           "%d additional candidates\n", positions, central, extras);
    return ok ? 0 : 1;
}
