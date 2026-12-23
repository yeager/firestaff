#include "dm2_v2_scene_cells.h"
#include <string.h>

static uint32_t mix_word(uint32_t hash, uint32_t word)
{
    hash ^= word;
    return hash * UINT32_C(16777619);
}

int dm2_v2_scene_capture_cells(const DM2_V1_DungeonData *dungeon,
    int map, int party_x, int party_y, int party_dir,
    DM2_V2_SceneCells *out)
{
    static const int8_t forward_x[4] = { 0, 1, 0, -1 };
    static const int8_t forward_y[4] = { -1, 0, 1, 0 };
    uint32_t hash = UINT32_C(2166136261);
    int forward, right, index = 0;
    if (out) memset(out, 0, sizeof(*out));
    if (!out || !dungeon || !dungeon->raw_data ||
        map < 0 || map >= dungeon->level_count ||
        party_dir < 0 || party_dir > 3 ||
        party_x < 0 || party_x >= dungeon->level_widths[map] ||
        party_y < 0 || party_y >= dungeon->level_heights[map] ||
        dm2_v1_dungeon_get_tile_raw(dungeon, map, party_x, party_y) < 0)
        return 0;
    out->map = (int16_t)map;
    out->party_x = (int16_t)party_x;
    out->party_y = (int16_t)party_y;
    out->party_dir = (uint8_t)party_dir;
    hash = mix_word(hash, (uint32_t)map);
    hash = mix_word(hash, (uint32_t)party_x);
    hash = mix_word(hash, (uint32_t)party_y);
    hash = mix_word(hash, (uint32_t)party_dir);
    for (forward = -1; forward <= 3; ++forward) {
        for (right = -1; right <= 1; ++right, ++index) {
            DM2_V2_SceneCell *cell = &out->cells[index];
            int x = party_x + forward * forward_x[party_dir] -
                    right * forward_y[party_dir];
            int y = party_y + forward * forward_y[party_dir] +
                    right * forward_x[party_dir];
            int raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
            cell->map_x = (int16_t)x;
            cell->map_y = (int16_t)y;
            cell->right = (int16_t)right;
            cell->forward = (int16_t)forward;
            if (raw < 0) {
                hash = mix_word(hash, UINT32_C(0xffffffff));
                continue;
            }
            cell->raw_tile = (uint16_t)raw;
            cell->square_type = (int16_t)dm2_v1_dungeon_get_square_type(
                dungeon, map, x, y);
            cell->valid = 1u;
            ++out->valid_count;
            hash = mix_word(hash, (uint32_t)(uint16_t)raw);
            hash = mix_word(hash, (uint32_t)(uint16_t)cell->square_type);
        }
    }
    out->source_hash = hash;
    return 1;
}

const DM2_V2_SceneCell *dm2_v2_scene_wall_cell_for_skproject(
    const DM2_V2_SceneCells *cells, unsigned skproject_cell)
{
    /* Firestaff's s_dm2_square_to_skproject_cell mirrors SKProject
     * c_map.cpp::table1d6ad0: D0=0/1/2, D1=3/4/5,
     * D2=6/7/8 and D3=11/12/13, each center/left/right. */
    static const int8_t forward[14] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, -1, -1, 3, 3, 3
    };
    static const int8_t right[14] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, 0, 0, 0, -1, 1
    };
    const DM2_V2_SceneCell *cell;
    unsigned index;
    if (!cells || !cells->source_hash || skproject_cell >= 14u ||
        forward[skproject_cell] < 0) return NULL;
    index = (unsigned)(forward[skproject_cell] + 1) * 3u +
        (unsigned)(right[skproject_cell] + 1);
    cell = &cells->cells[index];
    return cell->valid && cell->square_type == 0 ? cell : NULL;
}

DM2_V2_SceneWallCellKind dm2_v2_scene_query_skproject_wall_cell(
    const DM2_V1_DungeonData *dungeon, int map, int party_x, int party_y,
    int party_dir, unsigned skproject_cell, DM2_V2_SceneCell *out)
{
    /* SKWINDOS/src/dm2data.cpp:804-813 table1d6ad0, consumed by
     * SKWINDOS/dm2byf.cpp:2934 for each view-cell source square. */
    static const int8_t right[23] = {
        0, -1, 1, 0, -1, 1, 0, -1, 1, -2, 2,
        0, -1, 1, -2, 2, 0, -1, 1, -2, 2, -3, 3
    };
    static const int8_t forward[23] = {
        0, 0, 0, 1, 1, 1, 2, 2, 2, 2, 2,
        3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4
    };
    static const int8_t forward_x[4] = {0, 1, 0, -1};
    static const int8_t forward_y[4] = {-1, 0, 1, 0};
    int x, y, raw, source_value;
    if (out) memset(out, 0, sizeof(*out));
    if (!out || !dungeon || !dungeon->raw_data ||
        map < 0 || map >= dungeon->level_count ||
        party_dir < 0 || party_dir > 3 || skproject_cell >= 23u ||
        party_x < 0 || party_x >= dungeon->level_widths[map] ||
        party_y < 0 || party_y >= dungeon->level_heights[map] ||
        dm2_v1_dungeon_get_tile_raw(dungeon, map, party_x, party_y) < 0)
        return DM2_V2_SCENE_WALL_CELL_NONE;
    x = party_x + forward[skproject_cell] * forward_x[party_dir] -
        right[skproject_cell] * forward_y[party_dir];
    y = party_y + forward[skproject_cell] * forward_y[party_dir] +
        right[skproject_cell] * forward_x[party_dir];
    raw = dm2_v1_dungeon_get_tile_raw(dungeon, map, x, y);
    source_value = dm2_v1_dungeon_c_map_get_tile_value(dungeon, map, x, y);
    if (raw < 0 && source_value != 0xe0)
        return DM2_V2_SCENE_WALL_CELL_NONE;
    if (raw >= 0 && dm2_v1_dungeon_get_square_type(
            dungeon, map, x, y) != 0)
        return DM2_V2_SCENE_WALL_CELL_NONE;
    out->map_x = (int16_t)x;
    out->map_y = (int16_t)y;
    out->right = right[skproject_cell];
    out->forward = forward[skproject_cell];
    out->raw_tile = raw >= 0 ? (uint16_t)raw : 0xe0u;
    out->square_type = raw >= 0 ? 0 : 7;
    out->valid = raw >= 0 ? 1u : 0u;
    return raw >= 0 ? DM2_V2_SCENE_WALL_CELL_MAP :
        DM2_V2_SCENE_WALL_CELL_BOUNDARY_SENTINEL;
}

int dm2_v2_scene_capture_skproject_wall_cell(
    const DM2_V1_DungeonData *dungeon, int map, int party_x, int party_y,
    int party_dir, unsigned skproject_cell, DM2_V2_SceneCell *out)
{
    return dm2_v2_scene_query_skproject_wall_cell(dungeon, map,
        party_x, party_y, party_dir, skproject_cell, out) ==
        DM2_V2_SCENE_WALL_CELL_MAP;
}
