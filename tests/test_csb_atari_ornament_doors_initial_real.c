#include "csb_v1_csbwin_viewport_graphics_map.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "csb_v1_runtime_pc34_compat.h"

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
                if ((csb_v1_dungeon_get_raw_square(
                        &dungeon, 0, 1, 12) >> 5) == 0 &&
                    ((thing >> 14) & 3u) == 2u &&
                    ((target >> 6) & 31u) == 19u &&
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
    {
        CSB_V1_RuntimeProfile profile;
        int before = csb_v1_dungeon_get_raw_square(&dungeon, 0, 19, 2);

        /* This C001 is on a wall. ReDMCSB MOVESENS.C F0275 admits a
         * leader's click on its southeast face, then F0272/F0268 queue
         * CLEAR for the remote door and TIMELINE.C F0241 steps it. */
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 1;
        profile.party_y = 13;
        profile.party_dir = CSB_V1_DIR_NORTH;
        profile.champion_count = 1;
        profile.leader_index = 0;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.LeaderIndex = 0;
        profile.party_state.LeaderHandThing = 0xffffu;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.PartyMapX = 1;
        profile.party_state.PartyMapY = 13;
        profile.party_state.PartyDirection = CSB_V1_DIR_NORTH;
        csb_v1_dungeon_set_current_level(0);
        if ((before & 0xe7) != 0x80 ||
            csb_v1_runtime_trigger_wall_ornament_click_runtime_hand(
                &profile, 1, 12, 2) != 1 ||
            profile.timeline_queue.eventCount != 1) {
            fputs("Atari ornament-door wall click did not queue CLEAR\n", stderr);
            csb_v1_dungeon_free(&dungeon);
            return 6;
        }
        {
            const struct DM1_Event_V1 *event =
                &profile.timeline_queue.events[
                    profile.timeline_queue.timeline[0]];
            if (event->type != DM1_EVENT_DOOR ||
                event->b_mapX != 19u || event->b_mapY != 2u ||
                event->c_effect != DM1_EFFECT_CLEAR ||
                DM1_MAP_TIME_MAP(event->map_time) != 0u ||
                DM1_MAP_TIME_TIME(event->map_time) != 1u) {
                fputs("Atari ornament-door C001 event identity mismatch\n", stderr);
                csb_v1_dungeon_free(&dungeon);
                return 7;
            }
        }
        /* Source sensor Value=1 delays the C01 event by one game tick. */
        int ticked = csb_v1_runtime_tick_v1(&profile);
        if (ticked == 1) ticked = csb_v1_runtime_tick_v1(&profile);
        int after = csb_v1_dungeon_get_raw_square(&dungeon, 0, 19, 2);
        if (ticked != 1 || (after & 7) <= (before & 7)) {
            fprintf(stderr, "Atari ornament door did not begin closing: tick=%d before=%x after=%x time=%u queue=%d\n",
                ticked, before, after, profile.game_time,
                profile.timeline_queue.eventCount);
            csb_v1_dungeon_free(&dungeon);
            return 8;
        }
        for (unsigned step = 1u; step < 4u; ++step)
            if (csb_v1_runtime_tick_v1(&profile) != 1) {
                fputs("Atari ornament door animation tick failed\n", stderr);
                csb_v1_dungeon_free(&dungeon);
                return 9;
            }
        if ((csb_v1_dungeon_get_raw_square(&dungeon, 0, 19, 2) & 7) != 4 ||
            profile.timeline_queue.eventCount != 0) {
            fputs("Atari ornament door did not finish closing\n", stderr);
            csb_v1_dungeon_free(&dungeon);
            return 10;
        }
    }
    csb_v1_dungeon_free(&dungeon);
    puts("Original Atari C001 queues CLEAR and closes the G0196 door");
    return 0;
}
