/* Source-tile topology gate for optional DM2 V2 geometry. */
#include "dm2_v2_scene_mesh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition, message) do { \
    if (!(condition)) { fprintf(stderr, "FAIL: %s\n", message); return 1; } \
} while (0)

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
    DM2_V2_SceneMesh mesh;
    int i, map, x, y, special_found = 0;
    if (argc != 2) return 2;
    source = read_dos_dungeon(argv[1]);
    if (!source) { puts("SKIP: authenticated DOS Dungeon.dat unavailable"); return 77; }
    memset(&dungeon, 0, sizeof(dungeon));
    CHECK(dm2_v1_dungeon_load(&dungeon, source, 39437) == 0,
          "authentic DOS dungeon loads");
    CHECK(dm2_v2_scene_capture_cells(&dungeon, 0, 1, 8, 0, &cells) &&
          dm2_v2_scene_build_mesh(&cells, &mesh),
          "New Game source pose builds bounded geometry");
    CHECK(mesh.count <= DM2_V2_SCENE_CELL_COUNT &&
          mesh.source_hash == cells.source_hash,
          "bounded mesh retains source identity");
    /* The DOS New Game pose exposes two near wall fronts and one corner. */
    CHECK(mesh.count == 15 &&
          mesh.instances[1].source_x == 1 &&
          mesh.instances[1].source_y == 9 &&
          mesh.instances[1].face_mask == DM2_V2_SCENE_FACE_POS_Z &&
          mesh.instances[8].source_x == 2 &&
          mesh.instances[8].source_y == 7 &&
          mesh.instances[8].face_mask ==
              (DM2_V2_SCENE_FACE_NEG_X | DM2_V2_SCENE_FACE_POS_Z |
               DM2_V2_SCENE_FACE_NEG_Z),
          "authentic New Game walls expose source-adjacent faces");
    CHECK(dm2_v2_scene_wall_cell_for_skproject(&cells, 1u) ==
              &cells.cells[3] &&
          cells.cells[3].map_x == 0 && cells.cells[3].map_y == 8 &&
          dm2_v2_scene_wall_cell_for_skproject(&cells, 13u) ==
              &cells.cells[14] &&
          cells.cells[14].map_x == 2 && cells.cells[14].map_y == 5,
          "DOS view-cell wall identities retain original map coordinates");
    CHECK(!dm2_v2_scene_wall_cell_for_skproject(&cells, 0u) &&
          !dm2_v2_scene_wall_cell_for_skproject(&cells, 9u) &&
          !dm2_v2_scene_wall_cell_for_skproject(&cells, 20u),
          "floor and uncaptured side cells cannot claim wall materials");
    {
        DM2_V2_SceneCell side;
        CHECK(dm2_v1_dungeon_c_map_get_tile_value(&dungeon, 0, -1, 6) == 0xe0 &&
              dm2_v1_dungeon_c_map_get_tile_value(&dungeon, 0, -1, 5) == 0xe0 &&
              dm2_v1_dungeon_c_map_get_tile_value(&dungeon, 0, -1, 4) == 0xe0,
              "three New Game boundary panels query as source sentinel tiles");
        CHECK(dm2_v2_scene_capture_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 15u, &side) &&
              side.right == 2 && side.forward == 3 &&
              side.map_x == 3 && side.map_y == 5 &&
              dm2_v2_scene_capture_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 17u, &side) &&
              side.right == -1 && side.forward == 4 &&
              side.map_x == 0 && side.map_y == 4,
              "two distant DOS side panels bind to original wall tiles");
        CHECK(!dm2_v2_scene_capture_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 9u, &side) &&
              !dm2_v2_scene_capture_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 14u, &side) &&
              !dm2_v2_scene_capture_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 19u, &side) &&
              !dm2_v2_scene_capture_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 23u, &side),
              "out-of-map boundary panels cannot claim original wall tiles");
        CHECK(dm2_v2_scene_query_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 9u, &side) ==
                  DM2_V2_SCENE_WALL_CELL_BOUNDARY_SENTINEL &&
              side.map_x == -1 && side.map_y == 6 &&
              side.raw_tile == 0xe0u && !side.valid &&
              dm2_v2_scene_query_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 15u, &side) ==
                  DM2_V2_SCENE_WALL_CELL_MAP && side.valid &&
              dm2_v2_scene_query_skproject_wall_cell(
                  &dungeon, 0, 1, 8, 0, 0u, &side) ==
                  DM2_V2_SCENE_WALL_CELL_NONE,
              "boundary, map wall and floor report separate source kinds");
    }
    for (i = 0; i < DM2_V2_SCENE_CELL_COUNT; ++i) {
        const DM2_V2_SceneCell *cell = &cells.cells[i];
        int j, matched = 0;
        if (!cell->valid) {
            CHECK((mesh.invalid_mask & (1u << i)) != 0,
                  "out-of-map boundary remains invalid");
            continue;
        }
        CHECK((mesh.record_overlay_unresolved_mask & (1u << i)) != 0,
              "record overlays remain explicitly unresolved");
        if (cell->square_type != 0 && cell->square_type != 1) {
            CHECK((mesh.unresolved_mask & (1u << i)) != 0,
                  "special source tile remains unresolved");
            continue;
        }
        for (j = 0; j < mesh.count; ++j) {
            const DM2_V2_SceneMeshInstance *instance = &mesh.instances[j];
            if (instance->source_x == cell->map_x &&
                instance->source_y == cell->map_y &&
                instance->source_tile == cell->raw_tile &&
                instance->center[0] == cell->right &&
                instance->center[2] == cell->forward &&
                instance->kind == (cell->square_type == 0 ?
                    DM2_V2_SCENE_MESH_WALL : DM2_V2_SCENE_MESH_FLOOR)) {
                matched = 1;
                break;
            }
        }
        CHECK(matched, "each mesh instance maps to an original wall/floor tile");
    }
    for (map = 0; map < dungeon.level_count && !special_found; ++map) {
        for (x = 0; x < dungeon.level_widths[map] && !special_found; ++x) {
            for (y = 0; y < dungeon.level_heights[map]; ++y) {
                int type = dm2_v1_dungeon_get_square_type(&dungeon, map, x, y);
                if (type <= 1) continue;
                CHECK(dm2_v2_scene_capture_cells(&dungeon, map, x, y, 0,
                                                    &cells) &&
                      dm2_v2_scene_build_mesh(&cells, &mesh) &&
                      (mesh.unresolved_mask & (1u << 4)) != 0,
                      "authentic special tile is never replaced by generic geometry");
                special_found = 1;
                break;
            }
        }
    }
    CHECK(special_found, "DOS original contains a special tile fixture");
    dm2_v1_dungeon_free(&dungeon);
    free(source);
    puts("PASS: authentic DOS V2 wall/floor mesh and special-tile omission");
    return 0;
}
