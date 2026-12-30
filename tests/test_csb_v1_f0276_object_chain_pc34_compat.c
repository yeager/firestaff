#include "csb_v1_runtime_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "memory_combat_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int passed;
static int failed;

#define CHECK(condition, message) do { \
    if (condition) { ++passed; printf("  PASS: %s\n", message); } \
    else { ++failed; printf("  FAIL: %s\n", message); } \
} while (0)

static void put_le16(unsigned char *bytes, int offset, unsigned short value)
{
    bytes[offset] = (unsigned char)(value & 0xffu);
    bytes[offset + 1] = (unsigned char)(value >> 8);
}

static unsigned short get_le16(const unsigned char *bytes, int offset)
{
    return (unsigned short)(bytes[offset] | ((unsigned short)bytes[offset + 1] << 8));
}

static int square_offset(int x, int y)
{
    return x * 3 + y;
}

static unsigned short sensor_target(int x, int y, int cell)
{
    return (unsigned short)(((cell & 3) << 4) |
                            ((x & 0x1f) << 6) |
                            ((y & 0x1f) << 11));
}

static void queue_projectile_move(CSB_V1_RuntimeProfile *profile,
                                  const struct TimelineEvent_Compat *event)
{
    struct DM1_Event_V1 timeline_event;

    memset(&timeline_event, 0, sizeof(timeline_event));
    timeline_event.type = DM1_EVENT_MOVE_PROJECTILE;
    timeline_event.map_time = DM1_MAP_TIME_MAKE(event->mapIndex,
                                                 event->fireAtTick);
    timeline_event.priority = (unsigned char)event->aux0;
    timeline_event.b_mapX = (unsigned char)event->mapX;
    timeline_event.b_mapY = (unsigned char)event->mapY;
    timeline_event.c_cell = (unsigned char)event->cell;
    timeline_event.c_effect = (unsigned char)event->aux3;
    CHECK(csb_v1_runtime_add_timeline_event(profile, &timeline_event) >= 0,
          "C49 move is queued through the live CSB timeline");
}

int main(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat first_move;
    unsigned char raw[128];
    int slot = -1;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 3;
    dungeon.level_heights[0] = 3;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[1] = 72;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[3] = 80;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 88;
    dungeon.thing_type_counts[5] = 1;
    memset(raw, (unsigned char)(1u << 5), 9u);
    raw[square_offset(0, 0)] = (unsigned char)(6u << 5);
    raw[square_offset(1, 0)] = (unsigned char)((5u << 5) | 0x18u);
    raw[square_offset(2, 0)] = (unsigned char)((1u << 5) | 0x10u);
    put_le16(raw, 60 + 1 * 2, 0u);
    put_le16(raw, 60 + 2 * 2, 1u);
    put_le16(raw, 66, (unsigned short)(3u << 10));
    put_le16(raw, 68, 0xfffeu);
    put_le16(raw, 72, 0xfffeu);
    put_le16(raw, 74, (unsigned short)(2u | (2u << 13)));
    put_le16(raw, 76, 0u);
    put_le16(raw, 80, (unsigned short)(1u << 10));
    put_le16(raw, 82, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    /* A one-tick Remote.Value would leave a wrong event in the queue. */
    put_le16(raw, 84, (unsigned short)((DM1_EFFECT_HOLD << 3) | (1u << 7)));
    put_le16(raw, 86, sensor_target(0, 0, 0));
    put_le16(raw, 88, 0xfffeu);
    put_le16(raw, 90, 27u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;

    memset(&input, 0, sizeof(input));
    memset(&first_move, 0, sizeof(first_move));
    input.category = PROJECTILE_CATEGORY_KINETIC;
    input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = 1;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 0;
    input.direction = 0;
    input.kineticEnergy = 10;
    input.attack = 20;
    input.launcherStrength = 20;
    input.stepEnergy = 1;
    input.associatedThing = (int)(5u << 10);
    CHECK(F0810_PROJECTILE_Create_Compat(&input, &profile.projectiles,
                                         &slot, &first_move) == 1 && slot == 0,
          "C49 projectile owns a real-format associated object");
    queue_projectile_move(&profile, &first_move);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "first C49 boundary advances the live projectile");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "second C49 boundary materializes the associated object");
    CHECK(profile.projectiles.count == 0,
          "wall impact consumes the projectile before object routing");
    CHECK(get_le16(raw, 66) == (unsigned short)(3u << 10) &&
              get_le16(raw, 80) == (unsigned short)(1u << 10) &&
              get_le16(raw, 72) == 0xfffeu,
          "C001 and C05 remain at the object source square");
    CHECK(get_le16(raw, 68) == (unsigned short)(5u << 10) &&
              get_le16(raw, 88) == 0xfffeu,
          "F0267 routes the object through the object-scope C05 target");
    /* F0215:258 passes CM2 as the source square, so F0267 resolves the
     * teleporter first and runs F0276 only on the final square. */
    CHECK(profile.timeline_queue.eventCount == 0 &&
              raw[square_offset(0, 0)] == (unsigned char)(6u << 5),
          "C001 on the teleporter square never sees the landing object");

    printf("PASSED: %d\nFAILED: %d\n", passed, failed);
    return failed ? 1 : 0;
}
