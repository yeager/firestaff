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
    struct DM1_Event_V1 queued;

    memset(&queued, 0, sizeof(queued));
    queued.type = DM1_EVENT_MOVE_PROJECTILE;
    queued.map_time = DM1_MAP_TIME_MAKE(event->mapIndex, event->fireAtTick);
    queued.priority = (unsigned char)event->aux0;
    queued.b_mapX = (unsigned char)event->mapX;
    queued.b_mapY = (unsigned char)event->mapY;
    queued.c_cell = (unsigned char)event->cell;
    queued.c_effect = (unsigned char)event->aux3;
    CHECK(csb_v1_runtime_add_timeline_event(profile, &queued) >= 0,
          "C49 move enters the live CSB timeline");
}

int main(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat first_move;
    unsigned char raw[112];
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
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[3] = 72;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 80;
    dungeon.thing_type_counts[5] = 1;
    memset(raw, (unsigned char)(1u << 5), 9u);
    raw[square_offset(0, 0)] = (unsigned char)(6u << 5);
    raw[square_offset(1, 0)] = (unsigned char)((1u << 5) | 0x10u);
    put_le16(raw, 60 + 1 * 2, 0u);
    put_le16(raw, 66, (unsigned short)(3u << 10));
    put_le16(raw, 72, 0xfffeu);
    put_le16(raw, 74,
             (unsigned short)((27u << 7) | DM1_SENSOR_FLOOR_OBJECT));
    put_le16(raw, 76, (unsigned short)((DM1_EFFECT_SET << 3) | (1u << 6)));
    put_le16(raw, 78, sensor_target(0, 0, 0));
    put_le16(raw, 80, 0xfffeu);
    put_le16(raw, 82, 7u /* C05 weapon subtype maps to G0237 object type 27 */);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    /* F0064 must measure this C004 impact from the live party, not from the
     * default Prison handoff pose used by runtime_init(). */
    profile.party_x = 0;
    profile.party_y = 0;
    profile.dungeon_handle = &dungeon;
    memset(&input, 0, sizeof(input));
    memset(&first_move, 0, sizeof(first_move));
    input.category = PROJECTILE_CATEGORY_KINETIC;
    input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = 2;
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
          "C49 projectile owns an object for C004 placement");
    queue_projectile_move(&profile, &first_move);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "first C49 boundary advances the projectile");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "second C49 boundary materializes the object on C004");
    CHECK(profile.projectiles.count == 0,
          "C49 impact consumes the projectile");
    {
        int16_t sound = CSB_V1_SOUND_NONE, volume = 0;
        const CsbV1Pc34SoundSpec *spec =
            csb_v1_audio_runtime_pc34_sound_spec(CSB_V1_SOUND_SWITCH);
        CHECK(profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
              profile.audio_runtime.totalRequests == 2u &&
              profile.audio_runtime.totalCompletedPlays == 1u &&
              csb_v1_audio_runtime_completed_play_details_at(
                  &profile.audio_runtime, 1u, &sound, &volume) &&
              sound == CSB_V1_SOUND_METALLIC_THUD && volume == 3 &&
              spec && spec->priority == 15u,
              "F0064: the weapon's loud thud wins over the soft C004 switch");
    }
    CHECK((raw[square_offset(0, 0)] & 0x04u) != 0 &&
              profile.last_timeline_dispatch.count >= 2 &&
              profile.last_timeline_dispatch.records[1].eventType == DM1_EVENT_FAKEWALL,
          "Audible C004 dispatches its ordinary remote square event in the same tick");

    printf("PASSED: %d\nFAILED: %d\n", passed, failed);
    return failed ? 1 : 0;
}
