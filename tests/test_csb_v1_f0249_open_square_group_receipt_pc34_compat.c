/* ReDMCSB TIMELINE.C F0249 C04-first open-square admission. */
#include "csb_v1_runtime_pc34_compat.h"
#include "dm1_v1_c15_layout_pc34_compat.h"
#include "dm1_v1_c25_owner_receipt_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failed;

#define CHECK(condition, message) do { \
    if (condition) printf("  PASS: %s\n", message); \
    else { ++failed; printf("  FAIL: %s\n", message); } \
} while (0)

static void put_le16(unsigned char *bytes, int offset, unsigned short value)
{
    bytes[offset] = (unsigned char)(value & 0xffu);
    bytes[offset + 1] = (unsigned char)(value >> 8);
}

static unsigned short read_le16(const unsigned char *bytes)
{
    return (unsigned short)(bytes[0] | ((unsigned short)bytes[1] << 8));
}

/* F0249 snapshots Next before F0267 relinks each resident C10. */
static void test_open_square_resident_objects(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[160];
    unsigned short teleporter = (unsigned short)(THING_TYPE_TELEPORTER << 10);
    unsigned short first = (unsigned short)(THING_TYPE_JUNK << 10);
    unsigned short second = (unsigned short)(first | 1u);

    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 64;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 80;
    dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 96;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 2;
    raw[0] = 0xb0u; /* Closed C08 with C05 -> C10 -> C10. */
    raw[1] = 0x30u; /* Destination has a Thing-list slot. */
    put_le16(raw, 60, 0u);
    put_le16(raw, 62, 1u);
    put_le16(raw, 64, teleporter);
    put_le16(raw, 66, THING_ENDOFLIST);
    put_le16(raw, 80, first);
    put_le16(raw, 82, 0x6001u); /* Everything scope, target (1, 0). */
    put_le16(raw, 84, 0u);
    put_le16(raw, 96, second);
    put_le16(raw, 98, 0u);
    put_le16(raw, 100, THING_ENDOFLIST);
    put_le16(raw, 102, 0u);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_TELEPORTER;
    event.c_effect = DM1_EFFECT_SET;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "C08 SET dispatches resident objects");
    CHECK(read_le16(raw + 80) == THING_ENDOFLIST &&
              read_le16(raw + 66) == first &&
              read_le16(raw + 96) == second &&
              read_le16(raw + 100) == THING_ENDOFLIST,
          "F0249 moves both linked C10 records in source order");
}

/* F0003 puts a C22 event in the timeline before the groups of a new level, at
 * most once in 500 ticks, and only on Atari ST and Amiga. */
static void test_level_load_event(void)
{
    CSB_V1_RuntimeProfile profile;
    int n;

    memset(&profile, 0, sizeof(profile));
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.current_level = 4;
    profile.game_time = 19u;
    n = profile.timeline_queue.eventCount;
    csb_v1_runtime_native_level_load_event(&profile, 1);
    CHECK(profile.timeline_queue.eventCount == n + 1 &&
              profile.timeline_queue.events[0].type == DM1_EVENT_CPSE &&
              profile.timeline_queue.events[0].map_time ==
                  DM1_MAP_TIME_MAKE(4, 22u),
          "a loaded game gets C22 three ticks later");
    profile.game_time = 520u;
    csb_v1_runtime_native_level_load_event(&profile, 0);
    CHECK(profile.timeline_queue.eventCount == n + 1,
          "500 ticks after the last one there is no new C22");
    profile.game_time = 521u;
    csb_v1_runtime_native_level_load_event(&profile, 0);
    CHECK(profile.timeline_queue.eventCount == n + 2,
          "after more than 500 ticks there is");
    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile.game_time = 5000u;
    csb_v1_runtime_native_level_load_event(&profile, 0);
    CHECK(profile.timeline_queue.eventCount == n + 2,
          "FM Towns has no C22");
}

/* A teleporter opens under a group and sends it to the party's map. F0267
 * calls F0183 there, and F0179(false) gives the group its first pose with
 * five draws of a single creature of type 2 (Atari ST 2.1, returns to
 * 0x17c6e), before F0180 queues its C37. */
