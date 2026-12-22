#include "csb_v22_scene_things_pc34.h"

#include <string.h>

int csb_v22_scene_things_collect_pc34(
    const CSB_V1_DungeonData *dungeon,
    const CSB_V22_SceneSnapshot *snapshot,
    CSB_V22_SceneThings *output)
{
    CSB_V22_SceneThings candidate;
    int maximum_links = 0;
    int type, square;
    if (!dungeon || dungeon->square_bytes != 1 || !snapshot || !output ||
        snapshot->level < 0 || snapshot->level >= dungeon->level_count)
        return 0;
    for (type = 0; type < 16; ++type) {
        if (dungeon->thing_type_counts[type] < 0 ||
            maximum_links > 32767 - dungeon->thing_type_counts[type])
            return 0;
        maximum_links += dungeon->thing_type_counts[type];
    }
    memset(&candidate, 0, sizeof(candidate));
    /* ReDMCSB DUNVIEW.C F0115:4547-4579 traverses each source square's
     * Thing list; DEFS.H:396-400 stores cell/type/index in the handle.
     * F0162 starts after non-drawable door/teleporter/text/sensor records. */
    for (square = 0; square < CSB_V22_SCENE_SNAPSHOT_CELLS; ++square) {
        const CSB_V22_SnapshotCell *cell = &snapshot->cells[square];
        uint16_t thing =
            csb_v1_dungeon_f0162_get_square_first_object_pc34(
                dungeon, snapshot->level, cell->map_x, cell->map_y);
        int visited = 0;
        if (cell->map_x < 0 || cell->map_y < 0) return 0;
        while (thing != 0xfffeu) {
            const uint8_t *record;
            uint16_t next;
            int record_size;
            CSB_V22_SceneThing *item;
            if (thing == 0xffffu || ++visited > maximum_links ||
                candidate.count >= CSB_V22_SCENE_MAX_THINGS)
                return 0;
            record = csb_v1_dungeon_get_thing_record(
                dungeon, thing, &type, NULL, &record_size);
            if (!record || record_size < 2 || type < 4 || type > 15)
                return 0;
            item = &candidate.items[candidate.count++];
            item->handle = thing;
            item->type = (uint8_t)type;
            item->cell = (uint8_t)(thing >> 14);
            item->creature_type =
                (uint8_t)(type == 4 && record_size >= 5 ? record[4] : 0xffu);
            if (type == 4) {
                uint16_t group_word;
                if (record_size < 16) return 0;
                /* ReDMCSB DEFS.H GROUP:1310-1336: packed Cells byte and
                 * Behavior/Count/Direction word on an inactive map. */
                group_word = (uint16_t)record[14] |
                             ((uint16_t)record[15] << 8);
                item->creature_count =
                    (uint8_t)(((group_word >> 5) & 3u) + 1u);
                item->group_cells = record[5];
                item->group_direction =
                    (uint8_t)((group_word >> 8) & 3u);
            }
            item->view_square = (uint8_t)square;
            item->map_x = cell->map_x;
            item->map_y = cell->map_y;
            item->depth = cell->local.depth;
            item->lateral = cell->local.lateral;
            next = csb_v1_dungeon_f0159_get_next_thing_pc34(dungeon, thing);
            if (next != 0xfffeu &&
                !csb_v1_dungeon_get_thing_record(dungeon, next, NULL,
                                                  NULL, NULL)) return 0;
            thing = next;
        }
    }
    *output = candidate;
    return 1;
}
