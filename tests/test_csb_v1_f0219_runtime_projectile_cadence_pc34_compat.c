/* Structural source comparison, not an original-executable capture.
 * ReDMCSB PROJEXPL.C F0219:755-760: S20E/S21E adds one on all maps;
 * MEDIA183 A31/A35/F31 compares the restored SOURCE CurrentMap with the
 * PartyMapIndex (MOVESENS.C F0267:439,892-898).
 * Exercise the actual CSB C49 dispatcher and requeue owner through both
 * ordinary movement and an original-format C05 crossing. */
#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_projectile_speed_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failures;

static void check(int condition, const char *label, int variant,
                  int crossing, int party_map, int global_mode)
{
    if (!condition) {
        fprintf(stderr, "FAIL %s variant%d crossing%d partyMap%d global%d\n",
                label, variant, crossing, party_map, global_mode);
        ++failures;
    }
}

static void word(unsigned char *raw, int offset, unsigned value)
{
    raw[offset] = (unsigned char)value;
    raw[offset + 1] = (unsigned char)(value >> 8);
}

static void fixture(CSB_V1_RuntimeProfile *profile,
                    CSB_V1_DungeonData *dungeon, unsigned char raw[160],
                    int crossing)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, 160);
    dungeon->level_count = 2;
    dungeon->level_widths[0] = dungeon->level_widths[1] = 3;
    dungeon->level_heights[0] = dungeon->level_heights[1] = 3;
    dungeon->level_offsets[1] = 9;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = 160;
    dungeon->square_first_thing_base = 100;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[1] = 140;
    dungeon->thing_type_counts[1] = 1;
    for (int i = 0; i < 18; ++i) raw[i] = 0x20;
    if (crossing) {
        raw[3] = 0xb8; /* open C05 map0(1,0) -> map1(0,0) */
        word(raw, 78, 0);
        word(raw, 100, 0x0400);
        word(raw, 140, 0xfffe);
        word(raw, 142, 0); /* object/party-capable scope */
        word(raw, 144, 0x0100);
    }
    csb_v1_runtime_init(profile, NULL);
    profile->chaos_magic.magic_initialized = 1;
    profile->dungeon_handle = dungeon; /* borrowed test-owned fixture */
    profile->dungeon_seed = 0x0219c49u;
    profile->party_x = profile->party_y = 2;
}