static void test_open_square_group_reaches_party_map(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[176];
    unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);
    uint32_t seed;
    int i, active = -1, draws = 0;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.level_widths[1] = 9;
    dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 1;
    dungeon.map_creature_type_count[1] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 100;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 110;
    dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 120;
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    raw[0] = 0xb0u;              /* Closed C05 with the group on it. */
    raw[1] = 0x30u;              /* Its target on map 1. */
    for (i = 2; i < 10; ++i) raw[i] = 0x20u;
    raw[10] = 2u;                /* Map 1 admits creature type 2. */
    for (i = 0; i < 10; ++i) put_le16(raw, 76 + 2 * i, i ? i > 1 ? 2 : 1 : 0);
    put_le16(raw, 100, (unsigned short)(THING_TYPE_TELEPORTER << 10));
    put_le16(raw, 102, THING_ENDOFLIST);
    put_le16(raw, 110, group);
    put_le16(raw, 112, 0x6000u); /* Everything, target (0, 0). */
    put_le16(raw, 114, 0x0100u); /* Map 1. */
    put_le16(raw, 120, THING_ENDOFLIST);
    put_le16(raw, 122, THING_ENDOFLIST);
    raw[124] = 2u;
    raw[125] = 0xffu;
    put_le16(raw, 126, 100u);
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 1;
    profile.party_x = 8;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = seed = 1u;
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_TELEPORTER;
    event.c_effect = DM1_EFFECT_SET;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              read_le16(raw + 102) == group,
          "the opened C05 sends its group to the party's map");
    while (seed != profile.csbwin_random_seed && draws < 100) {
        seed = seed * 0xbb40e62du + 11u;
        ++draws;
    }
    CHECK(draws == 5, "F0183 draws the first pose, and nothing else is drawn");
    for (i = 0; i < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++i)
        if (profile.active_group_state[i].valid &&
            profile.active_group_state[i].group_thing == group) active = i;
    CHECK(active >= 0, "the group is active on the party's map");
    if (draws != 5) printf("  drawn: %d\n", draws);
}

/* A single approaching creature (behaviour 7) steps east into an open C05 that
 * sends it straight back to its own square, faced south. F0267 then returns FALSE and F0209
 * still calls F0206, so the creature faces the way it stepped. */
static void test_group_returned_by_teleporter_turns(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[176];
    unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);
    int i, direction = -1;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 9;
    dungeon.level_heights[0] = 1;
    dungeon.map_creature_type_count[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 100;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 110;
    dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 120;
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    for (i = 0; i < 9; ++i) raw[i] = 0x20u;
    raw[0] = 0x30u;              /* The group's square. */
    raw[1] = 0xb8u;              /* Open C05 with its record. */
    raw[9] = 2u;
    for (i = 0; i < 9; ++i) put_le16(raw, 76 + 2 * i, i > 1 ? 2 : i);
    put_le16(raw, 100, group);
    put_le16(raw, 102, (unsigned short)(THING_TYPE_TELEPORTER << 10));
    put_le16(raw, 110, THING_ENDOFLIST);
    put_le16(raw, 112, 0x7800u); /* Everything, faced south, target (0, 0). */
    put_le16(raw, 120, THING_ENDOFLIST);
    put_le16(raw, 122, THING_ENDOFLIST);
    raw[124] = 2u;
    raw[125] = 0xffu;
    put_le16(raw, 126, 100u);
    put_le16(raw, 134, 0x0107u); /* Behaviour 7, facing east. */
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 3;
    profile.champion_count = 1;
    profile.game_time = 100u;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 1u;
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = group;
    profile.active_group_state[0].cells = 0xffu;
    profile.active_group_state[0].directions = 1u;
    profile.active_group_state[0].target_map_x = 3;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              read_le16(raw + 100) == group,
          "the C05 sends the group back to its own square");
    for (i = 0; i < CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++i)
        if (profile.active_group_state[i].valid &&
            profile.active_group_state[i].group_thing == group)
            direction = profile.active_group_state[i].directions & 3;
    CHECK(direction == 1, "and F0206 turns it east all the same");
    if (direction != 1) printf("  direction: %d\n", direction);
}

/* A worm with active group number 2 steps from the party's map into a C05 to a
 * map that refuses its type. F0188 then runs with the other map as the current
 * one, where F0145 returns the record's byte: the active group number. So three
 * of four dropped pieces lie in cell 2, and only the fourth in a drawn cell.
 * way 1: the C05 leads into a wall, as 9(21,24) and 9(25,3) of the original do.
 * way 2: a pit opens under the worm instead, and it survives the fall.
 * way 3: the same pit, but the party is below. The worm is not active, and F0145
 * takes its cells (2) for an ACTIVE_GROUP number: a freed one that held 1.
 * way 4: the map below admits the worm, but the party stands in the way. The
 * fall hurts it all the same (F0191 comes first), and it waits as C60. */
