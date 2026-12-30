/* CSBWin restored timer-queue to live-tick DSA regression.
 * Source: SaveGame.cpp:1844-1858; CSBCode.cpp ProcessTimers:6430-6470;
 * Timer.cpp ProcessTT_STONEROOM:2118-2185; DSA.cpp ProcessDSATimer6. */

#include "csb_v1_runtime_pc34_compat.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CSB_TEST_THING_TYPE_TEXTSTRING 2u

static void check(int condition, const char *message)
{
    if (condition) printf("PASS: %s\n", message);
    else {
        fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

static void put_le16(uint8_t *bytes, size_t offset, uint16_t value)
{
    bytes[offset] = (uint8_t)value;
    bytes[offset + 1u] = (uint8_t)(value >> 8);
}

static void put_le32(uint8_t *bytes, size_t offset, uint32_t value)
{
    bytes[offset] = (uint8_t)value;
    bytes[offset + 1u] = (uint8_t)(value >> 8);
    bytes[offset + 2u] = (uint8_t)(value >> 16);
    bytes[offset + 3u] = (uint8_t)(value >> 24);
}

static uint32_t fnv1a32(const uint8_t *bytes, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

/* TIMELINE.C F0255 CHANGE8_03_FIX frees consumed bones from
 * S21E onward. S20E only unlinks them, preserving F0164's ENDOfLIST. */
static void check_altar_bones_edition_ownership(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J,
        CSB_V1_VARIANT_FMTOWNS_EN
    };
    for (unsigned i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d = {0};
        struct DM1_Event_V1 event = {0};
        uint8_t raw[160] = {0};
        uint16_t bones = 10u << 10;
        d.level_count = 1;
        d.level_widths[0] = d.level_heights[0] = 1;
        d.level_offsets[0] = 80;
        d.square_bytes = 1;
        d.square_first_thing_base = 62;
        d.square_first_thing_count = 1;
        d.thing_data_bases[10] = 100;
        d.thing_type_counts[10] = 1;
        d.raw_data = raw;
        d.raw_size = sizeof(raw);
        raw[80] = 0x30;
        put_le16(raw, 62, bones);
        put_le16(raw, 100, 0xfffe);
        put_le16(raw, 102, 5u | (1u << 14));
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[i];
        p.dungeon_handle = &d;
        p.party_state_valid = 1;
        p.party_state.ChampionCount = 2;
        p.champion_count = 2;
        event.map_time = DM1_MAP_TIME_MAKE(0, p.game_time);
        event.type = DM1_EVENT_VI_ALTAR_REBIRTH;
        event.priority = 1;
        event.c_effect = 1;
        check(dm1v1_event_add(&p.timeline_queue, &event) >= 0 &&
                  csb_v1_runtime_tick_v1(&p) == 1 &&
                  /* F0164 releases the emptied square's first-Thing slot. */
                  raw[62] == 0xff && raw[63] == 0xff && raw[80] == 0x20 &&
                  raw[100] == ((variants[i] == CSB_V1_VARIANT_ST20_EN ||
                                   variants[i] == CSB_V1_VARIANT_ST_F20E ||
                                   variants[i] == CSB_V1_VARIANT_ST_F20J) ? 0xfe : 0xff) &&
                  raw[101] == 0xff,
              "F0255 consumes bones with edition-specific record ownership");
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
}

/* CSBWin Timer.cpp::ProcessLightLevelTimer uses the signed serialized
 * word and requeues a source-owned TT_LIGHT four ticks later. */
static void test_materialized_light_timer(CSB_V1_VariantId variant)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWin512TimerSummary *timer;
    int tick;
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = variant;
    profile.party_state_valid = 1;
    profile.current_level = 2;
    profile.party_state.MagicalLightAmount = 100;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_num_timer = 1u;
    profile.csbwin_timer_summary_count = 1u;
    profile.csbwin_timer_summary_total = 1u;
    profile.csbwin_max_timers = 1u;
    profile.csbwin_first_avail_timer = 1u;
    profile.csbwin_timer_queue_summary_count = 1u;
    profile.csbwin_timer_queue_summary_total = 1u;
    profile.csbwin_timer_queue[0] = 0u;
    timer = &profile.csbwin_timers[0];
    timer->valid = 1;
    timer->source_index = 0u;
    timer->function = DM1_EVENT_LIGHT;
    timer->ubyte6 = 0u;
    timer->ubyte7 = 3u;
    timer->level = 2u;
    timer->time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.MagicalLightAmount == 112 &&
              timer->function == DM1_EVENT_LIGHT &&
              timer->ubyte6 == 0u && timer->ubyte7 == 2u &&
              timer->time == 4u && profile.timeline_queue.eventCount == 1,
          "TT_LIGHT applies serialized power and retains its source timer");
    for (tick = 1; tick <= 4; ++tick) {
        profile.game_time = (uint32_t)tick;
        (void)csb_v1_runtime_tick_v1(&profile);
    }
    check(profile.party_state.MagicalLightAmount == 119 &&
              timer->function == DM1_EVENT_LIGHT && timer->ubyte7 == 1u &&
              timer->time == 8u,
          "TT_LIGHT requeues the next power four ticks later");
    for (tick = 5; tick <= 8; ++tick) {
        profile.game_time = (uint32_t)tick;
        (void)csb_v1_runtime_tick_v1(&profile);
    }
    check(profile.party_state.MagicalLightAmount == 124 &&
              profile.timeline_queue.eventCount == 0,
          "TT_LIGHT finishes the last step without a successor");
    csb_v1_runtime_cleanup(&profile);
}

static void test_csbwin_clock_boundary(void)
{
    CSB_V1_RuntimeProfile profile;
    csb_v1_runtime_init(&profile, NULL);
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.game_time = 0x00fffffeu;
    check(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.game_time == 0x00ffffffu,
          "CSBWin clock reaches the last representable queue time");
    check(csb_v1_runtime_tick_v1(&profile) == 0 &&
              profile.game_time == 0x00ffffffu,
          "CSBWin tick rejects clock overflow without changing time");
    check(csb_v1_runtime_f0446_begin_frame_pc34(&profile) == 0 &&
              csb_v1_runtime_f0446_end_frame_pc34(&profile) == 0 &&
              profile.game_time == 0x00ffffffu,
          "CSBWin frame path rejects clock overflow");
    csb_v1_runtime_cleanup(&profile);
}

static void test_rebirth_cloud_advance(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon = {0};
    struct DM1_Event_V1 altar = {0};
    uint8_t raw[128] = {0};

    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 80;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    raw[80] = 0x20u; /* Empty corridor. */
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.party_x = profile.party_y = profile.current_level = 0;
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    altar.type = DM1_EVENT_VI_ALTAR_REBIRTH;
    altar.c_effect = 2;
    check(dm1v1_event_add(&profile.timeline_queue, &altar) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "C13 creates the first rebirth cloud");
    profile.game_time = 5u;
    check(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_STRONG_EXPLOSION,
          "C100 advance requests the source strong explosion sound");
    check(profile.explosions.entries[0].explosionType == C101_EXPLOSION_REBIRTH_STEP2 &&
              profile.explosions.entries[0].scheduledAtTick == 6,
          "C100 advances to C101 for exactly one tick");
    profile.game_time = 6u;
    check(csb_v1_runtime_tick_v1(&profile) == 1 && profile.explosions.count == 0,
          "C101 retires the rebirth cloud after its single frame");
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);
}

static void test_materialized_altar_start(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWin512TimerSummary *timer;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_x = profile.party_y = profile.current_level = 0;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_num_timer = 1u;
    profile.csbwin_timer_summary_count = 1u;
    profile.csbwin_timer_summary_total = 1u;
    profile.csbwin_max_timers = 1u;
    profile.csbwin_first_avail_timer = 1u;
    profile.csbwin_timer_queue_summary_count = 1u;
    profile.csbwin_timer_queue_summary_total = 1u;
    profile.csbwin_timer_queue[0] = 0u;
    timer = &profile.csbwin_timers[0];
    timer->valid = 1;
    timer->source_index = 0u;
    timer->function = 13u;
    timer->ubyte5 = 10u; /* position 2, state 2 */
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              timer->ubyte5 == 9u && timer->time == 5u &&
              profile.timeline_queue.eventCount == 2 &&
              profile.explosions.count == 1 &&
              profile.explosions.entries[0].cell == 2 &&
              profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SPELL,
          "restored C13 state 2 creates cloud and sound and retains source timer at +5");
    csb_v1_runtime_cleanup(&profile);
}


/* CSBWin CSBCode.cpp:7533-7559 keeps the TIMER index on the champion
 * and adjusts that timer in place on a second damage display. Timer pool
 * indices and Firestaff event indices need not be equal. */
static void check_damage_timer_refresh(void)
{
    static CSB_V1_RuntimeProfile p;
    int event_index, ordinal;
    struct DM1_Event_V1 unrelated = {0};
    csb_v1_runtime_init(&p, NULL);
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_timer_summary_count = p.csbwin_timer_summary_total = 4;
    p.csbwin_timer_queue_summary_count = p.csbwin_timer_queue_summary_total = 2;
    p.csbwin_max_timers = 4;
    p.csbwin_num_timer = 2;
    p.csbwin_first_avail_timer = 0;
    p.csbwin_timer_queue[0] = 3;
    p.csbwin_timer_queue[1] = 1;
    p.csbwin_timers[1].valid = 1;
    p.csbwin_timers[1].source_index = 1;
    p.csbwin_timers[1].function = DM1_EVENT_HIDE_DAMAGE_RECEIVED;
    p.csbwin_timers[1].ubyte5 = 1;
    p.csbwin_timers[1].level = 2;
    p.csbwin_timers[1].time = 10;
    p.csbwin_timers[3].valid = 1;
    p.csbwin_timers[3].source_index = 3;
    p.csbwin_timers[3].function = DM1_EVENT_HIDE_DAMAGE_RECEIVED;
    p.csbwin_timers[3].level = 2;
    p.csbwin_timers[3].time = 9;
    p.current_level = 2;
    p.game_time = 6;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = p.champion_count = 2;
    p.party_state.Champions[1].CurrentHealth = 100;
    p.party_state.Champions[1].HideDamageReceivedEventIndex = 1;
    p.party_state.Champions[0].CurrentHealth = 100;
    p.party_state.Champions[0].MaximumHealth = 100;
    p.party_state.Champions[0].HideDamageReceivedEventIndex = 3;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 2,
          "materialize damage TIMER at source slot 3");
    unrelated.type = DM1_EVENT_HIDE_DAMAGE_RECEIVED;
    unrelated.priority = 1;
    unrelated.map_time = DM1_MAP_TIME_MAKE(2, 30);
    check(dm1v1_event_add(&p.timeline_queue, &unrelated) >= 0,
          "add independent runtime event beside restored TIMER");
    p.champion_pending_damage[0] = 4;
    check(csb_v1_runtime_tick_v1(&p) == 1,
          "apply repeated damage");
    event_index = -1;
    for (ordinal = 0; ordinal < p.timeline_queue.eventCount; ++ordinal) {
        int candidate = p.timeline_queue.timeline[ordinal];
        unsigned int slot = p.csbwin_timeline_event_queue_slot[candidate];
        if (slot < p.csbwin_timer_queue_summary_count &&
            p.csbwin_timer_queue[slot] == 3) event_index = candidate;
    }
    check(event_index >= 0 && p.timeline_queue.eventCount == 3 &&
              p.csbwin_timer_queue[0] == 1 &&
              p.party_state.Champions[0].HideDamageReceivedEventIndex == 3 &&
              p.csbwin_timers[3].time == 11 &&
              p.csbwin_timers[3].level == 2 &&
              event_index >= 0 && p.timeline_queue.events[event_index].map_time == DM1_MAP_TIME_MAKE(2, 11),
          "refresh original source TIMER and its mapped event without duplication");
    p.game_time = 9;
    check(csb_v1_runtime_tick_v1(&p) == 1 &&
              p.champion_display_damage[0] == 4,
          "damage display remains until refreshed time");
    p.game_time = 11;
    check(csb_v1_runtime_tick_v1(&p) == 1 &&
              p.champion_display_damage[0] == 0,
          "refreshed damage display expires");
    check(p.csbwin_num_timer == 0 &&
              p.csbwin_timer_queue_summary_count == 0 &&
              p.csbwin_timers[1].function == DM1_EVENT_NONE &&
              p.csbwin_timers[3].function == DM1_EVENT_NONE &&
              p.csbwin_first_avail_timer == 0 &&
              p.timeline_queue.eventCount == 1,
          "expired TT_12 releases both source TIMER handles, preserving unrelated event");
}

