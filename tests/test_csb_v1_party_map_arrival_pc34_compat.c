/* ReDMCSB GAMELOOP.C:58-63 / NEWMAP.C F0003 / MOVESENS.C F0267:
 * a cross-map stair handoff runs destination F0276 after the map switch,
 * with the new facing and without a source square. */
#include "csb_v1_runtime_pc34_compat.h"
#include "dm1_v1_input_command_queue_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static void word(unsigned char *raw, int offset, unsigned value)
{
    raw[offset] = (unsigned char)value;
    raw[offset + 1] = (unsigned char)(value >> 8);
}

int main(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_InputCommandRuntimeResult result;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    unsigned char raw[128];
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 1u << 5, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[0] = dungeon.level_widths[1] = 3;
    dungeon.level_heights[0] = dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.map_levels[1] = 1;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 88;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 90;
    dungeon.thing_type_counts[3] = 1;
    /* Enter down stairs at map 0 (0,1). The corresponding map 1
     * stairs has an east-facing exit and a directional party sensor. */
    raw[1] = 3u << 5;
    raw[10] = (3u << 5) | 0x04u | 0x10u;
    word(raw, 82, 0); /* map 1 column 0 cumulative thing index */
    word(raw, 88, 3u << 10);
    word(raw, 90, 0xfffeu);
    word(raw, 92, DM1_SENSOR_FLOOR_PARTY | (2u << 7));
    word(raw, 94, (DM1_EFFECT_SET << 3) | (3u << 7));
    word(raw, 96, (2u << 6)); /* target (2,0) */
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = profile.party_y = 0;
    profile.party_dir = CSB_V1_DIR_SOUTH;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    if (!DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
            &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0) ||
        csb_v1_runtime_process_input_queue(&profile, &queue, 0, 0, 0, &result) != 1 ||
        !result.stair_transition_applied || profile.current_level != 1 ||
        profile.party_x != 0 || profile.party_y != 1 || profile.party_dir != 1 ||
        !result.deferred_new_party_map_index_valid ||
        result.deferred_new_party_map_index != 1 ||
        !result.sensor_destination_add_checked || result.sensor_trigger_count != 1 ||
        result.sensor_last_type != DM1_SENSOR_FLOOR_PARTY ||
        result.sensor_event_count != 1 || profile.timeline_queue.eventCount != 1 ||
        DM1_MAP_TIME_MAP(profile.timeline_queue.events[0].map_time) != 1) {
        fputs("FAIL: cross-map arrival must process the destination party sensor once\n", stderr);
        return 1;
    }
    puts("PASS: cross-map stair arrival processes destination sensor with new facing");
    return 0;
}