static void test_refused_active_group_drops_by_its_number(int way)
{
    const int want = way == 3 ? 1 : 2;
    int seed, i, drops = 0, in_cell = 0, removed = 0, hurt = 0, waits = 0;

    for (seed = 1; seed <= 24; ++seed) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        struct DM1_Event_V1 event;
        unsigned char raw[176];
        unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);
        unsigned short thing;

        memset(&dungeon, 0, sizeof(dungeon));
        memset(raw, 0, sizeof(raw));
        dungeon.raw_data = raw;
        dungeon.raw_size = (int)sizeof(raw);
        dungeon.level_count = 2;
        dungeon.level_widths[0] = 9;
        dungeon.level_heights[0] = 1;
        dungeon.level_widths[1] = 1;
        dungeon.level_heights[1] = 1;
        dungeon.level_offsets[1] = 11;
        dungeon.map_levels[1] = 1;
        dungeon.map_creature_type_count[0] = 1;
        dungeon.map_creature_type_count[1] = 1;
        dungeon.square_bytes = 1;
        dungeon.square_first_thing_base = 100;
        dungeon.square_first_thing_count = 4;
        dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 110;
        dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
        dungeon.thing_data_bases[THING_TYPE_GROUP] = 120;
        dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
        dungeon.thing_data_bases[THING_TYPE_JUNK] = 140;
        dungeon.thing_type_counts[THING_TYPE_JUNK] = 6; /* F0166 keeps three. */
        for (i = 0; i < 9; ++i) raw[i] = 0x20u;
        raw[0] = 0x30u;
        raw[1] = 0xb8u;
        raw[9] = 15u;            /* Map 0 admits worms, */
        raw[11] = way == 1 ? 0x00u : 0x20u;
        if (way >= 2) raw[0] = 0x50u; /* Closed C02. */
        raw[12] = way == 4 ? 15u : 2u; /* map 1 only type 2. */
        for (i = 0; i < 10; ++i) put_le16(raw, 76 + 2 * i, i > 1 ? 2 : i);
        put_le16(raw, 100, group);
        put_le16(raw, 102, (unsigned short)(THING_TYPE_TELEPORTER << 10));
        put_le16(raw, 104, THING_NONE);
        put_le16(raw, 106, THING_NONE);
        put_le16(raw, 110, THING_ENDOFLIST);
        put_le16(raw, 112, 0x6000u);
        put_le16(raw, 114, 0x0100u);
        put_le16(raw, 120, THING_ENDOFLIST);
        put_le16(raw, 122, THING_ENDOFLIST);
        raw[124] = 15u;
        raw[125] = 0xffu;
        put_le16(raw, 126, 100u);
        put_le16(raw, 134, 0x0107u);
        for (i = 0; i < 6; ++i) put_le16(raw, 140 + 4 * i, THING_NONE);
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = CSB_V1_VARIANT_ST21_EN;
        profile.dungeon_handle = &dungeon;
        profile.party_x = 3;
        profile.champion_count = 1;
        profile.game_time = 100u;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = (uint32_t)seed * 7919u;
        memset(&event, 0, sizeof(event));
        event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
        event.type = way >= 2 ? DM1_EVENT_PIT : DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        event.c_effect = way >= 2 ? DM1_EFFECT_SET : 0;
        profile.active_group_state[2].valid = 1;
        profile.active_group_state[2].group_thing = group;
        profile.active_group_state[2].cells = 0xffu;
        profile.active_group_state[2].directions = 1u;
        profile.active_group_state[2].target_map_x = 3;
        if (way >= 3) {
            memset(&profile.active_group_state[2], 0,
                   sizeof(profile.active_group_state[2]));
            profile.freed_active_group_cells[2] = 1u;
            profile.current_level = 1;
            profile.party_x = 0;
            profile.party_y = 0;
            raw[125] = 2u;
        }
        (void)csb_v1_runtime_add_timeline_event(&profile, &event);
        (void)csb_v1_runtime_tick_v1(&profile);
        removed += read_le16(raw + 120) == THING_NONE;
        hurt += read_le16(raw + 126) < 100u;
        for (i = 0; i < DM1_EVENT_MAX_COUNT; ++i)
            waits += profile.timeline_queue.events[i].type ==
                DM1_EVENT_MOVE_GROUP_SILENT;
        thing = raw[11] & 0x10u ? read_le16(raw + 102 +
            (raw[0] & 0x10u ? 2 : 0)) : THING_ENDOFLIST;
        for (i = 0; i < 4 && thing != THING_ENDOFLIST; ++i) {
            ++drops;
            in_cell += thing >> 14 == want;
            thing = read_le16(raw + 140 + 4 * (thing & 0x3ffu));
        }
    }
    if (way == 4) {
        CHECK(!removed && hurt >= 20 && waits == 24,
              "a worm that falls onto the party is hurt and waits");
        if (hurt < 20 || waits != 24)
            printf("  %d removed, %d hurt, %d wait\n", removed, hurt, waits);
        return;
    }
    CHECK(removed == 24, "a map that refuses worms removes the group");
    CHECK(drops >= 24 && in_cell * 10 >= drops * 7,
          "F0188 drops in the cell of the active group number");
}

