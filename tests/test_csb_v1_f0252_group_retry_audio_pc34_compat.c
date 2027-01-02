/* ReDMCSB TIMELINE.C F0252 C60/C61 raw group-retry audio. */
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_audio_runtime_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failed;

#define CHECK(condition, message) do { \
    if (!(condition)) { ++failed; fprintf(stderr, "FAIL: %s\n", message); } \
} while (0)

static void put_le16(unsigned char *bytes, int offset, unsigned short value)
{
    bytes[offset] = (unsigned char)(value & 0xffu);
    bytes[offset + 1] = (unsigned char)(value >> 8);
}

static unsigned short get_le16(const unsigned char *bytes, int offset)
{
    return (unsigned short)(bytes[offset] |
                            ((unsigned short)bytes[offset + 1] << 8));
}

static void make_dungeon(CSB_V1_DungeonData *dungeon, unsigned char *raw,
                         size_t raw_size)
{
    const unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);

    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 2;
    dungeon->level_heights[0] = 1;
    dungeon->square_bytes = 1;
    dungeon->square_first_thing_base = 64;
    dungeon->square_first_thing_count = 2;
    dungeon->thing_data_bases[THING_TYPE_GROUP] = 72;
    dungeon->thing_type_counts[THING_TYPE_GROUP] = 1;
    raw[0] = (unsigned char)((1u << 5) | 0x10u);
    raw[1] = (unsigned char)((1u << 5) | 0x10u);
    put_le16(raw, 60, 0u);
    put_le16(raw, 62, 1u);
    put_le16(raw, 64, group);
    put_le16(raw, 66, THING_ENDOFLIST);
    put_le16(raw, 72, THING_ENDOFLIST);
    raw[76] = 9u;
    raw[77] = 0xffu;
    put_le16(raw, 78, 40u);
    put_le16(raw, 86, 7u);
}

/* word_order: 0 low byte first, 1 Atari ST, 2 Atari ST saved by an older Firestaff
 * with the two bytes of C.Slot the other way round. */
static void run_retry(int audible, int word_order)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[112];
    const unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);
    uint32_t requests_before;

    make_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    if (word_order) profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 0;
    profile.party_y = 0;
    memset(&event, 0, sizeof(event));
    event.type = audible ? DM1_EVENT_MOVE_GROUP_AUDIBLE
                         : DM1_EVENT_MOVE_GROUP_SILENT;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 1;
    event.b_mapY = 0;
    event.c_cell = (unsigned char)(word_order == 1 ? group >> 8 : group);
    event.c_effect = (unsigned char)(word_order == 1 ? group : group >> 8);
    requests_before = profile.audio_runtime.totalRequests;

    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "raw C60/C61 timer enters the live CSB timeline");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "F0252 consumes the raw C60/C61 timer");
    CHECK(get_le16(raw, 64) == THING_ENDOFLIST &&
              get_le16(raw, 66) == group,
          "F0252 commits the linked raw C04 relocation before audio");
    if (word_order) return; /* the Atari ST has its own sound numbers */
    if (audible) {
        CHECK(profile.audio_runtime.totalRequests == requests_before + 2u &&
                  profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
                  profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_BUZZ,
              "C61 publishes the source buzz alongside F0267 movement audio");
    } else {
        CHECK(profile.audio_runtime.totalRequests == requests_before + 1u &&
                  profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
                  profile.audio_runtime.lastPlayedSoundIndex != CSB_V1_SOUND_NONE &&
                  profile.audio_runtime.lastPlayedSoundIndex != CSB_V1_SOUND_BUZZ,
              "C60 retains F0267 movement audio without the C61 buzz");
    }
}

static void run_offparty_retry(int audible)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[128];
    const unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);

    make_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = 2;
    dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 2;
    dungeon.square_first_thing_base = 96;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 112;
    raw[0] = 0x20u;
    raw[1] = 0x20u;
    raw[2] = 0x30u;
    raw[3] = 0x30u;
    put_le16(raw, 76, 0u);
    put_le16(raw, 78, 0u);
    put_le16(raw, 80, 0u);
    put_le16(raw, 82, 1u);
    put_le16(raw, 96, group);
    put_le16(raw, 98, THING_ENDOFLIST);
    put_le16(raw, 112, THING_ENDOFLIST);
    raw[116] = 9u;
    raw[117] = 0xffu;
    put_le16(raw, 118, 40u);
    put_le16(raw, 126, 7u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 0;
    memset(&event, 0, sizeof(event));
    event.type = audible ? DM1_EVENT_MOVE_GROUP_AUDIBLE
                         : DM1_EVENT_MOVE_GROUP_SILENT;
    event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
    event.b_mapX = 1;
    event.c_cell = (unsigned char)(group & 0xffu);
    event.c_effect = (unsigned char)(group >> 8);
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "off-party C60/C61 timer dispatches");
    CHECK(get_le16(raw, 96) == THING_ENDOFLIST &&
              get_le16(raw, 98) == group,
          "off-party C60/C61 relocates its C04");
    CHECK(profile.audio_runtime.totalRequests == 0u,
          "F0252 and F0267 reject prioritized sound on the off-party map");
}

/* A group that cannot arrive waits in C60 without an ACTIVE_GROUP. The slot
 * used to survive, and F0194/F0195 then failed at the next map change. */
static void run_blocked_retry_releases_active_group(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[112];
    const unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);

    make_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 1;
    profile.party_y = 0;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = group;
    profile.active_group_state[0].cells = 0xffu;
    profile.active_group_state[0].directions = 0x00aau;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_MOVE_GROUP_SILENT;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 1;
    event.c_cell = (unsigned char)(group & 0xffu);
    event.c_effect = (unsigned char)(group >> 8);
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "blocked C60 timer dispatches");
    CHECK(get_le16(raw, 64) == THING_ENDOFLIST &&
              get_le16(raw, 66) == THING_ENDOFLIST,
          "the blocked group waits outside the map");
    CHECK(profile.active_group_state_count == 0u &&
              !profile.active_group_state[0].valid,
          "F0184 releases the ACTIVE_GROUP of the waiting group");
    CHECK((get_le16(raw, 86) & 0x0300u) == 0x0200u,
          "F0184 writes the live facing back to the group");
    CHECK(csb_v1_runtime_f0194_remove_all_active_groups_pc34(&profile) >= 0,
          "the next map change can run F0194");
}

int main(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[112];
    const unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);

    run_blocked_retry_releases_active_group();
    for (int order = 0; order < 3; ++order) run_retry(0, order);
    for (int order = 0; order < 3; ++order) run_retry(1, order);
    run_offparty_retry(0);
    run_offparty_retry(1);

    make_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    put_le16(raw, 64, THING_ENDOFLIST);
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_MOVE_GROUP_AUDIBLE;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 1;
    event.b_mapY = 0;
    event.c_cell = (unsigned char)(group & 0xffu);
    event.c_effect = (unsigned char)(group >> 8);
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.audio_runtime.totalRequests == 0u,
          "stale C61 owner fails closed without publishing buzz audio");
    return failed ? 1 : 0;
}
