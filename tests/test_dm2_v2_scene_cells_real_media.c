/* Read-only V2 cell snapshot against the authenticated local DOS dungeon. */
#include "dm2_v2_scene_cells.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\n", message); return 1; } \
} while (0)

static unsigned char *read_dungeon(const char *path, size_t *size)
{
    FILE *file;
    unsigned char *bytes;
    long length;
    *size = 0;
    file = fopen(path, "rb");
    if (!file) return NULL;
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) != 39437L ||
        fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    bytes = malloc((size_t)length);
    if (!bytes) { fclose(file); return NULL; }
    if (fread(bytes, 1, (size_t)length, file) != (size_t)length) {
        free(bytes); fclose(file); return NULL;
    }
    fclose(file);
    *size = (size_t)length;
    return bytes;
}

int main(int argc, char **argv)
{
    unsigned char *bytes;
    size_t size;
    DM2_V1_DungeonData dungeon;
    DM2_V2_SceneCells north, east, repeat, edge;
    int i;
    if (argc != 2) return 2;
    bytes = read_dungeon(argv[1], &size);
    if (!bytes) { puts("SKIP: authenticated DOS Dungeon.dat unavailable"); return 77; }
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(dm2_v1_dungeon_load(&dungeon, bytes, (int)size) == 0,
          "original DOS dungeon loads");
    CHECK(dm2_v2_scene_capture_cells(&dungeon, 0, 1, 8, 0, &north),
          "New Game pose admits a source tile window");
    CHECK(north.valid_count >= 5 && north.cells[4].valid &&
          north.cells[4].raw_tile ==
              dm2_v1_dungeon_get_tile_raw(&dungeon, 0, 1, 8),
          "center retains the source raw tile");
    for (i = 0; i < DM2_V2_SCENE_CELL_COUNT; ++i) {
        const DM2_V2_SceneCell *cell = &north.cells[i];
        int raw = dm2_v1_dungeon_get_tile_raw(&dungeon, 0,
                                              cell->map_x, cell->map_y);
        CHECK(cell->valid == (raw >= 0), "edge admission matches source bounds");
        if (cell->valid) {
            CHECK(cell->raw_tile == raw && cell->square_type ==
                dm2_v1_dungeon_get_square_type(&dungeon, 0,
                                                cell->map_x, cell->map_y),
                "all cells retain original tile identity");
        }
    }
    CHECK(dm2_v2_scene_capture_cells(&dungeon, 0, 1, 8, 0, &repeat) &&
          memcmp(&north, &repeat, sizeof(north)) == 0,
          "read-only snapshot is deterministic");
    CHECK(dm2_v2_scene_capture_cells(&dungeon, 0, 1, 8, 1, &east) &&
          east.cells[1].map_x == 0 && east.cells[1].map_y == 8 &&
          east.cells[7].map_x == 2 && east.cells[7].map_y == 8 &&
          east.cells[10].map_x == 3 && east.cells[10].map_y == 8 &&
          east.cells[13].map_x == 4 && east.cells[13].map_y == 8 &&
          north.cells[10].map_x == 1 && north.cells[10].map_y == 6 &&
          north.cells[13].map_x == 1 && north.cells[13].map_y == 5 &&
          east.source_hash != north.source_hash,
          "camera-relative depth-three axis rotates with the party");
    CHECK(dm2_v2_scene_capture_cells(&dungeon, 0, 0, 0, 0, &edge) &&
          edge.valid_count < DM2_V2_SCENE_CELL_COUNT && !edge.cells[0].valid,
          "map edge remains explicitly invalid");
    CHECK(!dm2_v2_scene_capture_cells(&dungeon, dungeon.level_count,
                                      1, 8, 0, &repeat) &&
          !dm2_v2_scene_capture_cells(&dungeon, 0, 1, 8, 4, &repeat),
          "invalid map and direction fail closed");
    dm2_v1_dungeon_free(&dungeon);
    free(bytes);
    puts("PASS: authentic DOS 3x5 source-cell snapshot");
    return 0;
}