/* way 0: a pit opens under a flying creature (type 3) and two things. The
 * creature stays. F0249 counts two things but starts its walk at the creature,
 * so only the first thing falls.
 * way 1: it opens under a worm that the map below refuses. F0189 takes the worm
 * away through F0267, so the C007 creature sensor on the square acts, once. */
static void test_pit_opens_under_group_with_company(int way)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    unsigned char raw[176];
    const unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);
    const unsigned short junk = (unsigned short)(THING_TYPE_JUNK << 10);
    int i;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 2;
    dungeon.level_widths[0] = 9;
    dungeon.level_heights[0] = 1;
    dungeon.level_widths[1] = 1;
    dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = 11;
    dungeon.map_levels[1] = 1;
    dungeon.map_creature_type_count[0] = 1;
    dungeon.map_creature_type_count[1] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 100;
    dungeon.square_first_thing_count = 4;
    dungeon.thing_data_bases[THING_TYPE_SENSOR] = 110;
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 1;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 120;
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 140;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 6;
    for (i = 0; i < 9; ++i) raw[i] = 0x20u;
    raw[0] = 0x50u;              /* Closed C02. */
    raw[9] = way ? 15u : 3u;
    raw[11] = 0x20u;
    raw[12] = way ? 2u : 3u;
    for (i = 0; i < 10; ++i) put_le16(raw, 76 + 2 * i, i > 0);
    put_le16(raw, 100, way ? (unsigned short)(THING_TYPE_SENSOR << 10) : group);
    for (i = 1; i < 4; ++i) put_le16(raw, 100 + 2 * i, THING_NONE);
    put_le16(raw, 110, group);
    put_le16(raw, 112, 7u);      /* C007, as 265 on 6(7,17) of the original. */
    put_le16(raw, 114, 0x00a4u); /* Once only. */
    put_le16(raw, 116, 0x0100u);
    put_le16(raw, 120, way ? THING_ENDOFLIST : junk);
    put_le16(raw, 122, THING_ENDOFLIST);
    raw[124] = way ? 15u : 3u;
    raw[125] = 0xffu;
    put_le16(raw, 126, 100u);
    for (i = 0; i < 6; ++i) put_le16(raw, 140 + 4 * i, THING_NONE);
    if (!way) {
        put_le16(raw, 140, (unsigned short)(junk | 1u));
        put_le16(raw, 144, THING_ENDOFLIST);
    }
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 3;
    profile.game_time = 100u;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 1u;
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_PIT;
    event.c_effect = DM1_EFFECT_SET;
    (void)csb_v1_runtime_add_timeline_event(&profile, &event);
    (void)csb_v1_runtime_tick_v1(&profile);
    if (way) {
        CHECK(read_le16(raw + 120) == THING_NONE &&
                  (read_le16(raw + 112) & 0x7fu) == 0u,
              "the creature sensor notices that the refused worm is gone");
        return;
    }
    CHECK(read_le16(raw + 100) == group &&
              read_le16(raw + 120) == (unsigned short)(junk | 1u) &&
              read_le16(raw + 144) == THING_ENDOFLIST,
          "the creature and the last thing stay over the open pit");
    CHECK((raw[11] & 0x10u) != 0u && read_le16(raw + 102) == junk &&
              read_le16(raw + 140) == THING_ENDOFLIST,
          "the first thing falls");
}

/* F0217 removes a Ven or Ful Bomb that goes off at a creature (way 0). A flask
 * of something else drops (way 1). */
