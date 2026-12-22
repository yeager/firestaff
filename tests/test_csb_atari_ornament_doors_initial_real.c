#include "csb_v1_csbwin_viewport_graphics_map.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] :
        getenv("FIRESTAFF_CSB_ATARI_DUNGEON");
    CSB_V1_DungeonData dungeon;
    static const int locations[2][2] = {{19, 2}, {1, 14}};

    if (!path || !path[0]) return 77;
    if (csb_v1_dungeon_load_from_file(&dungeon, path) != 0) {
        fprintf(stderr, "cannot load original Atari DUNGEON.DAT\n");
        return 1;
    }
    if (dungeon.level_count != 2 || dungeon.square_bytes != 1) {
        fprintf(stderr, "unexpected Atari dungeon map layout\n");
        csb_v1_dungeon_free(&dungeon);
        return 2;
    }
    for (unsigned i = 0; i < 2; ++i) {
        int x = locations[i][0], y = locations[i][1];
        int square = csb_v1_dungeon_get_raw_square(&dungeon, 0, x, y);
        int first = csb_v1_dungeon_get_first_thing(&dungeon, 0, x, y);
        int type = -1, size = 0;
        const uint8_t *record = csb_v1_dungeon_get_thing_record(
            &dungeon, (uint16_t)first, &type, NULL, &size);
        uint16_t word;
        CSB_V1_AtariDoorOrnamentPlan plan;

        /* ReDMCSB DUNVIEW.C F0109 skips the panel when DoorState is 0.
         * The two real G0196-ordinal-one doors start in that open state. */
        if (square < 0 || ((square >> 5) & 7) != 4 ||
            (square & 7) != 0 || first < 0 || !record ||
            type != 0 || size < 4) {
            fprintf(stderr, "Atari ornament door %d,%d is not initially open\n",
                    x, y);
            csb_v1_dungeon_free(&dungeon);
            return 3;
        }
        word = (uint16_t)record[2] | ((uint16_t)record[3] << 8);
        if (((word >> 1) & 15u) != 1u ||
            !csb_v1_csbwin_atari_door_ornament_plan(
                &dungeon, 0, word, 0, 0, 0, &plan) ||
            plan.graphic_index != 303u || plan.coordinate_set != 0u) {
            fprintf(stderr, "Atari ornament door %d,%d source plan mismatch\n",
                    x, y);
            csb_v1_dungeon_free(&dungeon);
            return 4;
        }
    }
    {
        uint16_t thing = (uint16_t)csb_v1_dungeon_get_first_thing(
            &dungeon, 0, 1, 12);
        int found = 0;
        for (unsigned i = 0; i < 256u && thing != 0xfffeu &&
             thing != 0xffffu; ++i) {
            int type = -1, size = 0;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                &dungeon, thing, &type, NULL, &size);
            if (!record) break;
            if (type == 3 && size >= 8) {
                uint16_t flags = (uint16_t)record[4] |
                    ((uint16_t)record[5] << 8);
                uint16_t target = (uint16_t)record[6] |
                    ((uint16_t)record[7] << 8);
                /* ReDMCSB MOVESENS.C F0272 queues this remote CLEAR event;
                 * TIMELINE.C F0241 increments an open door toward closed. */
                if (((target >> 6) & 31u) == 19u &&
                    ((target >> 11) & 31u) == 2u &&
                    record[2] == 1u && record[3] == 0u &&
                    ((flags >> 3) & 3u) == 1u &&
                    ((flags >> 2) & 1u) == 1u &&
                    ((flags >> 11) & 1u) == 0u)
                    ++found;
            }
            thing = csb_v1_dungeon_f0159_get_next_thing_pc34(&dungeon,
                thing);
        }
        if (found != 1) {
            fprintf(stderr, "Atari door-closing sensor mismatch: %d\n", found);
            csb_v1_dungeon_free(&dungeon);
            return 5;
        }
    }
    csb_v1_dungeon_free(&dungeon);
    puts("Original Atari ornament doors start open; west sensor targets G0196 door with CLEAR");
    return 0;
}