/* These scenarios replay one saved TIMER independently. Successful
 * TT_11/TT_12 dispatch deletes its native handle, so restore the queue
 * receipt before materializing the next scenario. Preserve source_index
 * for the deliberately malformed identity cases. */
static void restore_single_timer_fixture(CSB_V1_RuntimeProfile *profile)
{
    profile->csbwin_num_timer = 1u;
    profile->csbwin_timer_queue_summary_count = 1u;
    profile->csbwin_timer_queue_summary_total = 1u;
    profile->csbwin_timer_queue[0] = 0u;
    profile->csbwin_first_avail_timer = 1u;
}

/* CSBWin CSBCode.cpp:6796-6805 dispatches TT_11 after
 * GameTimers::GetNextTimerEntry has deleted its original TIMER handle. */
static void check_action_timer_retirement(void)
{
    static CSB_V1_RuntimeProfile p;
    CSB_V1_Champion *c;
    csb_v1_runtime_init(&p, NULL);
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_timer_summary_count = p.csbwin_timer_summary_total = 2;
    p.csbwin_timer_queue_summary_count = p.csbwin_timer_queue_summary_total = 2;
    p.csbwin_max_timers = p.csbwin_num_timer = p.csbwin_first_avail_timer = 2;
    p.csbwin_timer_queue[0] = 1;
    p.csbwin_timer_queue[1] = 0;
    p.csbwin_timers[1].valid = 1;
    p.csbwin_timers[1].source_index = 1;
    p.csbwin_timers[1].function = 11;
    p.csbwin_timers[1].time = 5;
    p.csbwin_timers[1].level = 2;
    p.csbwin_timers[0].valid = 1;
    p.csbwin_timers[0].source_index = 0;
    p.csbwin_timers[0].function = 12;
    p.csbwin_timers[0].time = 20;
    p.csbwin_timers[0].level = 2;
    p.current_level = 2;
    p.game_time = 6;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = p.champion_count = 1;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = c->MaximumHealth = 100;
    c->ActionIndex = 0;
    c->EnableActionEventIndex = 1;
    c->Attributes |= 8u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 2,
          "materialize TT_11 and unrelated future TT_12");
    check(csb_v1_runtime_tick_v1(&p) == 1 &&
              c->EnableActionEventIndex == -1 && !(c->Attributes & 8u) &&
              c->ActionIndex == CSB_V1_ACTION_NONE,
          "TT_11 enables the champion action");
    check(p.csbwin_num_timer == 1 && p.csbwin_timer_queue_summary_count == 1 &&
              p.csbwin_timers[1].function == 0 &&
              p.csbwin_first_avail_timer == 1 &&
              p.csbwin_timer_queue[0] == 0 && p.timeline_queue.eventCount == 1,
          "TT_11 releases its native handle and preserves the future timer");
    csb_v1_runtime_cleanup(&p);
}


static void check_simultaneous_native_expiries(void)
{
    static CSB_V1_RuntimeProfile p;
    static const unsigned char functions[5] = {12, 73, 73, 11, 71};
    static const unsigned char order[5] = {3, 0, 4, 2, 1};
    int i, event_index;
    csb_v1_runtime_init(&p, NULL);
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_timer_summary_count = p.csbwin_timer_summary_total = 5;
    p.csbwin_timer_queue_summary_count = p.csbwin_timer_queue_summary_total = 5;
    p.csbwin_max_timers = p.csbwin_num_timer = p.csbwin_first_avail_timer = 5;
    for (i = 0; i < 5; ++i) {
        p.csbwin_timer_queue[i] = order[i];
        p.csbwin_timers[i].valid = 1;
        p.csbwin_timers[i].source_index = i;
        p.csbwin_timers[i].function = functions[i];
        p.csbwin_timers[i].time = i == 1 ? 20 : 5;
    }
    p.game_time = 5;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = p.champion_count = 1;
    p.party_state.Champions[0].CurrentHealth = 100;
    p.party_state.Champions[0].ActionIndex = CSB_V1_ACTION_NONE;
    p.party_state.Champions[0].EnableActionEventIndex = 3;
    p.party_state.Champions[0].HideDamageReceivedEventIndex = 0;
    p.party_state.Champions[0].Attributes = 8;
    p.champion_display_damage[0] = 4;
    p.csbwin_character_tail_invisible = 1;
    p.csbwin_character_tail_see_thru_walls = 2;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 5,
          "materialize mixed simultaneous timers");
    check(csb_v1_runtime_tick_v1(&p) == 1 &&
              p.party_state.Champions[0].EnableActionEventIndex == -1 &&
              p.party_state.Champions[0].HideDamageReceivedEventIndex == -1 &&
              p.champion_display_damage[0] == 0 &&
              p.csbwin_character_tail_invisible == 0 &&
              p.csbwin_character_tail_see_thru_walls == 1,
          "mixed simultaneous expiries apply once each");
    event_index = p.timeline_queue.timeline[0];
    check(p.csbwin_num_timer == 1 && p.csbwin_timer_queue_summary_count == 1 &&
              p.csbwin_timer_queue[0] == 1 &&
              p.csbwin_timers[1].function == 73 &&
              p.csbwin_timers[0].function == 0 &&
              p.csbwin_timers[2].function == 0 &&
              p.csbwin_timers[3].function == 0 &&
              p.csbwin_timers[4].function == 0 &&
              p.timeline_queue.eventCount == 1 &&
              p.csbwin_timeline_event_queue_slot[event_index] == 0,
          "mixed expiries remap swapped last TIMER and preserve future event");
    p.game_time = 20;
    check(csb_v1_runtime_tick_v1(&p) == 1 &&
              p.csbwin_num_timer == 0 && p.timeline_queue.eventCount == 0 &&
              p.csbwin_character_tail_see_thru_walls == 0,
          "remapped future TIMER expires once at its deadline");
}
/* CSBWin CSBCode.cpp:6771 calls ProcessTT_BASH_DOOR after
 * GetNextTimerEntry has deleted the one-shot native TIMER. */
static void check_bash_door_timer_retirement(void)
{
    static CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d = {0};
    uint8_t raw[96] = {0};
    d.level_count = 1;
    d.level_widths[0] = d.level_heights[0] = 1;
    d.level_offsets[0] = 80;
    d.square_bytes = 1;
    d.raw_data = raw;
    d.raw_size = sizeof(raw);
    raw[80] = 0x83u;
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &d;
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_timer_summary_count = p.csbwin_timer_summary_total = 2;
    p.csbwin_timer_queue_summary_count = p.csbwin_timer_queue_summary_total = 2;
    p.csbwin_max_timers = p.csbwin_num_timer = p.csbwin_first_avail_timer = 2;
    p.csbwin_timer_queue[0] = 1;
    p.csbwin_timer_queue[1] = 0;
    p.csbwin_timers[1].valid = 1;
    p.csbwin_timers[1].source_index = 1;
    p.csbwin_timers[1].function = 2;
    p.csbwin_timers[1].time = 5;
    p.csbwin_timers[0].valid = 1;
    p.csbwin_timers[0].source_index = 0;
    p.csbwin_timers[0].function = 12;
    p.csbwin_timers[0].time = 20;
    p.game_time = 6;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 2,
          "materialize TT_BASH_DOOR and future timer");
    check(csb_v1_runtime_tick_v1(&p) == 1 && raw[80] == 0x85u,
          "TT_BASH_DOOR marks the source door bashed");
    check(p.csbwin_num_timer == 1 && p.csbwin_timer_queue_summary_count == 1 &&
              p.csbwin_timers[1].function == 0 &&
              p.csbwin_first_avail_timer == 1 && p.csbwin_timer_queue[0] == 0 &&
              p.timeline_queue.eventCount == 1,
          "TT_BASH_DOOR releases its native handle and preserves the future timer");
    p.dungeon_handle = NULL; /* The fixture owns the stack dungeon. */
    csb_v1_runtime_cleanup(&p);
}

/* CSBWin PoisonCharacter decrements Attack before SetTimer; Attack 1
 * consumes its TIMER without installing another poison event. */
static void check_terminal_poison_timer(void)
{
    static CSB_V1_RuntimeProfile p;
    csb_v1_runtime_init(&p, NULL);
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_timer_summary_count = p.csbwin_timer_summary_total = 2;
    p.csbwin_timer_queue_summary_count = p.csbwin_timer_queue_summary_total = 2;
    p.csbwin_max_timers = p.csbwin_num_timer = p.csbwin_first_avail_timer = 2;
    p.csbwin_timer_queue[0] = 1;
    p.csbwin_timer_queue[1] = 0;
    p.csbwin_timers[1].valid = 1;
    p.csbwin_timers[1].source_index = 1;
    p.csbwin_timers[1].function = 75;
    p.csbwin_timers[1].ubyte7 = 1;
    p.csbwin_timers[1].time = 5;
    p.csbwin_timers[0].valid = 1;
    p.csbwin_timers[0].source_index = 0;
    p.csbwin_timers[0].function = 12;
    p.csbwin_timers[0].time = 20;
    p.game_time = 6;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = p.champion_count = 1;
    p.party_state.Champions[0].CurrentHealth = 100;
    p.party_state.Champions[0].MaximumHealth = 100;
    p.party_state.Champions[0].PoisonEventCount = 1;
    {
        int i, poison_events = 0;
        int materialized = csb_v1_runtime_materialize_csbwin_timer_queue(&p);
        int ticked = csb_v1_runtime_tick_v1(&p);
        for (i = 0; i < p.timeline_queue.eventCount; ++i)
            if (p.timeline_queue.events[p.timeline_queue.timeline[i]].type == 75)
                ++poison_events;
        check(materialized == 2 && ticked == 1 &&
                  p.party_state.Champions[0].PoisonEventCount == 0 &&
                  p.csbwin_num_timer == 1 &&
                  p.csbwin_timer_queue_summary_count == 1 &&
                  p.csbwin_timers[1].function == DM1_EVENT_NONE &&
                  p.csbwin_timer_queue[0] == 0 && poison_events == 0,
              "terminal C75 frees its native handle and preserves future timers");
    }
    csb_v1_runtime_cleanup(&p);
}

/* CSBWin GetNextTimerEntry deletes TT_20 before QueueSound. */
static void check_sound_timer_retirement(void)
{
    static CSB_V1_RuntimeProfile p;
    csb_v1_runtime_init(&p, NULL);
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_timer_summary_count = p.csbwin_timer_summary_total = 2;
    p.csbwin_timer_queue_summary_count = p.csbwin_timer_queue_summary_total = 2;
    p.csbwin_max_timers = p.csbwin_num_timer = p.csbwin_first_avail_timer = 2;
    p.csbwin_timer_queue[0] = 1;
    p.csbwin_timer_queue[1] = 0;
    p.csbwin_timers[1].valid = 1;
    p.csbwin_timers[1].source_index = 1;
    p.csbwin_timers[1].function = 20;
    p.csbwin_timers[1].time = 5;
    p.csbwin_timers[0].valid = 1;
    p.csbwin_timers[0].source_index = 0;
    p.csbwin_timers[0].function = 12;
    p.csbwin_timers[0].time = 20;
    p.game_time = 6;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 2 &&
              csb_v1_runtime_tick_v1(&p) == 1 &&
              p.csbwin_num_timer == 1 &&
              p.csbwin_timer_queue_summary_count == 1 &&
              p.csbwin_timers[1].function == DM1_EVENT_NONE &&
              p.csbwin_timer_queue[0] == 0 && p.timeline_queue.eventCount == 1,
          "TT_20 releases its native handle and preserves the future timer");
    csb_v1_runtime_cleanup(&p);
}