static void test_bomb_at_creature_is_used_up(int way)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    unsigned char raw[176];
    const unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);
    const unsigned short flask = (unsigned short)(THING_TYPE_POTION << 10);
    int i, slot = -1;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 9;
    dungeon.level_heights[0] = 1;
    dungeon.map_creature_type_count[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 100;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 120;
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    dungeon.thing_data_bases[THING_TYPE_POTION] = 140;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    for (i = 0; i < 9; ++i) raw[i] = 0x20u;
    raw[1] = 0x30u;
    raw[9] = 15u;
    for (i = 0; i < 9; ++i) put_le16(raw, 76 + 2 * i, i > 1);
    put_le16(raw, 100, group);
    put_le16(raw, 102, THING_NONE);
    put_le16(raw, 120, THING_ENDOFLIST);
    put_le16(raw, 122, THING_ENDOFLIST);
    raw[124] = 15u;
    raw[125] = 0xffu;
    put_le16(raw, 126, 500u);
    put_le16(raw, 140, THING_ENDOFLIST);
    put_le16(raw, 142, way ? 0x0647u : 0x0347u);
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 7;
    profile.party_y = 0;
    profile.game_time = 100u;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 1u;
    memset(&input, 0, sizeof(input));
    memset(&first, 0, sizeof(first));
    input.category = PROJECTILE_CATEGORY_KINETIC;
    input.subtype = way ? PROJECTILE_SUBTYPE_KINETIC_ARROW
                        : PROJECTILE_SUBTYPE_POISON_CLOUD;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION;
    input.mapX = 2;
    input.cell = 3;
    input.direction = 3;
    input.kineticEnergy = 100;
    input.attack = 20;
    input.stepEnergy = 1;
    input.potionPower = way ? 0 : 0x47;
    input.currentTick = (int)profile.game_time;
    input.associatedThing = flask;
    CHECK(F0810_PROJECTILE_Create_Compat(&input, &profile.projectiles, &slot,
                                         &first) == 1,
          "a flask flies at a creature");
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, first.fireAtTick);
    event.type = DM1_EVENT_MOVE_PROJECTILE;
    event.priority = (uint8_t)first.aux0;
    event.b_mapX = (uint8_t)first.mapX;
    event.b_mapY = (uint8_t)first.mapY;
    event.c_cell = (uint8_t)first.cell;
    event.c_effect = (uint8_t)first.aux3;
    (void)csb_v1_runtime_add_timeline_event(&profile, &event);
    for (i = 0; i < 6 && profile.projectiles.count; ++i)
        (void)csb_v1_runtime_tick_v1(&profile);
    CHECK(profile.projectiles.count == 0 &&
              profile.explosions.count == (way ? 0 : 1),
          "the flask hits the creature, and a bomb goes off");
    if (way)
        CHECK((read_le16(raw + 120) & 0x3fffu) == flask,
              "a flask that is no bomb drops");
    else
        CHECK(read_le16(raw + 120) == THING_ENDOFLIST &&
                  read_le16(raw + 140) == THING_NONE,
              "F0217 uses the bomb up");
}

/* A native C15/C25 pair follows a single open C05. A stale owner
 * fingerprint must leave the square and event unchanged. */
static void test_open_square_explosion(int stale)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    struct ExplosionInstance_Compat *explosion;
    unsigned char raw[160];
    unsigned short teleporter = (unsigned short)(THING_TYPE_TELEPORTER << 10);
    unsigned short thing = (unsigned short)((THING_TYPE_EXPLOSION << 10) | 0x4000u);
    int receipt, index, matches = 0;

    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 64;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 80;
    dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
    dungeon.thing_data_bases[THING_TYPE_EXPLOSION] = 96;
    dungeon.thing_type_counts[THING_TYPE_EXPLOSION] = 1;
    raw[0] = 0xb0u;
    raw[1] = 0x30u;
    put_le16(raw, 60, 0u);
    put_le16(raw, 62, 1u);
    put_le16(raw, 64, teleporter);
    put_le16(raw, 66, THING_ENDOFLIST);
    put_le16(raw, 80, thing);
    put_le16(raw, 82, 0x6401u); /* Relative rotation +1, all scope. */
    put_le16(raw, 84, 0u);
    put_le16(raw, 96, THING_ENDOFLIST);
    raw[98] = 0u;
    raw[99] = 42u;
    if (stale == 2) {
        dungeon.thing_type_counts[THING_TYPE_EXPLOSION] = 2;
        put_le16(raw, 66, (unsigned short)(THING_TYPE_EXPLOSION << 10 | 1));
        put_le16(raw, 100, THING_ENDOFLIST);
        raw[102] = 0u;
        raw[103] = 17u;
    }
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    CHECK(dm1_v1_c25_owner_receipt_pack_pc34(thing, 17, &receipt),
          "C25 packs exact C15 owner");
    explosion = &profile.explosions.entries[0];
    memset(explosion, 0, sizeof(*explosion));
    explosion->slotIndex = 0;
    explosion->reserved0 = 1;
    explosion->cell = 1;
    explosion->attack = 42;
    explosion->scheduledAtTick = 20;
    explosion->sourceC25Priority = receipt;
    explosion->sourceC15Fingerprint = dm1_v1_c15_layout_fingerprint_pc34(raw + 96, 4);
    if (stale == 1) explosion->sourceC15Fingerprint ^= 1u;
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, 20);
    event.type = DM1_EVENT_EXPLOSION;
    event.c_cell = 1;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C25 queued before opening C08");
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_TELEPORTER;
    event.c_effect = DM1_EFFECT_SET;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1, "C08 opens");
    for (int i = 0; i < profile.timeline_queue.eventCount; ++i) {
        index = profile.timeline_queue.timeline[i];
        if (profile.timeline_queue.events[index].type == DM1_EVENT_EXPLOSION &&
            profile.timeline_queue.events[index].b_mapX == (stale ? 0 : 1) &&
            profile.timeline_queue.events[index].c_cell == (stale ? 1 : 2) &&
            DM1_MAP_TIME_TIME(profile.timeline_queue.events[index].map_time) == 20)
            ++matches;
    }
    CHECK(matches == 1 && explosion->mapX == (stale ? 0 : 1) &&
              explosion->cell == (stale ? 1 : 2) &&
              read_le16(raw + 80) == (stale ? thing : THING_ENDOFLIST) &&
              read_le16(raw + 66) == (stale == 2 ? (THING_TYPE_EXPLOSION << 10 | 1) :
                  stale ? THING_ENDOFLIST : (thing ^ 0xc000u)) &&
              (stale != 2 || (read_le16(raw + 100) == THING_ENDOFLIST &&
                               raw[103] == 17u)),
          "C15, C25 and list move together only for a valid owner");
    if (!stale) {
        unsigned short moved;
        unsigned char priority;
        CHECK(dm1_v1_c25_owner_receipt_unpack_pc34(
                  explosion->sourceC25Priority, &moved, &priority) &&
                  moved == (unsigned short)(thing ^ 0xc000u) && priority == 17 &&
                  explosion->sourceC15Fingerprint ==
                      dm1_v1_c15_layout_fingerprint_pc34(raw + 96, 4),
              "C25 retains priority and updated C15 cell identity");
    }
}

