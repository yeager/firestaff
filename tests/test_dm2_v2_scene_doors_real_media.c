#include "dm2_v2_scene_doors.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\n", message); return 1; } \
} while (0)

typedef struct DoorFixture {
    int map, x, y, state, calls;
} DoorFixture;

static int query_door(void *context, int map, int x, int y)
{
    DoorFixture *fixture = context;
    ++fixture->calls;
    if (map != fixture->map || x != fixture->x || y != fixture->y)
        return -1;
    return fixture->state;
}

static unsigned char *read_dos_dungeon(const char *path)
{
    FILE *file = fopen(path, "rb");
    unsigned char *data;
    if (!file) return NULL;
    data = malloc(39437u);
    if (!data) { fclose(file); return NULL; }
    if (fread(data, 1, 39437u, file) != 39437u || fgetc(file) != EOF) {
        free(data); fclose(file); return NULL;
    }
    fclose(file);
    return data;
}

int main(int argc, char **argv)
{
    unsigned char *source;
    DM2_V1_DungeonData dungeon;
    DM2_V2_SceneCells cells;
    DM2_V2_SceneDoors doors;
    DoorFixture fixture;
    int map, x, y, state, found = 0;
    const int expected_pct[6] = { 100, 75, 50, 25, 0, 100 };
    if (argc != 2) return 2;
    source = read_dos_dungeon(argv[1]);
    if (!source) { puts("SKIP: authenticated DOS Dungeon.dat unavailable"); return 77; }
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(dm2_v1_dungeon_load(&dungeon, source, 39437) == 0,
          "authentic DOS dungeon loads");
    for (map = 0; map < dungeon.level_count && !found; ++map)
        for (x = 0; x < dungeon.level_widths[map] && !found; ++x)
            for (y = 0; y < dungeon.level_heights[map]; ++y)
                if (dm2_v1_dungeon_get_square_type(&dungeon, map, x, y) == 4) {
                    found = 1;
                    break;
                }
    CHECK(found, "authentic DOS dungeon has a type-4 door tile");
    --map;
    --x;
    CHECK(dm2_v2_scene_capture_cells(&dungeon, map, x, y, 0, &cells),
          "door tile captured from original map");
    CHECK(cells.cells[4].valid && cells.cells[4].square_type == 4,
          "center cell retains source door type");
    fixture.map = map; fixture.x = x; fixture.y = y;
    for (state = 0; state <= 5; ++state) {
        fixture.state = state; fixture.calls = 0;
        CHECK(dm2_v2_scene_capture_doors(&cells, query_door, &fixture, &doors),
              "door receipt builds");
        CHECK(fixture.calls > 0 && doors.source_hash == cells.source_hash,
              "live query is addressed and source identity retained");
        CHECK(doors.count == 1 && doors.doors[0].cell_index == 4 &&
              doors.doors[0].source_x == x && doors.doors[0].source_y == y &&
              doors.doors[0].source_tile == cells.cells[4].raw_tile &&
              doors.doors[0].state == state &&
              doors.doors[0].open_pct == expected_pct[state],
              "source door state and openness receipt match fixture");
    }
    fixture.state = -1;
    CHECK(dm2_v2_scene_capture_doors(&cells, query_door, &fixture, &doors) &&
          doors.count == 0 && (doors.unresolved_mask & (1u << 4)),
          "unavailable live state leaves source door unresolved");
    CHECK(dm2_v2_scene_capture_doors(&cells, NULL, NULL, &doors) &&
          doors.count == 0 && (doors.unresolved_mask & (1u << 4)),
          "missing runtime query leaves source door unresolved");
    fixture.state = 6;
    CHECK(dm2_v2_scene_capture_doors(&cells, query_door, &fixture, &doors) &&
          doors.count == 0 && (doors.unresolved_mask & (1u << 4)),
          "out-of-range state leaves source door unresolved");
    dm2_v1_dungeon_free(&dungeon);
    free(source);
    puts("PASS: original DOS type-4 tile and bounded live-state door receipts");
    return 0;
}
