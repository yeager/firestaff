/* Structural source comparison, not a retail binary capture.
 * GROUP.C F0202:1524-1533 + DUNGEON.C F0139:1050-1079: actual C37
 * movement must depend on target-map admission, not a creature whitelist. */
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int passed,failed;
#define CHECK(c,m) do {if(c)++passed;else{++failed;fprintf(stderr,"FAIL %s\n",m);}}while(0)

static void test_put_le16(uint8_t *buf, int offset, uint16_t value)
{
    buf[offset + 0] = (uint8_t)(value & 0xffu);
    buf[offset + 1] = (uint8_t)((value >> 8) & 0xffu);
}

static uint16_t test_get_le16(const uint8_t *buf, int offset)
{
    return (uint16_t)(buf[offset + 0] | ((uint16_t)buf[offset + 1] << 8));
}

static int real_format_square_offset(int x, int y)
{
    return x * 3 + y;
}

static void make_real_format_square_event_dungeon(CSB_V1_DungeonData *dungeon,
                                                  uint8_t *raw,
                                                  size_t raw_size)
{
    size_t i;

    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    for (i = 0; i < raw_size; ++i) {
        raw[i] = (uint8_t)(1u << 5); /* C01_ELEMENT_CORRIDOR */
    }
}

/* Census the complete bounded original-format Thing chains, including
 * a C04 behind its structural C05, rather than only testing two squares. */
static int group_owners(const CSB_V1_DungeonData *dungeon)
{
    int owners = 0;
    for (int x = 0; x < 3; ++x) for (int y = 0; y < 3; ++y) {
        int thing = csb_v1_dungeon_get_first_thing(dungeon, 0, x, y);
        int guard = 0;
        if (thing < 0 && (csb_v1_dungeon_get_raw_square(dungeon, 0, x, y) & 0x10))
            return -1;
        while (thing >= 0 && thing != 0xfffe && thing != 0xffff) {
            int type, index, size;
            const uint8_t *record = csb_v1_dungeon_get_thing_record(
                dungeon, (uint16_t)thing, &type, &index, &size);
            if (++guard > 2 || !record || size < 2) return -1;
            if (type == 4 && index == 0) ++owners;
            thing = test_get_le16(record, 0);
        }
    }
    return owners;
}

/* away: the party is on another map, where F0202 asks for the type of G0380's
 * thing (BUG0_67). With nothing handled yet that is door 0, and byte 4 from
 * there is the first byte of door 1. group_known: G0380 is this Demon. */
static void run_target_admission(int admits_creature, int away,
                                 int variant, uint16_t door1_next,
                                 int group_known)
{
    /* A second map descriptor and three more columns move the lists. */
    const int columns = away ? 76 : 60, lists = away ? 32 : 0;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    uint8_t *raw = calloc(192, 1);
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C37 wary teleporter admission --\n");

    CHECK(dungeon && raw, "owned fixture allocation succeeds");
    if (!dungeon || !raw) { free(dungeon); free(raw); return; }
    make_real_format_square_event_dungeon(dungeon, raw, 192);
    /* Install the same singleton used by M10's live F0164/F0163 owner.
     * Two slots deliberately require reuse of the emptied source row. */
    csb_v1_dungeon_set_current(dungeon);
    raw[real_format_square_offset(0, 1)] = 0u; /* only east is a legal exit */
    dungeon->square_first_thing_base = lists + 66;
    dungeon->square_first_thing_count = 2;
    dungeon->thing_data_bases[1] = lists + 70;
    dungeon->thing_type_counts[1] = 1;
    dungeon->thing_data_bases[4] = lists + 76;
    dungeon->thing_type_counts[4] = 1;
    /* F0139 metadata starts after the 3x3 bank at byte 9. Vary only
     * whether this same native Demon is admitted on the target map. */
    dungeon->map_creature_type_count[0] = away || admits_creature ? 1 : 0;
    if (away) {
        dungeon->thing_data_bases[0] = lists + 100;
        dungeon->thing_type_counts[0] = 2;
        test_put_le16(raw, lists + 100, 0xfffeu);
        test_put_le16(raw, lists + 102, 0u);
        test_put_le16(raw, lists + 104, door1_next);
        test_put_le16(raw, lists + 106, 0u);
        /* A second map, so that the party can be away. */
        dungeon->level_count = 2;
        dungeon->level_widths[1] = 3;
        dungeon->level_heights[1] = 3;
        dungeon->level_offsets[1] = lists + 110;
        for (int x = 0; x < 3; ++x)
            test_put_le16(raw, columns + 6 + x * 2, 2);
    }
    raw[9] = 22u; /* optional raw F0139 metadata entry */
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    test_put_le16(raw, columns + 0 * 2, 0);
    test_put_le16(raw, columns + 1 * 2, 1);
    test_put_le16(raw, columns + 2 * 2, 2);
    test_put_le16(raw, lists + 66, (uint16_t)(4u << 10));
    test_put_le16(raw, lists + 68, (uint16_t)(1u << 10));
    test_put_le16(raw, lists + 70, 0xfffeu);
    test_put_le16(raw, lists + 72, 0x2002u); /* C05 Scope includes groups. */
    test_put_le16(raw, lists + 74, 0u);      /* TargetMapIndex = 0. */
    test_put_le16(raw, lists + 76, 0xfffeu);
    test_put_le16(raw, lists + 78, 0xfffeu); /* GROUP.Slot is empty. */
    raw[lists + 80] = 22u; /* Demon: Properties high nibble B, wariness 11. */
    raw[lists + 81] = 0xffu;
    test_put_le16(raw, lists + 82, 40u);
    test_put_le16(raw, lists + 90, 0u); /* C0 wandering. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = dungeon;
    profile.current_level = away ? 1 : 0;
    if (away) {
        profile.variant_id = (CSB_V1_VariantId)variant;
        if (group_known) profile.g0380_group_thing = (uint16_t)(4u << 10);
    }
    profile.party_x = 2;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = away ? 6u : 29u; /* F0029 chooses east. */

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 wary-teleporter fixture queues the source event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 wary-teleporter fixture dispatches once");
    int group_x = admits_creature ? 2 : 0;
    CHECK(csb_v1_dungeon_get_first_thing(dungeon, 0, group_x, 0) ==
              (int)(4u << 10),
          "the same Demon follows the actual F0139 target-map admission");
    CHECK(csb_v1_dungeon_get_first_thing(dungeon, 0,
              admits_creature ? 0 : 2, 0) != (int)(4u << 10),
          "the original C04 has only the correctly admitted physical square");
    CHECK(group_owners(dungeon) == 1,
          "full bounded physical census retains exactly one original C04 owner");
    CHECK(raw[lists + 80] == 22u && test_get_le16(raw, lists + 82) == 40u,
          "admission does not replace the creature or alter its health");
    CHECK((raw[real_format_square_offset(0, 0)] & 0x10u) ==
              (admits_creature ? 0u : 0x10u),
          "live F0164 compacts the emptied source row and clears its flag");
    csb_v1_runtime_cleanup(&profile);
}