/* F0263 changes direction and relative cell; F0249 updates the same
 * C48/C49 without rescheduling. A stale C14 EventIndex cannot move it. */
static void test_open_square_projectile(int stale, int absolute)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    struct ProjectileInstance_Compat *projectile;
    unsigned char raw[160];
    unsigned short teleporter = (unsigned short)(THING_TYPE_TELEPORTER << 10);
    unsigned short thing = (unsigned short)((THING_TYPE_PROJECTILE << 10) | 0x4000u);
    int event_index, matches = 0;
    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 64;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 80;
    dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
    dungeon.thing_data_bases[THING_TYPE_PROJECTILE] = 96;
    dungeon.thing_type_counts[THING_TYPE_PROJECTILE] = 1;
    raw[0] = 0xb0u;
    raw[1] = 0x30u;
    put_le16(raw, 60, 0u);
    put_le16(raw, 62, 1u);
    put_le16(raw, 64, teleporter);
    put_le16(raw, 66, THING_ENDOFLIST);
    put_le16(raw, 80, thing);
    put_le16(raw, 82, (unsigned short)(0x6401u | (absolute ? 0x1000u : 0u)));
    put_le16(raw, 84, 0u);
    put_le16(raw, 96, THING_ENDOFLIST);
    put_le16(raw, 98, 0xff00u);
    raw[100] = 40;
    raw[101] = 30;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    if (stale == 2) {
        /* Appending to this C15 would rewrite its fingerprinted Next. */
        dungeon.thing_data_bases[THING_TYPE_EXPLOSION] = 112;
        dungeon.thing_type_counts[THING_TYPE_EXPLOSION] = 1;
        put_le16(raw, 66, (unsigned short)(THING_TYPE_EXPLOSION << 10));
        put_le16(raw, 112, THING_ENDOFLIST);
        raw[114] = 0u;
        raw[115] = 42u;
    }
    projectile = &profile.projectiles.entries[0];
    memset(projectile, 0, sizeof(*projectile));
    projectile->slotIndex = 0;
    projectile->reserved3 = 1;
    projectile->reserved1 = 0xff00;
    projectile->cell = 1;
    projectile->direction = 2;
    projectile->kineticEnergy = 40;
    projectile->attack = 30;
    projectile->scheduledAtTick = 20;
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, 20);
    event.type = DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS;
    event.c_cell = 1;
    event_index = csb_v1_runtime_add_timeline_event(&profile, &event);
    CHECK(event_index >= 0, "C48 queued before opening C08");
    put_le16(raw, 102, (unsigned short)(event_index + (stale == 1 ? 1 : 0)));
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_TELEPORTER;
    event.c_effect = DM1_EFFECT_SET;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1, "C08 opens for C14");
    for (int i = 0; i < profile.timeline_queue.eventCount; ++i) {
        int index = profile.timeline_queue.timeline[i];
        struct DM1_Event_V1 *e = &profile.timeline_queue.events[index];
        if (index == event_index && e->type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
            e->b_mapX == (stale ? 0 : 1) &&
            e->c_cell == (stale || absolute ? 1 : 2) &&
            DM1_MAP_TIME_TIME(e->map_time) == 20) ++matches;
    }
    CHECK(matches == 1 && projectile->mapX == (stale ? 0 : 1) &&
              projectile->cell == (stale || absolute ? 1 : 2) &&
              projectile->direction == (stale ? 2 : absolute ? 1 : 3) &&
              read_le16(raw + 80) == (stale ? thing : THING_ENDOFLIST) &&
              read_le16(raw + 66) == (stale == 2 ? (THING_TYPE_EXPLOSION << 10) :
                  stale ? THING_ENDOFLIST : absolute ? thing : (thing ^ 0xc000u)) &&
              (stale != 2 || read_le16(raw + 112) == THING_ENDOFLIST),
          "C14 and its original C48 relocate with source rotation, or reject stale owner");
}