static void run_case(CSB_V1_VariantId variant, int all_maps_full_speed,
                     int crossing, int party_map, int global_mode)
{
    static CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    unsigned char raw[160], tp_before[6];
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    struct DM1_Event_V1 event;
    int slot = -1;

    fixture(&profile, &dungeon, raw, crossing);
    profile.variant_id = variant;
    profile.current_level = party_map;
    memcpy(tp_before, raw + 140, 6);
    csb_v1_projectile_speed_normalization_set(global_mode);
    memset(&input, 0, sizeof(input));
    input.category = PROJECTILE_CATEGORY_KINETIC;
    input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.mapIndex = 0;
    input.mapX = input.mapY = 1;
    input.cell = 0;
    input.direction = 0;
    input.kineticEnergy = input.attack = input.launcherStrength = 30;
    input.stepEnergy = 1;
    input.associatedThing = -1;
    int created = F0810_PROJECTILE_Create_Compat(
        &input, &profile.projectiles, &slot, &first);
    check(created && slot == 0, "create actual C14", variant,
          crossing, party_map, global_mode);
    if (!created) goto cleanup;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_MOVE_PROJECTILE;
    event.map_time = DM1_MAP_TIME_MAKE(0, first.fireAtTick);
    event.priority = (unsigned char)first.aux0;
    event.b_mapX = (unsigned char)first.mapX;
    event.b_mapY = (unsigned char)first.mapY;
    event.c_cell = (unsigned char)first.cell;
    event.c_effect = (unsigned char)first.aux3;
    int queued = csb_v1_runtime_add_timeline_event(&profile, &event);
    check(queued >= 0, "queue real C49", variant,
          crossing, party_map, global_mode);
    if (queued < 0) goto cleanup;
    profile.game_time = first.fireAtTick;
    profile.timeline_queue.gameTick = profile.game_time;
    unsigned processed_tick = profile.game_time;
    int advanced = csb_v1_runtime_tick_v1(&profile);
    const struct ProjectileInstance_Compat *projectile =
        &profile.projectiles.entries[slot];
    int destination = crossing ? 1 : 0;
    /* F0267 restores the input projectile's original current map before
     * F0219 adds its delay. Do not derive the oracle from the destination. */
    unsigned delay = all_maps_full_speed || input.mapIndex == party_map ? 1u : 3u;
    unsigned due = processed_tick + delay;
    check(advanced == 1 && profile.game_time == processed_tick + 1,
          "one actual dispatcher tick", variant, crossing, party_map, global_mode);
    check(profile.projectiles.count == 1 && projectile->reserved3 &&
          projectile->mapIndex == destination && projectile->mapY == 0 &&
          projectile->mapX == (crossing ? 0 : 1),
          "retained C14 reaches actual source destination", variant,
          crossing, party_map, global_mode);
    check(projectile->scheduledAtTick == (int)due,
          "C14 clock follows source edition and original current map and party map", variant,
          crossing, party_map, global_mode);
    int matches = 0;
    for (int i = 0; i < profile.timeline_queue.maxEvents; ++i) {
        const struct DM1_Event_V1 *next = &profile.timeline_queue.events[i];
        if (next->type != DM1_EVENT_MOVE_PROJECTILE) continue;
        ++matches;
        check(DM1_MAP_TIME_TIME(next->map_time) == due &&
              DM1_MAP_TIME_MAP(next->map_time) == destination &&
              next->b_mapX == projectile->mapX &&
              next->b_mapY == projectile->mapY &&
              next->c_cell == projectile->cell && next->priority == slot,
              "native queue successor matches the C14 owner and source clock",
              variant, crossing, party_map, global_mode);
    }
    check(matches == 1 && profile.timeline_queue.eventCount == 1,
          "one retained C49 successor", variant, crossing, party_map, global_mode);
    check(memcmp(tp_before, raw + 140, 6) == 0,
          "C05 payload is unchanged", variant, crossing, party_map, global_mode);
cleanup:
    profile.dungeon_handle = NULL; /* cleanup must not free borrowed stack data */
    csb_v1_runtime_cleanup(&profile);
}

int main(void)
{
    static const struct {
        CSB_V1_VariantId variant;
        int all_maps_full_speed;
    } editions[] = {
        {CSB_V1_VARIANT_ST20_EN, 1},
        {CSB_V1_VARIANT_ST21_EN, 1},
        {CSB_V1_VARIANT_AMIGA31_EN, 0},
        {CSB_V1_VARIANT_AMIGA31_MULTI, 0},
        {CSB_V1_VARIANT_AMIGA35_EN, 0},
        {CSB_V1_VARIANT_AMIGA35_MULTI, 0},
        {CSB_V1_VARIANT_FMTOWNS_EN, 0},
        {CSB_V1_VARIANT_FMTOWNS_JA, 0}
    };
    int old_mode = csb_v1_projectile_speed_normalization_get();
    for (unsigned e = 0; e < sizeof(editions) / sizeof(editions[0]); ++e)
        for (int crossing = 0; crossing <= 1; ++crossing)
            for (int party_map = 0; party_map <= 1; ++party_map)
                for (int global_mode = 0; global_mode <= 1; ++global_mode)
                    run_case(editions[e].variant, editions[e].all_maps_full_speed,
                             crossing, party_map, global_mode);
    csb_v1_projectile_speed_normalization_set(old_mode);
    printf("CSB F0219 runtime source cadence: 64 cases, %d failures\n", failures);
    return failures ? 1 : 0;
}
