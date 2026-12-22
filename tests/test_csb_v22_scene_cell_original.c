/* Focused original-media test. Build with the source dungeon loader and
 * dungeon_decompressor_ftl.c; no archive extractor is needed for a loose DAT. */
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v22_scene_cell.h"

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

/* The loose-file test does not use the loader's virtual-archive branch. */
int asset_read_virtual_path_alloc(const char *path, uint8_t **bytes,
                                  size_t *size)
{
    (void)path;
    (void)bytes;
    (void)size;
    return 0;
}

int main(void)
{
    const char *path = getenv("FIRESTAFF_CSB_DUNGEON_DAT");
    CSB_V1_DungeonData dungeon;
    int level, px, py, direction, x, y, square, count = 0;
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
    for (square = 0; square < 19; ++square) {
        if (!csb_v22_scene_cell_map_position(square, px, py, direction,
                                               &x, &y)) {
            fputs("FAIL: source view square has no map coordinate\n", stderr);
            csb_v1_dungeon_free(&dungeon);
            return 1;
        }
        if (csb_v1_dungeon_get_raw_square(&dungeon, level, x, y) >= 0) {
            ++count;
        }
    }
    printf("original dungeon: level=%d pose=%d,%d,%d in-map view cells=%d/19\n",
           level, px, py, direction, count);
    csb_v1_dungeon_free(&dungeon);
    return count == 19 ? 0 : 1;
}