/* F0163 appends C10 after an existing C15. Its Next changes, but
 * the authenticated C15/C25 owner must remain usable afterward. */
static void test_open_square_c15_link_refresh(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    struct ExplosionInstance_Compat *explosion;
    unsigned char raw[160];
    unsigned short teleporter = (unsigned short)(THING_TYPE_TELEPORTER << 10);
    unsigned short junk = (unsigned short)(THING_TYPE_JUNK << 10);
    unsigned short c15 = (unsigned short)(THING_TYPE_EXPLOSION << 10);
    int receipt;
    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 64;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 80;
    dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 96;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    dungeon.thing_data_bases[THING_TYPE_EXPLOSION] = 112;
    dungeon.thing_type_counts[THING_TYPE_EXPLOSION] = 1;
    raw[0] = 0xb0u;
    raw[1] = 0x30u;
    put_le16(raw, 60, 0u);
    put_le16(raw, 62, 1u);
    put_le16(raw, 64, teleporter);
    put_le16(raw, 66, c15);
    put_le16(raw, 80, junk);
    put_le16(raw, 82, 0x6001u);
    put_le16(raw, 84, 0u);
    put_le16(raw, 96, THING_ENDOFLIST);
    put_le16(raw, 98, 0u);
    put_le16(raw, 112, THING_ENDOFLIST);
    raw[114] = 0u;
    raw[115] = 42u;
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    CHECK(dm1_v1_c25_owner_receipt_pack_pc34(c15, 17, &receipt),
          "C15 link fixture has an owner");
    explosion = &profile.explosions.entries[0];
    memset(explosion, 0, sizeof(*explosion));
    explosion->slotIndex = 0;
    explosion->reserved0 = 1;
    explosion->attack = 42;
    explosion->mapX = 1;
    explosion->sourceC25Priority = receipt;
    explosion->sourceC15Fingerprint = dm1_v1_c15_layout_fingerprint_pc34(raw + 112, 4);
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_TELEPORTER;
    event.c_effect = DM1_EFFECT_SET;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1, "C08 opens before C10 append");
    CHECK(read_le16(raw + 112) == junk &&
              explosion->sourceC15Fingerprint == dm1_v1_c15_layout_fingerprint_pc34(raw + 112, 4) &&
              explosion->sourceC25Priority == receipt,
          "C15 Next fingerprint follows C10 append without changing C25 owner");
}

/* F0373/F0374 can unlink or append after an existing C15. Its
 * mutable Next must not invalidate the otherwise unchanged C25 owner. */
static void test_hand_c15_link_refresh(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct ExplosionInstance_Compat *explosion;
    unsigned char raw[160];
    unsigned short c15 = (unsigned short)(THING_TYPE_EXPLOSION << 10);
    unsigned short junk = (unsigned short)(THING_TYPE_JUNK << 10);
    unsigned short grabbed = THING_NONE;
    int receipt;
    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 64;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 96;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    dungeon.thing_data_bases[THING_TYPE_EXPLOSION] = 112;
    dungeon.thing_type_counts[THING_TYPE_EXPLOSION] = 1;
    raw[0] = 0x30u;
    raw[1] = 0x20u;
    put_le16(raw, 60, 0u);
    put_le16(raw, 62, 1u);
    put_le16(raw, 64, c15);
    put_le16(raw, 112, junk);
    raw[114] = 0u;
    raw[115] = 42u;
    put_le16(raw, 96, THING_ENDOFLIST);
    put_le16(raw, 98, 29u);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderHandThing = THING_NONE;
    profile.leader_index = 0;
    CHECK(dm1_v1_c25_owner_receipt_pack_pc34(c15, 17, &receipt),
          "hand fixture binds C15 owner");
    explosion = &profile.explosions.entries[0];
    memset(explosion, 0, sizeof(*explosion));
    explosion->slotIndex = 0;
    explosion->reserved0 = 1;
    explosion->attack = 42;
    explosion->sourceC25Priority = receipt;
    explosion->sourceC15Fingerprint = dm1_v1_c15_layout_fingerprint_pc34(raw + 112, 4);
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 0;
    profile.party_dir = 0;
    CHECK(csb_v1_runtime_grab_floor_object_for_view_cell_pc34(&profile, 0, &grabbed) &&
              grabbed == junk && read_le16(raw + 112) == THING_ENDOFLIST &&
              explosion->sourceC15Fingerprint == dm1_v1_c15_layout_fingerprint_pc34(raw + 112, 4),
          "pickup refreshes C15 Next fingerprint");
    CHECK(csb_v1_runtime_drop_leader_hand_for_view_cell_pc34(&profile, 0) &&
              read_le16(raw + 112) == junk &&
              explosion->sourceC15Fingerprint == dm1_v1_c15_layout_fingerprint_pc34(raw + 112, 4) &&
              explosion->sourceC25Priority == receipt,
          "drop refreshes C15 Next without changing C25 owner");
}