static void test_target_admission(int admits_creature)
{
    run_target_admission(admits_creature, 0, 0, 0, 0);
}

/* GROUP.C F0209 T0209058: a group that chases the party steps onto every
 * square F0202 admits. A door that slides up admits a creature no higher than
 * the gap, and a closed door one that is not material (seen on map 8 (10,27)
 * in the Atari ST original). type, state of the door, does it pass. */
static void test_chase_through_door(int type, int state, int passes)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    uint8_t *raw = calloc(192, 1);
    struct DM1_Event_V1 ev;
    int thing;
    CHECK(dungeon && raw, "chase fixture allocation succeeds");
    if (!dungeon || !raw) { free(dungeon); free(raw); return; }
    make_real_format_square_event_dungeon(dungeon, raw, 192);
    csb_v1_dungeon_set_current(dungeon);
    raw[real_format_square_offset(0, 1)] = 0u;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 2;
    dungeon->thing_data_bases[0] = 70;
    dungeon->thing_type_counts[0] = 1;
    dungeon->thing_data_bases[4] = 76;
    dungeon->thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] = (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((4u << 5) | 0x10u | (unsigned)state);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 2);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0u);
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0x0020u); /* Vertical */
    test_put_le16(raw, 76, 0xfffeu);
    test_put_le16(raw, 78, 0xfffeu);
    raw[80] = (uint8_t)type;
    raw[81] = 0xffu;
    test_put_le16(raw, 82, 40u);
    test_put_le16(raw, 90, 7u); /* C7 approach */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = dungeon;
    profile.party_x = 2;
    profile.party_y = 0;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 29u;
    profile.game_time = 200;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].target_map_x = 2;
    profile.active_group_state[0].target_map_y = 0;
    profile.active_group_state[0].cells = 0xff;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0 &&
          csb_v1_runtime_tick_v1(&profile) == 1, "the chase runs one tick");
    thing = csb_v1_dungeon_get_first_thing(dungeon, 0, 1, 0);
    CHECK(thing == 0 && test_get_le16(raw, 70) ==
              (passes ? (uint16_t)(4u << 10) : 0xfffeu),
          "a chasing group enters a door F0202 admits, and no other");
    CHECK(group_owners(dungeon) == 1, "the chase keeps one group");
    csb_v1_runtime_cleanup(&profile);
}

int main(void)
{
    test_chase_through_door(14, 3, 1); /* Vexirk, height 3 */
    test_chase_through_door(14, 4, 0);
    test_chase_through_door(0, 3, 0);
    test_chase_through_door(0, 1, 1);
    test_chase_through_door(19, 4, 1); /* not material */
    test_target_admission(0);
    test_target_admission(1);
    /* The Demon, type 22 = 0x16, may enter the target map in all of these. */
    run_target_admission(1, 1, CSB_V1_VARIANT_ST21_EN, 0x1605u, 0);
    run_target_admission(0, 1, CSB_V1_VARIANT_ST21_EN, 0x0516u, 0);
    run_target_admission(0, 1, CSB_V1_VARIANT_ST21_EN, 0xfffeu, 0);
    run_target_admission(1, 1, CSB_V1_VARIANT_ST21_EN, 0xfffeu, 1);
    run_target_admission(1, 1, CSB_V1_VARIANT_FMTOWNS_EN, 0x0516u, 0);
    printf("CSB F0202 live target admission: %d passed, %d failed\n",passed,failed);
    return failed?1:0;
}