int main(void)
{
    check_sound_timer_retirement();
    check_terminal_poison_timer();
    check_bash_door_timer_retirement();
    check_simultaneous_native_expiries();
    check_action_timer_retirement();
    check_damage_timer_refresh();
    test_csbwin_clock_boundary();
    test_materialized_altar_start();
    test_rebirth_cloud_advance();
    test_materialized_light_timer(CSB_V1_VARIANT_ST20_EN);
    test_materialized_light_timer(CSB_V1_VARIANT_FMTOWNS_EN);
    check_altar_bones_edition_ownership();
    int i;
    uint8_t raw[128] = { 0 };
    uint8_t tail[2u * CSB_V1_CSBWIN_EXPOOL_BLOCK_BYTES] = { 0 };
    uint8_t exported_save[8192] = { 0 };
    size_t exported_save_size = 0u;
    uint16_t store_global[] = { 0x0686u, 0x55aau, 0x0054u };
    uint16_t discard_text[] = { 0x1ccbu };
    const uint32_t message_record_id = (1u << 24);
    const uint32_t global_record_id = (5u << 24) | (4u << 16);
    const uint32_t message_bucket = 32u +
        ((message_record_id * 0xbb40e62du) >> 27);
    const uint32_t global_bucket = 32u +
        ((global_record_id * 0xbb40e62du) >> 27);
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DSAImportedAction action;
    CSB_V1_CSBWin512TimerSummary timer;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(&profile, 0, sizeof(profile));
    memset(&action, 0, sizeof(action));
    memset(&timer, 0, sizeof(timer));

    /* Source-shaped one-square byte map: column count at 60, first Thing at
     * 62, square byte at 80, then an eight-byte type-47 DB3 at 90. */
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 1;
    dungeon.level_heights[0] = 1;
    dungeon.level_offsets[0] = 80;
    dungeon.square_bytes = 1;
    dungeon.square_first_thing_base = 62;
    dungeon.square_first_thing_count = 1;
    dungeon.text_data_base = 104;
    dungeon.text_word_count = 2;
    dungeon.thing_data_bases[CSB_V1_THING_TYPE_ACTUATOR] = 90;
    dungeon.thing_type_counts[CSB_V1_THING_TYPE_ACTUATOR] = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = (int)sizeof(raw);
    raw[80] = 0x10u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u, 0xfffeu);
    put_le16(raw, 92u, 0x012fu);
    put_le16(raw, 96u, 1u);

    /* CSBWin EXPOOL records: a source-index-0 parameter message followed
     * by the global store record used by the authenticated DSA program. */
    put_le16(tail, 2u, 3u);
    put_le32(tail, (size_t)message_bucket * 4u, 1u);
    put_le32(tail, 1u * 4u, 0u);
    put_le32(tail, 2u * 4u, message_record_id);
    put_le32(tail, 3u * 4u, 0x12345678u);
    put_le16(tail, 64u * 4u + 2u, 18u);
    put_le32(tail, (size_t)global_bucket * 4u, 65u);
    put_le32(tail, 65u * 4u,
             global_bucket == message_bucket ? 1u : 0u);
    put_le32(tail, 66u * 4u, global_record_id);

    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_extended_features_valid = 1;
    profile.csbwin_extended_level_index_present = 1;
    profile.csbwin_extended_level_dsa_index[0][2] = 7u;
    profile.csbwin_global_variables_valid = 1;
    profile.csbwin_global_variable_count = 16u;
    profile.csbwin_appended_tail_valid = 1;
    profile.csbwin_appended_tail_size = sizeof(tail);
    profile.csbwin_appended_tail_preserved_size = sizeof(tail);
    memcpy(profile.csbwin_appended_tail, tail, sizeof(tail));
    profile.csbwin_appended_tail_fnv1a = fnv1a32(tail, sizeof(tail));
    action.dsa_id = 7u;
    action.state_index = 1u;
    action.column = 0u;
    action.program_words = store_global;
    action.program_word_count = 3;
    profile.csbwin_extended_dsa_state.imported_actions = &action;
    profile.csbwin_extended_dsa_state.imported_action_count = 1;
    profile.csbwin_extended_dsa_state.imported_headers[7].valid = 1;
    profile.csbwin_extended_dsa_state.imported_headers[7].local_state = 2u;
    profile.csbwin_extended_dsa_state.imported_headers[7].state_slot_count = 2u;
    timer.valid = 1;
    timer.source_index = 0u;
    timer.function = 6u;
    timer.time = 0u;
    profile.csbwin_timer_summary_count = 1u;
    profile.csbwin_timer_summary_total = 1u;
    profile.csbwin_timer_queue_summary_count = 1u;
    profile.csbwin_timer_queue_summary_total = 1u;
    profile.csbwin_max_timers = 1u;
    profile.csbwin_num_timer = 1u;
    profile.csbwin_first_avail_timer = 1u;
    profile.csbwin_timers[0] = timer;
    profile.csbwin_timer_queue[0] = 0u;

    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "restored queue timer reaches authenticated DSA through live tick dispatch");

    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].source_index = 1u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0u,
          "stale restored timer identity cannot reach the live DSA dispatcher");

    raw[80] = 0x10u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = 7u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x14u,
          "restored falsewall SET timer applies its source cell flag");

    raw[80] = 0x10u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x10u,
          "stale falsewall SET timer cannot mutate a source cell flag");

    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = 255u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.last_timeline_dispatch.count == 1 &&
              profile.last_timeline_dispatch.records[0].eventType ==
                  DM1_EVENT_NONE,
          "source-slotted unsupported timer is consumed before generic dispatch");
    profile.csbwin_timers[0].function = 7u;

    /* No type-47 DSA or portrait actuator owns this square, so the source
     * timerTypeModifier[1] mapping remains CSBWin's canonical CLEAR action. */
    raw[80] = 0x14u;
    put_le16(raw, 92u, 0u);
    profile.csbwin_timers[0].function = 7u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 1u;
    profile.csbwin_timers[0].level = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x10u,
          "restored falsewall CLEAR applies only its source-owned cell action");

    profile.csbwin_timers[0].ubyte9 = 2u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x14u,
          "restored falsewall TOGGLE uses its source-owned SET arm");

    {
        static CSB_V1_RuntimeProfile saved;
        uint8_t head[2] = {raw[62], raw[63]};
        saved = profile;
        put_le16(raw, 62u, 0xfffeu);
        for (unsigned function = 5; function <= 6; ++function) {
            memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
            memset(profile.csbwin_timeline_event_queue_slot, 0xff,
                   sizeof(profile.csbwin_timeline_event_queue_slot));
            restore_single_timer_fixture(&profile);
            profile.csbwin_timers[0].valid = 1u;
            profile.csbwin_timers[0].truncated = 0u;
            profile.csbwin_timers[0].source_index = 0u;
            profile.csbwin_timers[0].function = (uint8_t)function;
            profile.csbwin_timers[0].level = 0u;
            profile.csbwin_timers[0].ubyte5 = 0u;
            profile.csbwin_timers[0].ubyte6 = 0u;
            profile.csbwin_timers[0].ubyte7 = 0u;
            profile.csbwin_timers[0].ubyte8 = 0u;
            profile.csbwin_timers[0].ubyte9 = 0u;
            profile.csbwin_timers[0].time = profile.game_time;
            check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                      csb_v1_runtime_tick_v1(&profile) == 1 &&
                      profile.csbwin_num_timer == 0 &&
                      profile.csbwin_timers[0].function == DM1_EVENT_NONE &&
                      profile.timeline_queue.eventCount == 0,
                  "empty room timer releases its consumed native handle");
        }
        profile = saved;
        raw[62] = head[0]; raw[63] = head[1];
    }

    /* ProcessTT_OPENROOM changes DB2::show directly.  A newly visible sole
     * DB2 under the party reaches CSBWin's QuePrintLines source path through
     * the bounded F0168 runtime receipt, never a host message log. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    dungeon.thing_data_bases[CSB_TEST_THING_TYPE_TEXTSTRING] = 100;
    dungeon.thing_type_counts[CSB_TEST_THING_TYPE_TEXTSTRING] = 1;
    raw[80] = 0x50u;
    put_le16(raw, 62u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10));
    put_le16(raw, 100u, 0xfffeu);
    put_le16(raw, 102u, 0u);
    /* H,E,L then end marker in ReDMCSB F0168's three five-bit codes/word. */
    put_le16(raw, 104u, (uint16_t)((7u << 10) | (4u << 5) | 11u));
    put_le16(raw, 106u, (uint16_t)(31u << 10));
    profile.party_x = 0;
    profile.party_y = 0;
    profile.csbwin_timers[0].function = 5u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csb_party_text_rows_receipt.valid = 1;
    profile.csb_party_text_rows_receipt.source_game_time = profile.game_time;
    strcpy(profile.csb_party_text_rows_receipt.rows[3], "BEFORE");
    profile.csb_party_text_row_colors[3] = 9u;
    profile.csb_party_text_row_game_times[3] = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 5u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[102] == 1u &&
              profile.timeline_queue.eventCount == 0 &&
              profile.csbwin_text_message_receipt.valid &&
              strcmp(profile.csbwin_text_message_receipt.text, "HEL") == 0,
          "TT_OPENROOM exposes only its real DB2/F0168 party message");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "TT_OPENROOM text update releases the consumed native TIMER");

    check(profile.csb_party_text_rows_receipt.valid &&
              strcmp(profile.csb_party_text_rows_receipt.rows[2], "BEFORE") == 0 &&
              strcmp(profile.csb_party_text_rows_receipt.rows[3], "HEL") == 0 &&
              profile.csb_party_text_row_colors[2] == 9u &&
              profile.csb_party_text_row_colors[3] == 15u,
          "TT_OPENROOM queues C015 text after earlier rows");

    /* CLEAR visits every DB2 without printing. A receipt for either text
     * under the party must be retired after the corresponding bit clears. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    dungeon.thing_type_counts[CSB_TEST_THING_TYPE_TEXTSTRING] = 2;
    put_le16(raw, 100u, (uint16_t)((CSB_TEST_THING_TYPE_TEXTSTRING << 10) | 1u));
    put_le16(raw, 102u, 1u);
    put_le16(raw, 104u, 0xfffeu);
    put_le16(raw, 106u, 1u);
    profile.csbwin_timers[0].ubyte9 = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 5u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[102] == 0u && raw[106] == 0u &&
              !profile.csbwin_text_message_receipt.valid,
          "TT_OPENROOM clears every listed DB2 and retires its receipt");
    /* Away from the party SET and TOGGLE need no print receipt. */
    profile.party_x = 1;
    for (int action_index = 0; action_index <= 2; action_index += 2) {
        memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
        memset(profile.csbwin_timeline_event_queue_slot, 0xff,
               sizeof(profile.csbwin_timeline_event_queue_slot));
        profile.csbwin_timers[0].ubyte9 = (uint8_t)action_index;
        profile.csbwin_timers[0].time = profile.game_time;
        restore_single_timer_fixture(&profile);
        profile.csbwin_timers[0].function = 5u;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  raw[102] == (action_index == 0 ? 1u : 0u) &&
                  raw[106] == (action_index == 0 ? 1u : 0u) &&
                  !profile.csbwin_text_message_receipt.valid,
              "TT_OPENROOM sets and toggles every off-party DB2");
    }
    /* Two newly visible texts print in source list order. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    memset(&profile.csb_party_text_rows_receipt, 0,
           sizeof(profile.csb_party_text_rows_receipt));
    dungeon.text_data_base = 120;
    dungeon.text_word_count = 4;
    put_le16(raw, 102u, 0u);
    put_le16(raw, 106u, 16u); /* text word offset 2 */
    put_le16(raw, 120u, (uint16_t)((7u << 10) | (4u << 5) | 11u));
    put_le16(raw, 122u, (uint16_t)(31u << 10));
    put_le16(raw, 124u, (uint16_t)((0u << 10) | (1u << 5) | 2u));
    put_le16(raw, 126u, (uint16_t)(31u << 10));
    profile.party_x = profile.party_y = 0;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 5u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[102] == 1u && raw[106] == 17u &&
              strcmp(profile.csb_party_text_rows_receipt.rows[2], "HEL") == 0 &&
              strcmp(profile.csb_party_text_rows_receipt.rows[3], "ABC") == 0 &&
              profile.csbwin_text_message_receipt.text_thing ==
                  (uint16_t)((CSB_TEST_THING_TYPE_TEXTSTRING << 10) | 1u),
          "TT_OPENROOM prints newly visible DB2s in list order");

    {
        static CSB_V1_RuntimeProfile saved;
        CSB_V1_DungeonData saved_dungeon = dungeon;
        uint8_t saved_raw[sizeof(raw)];
        saved = profile;
        memcpy(saved_raw, raw, sizeof(raw));
        dungeon.thing_data_bases[CSB_V1_THING_TYPE_GROUP] = 112;
        dungeon.thing_type_counts[CSB_V1_THING_TYPE_GROUP] = 1;
        put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_GROUP << 10));
        put_le16(raw, 112u, 0xfffeu);
        put_le16(raw, 114u, 0x1234u);
        memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
        memset(profile.csbwin_timeline_event_queue_slot, 0xff,
               sizeof(profile.csbwin_timeline_event_queue_slot));
        restore_single_timer_fixture(&profile);
        profile.csbwin_timers[0].function = 5u;
        profile.csbwin_timers[0].ubyte9 = 1u;
        profile.csbwin_timers[0].time = profile.game_time;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.csbwin_num_timer == 0 &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE &&
                  raw[114] == 0x34u && raw[115] == 0x12u,
              "TT_OPENROOM releases its TIMER for an inert-only list");
        profile = saved;
        dungeon = saved_dungeon;
        memcpy(raw, saved_raw, sizeof(raw));
    }

    {
        static CSB_V1_RuntimeProfile saved;
        CSB_V1_DungeonData saved_dungeon = dungeon;
        uint8_t saved_raw[sizeof(raw)];
        saved = profile;
        memcpy(saved_raw, raw, sizeof(raw));
        dungeon.thing_data_bases[CSB_V1_THING_TYPE_GROUP] = 112;
        dungeon.thing_type_counts[CSB_V1_THING_TYPE_GROUP] = 1;
        put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_GROUP << 10));
        put_le16(raw, 112u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10));
        put_le16(raw, 100u, 0xfffeu);
        put_le16(raw, 102u, 0u);
        profile.party_x = profile.party_y = 1;
        memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
        memset(profile.csbwin_timeline_event_queue_slot, 0xff,
               sizeof(profile.csbwin_timeline_event_queue_slot));
        restore_single_timer_fixture(&profile);
        profile.csbwin_timers[0].function = 5u;
        profile.csbwin_timers[0].ubyte9 = 0u;
        profile.csbwin_timers[0].time = profile.game_time;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  raw[102] == 1u && profile.csbwin_num_timer == 0 &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE,
              "TT_OPENROOM reaches text after an inert group and releases TIMER");
        profile = saved;
        dungeon = saved_dungeon;
        memcpy(raw, saved_raw, sizeof(raw));
    }

    /* A group after the text is inert to OPENROOM. It must not
     * prevent the text's CLEAR, or have its own record changed. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    dungeon.thing_data_bases[CSB_V1_THING_TYPE_GROUP] = 112;
    dungeon.thing_type_counts[CSB_V1_THING_TYPE_GROUP] = 1;
    put_le16(raw, 100u, (uint16_t)(CSB_V1_THING_TYPE_GROUP << 10));
    put_le16(raw, 112u, 0xfffeu);
    put_le16(raw, 114u, 0x1234u);
    profile.csbwin_timers[0].ubyte9 = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 5u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[102] == 0u && raw[114] == 0x34u && raw[115] == 0x12u,
          "TT_OPENROOM ignores an inert group while clearing text");
    dungeon.thing_type_counts[CSB_V1_THING_TYPE_GROUP] = 0;
    dungeon.text_data_base = 104;
    dungeon.text_word_count = 2;
    dungeon.thing_type_counts[CSB_TEST_THING_TYPE_TEXTSTRING] = 1;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.party_x = 1;
    profile.party_y = 1;
    put_le16(raw, 104u, 0u);
    put_le16(raw, 106u, 0u);

    /* A DSA-owned mixed list can execute only its pure-stack receipt; it
     * must not reach the generic C05 text mutation. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u,
             (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10));
    put_le16(raw, 92u, 0x012fu);
    put_le16(raw, 100u, 0xfffeu);
    put_le16(raw, 102u, 0u);
    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 5u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[102] == 0u &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "DSA-owned TT_OPENROOM blocks generic text mutation after receipt");

    /* STKOP_DiscardText reaches the same one-message owner through the
     * restored TIMER path; without that owner it remains a no-op and cannot
     * create, preserve, or route a host message log. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    profile.csbwin_text_message_receipt.valid = 1;
    profile.csbwin_text_message_receipt.text_thing =
        (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10);
    strcpy(profile.csbwin_text_message_receipt.text, "HEL");
    action.program_words = discard_text;
    action.program_word_count = (int)(sizeof(discard_text) /
                                      sizeof(discard_text[0]));
    profile.csbwin_timers[0].function = 5u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 5u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[102] == 0u &&
              !profile.csbwin_text_message_receipt.valid &&
              profile.csbwin_text_message_receipt.text[0] == '\0',
          "restored DSA DiscardText clears only the authenticated DB2 message receipt");
    action.program_words = store_global;
    action.program_word_count = (int)(sizeof(store_global) /
                                      sizeof(store_global[0]));

    /* ProcessTT_STONEROOM selects the DB2 by saved Thing position and has no
     * QuePrintLines branch, so a sole matching record owns this update. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    put_le16(raw, 62u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10));
    put_le16(raw, 100u, 0xfffeu);
    put_le16(raw, 102u, 0u);
    profile.csbwin_timers[0].function = 6u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[102] == 1u &&
              profile.timeline_queue.eventCount == 0,
          "DSA-free TT_STONEROOM retains its positioned DB2 owner");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "TT_STONEROOM text update releases the consumed native TIMER");


    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 6u;
    /* Two DB2s at the selected position both change. The third is at
     * another position and must remain untouched. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    dungeon.thing_type_counts[CSB_TEST_THING_TYPE_TEXTSTRING] = 3;
    put_le16(raw, 100u, (uint16_t)((CSB_TEST_THING_TYPE_TEXTSTRING << 10) | 1u));
    put_le16(raw, 102u, 0u);
    put_le16(raw, 104u, (uint16_t)(0x4000u | (CSB_TEST_THING_TYPE_TEXTSTRING << 10) | 2u));
    put_le16(raw, 106u, 0u);
    put_le16(raw, 108u, 0xfffeu);
    put_le16(raw, 110u, 0u);
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[102] == 1u && raw[106] == 1u && raw[110] == 0u,
          "TT_STONEROOM updates every matching-position DB2");
    dungeon.thing_type_counts[CSB_TEST_THING_TYPE_TEXTSTRING] = 1;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 6u;

    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u,
             (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10));
    put_le16(raw, 92u, 0x012fu);
    put_le16(raw, 100u, 0xfffeu);
    put_le16(raw, 102u, 0u);
    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[102] == 0u &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "DSA-owned TT_STONEROOM blocks generic text mutation after receipt");

    raw[80] = 0x14u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u, 0xfffeu);
    put_le16(raw, 92u, 0x012fu);
    profile.party_x = 0;
    profile.party_y = 0;

    put_le16(raw, 92u, 0x012fu);

    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = 8u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "restored teleporter timer reaches ActivateDSA before blocked cell effects");

    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].ubyte9 = 3u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0u,
          "unsupported teleporter action cannot reach the live DSA dispatcher");

    /* ProcessTT_TELEPORTER changes bit 3 after ActivateDSA. With no Thing
     * list and the party elsewhere, its WiggleEverything call is a source
     * no-op and the restored TIMER owns the exact cell update. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    raw[80] = 0xa0u;
    put_le16(raw, 62u, 0xfffeu);
    profile.party_x = 1;
    profile.party_y = 1;
    profile.csbwin_timers[0].function = 8u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0xa8u &&
              profile.timeline_queue.eventCount == 0,
          "DSA-free empty teleporter applies its source-owned cell flag");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "empty TT_TELEPORTER releases its native TIMER");


    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 8u;

    /* A type-47 owner may execute its authenticated pure-stack receipt, but
     * its unowned cell mutation must not fall into the generic M10 C08 path. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    raw[80] = 0xb0u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 92u, 0x012fu);
    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0xb0u &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "DSA-owned teleporter blocks generic cell mutation after its receipt");

    raw[80] = 0x14u;
    profile.party_x = 0;
    profile.party_y = 0;

    profile.csbwin_timers[0].function = 9u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "restored pit timer reaches ActivateDSA before blocked cell effects");

    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].ubyte9 = 3u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0u,
          "unsupported pit action cannot reach the live DSA dispatcher");

    /* ProcessTT_PITROOM uses the same empty-target source shape: opening
     * the pit changes bit 3, while WiggleEverything has nothing to move. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    raw[80] = 0x40u;
    put_le16(raw, 62u, 0xfffeu);
    profile.party_x = 1;
    profile.party_y = 1;
    profile.csbwin_timers[0].function = 9u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x48u &&
              profile.timeline_queue.eventCount == 0,
          "DSA-free empty pit applies its source-owned cell flag");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "empty TT_PITROOM releases its native TIMER");
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 9u;


    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    raw[80] = 0x50u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 92u, 0x012fu);
    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x50u &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "DSA-owned pit blocks generic cell mutation after its receipt");

    /* Clearing an active pit/teleporter never wiggles Things or party.
     * An already-open pit SET likewise avoids WiggleEverything. */
    for (int surface = 8; surface <= 9; ++surface) {
        memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
        memset(profile.csbwin_timeline_event_queue_slot, 0xff,
               sizeof(profile.csbwin_timeline_event_queue_slot));
        raw[80] = surface == 8 ? 0xa8u : 0x48u;
        put_le16(raw, 62u, (uint16_t)(CSB_TEST_THING_TYPE_TEXTSTRING << 10));
        put_le16(raw, 104u, 0xfffeu);
        profile.party_x = profile.party_y = 0;
        restore_single_timer_fixture(&profile);
        profile.csbwin_timers[0].function = (uint8_t)surface;
        profile.csbwin_timers[0].ubyte9 = 1u;
        profile.csbwin_timers[0].time = profile.game_time;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  raw[80] == (surface == 8 ? 0xa0u : 0x40u),
              "Clear surface with a listed text and party requires no wiggle");
        check(profile.csbwin_num_timer == 0 &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE,
              "clearing a listed surface releases its native TIMER");
    }
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    restore_single_timer_fixture(&profile);
    raw[80] = 0x48u;
    profile.csbwin_timers[0].function = 9u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x48u,
          "Setting an already-open pit with a listed Thing needs no wiggle");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "already-open pit releases its native TIMER");
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    raw[80] = 0x14u;
    profile.party_x = 0;
    profile.party_y = 0;

    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 10u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "restored door timer reaches ActivateDSA before blocked requeue effects");

    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].ubyte9 = 3u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0u,
          "unsupported door action cannot reach the live DSA dispatcher");

    profile.csbwin_timers[0].function = 102u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "restored DSA message reaches zero-parameter OPENROOM dispatch");

    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].ubyte9 = 3u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0u,
          "unsupported DSA message action cannot reach the live dispatcher");

    profile.csbwin_timers[0].function = 101u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0x55aau,
          "restored parameter message reaches authenticated EXPOOL DSA dispatch");

    profile.csbwin_global_variables[1] = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_appended_tail_fnv1a ^= 1u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_global_variables[1] == 0u,
          "altered parameter EXPOOL receipt cannot reach the live dispatcher");

    raw[80] = 0x83u; /* Source byte-map door, partially closed. */
    profile.csbwin_timers[0].function = 2u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].source_index = 0u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[80] == 0x85u,
          "restored bash-door timer reaches its exact source door receipt");

    raw[80] = 0x83u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].function = 2u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[80] == 0x83u,
          "malformed bash-door identity cannot fall through to generic destruction");

    raw[80] = 0x03u; /* Not a source byte-map door. */
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = 2u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[80] == 0x03u,
          "bash-door receipt cannot mutate a non-door square");

    profile.party_state_valid = 1;
    profile.champion_count = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].EnableActionEventIndex = 19;
    profile.party_state.Champions[0].Attributes = 0x0008u;
    profile.party_state.Champions[0].CsbWinWord64 = 37;
    profile.party_state.Champions[0].ActionDefense = 37;
    profile.party_state.Champions[0].ActionIndex = 33u;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.csbwin_timers[0].function = 11u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].function = 11u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].EnableActionEventIndex == -1 &&
              profile.party_state.Champions[0].Attributes == 0x8000u &&
              profile.party_state.Champions[0].ActionDefense == 44 &&
              profile.party_state.Champions[0].CsbWinWord64 == 44 &&
              profile.party_state.Champions[0].ActionIndex == CSB_V1_ACTION_NONE,
          "restored action-enable timer clears the authenticated champion lock");

    profile.party_state.Champions[0].CurrentHealth = 0;
    profile.party_state.Champions[0].Attributes = 0x0008u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].function = 11u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].Attributes == 0u,
          "dead champion action expiry does not mark the action display");
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].EnableActionEventIndex = 19;
    profile.party_state.Champions[0].Attributes = 0x0008u;
    profile.party_state.Champions[0].CsbWinWord64 = 37;
    profile.party_state.Champions[0].ActionDefense = 37;
    profile.party_state.Champions[0].ActionIndex = 33u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].function = 11u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].EnableActionEventIndex == 19 &&
              profile.party_state.Champions[0].Attributes == 0x0008u &&
              profile.party_state.Champions[0].ActionDefense == 37 &&
              profile.party_state.Champions[0].CsbWinWord64 == 37 &&
              profile.party_state.Champions[0].ActionIndex == 33u,
          "stale action-enable timer identity cannot clear a champion lock");

    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte6 = 31u;
    profile.csbwin_timers[0].function = 11u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].EnableActionEventIndex == 19 &&
              profile.party_state.Champions[0].Attributes == 0x0008u &&
              profile.party_state.Champions[0].ActionDefense == 37 &&
              profile.party_state.Champions[0].CsbWinWord64 == 37 &&
              profile.party_state.Champions[0].ActionIndex == 33u,
          "action-enable rearm branch remains blocked without saved inventory handoff");

    /* F0259 moves C12 before C07..C09 into the empty action hand.
     * Ordinary source records avoid special F0299/F0301 effects. */
    dungeon.thing_data_bases[5] = 112;
    dungeon.thing_type_counts[5] = 2;
    put_le16(raw, 112u, 0xfffeu);
    put_le16(raw, 114u, 10u);
    put_le16(raw, 116u, 0xfffeu);
    put_le16(raw, 118u, 11u);
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i)
        profile.party_state.Champions[0].Slots[i] = THING_NONE;
    profile.party_state.Champions[0].Slots[12] = (uint16_t)(5u << 10);
    profile.party_state.Champions[0].Slots[7] = (uint16_t)((5u << 10) | 1u);
    profile.csbwin_timers[0].ubyte6 = 2u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].function = 11u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].ActionIndex == CSB_V1_ACTION_NONE &&
              profile.party_state.Champions[0].Slots[1] == (5u << 10) &&
              profile.party_state.Champions[0].Slots[12] == THING_NONE &&
              profile.party_state.Champions[0].Slots[7] == ((5u << 10) | 1u),
          "restored C11 transfers the first quiver object to the action hand");
    profile.party_state.Champions[0].ActionIndex = 33u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timers[0].function = 11u;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].Slots[1] == (5u << 10) &&
              profile.party_state.Champions[0].Slots[7] == ((5u << 10) | 1u),
          "restored C11 leaves an occupied action hand unchanged");
    /* F0299 C01 bonuses are applied on arrival, except when cursed.
     * Each source weapon subtype resolves through the object icon table. */
    {
        static CSB_V1_RuntimeProfile saved_profile;
        uint8_t saved_raw[sizeof(raw)];
        static const int subtype[] = {4, 14, 16, 17, 21, 34, 35, 36, 37, 38, 39, 40, 41, 42};
        static const int mana[] = {4, 1, 4, 2, 0, 2, 1, 6, 4, 10, 8, 16, 7, 5};
        CSB_V1_Champion *c = &profile.party_state.Champions[0];
        saved_profile = profile;
        memcpy(saved_raw, raw, sizeof(raw));
        for (unsigned j = 0; j < sizeof(subtype) / sizeof(subtype[0]); ++j) {
            for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
            c->Slots[12] = (uint16_t)(5u << 10);
            c->MaximumMana = 100;
            for (i = 0; i < 3; ++i) c->Statistics[CSB_V1_STAT_STR][i] = 250;
            c->ActionIndex = 33u;
            put_le16(raw, 114u, (uint16_t)subtype[j]);
            profile.csbwin_timers[0].time = profile.game_time;
            profile.csbwin_timers[0].function = 11u;
            restore_single_timer_fixture(&profile);
            check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                      csb_v1_runtime_tick_v1(&profile) == 1 &&
                      c->Slots[1] == (5u << 10) &&
                      c->MaximumMana == 100 + mana[j] &&
                      c->Statistics[CSB_V1_STAT_STR][0] == (subtype[j] == 21 ? 255 : 250) &&
                      c->Statistics[CSB_V1_STAT_STR][1] == (subtype[j] == 21 ? 255 : 250) &&
                      c->Statistics[CSB_V1_STAT_STR][2] == (subtype[j] == 21 ? 255 : 250),
                  "restored C11 applies the source action-hand item modifier");
        }
        for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->Slots[12] = (uint16_t)(5u << 10);
        c->MaximumMana = 100;
        c->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR] = 30;
        c->ActionIndex = 33u;
        put_le16(raw, 114u, (uint16_t)(34u | 0x0100u));
        profile.csbwin_timers[0].time = profile.game_time;
        profile.csbwin_timers[0].function = 11u;
        restore_single_timer_fixture(&profile);
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 && c->Slots[1] == (5u << 10) &&
                  c->MaximumMana == 100 && c->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR] == 30,
              "cursed item retains its existing luck penalty without a new mana bonus");
        profile = saved_profile;
        memcpy(raw, saved_raw, sizeof(raw));
    }
    {
        static CSB_V1_RuntimeProfile saved_profile;
        uint8_t saved_raw[sizeof(raw)];
        CSB_V1_Champion *c = &profile.party_state.Champions[0];
        saved_profile = profile;
        memcpy(saved_raw, raw, sizeof(raw));
        for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->Slots[12] = (uint16_t)(5u << 10);
        c->ActionIndex = 33u;
        put_le16(raw, 114u, 2u); /* unlit torch, source subtype C02 */
        profile.csbwin_timers[0].ubyte6 = 1u; /* C00 ready hand */
        profile.csbwin_timers[0].time = profile.game_time;
        profile.csbwin_timers[0].function = 11u;
        restore_single_timer_fixture(&profile);
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  c->Slots[0] == (5u << 10) && c->Slots[12] == THING_NONE &&
                  raw[114] == 2u && raw[115] == 0x80u,
              "restored C11 lights a torch moved to the ready hand");
        for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->Slots[12] = (uint16_t)(5u << 10);
        for (i = 0; i < 3; ++i) c->Statistics[CSB_V1_STAT_LUCK][i] = 20;
        c->ActionIndex = 33u;
        put_le16(raw, 114u, 10u | 0x0100u);
        profile.csbwin_timers[0].ubyte6 = 14u; /* C13 backpack */
        profile.csbwin_timers[0].time = profile.game_time;
        profile.csbwin_timers[0].function = 11u;
        restore_single_timer_fixture(&profile);
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  c->Slots[13] == (5u << 10) && c->Slots[12] == THING_NONE &&
                  c->Statistics[CSB_V1_STAT_LUCK][0] == 23 &&
                  c->Statistics[CSB_V1_STAT_LUCK][1] == 23 &&
                  c->Statistics[CSB_V1_STAT_LUCK][2] == 23,
              "restored C11 removes the curse modifier on backpack arrival");
        profile = saved_profile;
        memcpy(raw, saved_raw, sizeof(raw));
    }
    dungeon.thing_type_counts[5] = 0;
    profile.csbwin_timers[0].ubyte6 = 0u;

    {
    static CSB_V1_RuntimeProfile before_damage_expiry;
    before_damage_expiry = profile;
    profile.party_state.Champions[0].HideDamageReceivedEventIndex = 23;
    profile.champion_display_damage[0] = 23u;
    profile.csbwin_timers[0].function = 12u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].HideDamageReceivedEventIndex == -1 &&
              profile.champion_display_damage[0] == 0u,
          "restored hide-damage timer clears the authenticated source receipt");
    profile = before_damage_expiry;
    }

    profile.party_state.Champions[0].HideDamageReceivedEventIndex = 23;
    profile.champion_display_damage[0] = 23u;
    profile.csbwin_timers[0].function = 12u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].HideDamageReceivedEventIndex == 23 &&
              profile.champion_display_damage[0] == 23u,
          "stale hide-damage timer identity cannot clear a champion receipt");

    {
        static CSB_V1_RuntimeProfile saved;
        uint8_t saved_square = raw[80], saved_head[2] = {raw[62], raw[63]};
        saved = profile;
        raw[80] = 0x80u; /* Door already open, SET is terminal. */
        put_le16(raw, 62u, 0xfffeu);
        profile.csbwin_timers[0].function = 10u;
        profile.csbwin_timers[0].ubyte5 = 0u;
        profile.csbwin_timers[0].ubyte6 = 0u;
        profile.csbwin_timers[0].ubyte7 = 0u;
        profile.csbwin_timers[0].ubyte8 = 0u;
        profile.csbwin_timers[0].ubyte9 = 0u;
        profile.csbwin_timers[0].level = 0u;
        profile.csbwin_timers[0].source_index = 0u;
        profile.csbwin_timers[0].time = profile.game_time;
        restore_single_timer_fixture(&profile);
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x80u &&
                  profile.csbwin_num_timer == 0 &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE,
              "terminal TT_DOOR releases its native TIMER without requeue");
        profile = saved;
        raw[80] = saved_square;
        raw[62] = saved_head[0]; raw[63] = saved_head[1];
    }

    raw[80] = 0x81u; /* Source byte-map door, terminal closing step. */
    profile.csbwin_timers[0].function = 1u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x80u,
          "restored terminal door timer closes its exact source byte-map door");

    raw[80] = 0x81u;
    profile.csbwin_timers[0].function = 1u; /* released by the last expiry */
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x81u,
          "stale terminal door identity cannot fall through to generic animation");

    raw[80] = 0x82u; /* A later closing step would need source requeue. */
    profile.csbwin_timers[0].function = 1u; /* released by the last expiry */
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x81u &&
              profile.csbwin_timers[0].time == profile.game_time &&
              profile.timeline_queue.eventCount == 1,
          "nonterminal restored door timer retains source requeue");

    /* CSBWin Timer.cpp ProcessTT_DOOR sets TT_1 at the same time.
     * CSBCode.cpp ProcessTimers and Timer.cpp CheckForTimerEvent
     * immediately dispatch it; ProcessTT_1 advances the next deadline. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    raw[80] = 0x82u;
    put_le16(raw, 62u, 0xfffeu);
    profile.csbwin_timers[0].function = 10u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80] == 0x81u &&
              profile.csbwin_timers[0].function == 1u &&
              profile.csbwin_timers[0].ubyte9 == 0u &&
              profile.csbwin_timers[0].time == profile.game_time &&
              profile.timeline_queue.eventCount == 1,
          "DSA-free restored TT_DOOR retains its TT_1 queue owner");

    check(csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[80] == 0x80u &&
              profile.last_timeline_dispatch.records[0].eventType ==
                  DM1_EVENT_NONE &&
              profile.timeline_queue.eventCount == 0,
          "converted restored TT_DOOR keeps its TT_1 follow-up source-owned");

    profile.csbwin_character_tail_invisible = 2u;
    profile.party_state.Event71CountInvisibility = 2u;
    profile.csbwin_timers[0].function = 71u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 71u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_invisible == 1u &&
              profile.party_state.Event71CountInvisibility == 1u,
          "restored invisibility-expiry timer decrements its source party count");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "passive expiry releases its source TIMER handle");

    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 71u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_invisible == 1u &&
              profile.party_state.Event71CountInvisibility == 1u,
          "stale invisibility-expiry identity cannot change the party count");

    profile.csbwin_character_tail_invisible = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 71u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_invisible == 0u,
          "invisibility expiry fails closed rather than underflowing a zero count");

    profile.party_state.Champions[0].ShieldStrength = 100u;
    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].function = 72u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 30u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 72u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].ShieldStrength == 70u &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) != 0u,
          "restored champion-shield timer applies its exact saved defense delta");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "passive expiry releases its source TIMER handle");

    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 72u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].ShieldStrength == 70u &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) == 0u,
          "stale champion-shield identity cannot change saved defense");

    profile.party_state.Champions[0].ShieldStrength = 10u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte6 = 11u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 72u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].ShieldStrength == 10u,
          "underflowing champion-shield expiry remains fail-closed");

    profile.csbwin_character_tail_see_thru_walls = 2u;
    profile.party_state.Event73CountThievesEye = 2u;
    profile.csbwin_timers[0].function = 73u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    {
        restore_single_timer_fixture(&profile);
        profile.csbwin_timers[0].function = 73u;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.csbwin_character_tail_see_thru_walls == 1u &&
                  profile.party_state.Event73CountThievesEye == 1u,
              "restored Thieves Eye timer decrements its source party count");
        check(profile.csbwin_num_timer == 0 &&
                  profile.csbwin_timer_queue_summary_count == 0 &&
                  profile.csbwin_timers[0].function == DM1_EVENT_NONE,
              "expired TT_73 releases its source TIMER handle");
        restore_single_timer_fixture(&profile);
        profile.csbwin_timers[0].function = 73u;
    }

    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_see_thru_walls == 1u &&
              profile.party_state.Event73CountThievesEye == 1u,
          "stale Thieves Eye identity cannot change the party count");

    profile.csbwin_character_tail_see_thru_walls = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    {
        static CSB_V1_RuntimeProfile before_zero_expiry;
        before_zero_expiry = profile;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_see_thru_walls == 0u,
          "Thieves Eye expiry fails closed rather than underflowing a zero count");
        profile = before_zero_expiry;
    }

    profile.csbwin_character_tail_party_shield = 100;
    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].function = 74u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 30u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 74u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_party_shield == 70 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) != 0u,
          "restored Party Shield timer applies its signed saved defense delta");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "passive expiry releases its source TIMER handle");

    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 74u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_party_shield == 70 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) == 0u,
          "stale Party Shield identity cannot change saved defense");

    profile.csbwin_character_tail_party_shield = 10;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte6 = 0xffu;
    profile.csbwin_timers[0].ubyte7 = 0xffu;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 74u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_party_shield == 10,
          "nonpositive Party Shield expiry remains fail-closed");

    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 11u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 74u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_party_shield == 10,
          "underflowing Party Shield expiry remains fail-closed");

    profile.csbwin_character_tail_spell_shield = 100;
    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].function = 77u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 30u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 77u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_spell_shield == 70 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) != 0u,
          "restored Spell Shield timer applies its signed saved defense delta");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "passive expiry releases its source TIMER handle");

    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 77u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_spell_shield == 70 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) == 0u,
          "stale Spell Shield identity cannot change saved defense");

    profile.csbwin_character_tail_spell_shield = 10;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte6 = 0xffu;
    profile.csbwin_timers[0].ubyte7 = 0xffu;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 77u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_spell_shield == 10,
          "nonpositive Spell Shield expiry remains fail-closed");

    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 11u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 77u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_spell_shield == 10,
          "underflowing Spell Shield expiry remains fail-closed");

    profile.csbwin_character_tail_fire_shield = 100;
    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].function = 78u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 30u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 78u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_fire_shield == 70 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) != 0u,
          "restored Fire Shield timer applies its signed saved defense delta");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "passive expiry releases its source TIMER handle");

    profile.party_state.Champions[0].Attributes &= (uint16_t)~0x1000u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 78u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_fire_shield == 70 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) == 0u,
          "stale Fire Shield identity cannot change saved defense");

    profile.csbwin_character_tail_fire_shield = 10;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte6 = 0xffu;
    profile.csbwin_timers[0].ubyte7 = 0xffu;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 78u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_fire_shield == 10,
          "nonpositive Fire Shield expiry remains fail-closed");

    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 11u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 78u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_fire_shield == 10,
          "underflowing Fire Shield expiry remains fail-closed");

    profile.csbwin_character_tail_magic_footprints_active = 2u;
    profile.party_state.Event79CountFootprints = 2u;
    profile.csbwin_timers[0].function = 79u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 79u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_magic_footprints_active == 1u &&
              profile.party_state.Event79CountFootprints == 1u,
          "restored Magic Footprints timer expires one source effect");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "passive expiry releases its source TIMER handle");

    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 79u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_magic_footprints_active == 1u &&
              profile.party_state.Event79CountFootprints == 1u,
          "stale Magic Footprints identity cannot change saved effect count");

    profile.csbwin_character_tail_magic_footprints_active = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 79u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_character_tail_magic_footprints_active == 0u,
          "underflowing Magic Footprints expiry remains fail-closed");

    profile.party_state.Champions[0].CurrentHealth = 10;
    profile.party_state.Champions[0].PoisonDose = 0u;
    profile.party_state.Champions[0].PoisonEventCount = 1u;
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 75u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 3u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].CurrentHealth == 9 &&
              profile.party_state.Champions[0].PoisonDose == 3u &&
              profile.party_state.Champions[0].PoisonEventCount == 1u,
          "restored poison timer applies its exact C75 tick and requeue");
    check(profile.csbwin_num_timer == 1 &&
              profile.csbwin_timer_queue_summary_count == 1 &&
              profile.csbwin_timers[profile.csbwin_timer_queue[0]].function == 75 &&
              profile.csbwin_timers[profile.csbwin_timer_queue[0]].ubyte6 == 0 &&
              profile.csbwin_timers[profile.csbwin_timer_queue[0]].ubyte7 == 2 &&
              profile.csbwin_timers[profile.csbwin_timer_queue[0]].time ==
                  profile.game_time + 35u, /* tick advances after dispatch */
          "C75 replaces the consumed native TIMER with Attack-1 at +36");


    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].CurrentHealth == 9 &&
              profile.party_state.Champions[0].PoisonDose == 3u &&
              profile.party_state.Champions[0].PoisonEventCount == 1u,
          "stale poison identity cannot enter the C75 runtime chain");

    profile.party_state.Champions[0].PoisonEventCount = 1u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte6 = 1u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].CurrentHealth == 5 &&
              profile.party_state.Champions[0].PoisonDose == 259u &&
              profile.party_state.Champions[0].PoisonEventCount == 1u,
          "wide saved poison attack keeps CSBWin timerWord6 through requeue");

    for (i = 0; i < 36; ++i) {
        (void)csb_v1_runtime_tick_v1(&profile);
    }
    check(profile.party_state.Champions[0].CurrentHealth == 2 &&
              profile.party_state.Champions[0].PoisonDose == 514u &&
              profile.party_state.Champions[0].PoisonEventCount == 1u,
          "wide poison continuation consumes its slot receipt at the next +36 tick");

    /* Rebuild the source square after prior timer cases and give TT_65 its
     * actual timerObj8 actuator handle (type 3, index 0). */
    raw[60u] = 0u;
    raw[61u] = 0u;
    raw[80u] = 0x10u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u, 0xfffeu);
    put_le16(raw, 92u, 0u);
    profile.csbwin_timers[0].function = 65u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 =
        (uint8_t)(CSB_V1_THING_TYPE_ACTUATOR << 2);
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              (raw[92u] & 0x7fu) == 6u,
          "restored generator timer reactivates its exact saved actuator");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "TT_65 releases the consumed native TIMER");


    put_le16(raw, 92u, 0u);
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 65u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[92u] == 0u,
          "stale generator timer cannot enter generic C65 mutation");

    /* CSBWin Timer.cpp::ProcessTT_ViAltar state 1 uses the old DB10 value
     * only when no EXPOOL ChampionBones record exists. */
    profile.csbwin_extended_features_valid = 0;
    profile.csbwin_appended_tail_valid = 0;
    raw[80u] = 0x10u;
    put_le16(raw, 62u, (uint16_t)(10u << 10));
    put_le16(raw, 100u, 0xfffeu);
    put_le16(raw, 102u, 0x0005u); /* DB10 Bones, old-save champion 0. */
    dungeon.thing_data_bases[10] = 100;
    dungeon.thing_type_counts[10] = 1;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].CurrentHealth = 0;
    profile.party_state.Champions[0].Attributes = 0;
    profile.csbwin_timers[0].function = 13u;
    profile.csbwin_timers[0].ubyte5 = 1u; /* packed position 0, state 1 */
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0x28u; /* DB10 thing index 0 */
    profile.csbwin_timers[0].level = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    dungeon.level_count = 2;
    dungeon.level_widths[1] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = dungeon.level_offsets[0];
    profile.current_level = 1;
    profile.csbwin_timers[0].level = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    profile.csbwin_timer_sequence = 41u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              raw[62u] == 0xfeu && raw[63u] == 0xffu && raw[100u] == 0xfeu &&
              raw[101u] == 0xffu && raw[102u] == 0u && raw[103u] == 0u &&
              profile.csbwin_timers[0].ubyte5 == 0u &&
              profile.csbwin_timers[0].time == profile.game_time &&
              profile.timeline_queue.eventCount == 1,
          "old-save Vi Altar bones step retains the source C13 queue owner");
    check(profile.csbwin_timer_sequence == 42u &&
              profile.csbwin_timers[0].sequence == 41u,
          "Vi Altar requeue advances the source timer sequence");

    profile.game_time = DM1_MAP_TIME_TIME(profile.csbwin_timers[0].time);
    check(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].MaximumHealth == 98 &&
              profile.party_state.Champions[0].CurrentHealth == 49 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) != 0u,
          "old-save Vi Altar successor reaches state 0 through its queue owner");
    profile.current_level = 0;
    dungeon.level_count = 1;
    profile.csbwin_timers[0].level = 0u;

    profile.party_dir = 3;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].CurrentHealth = 0;
    profile.party_state.Champions[0].Attributes = 0;
    profile.csbwin_timers[0].function = 13u;
    profile.csbwin_timers[0].ubyte5 = 0u; /* packed position 0, state 0 */
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].level = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].MaximumHealth == 98 &&
              profile.party_state.Champions[0].CurrentHealth == 49 &&
              profile.party_state.Champions[0].Direction == 3u &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) != 0u,
          "restored Vi Altar final stage applies exact source life penalty");

    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].CurrentHealth = 0;
    profile.party_state.Champions[0].Attributes = 0;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.Champions[0].MaximumHealth == 100 &&
              profile.party_state.Champions[0].CurrentHealth == 0 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u) == 0u,
          "stale Vi Altar receipt cannot enter generic rebirth handling");

    raw[80u] = 0x10u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u, 0xfffeu);
    put_le16(raw, 92u, 0u);
    profile.csbwin_timers[0].function = 65u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].ubyte8 = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              (raw[92u] & 0x7fu) == 6u,
          "old-save generator timer uses CSBWin first-disabled fallback");

    restore_single_timer_fixture(&profile);
    raw[80u] = 0x10u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u, 0xfffeu);
    put_le16(raw, 92u, 0x012fu);
    profile.csbwin_timers[0].function = 24u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 =
        (uint8_t)(CSB_V1_THING_TYPE_ACTUATOR << 2);
    profile.csbwin_timers[0].level = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[62u] == 0xfeu &&
              raw[63u] == 0xffu && raw[90u] == 0xffu && raw[91u] == 0xffu,
          "restored TT_24 removes and frees its exact saved object");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "TT_24 releases its consumed native TIMER");


    raw[80u] = 0x10u;
    put_le16(raw, 62u, (uint16_t)(CSB_V1_THING_TYPE_ACTUATOR << 10));
    put_le16(raw, 90u, 0xfffeu);
    put_le16(raw, 92u, 0x012fu);
    restore_single_timer_fixture(&profile);
    profile.csbwin_timers[0].function = 24u;
    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[62u] == 0x00u &&
              raw[63u] == 0x0cu && raw[90u] == 0xfeu && raw[91u] == 0xffu,
          "stale TT_24 receipt cannot unlink or free a saved object");

    profile.csbwin_timers[0].function = 53u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].level = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_timers[0].time == profile.game_time + 299u &&
              profile.timeline_queue.eventCount == 1,
          "restored watchdog timer retains its CSBWin owner through +300 requeue");

    profile.game_time = profile.csbwin_timers[0].time;
    check(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_timers[0].time == profile.game_time + 299u &&
              profile.timeline_queue.eventCount == 1,
          "requeued watchdog remains owned by its original saved timer slot");

    /* Timer.cpp's DeleteTimer/SetTimer path adjusts TimerQueue before
     * SaveGame.cpp serializes the retained TIMER entry and heap. The runtime
     * tick must therefore leave a recurring saved receipt exportable rather
     * than preserving a plausible-but-stale queue order. */
    check(csb_v1_runtime_export_csbwin_core_save_to_memory(
              &profile, exported_save, sizeof(exported_save),
              &exported_save_size) == 0 && exported_save_size > 0u,
          "requeued watchdog reaches the CSBWin core-save package handoff");

    profile.csbwin_timers[0].source_index = 1u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.timeline_queue.eventCount == 0 &&
              profile.csbwin_timers[0].time == profile.game_time - 1u,
          "stale watchdog identity cannot enter a generic recurring path");

    /* CSBWin Timer.cpp ProcessTimer60and61 reads timerObj8 before the shared
     * C60/C61 movement path. The party-square, non-Lord-Chaos branch has an
     * exact source +5 requeue and does not need the unretained move/RNG data. */
    put_le16(raw, 100u, 0xfffeu);
    raw[104u] = 0u; /* DB4 monsterType: Scorpion, not mon_LordChaos (0x17). */
    dungeon.thing_data_bases[CSB_V1_THING_TYPE_GROUP] = 100;
    dungeon.thing_type_counts[CSB_V1_THING_TYPE_GROUP] = 1;
    dungeon.level_count = 2;
    dungeon.level_widths[1] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = dungeon.level_offsets[0];
    profile.current_level = 1;
    profile.party_x = 0;
    profile.party_y = 0;
    profile.csbwin_timers[0].function = 60u;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 =
        (uint8_t)(CSB_V1_THING_TYPE_GROUP << 2);
    profile.csbwin_timers[0].level = 1u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_timers[0].time == profile.game_time + 4u &&
              profile.timeline_queue.eventCount == 1,
          "restored TT_60 preserves its CSBWin payload before M10 group mutation");

    profile.game_time = profile.csbwin_timers[0].time;
    check(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_timers[0].time == profile.game_time + 4u &&
              profile.timeline_queue.eventCount == 1,
          "requeued TT_60 retains its original CSBWin timer queue owner");

    dungeon.level_count = 1;
    profile.csbwin_timers[0].level = 0u;

    /* A source-owned TT_60 whose party-square precondition is absent must
     * not fall through to M10 C60/C61, where timerObj8 has incompatible
     * generic event-payload semantics. It is consumed without inventing a
     * successor or mutating the saved TIMER receipt. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    profile.current_level = 1;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.last_timeline_dispatch.count == 1 &&
              profile.last_timeline_dispatch.records[0].eventType ==
                  DM1_EVENT_NONE &&
              profile.timeline_queue.eventCount == 0 &&
              profile.csbwin_timers[0].time == profile.game_time - 1u,
          "unsupported TT_60 receipt cannot fall through to generic M10 group handling");

    /* TT_61 shares the CSBWin timerObj8 owner but its sound and movement
     * branches are not restored. A Lord Chaos target therefore remains
     * queue-owned and mutation-blocked rather than becoming a generic C61. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    profile.current_level = 0;
    raw[104u] = 0x17u; /* DB4 monsterType: mon_LordChaos. */
    profile.csbwin_timers[0].function = 61u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.last_timeline_dispatch.count == 1 &&
              profile.last_timeline_dispatch.records[0].eventType ==
                  DM1_EVENT_NONE &&
              profile.timeline_queue.eventCount == 0 &&
              profile.csbwin_timers[0].time == profile.game_time - 1u,
          "unsupported TT_61 Lord Chaos receipt cannot reach generic M10 handling");
    raw[104u] = 0u;

    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    profile.csbwin_timers[0].function = DM1_EVENT_CPSE;
    profile.csbwin_timers[0].ubyte5 = 0u;
    profile.csbwin_timers[0].ubyte6 = 0u;
    profile.csbwin_timers[0].ubyte7 = 0u;
    profile.csbwin_timers[0].ubyte8 = 0u;
    profile.csbwin_timers[0].ubyte9 = 0u;
    profile.csbwin_timers[0].level = 0u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].time = profile.game_time;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.last_timeline_dispatch.count == 1 &&
              profile.last_timeline_dispatch.records[0].eventType ==
                  DM1_EVENT_NONE &&
              profile.timeline_queue.eventCount == 0,
          "restored TT_22 keeps CSBWin's queue-owned restart no-op");
    check(profile.csbwin_num_timer == 0 &&
              profile.csbwin_timer_queue_summary_count == 0 &&
              profile.csbwin_timers[0].function == DM1_EVENT_NONE,
          "TT_22 no-op releases its consumed native TIMER");


    /* Timer.cpp DeleteTimer clears the dispatched handle and replaces its
     * queue entry with the final handle. SetTimer then uses firstAvailTimer,
     * assigns m_timerSequence, and appends the successor before heap repair.
     * Exercise the non-identical old/new handle path rather than accepting a
     * convenient in-place watchdog rewrite. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    memset(profile.csbwin_timers, 0, sizeof(profile.csbwin_timers));
    memset(profile.csbwin_timer_queue, 0, sizeof(profile.csbwin_timer_queue));
    profile.csbwin_timer_summary_count = 2u;
    profile.csbwin_timer_summary_total = 2u;
    profile.csbwin_timer_queue_summary_count = 1u;
    profile.csbwin_timer_queue_summary_total = 1u;
    profile.csbwin_max_timers = 2u;
    profile.csbwin_num_timer = 1u;
    profile.csbwin_first_avail_timer = 0u;
    profile.csbwin_timer_sequence = 7u;
    profile.csbwin_timers[0].valid = 1u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = DM1_EVENT_NONE;
    profile.csbwin_timers[1].valid = 1u;
    profile.csbwin_timers[1].source_index = 1u;
    profile.csbwin_timers[1].function = DM1_EVENT_WATCHDOG;
    profile.csbwin_timers[1].time = profile.game_time;
    profile.csbwin_timer_queue[0] = 1u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.timeline_queue.eventCount == 1 &&
              profile.csbwin_timer_queue[0] == 0u &&
              profile.csbwin_timers[0].function == DM1_EVENT_WATCHDOG &&
              profile.csbwin_timers[0].source_index == 0u &&
              profile.csbwin_timers[0].sequence == 7u &&
              profile.csbwin_timers[0].time == profile.game_time + 299u &&
              profile.csbwin_timers[1].function == DM1_EVENT_NONE &&
              profile.csbwin_first_avail_timer == 1u &&
              profile.csbwin_timer_sequence == 8u,
          "TT_53 uses Timer.cpp DeleteTimer/SetTimer slot transaction");

    /* ProcessTT_1 increments the source TIMER before SetTimer. The queue
     * owner must nevertheless come from DeleteTimer's released handle and
     * firstAvailTimer, not an in-place rewrite of the dispatched slot. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    memset(profile.csbwin_timers, 0, sizeof(profile.csbwin_timers));
    memset(profile.csbwin_timer_queue, 0, sizeof(profile.csbwin_timer_queue));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = dungeon.level_heights[1] = 1;
    dungeon.level_offsets[1] = dungeon.level_offsets[0];
    profile.current_level = 1;
    raw[80u] = 0x82u;
    put_le16(raw, 62u, 0xfffeu);
    profile.csbwin_timer_summary_count = 2u;
    profile.csbwin_timer_summary_total = 2u;
    profile.csbwin_timer_queue_summary_count = 1u;
    profile.csbwin_timer_queue_summary_total = 1u;
    profile.csbwin_max_timers = 2u;
    profile.csbwin_num_timer = 1u;
    profile.csbwin_first_avail_timer = 0u;
    profile.csbwin_timer_sequence = 19u;
    profile.csbwin_timers[0].valid = 1u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = DM1_EVENT_NONE;
    profile.csbwin_timers[1].valid = 1u;
    profile.csbwin_timers[1].source_index = 1u;
    profile.csbwin_timers[1].function = 1u;
    profile.csbwin_timers[1].level = 1u;
    profile.csbwin_timers[1].time = profile.game_time;
    profile.csbwin_timer_queue[0] = 1u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80u] == 0x81u &&
              profile.timeline_queue.eventCount == 1 &&
              profile.csbwin_timer_queue[0] == 0u &&
              profile.csbwin_timers[0].function == 1u &&
              profile.csbwin_timers[0].source_index == 0u &&
              profile.csbwin_timers[0].sequence == 19u &&
              profile.csbwin_timers[0].time == profile.game_time &&
              profile.csbwin_timers[1].function == DM1_EVENT_NONE &&
              profile.csbwin_first_avail_timer == 1u &&
              profile.csbwin_timer_sequence == 20u,
          "TT_1 uses Timer.cpp pool ownership for door requeue");

    {
        static CSB_V1_RuntimeProfile saved_profile;
        uint8_t saved_raw[sizeof(raw)];
        saved_profile = profile;
        memcpy(saved_raw, raw, sizeof(raw));
        memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
        memset(profile.csbwin_timeline_event_queue_slot, 0xff,
               sizeof(profile.csbwin_timeline_event_queue_slot));
        memset(profile.csbwin_timers, 0, sizeof(profile.csbwin_timers));
        memset(profile.csbwin_timer_queue, 0, sizeof(profile.csbwin_timer_queue));
        raw[80] = 0x82u;
        put_le16(raw, 62u, 0xfffeu);
        profile.current_level = profile.party_x = profile.party_y = 0;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.champion_count = 1;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        profile.party_state.Champions[0].Attributes = 0;
        profile.party_state.Champions[0].HideDamageReceivedEventIndex = -1;
        profile.candidate_champion_ordinal = 0;
        profile.csbwin_timer_summary_count = profile.csbwin_timer_summary_total = 2;
        profile.csbwin_timer_queue_summary_count =
            profile.csbwin_timer_queue_summary_total = 1;
        profile.csbwin_max_timers = 2;
        profile.csbwin_num_timer = 1;
        profile.csbwin_first_avail_timer = 0;
        profile.csbwin_timers[0].valid = 1;
        profile.csbwin_timers[0].source_index = 0;
        profile.csbwin_timers[1].valid = 1;
        profile.csbwin_timers[1].source_index = 1;
        profile.csbwin_timers[1].function = 1;
        profile.csbwin_timers[1].ubyte9 = 1;
        profile.csbwin_timers[1].time = profile.game_time;
        profile.csbwin_timer_queue[0] = 1;
        check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  raw[80] == 0x80u &&
                  profile.champion_display_damage[0] > 0 &&
                  profile.party_state.Champions[0].CurrentHealth ==
                      100 - profile.champion_display_damage[0] &&
                  profile.party_state.Champions[0].HideDamageReceivedEventIndex >= 0 &&
                  profile.csbwin_timers[profile.csbwin_timer_queue[0]].ubyte9 == 1,
              "restored F0241 opens on the party and applies F0320 damage");
        profile = saved_profile;
        memcpy(raw, saved_raw, sizeof(raw));
    }

    /* Deferred ProcessTT_FALSEWALL clear requeues at +1. Its successor must
     * use DeleteTimer/SetTimer's source allocator rather than retaining the
     * dispatched slot as an M10-side convenience. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    memset(profile.csbwin_timers, 0, sizeof(profile.csbwin_timers));
    memset(profile.csbwin_timer_queue, 0, sizeof(profile.csbwin_timer_queue));
    raw[80u] = 0x14u;
    put_le16(raw, 62u, 0xfffeu);
    profile.current_level = 1;
    profile.party_x = 0;
    profile.party_y = 0;
    profile.csbwin_timer_summary_count = 2u;
    profile.csbwin_timer_summary_total = 2u;
    profile.csbwin_timer_queue_summary_count = 1u;
    profile.csbwin_timer_queue_summary_total = 1u;
    profile.csbwin_max_timers = 2u;
    profile.csbwin_num_timer = 1u;
    profile.csbwin_first_avail_timer = 0u;
    profile.csbwin_timer_sequence = 27u;
    profile.csbwin_timers[0].valid = 1u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = DM1_EVENT_NONE;
    profile.csbwin_timers[1].valid = 1u;
    profile.csbwin_timers[1].source_index = 1u;
    profile.csbwin_timers[1].function = 7u;
    profile.csbwin_timers[1].level = 1u;
    profile.csbwin_timers[1].ubyte9 = 1u;
    profile.csbwin_timers[1].time = profile.game_time;
    profile.csbwin_timer_queue[0] = 1u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80u] == 0x14u &&
              profile.timeline_queue.eventCount == 1 &&
              profile.csbwin_timer_queue[0] == 0u &&
              profile.csbwin_timers[0].function == 7u &&
              profile.csbwin_timers[0].source_index == 0u &&
              profile.csbwin_timers[0].sequence == 27u &&
              profile.csbwin_timers[0].time == profile.game_time &&
              profile.csbwin_timers[1].function == DM1_EVENT_NONE &&
              profile.csbwin_first_avail_timer == 1u &&
              profile.csbwin_timer_sequence == 28u,
          "TT_7 deferred clear uses Timer.cpp pool ownership");

    /* ProcessTT_DOOR changes the consumed TIMER to TT_1 and immediately
     * passes it to SetTimer. The conversion remains a source pool handoff,
     * rather than rewriting the dispatched handle in place. */
    memset(&profile.timeline_queue, 0, sizeof(profile.timeline_queue));
    memset(profile.csbwin_timeline_event_queue_slot, 0xff,
           sizeof(profile.csbwin_timeline_event_queue_slot));
    memset(profile.csbwin_timers, 0, sizeof(profile.csbwin_timers));
    memset(profile.csbwin_timer_queue, 0, sizeof(profile.csbwin_timer_queue));
    raw[80u] = 0x82u;
    put_le16(raw, 62u, 0xfffeu);
    profile.csbwin_timer_summary_count = 2u;
    profile.csbwin_timer_summary_total = 2u;
    profile.csbwin_timer_queue_summary_count = 1u;
    profile.csbwin_timer_queue_summary_total = 1u;
    profile.csbwin_max_timers = 2u;
    profile.csbwin_num_timer = 1u;
    profile.csbwin_first_avail_timer = 0u;
    profile.csbwin_timer_sequence = 31u;
    profile.csbwin_timers[0].valid = 1u;
    profile.csbwin_timers[0].source_index = 0u;
    profile.csbwin_timers[0].function = DM1_EVENT_NONE;
    profile.csbwin_timers[1].valid = 1u;
    profile.csbwin_timers[1].source_index = 1u;
    profile.csbwin_timers[1].function = 10u;
    profile.csbwin_timers[1].level = 1u;
    profile.csbwin_timers[1].time = profile.game_time;
    profile.csbwin_timer_queue[0] = 1u;
    check(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1 && raw[80u] == 0x81u &&
              profile.timeline_queue.eventCount == 1 &&
              profile.csbwin_timer_queue[0] == 0u &&
              profile.csbwin_timers[0].function == 1u &&
              profile.csbwin_timers[0].source_index == 0u &&
              profile.csbwin_timers[0].sequence == 32u &&
              profile.csbwin_timers[0].time == profile.game_time &&
              profile.csbwin_timers[1].function == DM1_EVENT_NONE &&
              profile.csbwin_first_avail_timer == 1u &&
              profile.csbwin_timer_sequence == 33u,
          "TT_DOOR conversion uses Timer.cpp pool ownership");
    profile.current_level = 0;
    dungeon.level_count = 1;
    {
        struct DM1_Event_V1 altar = {0};
        csb_v1_runtime_init(&profile, NULL);
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 2;
        profile.champion_count = 2;
        profile.party_state.Champions[0].CurrentHealth = 50;
        profile.party_state.Champions[0].Cell = 0;
        profile.party_state.Champions[1].CurrentHealth = 0;
        profile.party_state.Champions[1].MaximumHealth = 100;
        profile.party_state.Champions[1].Cell = 0;
        profile.party_state.Champions[1].Slots[0] = 123;
        altar.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
        altar.type = DM1_EVENT_VI_ALTAR_REBIRTH;
        altar.priority = 1;
        altar.b_mapX = (uint8_t)profile.party_x;
        altar.b_mapY = (uint8_t)profile.party_y;
        altar.c_effect = 2;
        check(dm1v1_event_add(&profile.timeline_queue, &altar) >= 0 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.party_state.Champions[1].CurrentHealth == 0 &&
                  profile.timeline_queue.eventCount == 2,
              "C13 step 2 creates the rebirth effect and schedules step 1");
        check(profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SPELL &&
                  profile.audio_runtime.totalCompletedPlays > 0,
              "C13 step 2 plays the F0213 rebirth cloud spell sound");
        profile.game_time += 5;
        check(csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.party_state.Champions[1].CurrentHealth == 0,
              "C13 step 1 cannot revive without matching bones");
        altar.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
        altar.c_effect = 0;
        check(dm1v1_event_add(&profile.timeline_queue, &altar) >= 0 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.party_state.Champions[1].MaximumHealth == 98 &&
                  profile.party_state.Champions[1].CurrentHealth == 49 &&
                  profile.party_state.Champions[1].Cell == 1 &&
                  profile.party_state.Champions[1].Slots[0] == 0xffffu &&
                  profile.party_state.Champions[0].CurrentHealth == 50,
              "C13 step 0 uses priority as champion identity and restores source state");
        profile.dungeon_handle = &dungeon;
        dungeon.thing_data_bases[10] = 100;
        dungeon.thing_type_counts[10] = 1;
        raw[80] = 0x30u;
        put_le16(raw, 62u, (uint16_t)(10u << 10));
        put_le16(raw, 100u, 0xfffeu);
        put_le16(raw, 102u, (uint16_t)(5u | (1u << 14)));
        profile.party_state.Champions[1].CurrentHealth = 0;
        altar.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
        altar.b_mapX = 0;
        altar.b_mapY = 0;
        altar.c_effect = 1;
        check(dm1v1_event_add(&profile.timeline_queue, &altar) >= 0 &&
                  csb_v1_runtime_tick_v1(&profile) == 1 &&
                  raw[100] == 0xffu && raw[101] == 0xffu &&
                  profile.party_state.Champions[1].CurrentHealth == 0,
              "C13 step 1 consumes only matching champion bones");
        ++profile.game_time;
        check(csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.party_state.Champions[1].CurrentHealth > 0,
              "C13 step 1 schedules resurrection on the next tick");

        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 2;
        profile.champion_count = 2;
        profile.leader_index = 0;
        profile.party_x = 0;
        profile.party_y = 1;
        profile.party_dir = 0;
        profile.party_state.LeaderHandThing = (uint16_t)(10u << 10);
        profile.party_state.Champions[1].MaximumHealth = 100;
        dungeon.level_heights[0] = 2;
        raw[80] = 0x10u;
        raw[81] = 0x20u;
        put_le16(raw, 62u, 0xfffeu);
        put_le16(raw, 100u, 0xfffeu);
        put_le16(raw, 102u, (uint16_t)(5u | (1u << 14)));
        {
            uint16_t grabbed = 0xffffu;
            check(csb_v1_runtime_drop_leader_hand_into_alcove_pc34(&profile, 0) &&
                      profile.timeline_queue.eventCount == 0 &&
                      csb_v1_runtime_grab_alcove_object_pc34(&profile, &grabbed) &&
                      (grabbed & 0x3fffu) == (10u << 10),
                  "ordinary alcoves accept and return bones without rebirth");
        }
        check(csb_v1_runtime_drop_leader_hand_into_alcove_pc34(&profile, 1) &&
                  profile.party_state.LeaderHandThing == 0xffffu &&
                  profile.timeline_queue.eventCount == 1,
              "Vi Altar alcove accepts original bones and schedules C13");
        ++profile.game_time;
        (void)csb_v1_runtime_tick_v1(&profile);
        profile.game_time += 5;
        (void)csb_v1_runtime_tick_v1(&profile);
        ++profile.game_time;
        (void)csb_v1_runtime_tick_v1(&profile);
        check(raw[100] == 0xffu && raw[101] == 0xffu &&
                  profile.party_state.Champions[1].CurrentHealth == 49,
              "Vi Altar consumes the dropped bones and revives their owner");
    }
    return failures == 0 ? 0 : 1;
}