int main(void)
{
    test_level_load_event();
    test_open_square_group_reaches_party_map();
    test_group_returned_by_teleporter_turns();
    test_refused_active_group_drops_by_its_number(0);
    test_refused_active_group_drops_by_its_number(1);
    test_refused_active_group_drops_by_its_number(2);
    test_refused_active_group_drops_by_its_number(3);
    test_refused_active_group_drops_by_its_number(4);
    test_pit_opens_under_group_with_company(0);
    test_pit_opens_under_group_with_company(1);
    test_bomb_at_creature_is_used_up(0);
    test_bomb_at_creature_is_used_up(1);
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_F0175GroupThingReceiptPc34 group_receipt;
    CSB_V1_F0249OpenSquareGroupReceiptPc34 receipt;
    struct DM1_Event_V1 event;
    unsigned char raw[160];
    unsigned short teleporter = (unsigned short)(THING_TYPE_TELEPORTER << 10);
    unsigned short group = (unsigned short)(THING_TYPE_GROUP << 10);

    memset(&profile, 0, sizeof(profile));
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 2;
    dungeon.level_heights[0] = 1;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 64;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_TELEPORTER] = 80;
    dungeon.thing_type_counts[THING_TYPE_TELEPORTER] = 1;
    dungeon.thing_data_bases[THING_TYPE_GROUP] = 96;
    dungeon.thing_type_counts[THING_TYPE_GROUP] = 1;
    raw[0] = 0xb8u; /* Open C08 teleporter square with a Thing list. */
    raw[1] = 0x20u; /* Open corridor destination. */
    put_le16(raw, 60, 0u);
    put_le16(raw, 62, 1u);
    put_le16(raw, 64, teleporter);
    put_le16(raw, 66, THING_NONE);
    put_le16(raw, 80, group);
    put_le16(raw, 82, 0x2001u); /* Creature scope, target (1, 0). */
    put_le16(raw, 84, 0u);
    put_le16(raw, 96, THING_ENDOFLIST);
    put_le16(raw, 98, THING_ENDOFLIST);
    raw[100] = 3u;
    put_le16(raw, 110, 0u);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;

    CHECK(csb_v1_runtime_f0175_group_thing_receipt_pc34(
              &dungeon, 0, 0, 0, &group_receipt) == 1 &&
              group_receipt.group_thing == group,
          "fixture exposes the C04 after the C05 through the raw Thing chain");
    CHECK(csb_v1_runtime_f0249_open_square_group_receipt_pc34(
              &profile, 5, 0, 0, 0, &receipt) == 1,
          "F0249 admits the linked C04 first on a real open C08 square");
    CHECK(receipt.valid && receipt.group_thing == group &&
              receipt.group_record_offset == 96 && receipt.square_type == 5 &&
              receipt.group_record_fnv1a != 0u,
          "F0249 receipt preserves raw C04 identity before movement");

    raw[0] = 0xb0u; /* Closed C08 with the same source Thing chain. */
    memset(&event, 0, sizeof(event));
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.type = DM1_EVENT_TELEPORTER;
    event.b_mapX = 0u;
    event.b_mapY = 0u;
    event.c_effect = DM1_EFFECT_SET;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "C08 SET dispatches the loaded F0249 source square");
    CHECK((raw[0] & 0x08u) != 0u && read_le16(raw + 80) == THING_ENDOFLIST &&
              read_le16(raw + 66) == group,
          "F0249 moves the admitted C04 before later open-square consumers");

    put_le16(raw, 80, THING_ENDOFLIST);
    CHECK(csb_v1_runtime_f0249_open_square_group_receipt_pc34(
              &profile, 5, 0, 0, 0, &receipt) == 0,
          "an open C08 without a linked C04 fails closed");

    test_hand_c15_link_refresh();
    test_open_square_resident_objects();
    test_open_square_c15_link_refresh();
    test_open_square_explosion(0);
    test_open_square_explosion(1);
    test_open_square_explosion(2);
    test_open_square_projectile(0, 0);
    test_open_square_projectile(0, 1);
    test_open_square_projectile(1, 0);
    test_open_square_projectile(2, 0);
    printf("csb F0249 open-square group receipt: %s\n",
           failed ? "FAIL" : "PASS");
    return failed ? 1 : 0;
}
