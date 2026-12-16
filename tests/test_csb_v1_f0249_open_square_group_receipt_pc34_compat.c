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
